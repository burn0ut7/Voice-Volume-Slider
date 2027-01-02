// One synchronous antenna sample for the hardware hint and interference
// paths of this transmission. Keep the raw values until after dispatch.
// The wire encoding loses stance precision and cannot reconstruct the site.
class GRAY_TransmitSite : GRAY_RadioCover
{
	int KHz, Model, Fit;
	bool Rack;
	vector Position;
	float Height;

	//------------------------------------------------------------------------------------------------
	void Read(IEntity body, BaseTransceiver source, int frequency, out IEntity anchor = null, out vector feed = "0 0 0", out int mountCm = 0)
	{
		KHz = frequency;
		Position = body.GetOrigin();
		Height = GRAY_FieldLink.Height(body);
		Fit = GRAY_RadioKit.Read(source, Model, Rack);
		Probe(body, Position + Vector(0, Height, 0), true, KHz * 0.001, Rack);
		anchor = body;
		if (!Rack)
			return;
		Position = GRAY_VehicleStation.RackPosition(body, mountCm, anchor, feed);
		Height = mountCm * 0.01;
		if (Kind(State) == ROOF || GRAY_GroundAntenna.Of(anchor))
			State = OUTSIDE;
	}
}

// Only the owning controller of a native, eligible receiving dial gets the
// snapshot. It cannot start playback.
class GRAY_HardwareMessage : GRAY_RelayMessage
{
	BaseTransceiver Source;
	bool First;
	IEntity Body;
	vector Position;
	vector Velocity;
	WorldTimestamp Stamp;
	int Equipment;
	int Fit;
	ref GRAY_TransmitSite Site;

	//------------------------------------------------------------------------------------------------
	protected void Sample()
	{
		ChimeraWorld world = GetGame().GetWorld();
		Stamp = world.GetServerTimestamp();
		IEntity anchor;
		vector feed;
		int mountCm;
		Site = new GRAY_TransmitSite();
		Site.Read(Body, Source, Source.GetFrequency(), anchor, feed, mountCm);
		Fit = Site.Fit;
		Position = Site.Position;
		Velocity = GRAY_HardwareHint.Speed(anchor, Position, feed);
		Equipment = GRAY_HardwareHint.Pack(GRAY_RadioHardware.Code(Site.Model, Source), Site.Rack, Site.State, Site.Height, mountCm);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		if (!Body || !Source || Source.GetFrequency() != freq || !Source.GetRadio() || !Source.GetRadio().IsPowered())
			return;
		if (!Site)
			Sample();
		pc.GRAY_ForwardHardware(this, receiverId, index, freq);
	}
}

// Short-lived listener state. Keep the old prediction only long enough to
// blend away the error at a new sample. Never integrate from a predicted point.
class GRAY_HardwareHint
{
	static const int LIFE = 2500;
	static const int HORIZON = 1250;
	static const int BLEND = 250;
	protected static const int SLOW_REPORT = 2000;
	protected static const int CHANGE_SQ = 3 * 3;
	protected static const int SNAP_METRES = 40;
	protected float m_fHorizon = HORIZON;
	int Sender;
	BaseTransceiver Dial;
	int KHz;
	int Model;
	int Fit;
	bool Rack;
	float Expires;
	int TxCover;
	int TxCode;
	float Height;
	float Sampled;
	vector Velocity;
	protected vector m_vPosition;
	protected vector m_vError;
	protected float m_fReceived;
	protected float m_fGround;
	protected int m_iWater;
	protected bool m_bGroundKnown;
	protected WorldTimestamp m_Stamp;

	//------------------------------------------------------------------------------------------------
	static vector Speed(IEntity body, vector position = "0 0 0", vector feed = "0 0 0")
	{
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(body);
		if (vehicle)
			body = vehicle;
		Physics physics = body.GetPhysics();
		if (physics)
		{
			// Extrapolate the antenna, including the tangential velocity of
			// a tail-mounted whip in a turn. The wire format is unchanged.
			vector velocity;
			if (feed != vector.Zero)
			{
				position[1] = position[1] + feed[1];
				velocity = physics.GetVelocityAt(position);
			}
			else
				velocity = physics.GetVelocity();
			float speedSq = velocity.LengthSq();
			if (speedSq >= 0.04 && speedSq <= 350 * 350)
				return velocity;
		}
		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	// Bits 0..18 carry the model, mount, cover, stance and cabin loss or rack height.
	// The receiving dial retains all 12 positive bits. Bit 31 carries the new
	// model high bit, leaving every existing equipment and dial value intact.
	static const int INDEX_SHIFT = 19;
	static const int INDEX_MASK = 4095;
	static const int POSE_MASK = ((1 << INDEX_SHIFT) - 1) | (1 << 31);

	static int Code(int equipment)
	{
		return (equipment & 7) | ((equipment >> 28) & 8);
	}

	static int Slot(int equipment)
	{
		return (equipment >> INDEX_SHIFT) & INDEX_MASK;
	}
	// Unused combination of prone and crouch. The rack still owns all ten mount bits.
	static const int SEATED = 128 | 256;

	//------------------------------------------------------------------------------------------------
	static bool Immersed(BaseWorld world, vector at, float height)
	{
		int water;
		float surface = GRAY_RadioPath.Surface(world, at[0], at[2], water);
		return water != 0 && at[1] + height < surface - GRAY_RadioPath.SWELL;
	}

	//------------------------------------------------------------------------------------------------
	static int Pack(int model, bool rack, int cover, float height, int mountCm = 0)
	{
		int kind = GRAY_RadioCover.Kind(cover);
		int encoded = (model & 7) | ((model & 8) << 28);
		if (rack)
		{
			// The external antenna has neither a cabin penalty nor an operator stance.
			if (kind == GRAY_RadioCover.ROOF)
				kind = GRAY_RadioCover.OUTSIDE;
			return encoded | 8 | (kind << 4) | (GRAY_VehicleStation.MountCm(mountCm) << 9);
		}
		int state = encoded | (kind << 4);
		int loss = GRAY_RadioCover.Vehicle(cover);
		if (height == GRAY_RadioCabin.HEAD && (kind == GRAY_RadioCover.ROOF || kind == GRAY_RadioCover.EXPOSED))
			state |= SEATED | (loss << 9);
		else if (loss > 0)
			state |= 256 | (loss << 9);
		else if (height < 0.5)
			state |= 128;
		else if (height < 1.5)
			state |= 256;
		return state;
	}

	//------------------------------------------------------------------------------------------------
	static bool Report(float elapsed, vector previous, vector velocity, vector position, vector speed)
	{
		if (elapsed >= SLOW_REPORT)
			return true;
		if (elapsed < 500)
			return false;
		// Leave a lost-report margin on aircraft without a per-listener timer.
		if (elapsed >= 750 && speed.LengthSq() >= 1600)
			return true;
		if (elapsed >= 1000 && speed.LengthSq() > 0)
			return true;
		vector expected = previous + velocity * (elapsed * 0.001);
		return vector.DistanceSq(expected, position) >= CHANGE_SQ || vector.DistanceSq(velocity, speed) >= CHANGE_SQ;
	}

	//------------------------------------------------------------------------------------------------
	bool Accept(int freq, int equipment, vector position, vector speed, WorldTimestamp stamp, float now, float delay, int fit = 0)
	{
		bool same = KHz == freq && now < Expires;
		if (delay >= LIFE || (now < Expires && !stamp.Greater(m_Stamp)))
			return false;
		m_Stamp = stamp;
		KHz = freq;
		int code = Code(equipment);
		Model = GRAY_RadioHardware.Decode(code);
		TxCode = code;
		Fit = fit;
		Rack = (equipment & 8) != 0;
		TxCover = (equipment >> 4) & 7;
		int body = (equipment >> 9) & 1023;
		if (Rack)
		{
			// Earlier reports used these bits for the occupant's cabin loss.
			if (TxCover == GRAY_RadioCover.ROOF)
				body = 0;
			Height = GRAY_VehicleStation.MountCm(body) * 0.01;
		}
		else
		{
			if (TxCover == GRAY_RadioCover.ROOF)
				TxCover = GRAY_RadioCover.Inside(body);
			Height = 1.5;
			if ((equipment & SEATED) == SEATED)
				Height = GRAY_RadioCabin.HEAD;
			else if (equipment & 128)
				Height = 0.38;
			else if (equipment & 256)
				Height = 1.05;
		}
		Update(position, speed, now, Math.Max(delay, 0), same);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Update(vector position, vector speed, float now, float delay, bool smooth)
	{
		vector old;
		float horizon = HORIZON;
		if (smooth)
		{
			old = Predict(now);
			// Confirm the motion from two real fixes before bridging a paced
			// update. Limit extra travel to one correctable position error.
			float interval = now - delay - Sampled;
			if (interval >= 500 && speed != vector.Zero && vector.DistanceSq(Velocity, speed) < CHANGE_SQ)
			{
				vector expected = m_vPosition + Velocity * (interval * 0.001);
				if (vector.DistanceSq(expected, position) < CHANGE_SQ)
					horizon = Math.Min(SLOW_REPORT, HORIZON + SNAP_METRES * 1000.0 / speed.Length());
			}
		}
		m_fHorizon = horizon;
		m_vPosition = position;
		Velocity = speed;
		m_fReceived = now;
		Sampled = now - delay;
		Expires = Sampled + LIFE;
		m_bGroundKnown = false;
		m_vError = vector.Zero;
		if (!smooth)
			return;
		vector error = old - Predict(now);
		// Avoid tracing an invented journey after a respawn or teleport.
		if (error.LengthSq() <= SNAP_METRES * SNAP_METRES)
			m_vError = error;
	}

	//------------------------------------------------------------------------------------------------
	vector Predict(float now)
	{
		float seconds = Math.Clamp(now - Sampled, 0, m_fHorizon) * 0.001;
		float blend = Math.Clamp(1 - (now - m_fReceived) / BLEND, 0, 1);
		return m_vPosition + Velocity * seconds + m_vError * blend;
	}

	//------------------------------------------------------------------------------------------------
	// A single wave can put a floating hull on a steep downward trajectory.
	// Never infer a dive from that velocity. Keep the measured draft and use
	// only the blend interval for heave. Release that limit as a climb clears
	// half to all the swell allowance in one blend interval (1.2 to 2.4 m/s).
	// Use this between path updates too, without another terrain query.
	vector Motion(float now)
	{
		vector position = Predict(now);
		if (!m_bGroundKnown || !m_iWater)
			return position;
		float origin = m_vPosition[1];
		float floor = origin - Math.Max(0, m_fGround);
		if (m_fGround > 2)
		{
			position[1] = Math.Max(position[1], floor);
			return position;
		}
		// An actual dunk or recovery overrides the previous extrapolation.
		// The hull origin can be well underwater while a roof mast stays dry.
		float age = Math.Clamp(now - Sampled, 0, HORIZON);
		position[1] = Math.Max(origin + Velocity[1] * age * 0.001, floor);
		if (age <= BLEND || m_fGround + Height < -GRAY_RadioPath.SWELL)
			return position;
		float climb = Velocity[1] * (0.002 * BLEND / GRAY_RadioPath.SWELL) - 1;
		float share = Math.Clamp(climb, BLEND / age, 1);
		position[1] = Math.Lerp(origin, position[1], share);
		return position;
	}

	//------------------------------------------------------------------------------------------------
	// Follow the road or water surface, never the seabed. Preserve elevation
	// above the ground for aircraft and raised structures.
	vector Locate(BaseWorld world, float now)
	{
		if (!m_bGroundKnown)
		{
			if (Velocity == vector.Zero && m_vError == vector.Zero)
				return m_vPosition;
			m_fGround = m_vPosition[1] - GRAY_RadioPath.Surface(world, m_vPosition[0], m_vPosition[2], m_iWater);
			m_bGroundKnown = true;
		}
		vector position = Motion(now);
		if (!m_iWater && Math.AbsFloat(m_fGround) <= 2 && Math.AbsFloat(Velocity[1]) < 8)
			position[1] = GRAY_RadioPath.Surface(world, position[0], position[2]) + m_fGround;
		return position;
	}
}

modded class SCR_VoNComponent
{
	protected BaseTransceiver m_GRAYPublished;
	protected SCR_VONController m_GRAYKeyDriver;
	protected BaseTransceiver m_GRAYAccepted;
	protected float m_GRAYNextCheck;
	protected float m_GRAYSentAt;
	protected int m_GRAYReportedKHz;
	protected int m_iGRAYReportedFit;
	protected bool m_bGRAYReportedWet;
	protected float m_fGRAYReportedHeight;
	protected vector m_vGRAYOrigin;
	protected vector m_vGRAYSpeed;
	protected float m_fGRAYKeyed;
	protected bool m_bGRAYKeyWatch;

	//------------------------------------------------------------------------------------------------
	override protected event void OnCapture(BaseTransceiver transmitter)
	{
		super.OnCapture(transmitter);
		GRAY_ReportRadioUse(transmitter);
	}

	//------------------------------------------------------------------------------------------------
	// The controller knows about key-up earlier than a gap in the native
	// capture stream. Keep the timeout for routes without controller edges.
	void GRAY_ControllerKey(SCR_VONController driver, BaseTransceiver tx)
	{
		if (m_bGRAYKeyWatch && (!tx || (m_GRAYPublished && m_GRAYPublished != tx)))
			GRAY_EndRadioUse();
		m_GRAYAccepted = tx;
		m_GRAYKeyDriver = driver;
		if (tx)
			GRAY_ReportRadioUse(tx);
	}

	void GRAY_ReportRadioUse(BaseTransceiver transmitter)
	{
		// Capture can drain after key-up revoked a temporary exterior radio.
		if (!transmitter || !transmitter.GetRadio() || !transmitter.GetRadio().IsPowered() || GRAY_IsSpectator())
			return;
		IEntity device = transmitter.GetRadio().GetOwner();
		if (!device || device.IsDeleted())
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		m_fGRAYKeyed = now;
		int freq = transmitter.GetFrequency();
		bool same = transmitter == m_GRAYPublished && freq == m_GRAYReportedKHz;
		if (same && now < m_GRAYNextCheck)
			return;
		m_GRAYNextCheck = now + 250;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !pc.GetControlledEntity() || pc.GetControlledEntity().FindComponent(SCR_VoNComponent) != this)
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(transmitter);
		if (endpoint && !endpoint.m_bRack)
			return;
		IEntity body = pc.GetControlledEntity();
		int model;
		bool rack;
		int fit = GRAY_RadioKit.Read(transmitter, model, rack);
		IEntity anchor = body;
		vector at, feed;
		float height;
		if (rack)
		{
			int mount;
			at = GRAY_VehicleStation.RackPosition(body, mount, anchor, feed);
			height = mount * 0.01;
		}
		else
		{
			at = body.GetOrigin();
			height = GRAY_FieldLink.Height(body);
		}
		vector speed = GRAY_HardwareHint.Speed(anchor, at, feed);
		// A wave or seat change can cross the waterline without moving
		// three metres. Use the existing rate-limited report at either edge.
		bool wet = m_bGRAYReportedWet;
		if (!same || at != m_vGRAYOrigin || height != m_fGRAYReportedHeight)
			wet = GRAY_HardwareHint.Immersed(body.GetWorld(), at, height);
		if (same && fit == m_iGRAYReportedFit && wet == m_bGRAYReportedWet && height == m_fGRAYReportedHeight && !GRAY_HardwareHint.Report(now - m_GRAYSentAt, m_vGRAYOrigin, m_vGRAYSpeed, at, speed))
			return;
		// A quick re-key can fall inside the existing server report budget.
		// Leave the new key unpublished and retry on capture or the watch.
		if (!m_bGRAYKeyWatch)
		{
			m_bGRAYKeyWatch = true;
			GetGame().GetCallqueue().CallLater(GRAY_WatchKey, 200, true);
		}
		if (!same && m_GRAYSentAt > 0 && now - m_GRAYSentAt < 250)
			return;
		m_GRAYPublished = transmitter;
		m_GRAYReportedKHz = freq;
		m_iGRAYReportedFit = fit;
		m_bGRAYReportedWet = wet;
		m_fGRAYReportedHeight = height;
		m_GRAYSentAt = now;
		m_vGRAYOrigin = at;
		m_vGRAYSpeed = speed;
		pc.GRAY_ReportHardware(transmitter);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_WatchKey()
	{
		if (m_GRAYAccepted && m_GRAYKeyDriver && m_GRAYKeyDriver.RelayRadioActive(m_GRAYAccepted)
			&& m_GRAYAccepted.GetRadio() && m_GRAYAccepted.GetRadio().IsPowered())
		{
			GRAY_ReportRadioUse(m_GRAYAccepted);
			return;
		}
		if (!m_GRAYAccepted && GetGame().GetWorld().GetWorldTime() - m_fGRAYKeyed < 300)
			return;
		GRAY_EndRadioUse();
	}

	protected void GRAY_EndRadioUse()
	{
		m_GRAYAccepted = null;
		m_GRAYKeyDriver = null;
		m_bGRAYKeyWatch = false;
		m_GRAYPublished = null;
		GetGame().GetCallqueue().Remove(GRAY_WatchKey);
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GRAY_ReportRelease();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_bGRAYKeyWatch && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(GRAY_WatchKey);
		super.OnDelete(owner);
	}
}

// A player's authorized receiving sets share one rolling hardware budget.
// Never count voice packets here. Keep only sender IDs and times, never
// hold a delivery or re-send a report after permissions might have changed.
class GRAY_HardwareBudget
{
	static const int MIN_LIMIT = 16;
	static const int DEFAULT_LIMIT = 48;
	protected static const int WINDOW_MS = 1000;
	// A full bucket plus one second of refill bounds the recent history.
	protected static const int HISTORY = DEFAULT_LIMIT * 2;

	protected float m_aTime[HISTORY];
	protected int m_aSender[HISTORY];
	protected ref map<int, int> m_mLast = new map<int, int>();
	protected ref map<int, float> m_mWaiting;
	protected float m_fSweep;
	protected int m_iHead;
	protected int m_iCount;
	protected float m_fLast;
	protected float m_fCredit = DEFAULT_LIMIT * WINDOW_MS;
	bool Paced;

	//------------------------------------------------------------------------------------------------
	int RecentCount()
	{
		return m_iCount;
	}

	//------------------------------------------------------------------------------------------------
	// Contention only. Protect the next fresh offer from a missed sender.
	// A silent station loses its turn when its last report would expire.
	protected int Waiting(float now)
	{
		if (!m_mWaiting)
			return 0;
		if (now >= m_fSweep)
		{
			m_fSweep = now + GRAY_HardwareHint.LIFE;
			for (int i = m_mWaiting.Count() - 1; i >= 0; i--)
			{
				float expires = m_mWaiting.GetElement(i);
				if (now >= expires)
					m_mWaiting.Remove(m_mWaiting.GetKey(i));
				else
					m_fSweep = Math.Min(m_fSweep, expires);
			}
		}
		return m_mWaiting.Count();
	}

	//------------------------------------------------------------------------------------------------
	bool Admit(float now, int sender, int limit, bool first = false)
	{
		while (m_iCount && now >= m_aTime[m_iHead] + WINDOW_MS)
		{
			int previous = m_aSender[m_iHead];
			if (m_mLast.Get(previous) == m_iHead)
				m_mLast.Remove(previous);
			m_iHead = (m_iHead + 1) % HISTORY;
			m_iCount--;
		}

		// A new PTT can spend idle credit even if the last second included
		// repeated fixes. Never borrow from future seconds. One report
		// costs WINDOW_MS units and a millisecond earns 'limit' units.
		m_fCredit = Math.Min(limit * WINDOW_MS, m_fCredit + (now - m_fLast) * limit);
		m_fLast = now;
		int reserved = Waiting(now);
		bool owed = reserved > 0 && m_mWaiting.Contains(sender);
		// When there isn't room for two reports from every active station,
		// prefer one from each before spending another on the same station.
		bool recent = m_mLast.Contains(sender);
		Paced = !first && !owed && recent
			&& (m_mLast.Count() * 2 > limit || reserved > 0 || m_iCount >= limit);
		if (Paced)
			return false;
		bool full = m_iCount >= limit && (!first || recent);
		if (m_iCount >= HISTORY || m_fCredit < WINDOW_MS || full || (!first && !owed && m_iCount + reserved >= limit))
		{
			if (!owed && reserved < limit)
			{
				if (!m_mWaiting)
					m_mWaiting = new map<int, float>();
				if (!reserved)
					m_fSweep = now + GRAY_HardwareHint.LIFE;
				m_mWaiting.Set(sender, now + GRAY_HardwareHint.LIFE);
			}
			return false;
		}
		if (owed)
			m_mWaiting.Remove(sender);
		m_fCredit -= WINDOW_MS;
		int slot = (m_iHead + m_iCount) % HISTORY;
		m_aTime[slot] = now;
		m_aSender[slot] = sender;
		m_mLast.Set(sender, slot);
		m_iCount++;
		return true;
	}
}

modded class SCR_PlayerController
{
	[RplProp(condition: RplCondition.OwnerOnly)]
	protected RplId m_GRAYListenerId = RplId.Invalid();

	protected float m_GRAYNextHardware;
	protected BaseTransceiver m_GRAYMonitorTx;
	protected ref array<GRAY_MonitorReceiver> m_GRAYWatched;
	protected int m_iGRAYMonitorKHz;
	protected float m_fGRAYMonitorUntil;
	protected ref GRAY_HardwareBudget m_GRAYHardwareReturns;
	protected ref GRAY_RivalReport m_GRAYRivalReport;
	protected GRAY_RadioWindow m_GRAYLastReportWindow;

	//------------------------------------------------------------------------------------------------
	protected void GRAY_ReportRival(BaseTransceiver dial, GRAY_HardwareMessage hardware)
	{
		if (!GRAY_RivalMessage.Enabled)
		{
			m_GRAYRivalReport = null;
			return;
		}

		m_GRAYRivalReport = new GRAY_RivalReport();
		m_GRAYRivalReport.Send(this, dial, hardware);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_ReportHardware(BaseTransceiver dial)
	{
		BaseRadioComponent radio = dial.GetRadio();
		RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return;
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			if (dial != radio.GetTransceiver(i))
				continue;
			if (GRAY_MeshReceiver.Device(dial))
			{
				GRAY_KeyMesh(dial, node.Id(), i);
				return;
			}
			if (Replication.IsServer())
				RpcAsk_GRAYHardware(node.Id(), i, dial.GetFrequency());
			else
				Rpc(RpcAsk_GRAYHardware, node.Id(), i, dial.GetFrequency());
			return;
		}
	}

	protected BaseTransceiver GRAY_OwnedDial(RplId radioId, int index, int freq, bool receiving = false)
	{
		IEntity body = GetControlledEntity();
		if (!body)
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(radioId));
		if (!node || !node.GetEntity())
			return null;
		BaseRadioComponent radio = BaseRadioComponent.Cast(node.GetEntity().FindComponent(BaseRadioComponent));
		if (!radio || index < 0 || index >= radio.TransceiversCount() || radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return null;
		BaseTransceiver dial = radio.GetTransceiver(index);
		if (!GRAY_StillOwned(dial, body, freq, receiving))
			return null;
		return dial;
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void RpcAsk_GRAYHardware(RplId radioId, int index, int freq)
	{
		GRAY_HardwareRequest(radioId, index, freq, 0);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_HardwareRequest(RplId radioId, int index, int freq, int meshSerial)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (!Replication.IsServer() || now < m_GRAYNextHardware)
			return;
		m_GRAYNextHardware = now + 250;
		BaseTransceiver dial = GRAY_OwnedDial(radioId, index, freq);
		if (!dial)
			return;
		GRAY_ASIPConsole pack = GRAY_ASIPConsole.From(dial);
		if (pack && (!pack.CanTransmit() || (pack.Changeover() && pack.Changeover() != freq)))
			return;
		GRAY_MPU5Component meshRadio = GRAY_MeshReceiver.Device(dial);
		if ((meshRadio && !meshSerial) || (!meshRadio && meshSerial))
			return;
		// The regular hardware report and the ordered MPU5 request share
		// the same ownership checks, expiry, budget and release.
		// A valid change of set or tuning supersedes the old report, even
		// when an explicit key-up has not reached the server yet.
		if (m_GRAYMonitorTx && (m_GRAYMonitorTx != dial || m_iGRAYMonitorKHz != freq))
			GRAY_RivalReport.End(this);
		bool keyDown = !m_GRAYMonitorTx || now >= m_fGRAYMonitorUntil;
		if (!GRAY_RackPTT.CanKey(this, dial, now))
			return;
		m_GRAYMonitorTx = dial;
		m_iGRAYMonitorKHz = freq;
		m_fGRAYMonitorUntil = now + GRAY_Rival.LIFE;
		if (keyDown && m_GRAYWatched)
		{
			foreach (GRAY_MonitorReceiver watch : m_GRAYWatched)
			{
				if (watch)
					watch.Keyed(dial.GetRadio());
			}
		}
		GRAY_ASIPCarrier(dial, keyDown, now, m_fGRAYMonitorUntil);
		if (keyDown)
			GRAY_RackPTT.Changed(this, dial);
		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		int started;
		if (window)
		{
			started = System.GetTickCount();
			window.Reports++;
			if (window != m_GRAYLastReportWindow)
			{
				m_GRAYLastReportWindow = window;
				window.Senders++;
			}
		}

		if (keyDown && GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
		{
			SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
			if (mode)
				mode.GRAY_SpeakerKeyDown(this, now);
		}
		if (meshRadio)
		{
			GRAY_AdmitMesh(meshRadio, dial, meshSerial, now);
			if (window)
				window.DispatchMs += window.Measure(started);
			return;
		}
		GRAY_HardwareMessage message = new GRAY_HardwareMessage();
		message.Source = dial;
		message.First = keyDown;
		message.Body = GetControlledEntity();
		message.Sender = GetPlayerId();
		message.SetEncryptionKey(dial.GetRadio().GetEncryptionKey());
		dial.BeginTransmission(message);
		GRAY_ReportRival(dial, message);
		if (window)
			window.DispatchMs += window.Measure(started);
	}

	//------------------------------------------------------------------------------------------------
	// A bystander's receiver is a separate native radio. Apply the
	// physical set's transmit lock there as well, across all its dials.
	bool GRAY_KeysPortable(GRAY_RadioSpeaker source, float now)
	{
		return m_GRAYMonitorTx && now < m_fGRAYMonitorUntil && source.Anchor == GetControlledEntity()
			&& source.SameRadio(m_GRAYMonitorTx, null) && !GRAY_RadioDuplex.FullDuplex()
			&& GRAY_StillOwned(m_GRAYMonitorTx, source.Anchor, m_iGRAYMonitorKHz);
	}

	//------------------------------------------------------------------------------------------------
	// A validated press can select the other panel in the same vehicle.
	// This is a tuning hint only. Native reception and RF still gate audio.
	bool GRAY_CarriesSpeaker(GRAY_RadioSpeaker source, IEntity body, float now)
	{
		if (!m_GRAYMonitorTx || now >= m_fGRAYMonitorUntil || source.Frequency != m_iGRAYMonitorKHz)
			return false;
		if (!GRAY_StillOwned(m_GRAYMonitorTx, body, m_iGRAYMonitorKHz))
			return false;
		BaseRadioComponent tx = m_GRAYMonitorTx.GetRadio();
		if (tx.GetEncryptionKey() != source.Key)
			return false;
		if (!source.Panel)
			return source.Dial && source.Dial.GetRadio() != tx;
		GRAY_VehicleEndpoint sender = GRAY_VehicleEndpoint.From(m_GRAYMonitorTx);
		return (!sender || sender.RackUnit() != source.Panel) && source.Panel.Frequency(source.Channel) == source.Frequency && source.Panel.Audible(source.Key);
	}

	//------------------------------------------------------------------------------------------------
	// Only a second physical set may return the caller's voice, even if
	// several crew endpoints or two dials share the transmitting set.
	bool GRAY_MonitorSpeaker(GRAY_RadioSpeaker source, IEntity body, float now)
	{
		return m_GRAYMonitorTx && !m_GRAYMonitorTx.IsMuted() && !source.PanelBusy && GRAY_CarriesSpeaker(source, body, now);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_ForwardHardware(GRAY_HardwareMessage message, RplId receiverId, int index, int freq)
	{
		if (!Replication.IsServer())
			return;
		// Only a validated destination may spend this listener's allowance.
		if (index < 0 || index > GRAY_HardwareHint.INDEX_MASK)
			return;
		BaseTransceiver rx = GRAY_OwnedDial(receiverId, index, freq, true);
		if (!rx || rx.IsMuted() || rx.GetRadio().GetEncryptionKey() != message.Source.GetRadio().GetEncryptionKey())
			return;
		// A matching native carrier can stop the installed scanner even when
		// the owner has no menu open. Only a verified receiving dial on the
		// same net is eligible. No client supplies a channel or hang time.
		GRAY_ASIPConsole panel = GRAY_ASIPConsole.From(rx);
		if (panel && panel.Kind() == GRAY_EPackType.RT1796 && (panel.Controls() & GRAY_FalconReceiver.AUTO_SCAN))
		{
			GRAY_FalconReceiver scan = GRAY_FalconReceiver.Cast(panel.Machine());
			if (scan && GRAY_RadioHardware.Compatible(GRAY_HardwareHint.Code(message.Equipment), scan.HardwareCode()))
				scan.Heard(scan.Channel(), GRAY_ASIPMachine.Now());
		}
		if (!m_GRAYHardwareReturns)
			m_GRAYHardwareReturns = new GRAY_HardwareBudget();
		int limit = GRAY_Features.ServerHardwareLimit;
		bool admitted = m_GRAYHardwareReturns.Admit(GetGame().GetWorld().GetWorldTime(), message.Sender, limit, message.First);
		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		if (window)
		{
			int count = m_GRAYHardwareReturns.RecentCount();
			window.HardwarePeak = Math.Max(window.HardwarePeak, count);
			if (message.First)
				window.HardwareStarts++;
			if (!admitted)
			{
				window.Limited++;
				if (m_GRAYHardwareReturns.Paced)
					window.HardwarePaced++;
				else if (message.First)
					window.HardwareStartLimited++;
			}
		}
		if (!admitted)
			return;
		// Keep the eight-argument RPC and its byte count. The old index slot
		// now carries exact mW and antenna ID, even beyond body replication.
		int pose = message.Equipment | (index << GRAY_HardwareHint.INDEX_SHIFT);
		if (GRAY_RadioWindow.Active)
		{
			GRAY_RadioWindow.Active.Forwarded++;
			if (receiverId == m_GRAYListenerId)
				GRAY_RadioWindow.Active.SpeakerHardware++;
		}
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYHardware(message.Sender, receiverId, message.Fit, freq, pose, message.Position, message.Velocity, message.Stamp);
		else
			Rpc(RpcDo_GRAYHardware, message.Sender, receiverId, message.Fit, freq, pose, message.Position, message.Velocity, message.Stamp);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYHardware(int sender, RplId receiverId, int fit, int freq, int pose, vector position, vector speed, WorldTimestamp stamp)
	{
		SCR_PlayerController listener = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!listener || this != listener || listener.GRAY_IsVoiceBlocked(sender))
			return;
		int index = GRAY_HardwareHint.Slot(pose);
		BaseTransceiver dial = GRAY_OwnedDial(receiverId, index, freq, true);
		if (!dial || dial.IsMuted())
			return;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (slider)
			slider.GRAY_Hardware(sender, dial, freq, pose & GRAY_HardwareHint.POSE_MASK, position, speed, stamp, fit);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CurrentMesh(GRAY_MeshCall call, float now)
	{
		return m_GRAYMonitorTx == call.Dial && m_iGRAYMonitorKHz == call.Frequency && now < m_fGRAYMonitorUntil
			&& GRAY_StillOwned(call.Dial, call.Body, call.Frequency);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CanHearMesh(BaseTransceiver dial, int freq)
	{
		return Replication.IsServer() && GRAY_StillOwned(dial, GetControlledEntity(), freq, true);
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver GRAY_MeshDial(RplId device, int index, int freq)
	{
		return GRAY_OwnedDial(device, index, freq, true);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CanTune(BaseTransceiver dial)
	{
		return dial && dial.GetRadio() && dial.GetRadio().GetEncryptionKey() != GRAY_SpectatorVoice.KEY
			&& GRAY_StillOwned(dial, GetControlledEntity(), dial.GetFrequency());
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_StillOwned(BaseTransceiver dial, IEntity body, int freq, bool receiving = false)
	{
		if (!body || !dial || !dial.GetRadio() || !dial.GetRadio().IsPowered() || dial.GetFrequency() != freq || GRAY_V60Component.IsPhone(dial))
			return false;
		IEntity owner = dial.GetRadio().GetOwner();
		GRAY_SpeakerReceiver helper;
		if (owner)
			helper = GRAY_SpeakerReceiver.Cast(owner.FindComponent(GRAY_SpeakerReceiver));
		GRAY_MonitorReceiver feed = GRAY_MonitorReceiver.Cast(helper);
		if (feed)
			return receiving && feed.Authorized(body, Replication.IsServer());
		if (GRAY_SpectatorVoice.Active(body))
			return false;
		if (helper)
			return receiving && owner.GetParent() == body && GRAY_SpeakerReceiver.DeviceId(owner) == m_GRAYListenerId;
		while (owner && owner != body)
			owner = owner.GetParent();
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		return owner && (!endpoint || (endpoint.m_bRack && endpoint.Allowed(body) && (!receiving || endpoint.Routes(dial))));
	}

	//------------------------------------------------------------------------------------------------
	// Shared by the temporary vehicle and loudspeaker receivers.
	static void GRAY_Revoke(BaseRadioComponent radio)
	{
		if (!Replication.IsServer() || !radio)
			return;
		radio.SetPower(false);
		SCR_EntityHelper.DeleteEntityAndChildren(radio.GetOwner());
	}
}

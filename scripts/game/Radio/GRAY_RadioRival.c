// A power and its antenna pattern per foreign listener. The full terrain arrays
// are scratch space shared by all cache misses on the server.
class GRAY_RivalPath
{
	protected static const int LIFE_MS = 5000;
	protected static ref GRAY_FieldLink s_Link;
	protected static ref GRAY_GroundRay s_Ray;
	GRAY_RivalTask Pending;
	protected vector m_vFrom, m_vTo;
	protected float m_fTx, m_fRx, m_fBend;
	protected int m_iFreq, m_iSet, m_iFit, m_iCover, m_iTerrain, m_iRubble;
	protected bool m_bCurved, m_bRack;
	protected float m_fUntil;
	protected float m_fPower;
	protected float m_fPattern;
	protected GRAY_VerticalCut m_RxCut;
	protected float m_fReflection;
	protected bool m_bReflect;

	//------------------------------------------------------------------------------------------------
	bool Matches(vector a, vector b, float tx, float rx, int freq, int model, int cover, float now, bool rack = false, int fit = 0, GRAY_VerticalCut rxCut = null)
	{
		return now < m_fUntil && m_RxCut == rxCut && m_iFreq == freq && m_iSet == model && m_iFit == fit && m_iCover == cover && m_bRack == rack
			&& m_fTx == tx && m_fRx == rx
			&& vector.DistanceSq(a, m_vFrom) == 0 && vector.DistanceSq(b, m_vTo) == 0
			&& m_iTerrain == GRAY_FieldLink.Model && m_iRubble == GRAY_RadioRubble.Version
			&& m_bCurved == GRAY_RadioPath.Curved && m_fBend == GRAY_RadioPath.Bend
			&& m_bReflect == GRAY_RadioRealism.GroundReflection();
	}

	//------------------------------------------------------------------------------------------------
	float Power(bool receiverFlat = false)
	{
		// Share the path between receivers. Their antenna orientation can
		// change without a new terrain read or a change to the wire format.
		float power = m_fPower;
		if (receiverFlat)
			power += m_fPattern - GRAY_Antenna.PairPattern(m_iFit < 0, true, 0, m_iFreq * 0.001);
		if (receiverFlat == (m_iFit < 0))
			power += m_fReflection;
		return power;
	}

	//------------------------------------------------------------------------------------------------
	float Strength(BaseWorld world, vector a, vector b, float tx, float rx, int freq, int model, int cover, float now,
		bool rack = false, int fit = 0, bool receiverFlat = false, GRAY_VerticalCut rxCut = null,
		GRAY_RivalPath shared = null, out bool reused = false)
	{
		reused = false;
		if (Matches(a, b, tx, rx, freq, model, cover, now, rack, fit, rxCut))
			return Power(receiverFlat);

		// Crew on one rack and operators at one post can have the very same
		// path. Only borrow a finished solve from this report and world tick.
		// Keep each listener's queue slot, expiry and polarization independent.
		bool pendingCover;
		if (shared && shared != this && shared.m_fUntil == now + LIFE_MS
			&& shared.Matches(a, b, tx, rx, freq, model, cover, now, rack, fit, rxCut))
		{
			reused = true;
			m_fPower = shared.m_fPower;
			m_fPattern = shared.m_fPattern;
			m_fReflection = shared.m_fReflection;
			m_bReflect = shared.m_bReflect;
		}
		else
		{
			if (!s_Link)
				s_Link = new GRAY_FieldLink();

			s_Link.KHz = freq;
			s_Link.Limit = 64;
			s_Link.TxModel = model;
			s_Link.TxRack = rack;
			s_Link.TxFit = fit;
			// A different listener may have used this scratch path a metre away.
			// Keep the reference RX gain for the client's local adjustment.
			// Only the signed angular response needs the server path geometry.
			s_Link.Evaluate(world, a, b, tx, rx, GRAY_RadioCover.OUTSIDE, false, cover, true, rxCut);
			m_fUntil = 0;
			if (!s_Link.Ready)
				return s_Link.ReceivedDbm;
			m_fPower = s_Link.ReceivedDbm;
			m_fPattern = s_Link.ElevationLoss;
			// Only a co-polar pair has a coherent return. Cache that one
			// scalar beside the dry power. Never send geometry or a phase.
			m_bReflect = GRAY_RadioRealism.GroundReflection();
			m_fReflection = 0;
			if (m_bReflect && s_Link.Path.IsClear())
			{
				if (!s_Ray)
					s_Ray = new GRAY_GroundRay();
				s_Ray.Solve(s_Link.Path, fit < 0, fit < 0, s_Link.TxCut, s_Link.RxCut);
				m_fReflection = s_Ray.Value;
			}
			pendingCover = s_Link.Path.PendingCover();
		}

		// A provisional path still needs the current transmitter axis and frequency.
		m_iFit = fit;
		m_RxCut = rxCut;
		m_iFreq = freq;
		if (pendingCover)
			return Power(receiverFlat);

		m_vFrom = a;
		m_vTo = b;
		m_fTx = tx;
		m_fRx = rx;
		m_iSet = model;
		m_bRack = rack;
		m_iCover = cover;
		m_iTerrain = GRAY_FieldLink.Model;
		m_iRubble = GRAY_RadioRubble.Version;
		m_bCurved = GRAY_RadioPath.Curved;
		m_fBend = GRAY_RadioPath.Bend;
		m_fUntil = now + LIFE_MS;
		return Power(receiverFlat);
	}
}

// Transmitters on the listener's frequency that the listener's radio cannot decode, such as
// another faction. The server sends only how strong each one arrives, never who or where.
// See RADIO-PROPAGATION.md#other-transmitters.
class GRAY_RivalMessage : GRAY_RelayMessage
{
	static const float SILENT = -1000;
	// Traffic cutoff in dBm at the receiving antenna, before local cover.
	static const float FAINT = -130;
	// Host switch from VoiceSliderServer.json.
	static bool Enabled = true;
	// Radios beside the listener on other channels.
	static bool Crowding = true;
	GRAY_RivalReport Report;
	string TargetKey;

	//------------------------------------------------------------------------------------------------
	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		if (Report && Report.KHz == freq)
			Report.Offer(pc, receiverId, index, TargetKey);
	}
}

// One server snapshot for all foreign keys and their listeners.
class GRAY_RivalReport
{
	SCR_PlayerController Sender;
	IEntity Body;
	BaseTransceiver Source;
	int KHz;
	string Key;
	float Stamp;
	protected ref map<IEntity, GRAY_RivalPath> m_mMeasured;
	protected float m_fMeasuredAt;
	// Beyond this a 5 W set no longer reaches the traffic cutoff through the filter.
	static const float NEARBY = 120;
	int Cover = -1;
	int Model;
	int Fit;
	float Height;
	bool Rack;
	vector Position;

	//------------------------------------------------------------------------------------------------
	//! Look up a candidate only for a physical rack or monitor. No queue state
	//! is shared. Strength rechecks all inputs and rejects provisional results.
	GRAY_RivalPath Previous(IEntity antenna, float now, GRAY_RivalPath path)
	{
		// Building penetration adds more rays on a real-time clock. Even
		// within one simulation tick the next listener can advance that work.
		if (Cover == GRAY_RadioCover.ROOM)
			return null;
		if (!m_mMeasured)
			m_mMeasured = new map<IEntity, GRAY_RivalPath>();
		else if (m_fMeasuredAt != now)
			m_mMeasured.Clear();
		m_fMeasuredAt = now;

		GRAY_RivalPath previous = m_mMeasured.Get(antenna);
		m_mMeasured.Set(antenna, path);
		return previous;
	}

	//------------------------------------------------------------------------------------------------
	// Retire the previous carrier and its crew indication when a validated
	// report changes radio or channel before the old release arrives.
	static void End(SCR_PlayerController sender)
	{
		sender.GRAY_ReportRelease();
	}

	//------------------------------------------------------------------------------------------------
	void Send(SCR_PlayerController sender, BaseTransceiver source, GRAY_HardwareMessage hardware = null)
	{
		Sender = sender;
		Source = source;
		Body = sender.GetControlledEntity();
		KHz = source.GetFrequency();
		Key = source.GetRadio().GetEncryptionKey();
		Stamp = GetGame().GetWorld().GetWorldTime();
		FactionManager manager = GetGame().GetFactionManager();
		if (!manager || !Body)
			return;

		UseHardware(hardware);

		array<string> keys = {Key};
		array<Faction> factions = {};
		manager.GetFactionsList(factions);
		foreach (Faction item : factions)
		{
			SCR_Faction faction = SCR_Faction.Cast(item);
			if (!faction)
				continue;
			string target = faction.GetFactionRadioEncryptionKey();
			if (target.IsEmpty() || keys.Contains(target))
				continue;

			keys.Insert(target);
			GRAY_RivalMessage message = new GRAY_RivalMessage();
			message.Report = this;
			message.TargetKey = target;
			message.Sender = sender.GetPlayerId();
			message.SetEncryptionKey(target);
			source.BeginTransmission(message);
		}
		if (GRAY_RivalMessage.Crowding)
			Crowd();
	}

	//------------------------------------------------------------------------------------------------
	// Offer the signal to every radio nearby that is tuned to something else, friend or foe.
	protected void Crowd()
	{
		array<int> ids = {};
		PlayerManager pm = GetGame().GetPlayerManager();
		pm.GetPlayers(ids);
		vector here = Body.GetOrigin();
		foreach (int id : ids)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(pm.GetPlayerController(id));
			if (!pc || pc == Sender)
				continue;
			pc.GRAY_CrowdFeeds(this, here);
			IEntity listener = pc.GetControlledEntity();
			if (!listener || vector.DistanceSq(here, listener.GetOrigin()) > NEARBY * NEARBY)
				continue;
			SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(listener);
			if (!gadgets)
				continue;
			array<SCR_GadgetComponent> radios = {};
			radios.Copy(gadgets.GetGadgetsByType(EGadgetType.RADIO));
			radios.InsertAll(gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK));
			foreach (SCR_GadgetComponent item : radios)
			{
				if (!item)
					continue;
				BaseRadioComponent radio = BaseRadioComponent.Cast(item.GetOwner().FindComponent(BaseRadioComponent));
				RplComponent node = RplComponent.Cast(item.GetOwner().FindComponent(RplComponent));
				if (!radio || !radio.IsPowered() || !node)
					continue;
				for (int i = 0; i < radio.TransceiversCount(); i++)
				{
					BaseTransceiver dial = radio.GetTransceiver(i);
					if (!dial || dial.IsMuted() || dial.GetFrequency() == KHz)
						continue;
					int model;
					bool rack;
					GRAY_RadioKit.Read(dial, model, rack);
					Offer(pc, node.Id(), i, radio.GetEncryptionKey(), dial.GetFrequency(), GRAY_RadioHardware.Rejection(model, Math.AbsInt(dial.GetFrequency() - KHz)));
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// A native hardware delivery can already have measured this site.
	// Otherwise leave the probe lazy until the first rival offer.
	protected void UseHardware(GRAY_HardwareMessage hardware)
	{
		if (hardware && hardware.Body == Body && hardware.Source == Source && hardware.Site && hardware.Site.KHz == KHz)
			Sample(hardware.Site);
	}

	//------------------------------------------------------------------------------------------------
	protected void Sample(GRAY_TransmitSite measured = null)
	{
		GRAY_TransmitSite site = measured;
		if (!site)
		{
			site = new GRAY_TransmitSite();
			site.Read(Body, Source, KHz);
		}
		Position = site.Position;
		Height = site.Height;
		Fit = site.Fit;
		Model = site.Model;
		Rack = site.Rack;
		Cover = site.State;
	}

	//------------------------------------------------------------------------------------------------
	void Offer(SCR_PlayerController pc, RplId radio, int index, string target, int tuned = 0, float held = 0)
	{
		IEntity listener = pc.GetControlledEntity();
		if (!listener || !Sender || !Body || !Source || !Source.GetRadio() || Source.GetFrequency() != KHz)
			return;
		if (Cover < 0)
			Sample();

		if (!tuned)
			tuned = KHz;
		vector position;
		bool flat;
		GRAY_VerticalCut rxCut;
		int pathId = pc.GRAY_PathListener(radio);
		GRAY_MonitorReceiver monitor = pc.GRAY_FeedAt(radio);
		IEntity mount;
		float ear;
		if (monitor)
		{
			if (!monitor.Authorized(listener, true))
				return;
			// Reserve one additional path per operator outside speaker IDs.
			pathId = -GRAY_SpeakerNetwork.SOURCES - pc.GetPlayerId();
			int rxModel;
			bool mounted;
			int antenna = monitor.Fit(rxModel, mounted);
			flat = antenna < 0;
			rxCut = GRAY_Antenna.Cut(GRAY_RadioKit.Aerial(antenna, rxModel, mounted));
			position = monitor.Point;
			ear = monitor.Height;
			mount = monitor.SourceItem();
		}
		else
			ear = pc.GRAY_RivalHeight(radio, listener, position, flat, rxCut, index, mount);
		GRAY_RivalPath path = Sender.GRAY_RivalPathFor(pathId);
		if (path.Matches(Position, position, Height, ear, KHz, Model, Cover, Stamp, Rack, Fit, rxCut))
		{
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.Cached++;
			Sender.GRAY_RivalSent(pc, radio, index, tuned, path.Power(flat) - held);
			return;
		}

		GRAY_RivalTask task = new GRAY_RivalTask();
		task.Report = this;
		task.Path = path;
		task.Listener = pc;
		task.Body = listener;
		task.Radio = radio;
		task.Index = index;
		task.Key = target;
		task.Tuned = tuned;
		task.Held = held;
		task.Position = position;
		task.Height = ear;
		task.ReceiverFlat = flat;
		task.ReceiverCut = rxCut;
		task.Mount = mount;
		GRAY_RivalQueue.Get(listener.GetWorld()).Submit(task);
	}
}

// One undecodable transmitter as the listener's radio hears it.
class GRAY_Rival
{
	static const int LIFE = 2500;
	int Tag;
	BaseTransceiver Dial;
	int KHz;
	float Dbm;
	float Expires;
}

// One dial that was told about this transmission. Usually there is only
// one per player. Additional dials share that player's entry.
class GRAY_RivalListener
{
	SCR_PlayerController Player;
	RplId Radio;
	int Index;
	int KHz;
	bool Speaker;
	ref GRAY_RivalListener Next;
}

modded class SCR_PlayerController
{
	protected static int s_iGRAYTags;
	protected int m_iGRAYTag;
	protected ref map<int, ref GRAY_RivalListener> m_mGRAYRivalListeners;
	protected ref map<int, ref GRAY_RivalPath> m_mGRAYRivalPaths;
	protected ref GRAY_RivalPath m_GRAYExtraPath;

	//------------------------------------------------------------------------------------------------
	bool GRAY_CurrentRival(GRAY_RivalReport report)
	{
		if (report != m_GRAYRivalReport || report.Body != GetControlledEntity() || !GRAY_StillOwned(report.Source, report.Body, report.KHz))
			return false;
		int model;
		bool rack;
		int fit = GRAY_RadioKit.Read(report.Source, model, rack);
		return fit == report.Fit && report.Source.GetRadio().GetEncryptionKey() == report.Key;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_RivalDial(RplId radio, int index, int freq, string key)
	{
		BaseTransceiver dial = GRAY_OwnedDial(radio, index, freq, true);
		return dial && !dial.IsMuted() && dial.GetRadio().GetEncryptionKey() == key;
	}

	//------------------------------------------------------------------------------------------------
	// Skip the lookup only if all supported antennas agree. Leave the
	// transmitted value on the reference scale.
	protected bool GRAY_AboveRivalFloor(RplId radio, int index, int freq, float dbm)
	{
		float mhz = freq * 0.001;
		float incident = dbm + GRAY_Antenna.Loss(0, mhz);
		if (incident - GRAY_Antenna.MAX_LOSS >= GRAY_RivalMessage.FAINT)
			return true;
		if (incident - GRAY_Antenna.MIN_LOSS < GRAY_RivalMessage.FAINT)
			return false;

		BaseTransceiver dial = GRAY_OwnedDial(radio, index, freq, true);
		if (!dial || dial.IsMuted())
			return false;
		int model;
		bool rack;
		int fit = GRAY_RadioKit.Read(dial, model, rack);
		int antenna = GRAY_RadioKit.Aerial(fit, model, rack);
		return incident - GRAY_Antenna.Loss(antenna, mhz, rack) >= GRAY_RivalMessage.FAINT;
	}

	//------------------------------------------------------------------------------------------------
	// Keep faint paths too. They cost just as much to measure as audible ones.
	GRAY_RivalPath GRAY_RivalPathFor(int listenerId)
	{
		if (!m_mGRAYRivalPaths)
			m_mGRAYRivalPaths = new map<int, ref GRAY_RivalPath>();

		GRAY_RivalPath path;
		if (m_mGRAYRivalPaths.Find(listenerId, path))
			return path;

		if (m_mGRAYRivalPaths.Count() >= 128)
		{
			if (!m_GRAYExtraPath)
				m_GRAYExtraPath = new GRAY_RivalPath();
			return m_GRAYExtraPath;
		}

		path = new GRAY_RivalPath();
		m_mGRAYRivalPaths.Set(listenerId, path);
		return path;
	}

	//------------------------------------------------------------------------------------------------
	// Server, on the sender's controller. The tag tells rivals apart without naming the player.
	void GRAY_RivalSent(SCR_PlayerController listener, RplId radio, int index, int freq, float dbm)
	{
		int id = listener.GetPlayerId();
		bool speaker = radio == listener.m_GRAYListenerId && radio != RplId.Invalid();
		GRAY_RivalListener first;
		if (m_mGRAYRivalListeners)
			first = m_mGRAYRivalListeners.Get(id);
		if (first && first.Player != listener)
		{
			m_mGRAYRivalListeners.Remove(id);
			first = null;
		}
		// A listener can have only one temporary speaker dial. Returning to
		// earshot during a long call must replace the obsolete receiver ID.
		GRAY_RivalListener previous;
		GRAY_RivalListener known = first;
		while (known)
		{
			if (known.Speaker && speaker)
				break;
			if (known.Radio == radio && known.Index == index)
				break;
			previous = known;
			known = known.Next;
		}
		if (!listener.GRAY_AboveRivalFloor(radio, index, freq, dbm))
		{
			if (!known)
				return;
			bool sameRadio = known.Radio == radio;
			if (previous)
				previous.Next = known.Next;
			else if (known.Next)
				m_mGRAYRivalListeners.Set(id, known.Next);
			else
				m_mGRAYRivalListeners.Remove(id);
			if (!sameRadio)
				return;
			dbm = GRAY_RivalMessage.SILENT;
		}
		else
		{
			if (!known)
			{
				if (!m_mGRAYRivalListeners)
					m_mGRAYRivalListeners = new map<int, ref GRAY_RivalListener>();
				known = new GRAY_RivalListener();
				known.Player = listener;
				known.Next = first;
				m_mGRAYRivalListeners.Set(id, known);
			}
			known.Radio = radio;
			known.Index = index;
			known.KHz = freq;
			known.Speaker = speaker;
		}
		if (!m_iGRAYTag)
		{
			s_iGRAYTags++;
			m_iGRAYTag = s_iGRAYTags;
		}
		listener.GRAY_TellRival(m_iGRAYTag, radio, index, freq, dbm);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_TellRival(int tag, RplId radio, int index, int freq, float dbm)
	{
		if (GRAY_RadioWindow.Active)
		{
			if (radio == m_GRAYListenerId)
				GRAY_RadioWindow.Active.SpeakerRivals++;
			if (dbm == GRAY_RivalMessage.SILENT)
				GRAY_RadioWindow.Active.Clears++;
			else
				GRAY_RadioWindow.Active.Updates++;
		}
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYRival(tag, radio, index, freq, dbm);
		else
			Rpc(RpcDo_GRAYRival, tag, radio, index, freq, dbm);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYRival(int tag, RplId radio, int index, int freq, float dbm)
	{
		BaseTransceiver dial = GRAY_OwnedDial(radio, index, freq, true);
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (dial && slider)
			slider.GRAY_Rival(tag, dial, freq, dbm);
	}

	//------------------------------------------------------------------------------------------------
	// The owner released the key.
	void GRAY_ReportRelease()
	{
		m_GRAYMeshKey = null;
		if (Replication.IsServer())
			RpcAsk_GRAYRelease();
		else
			Rpc(RpcAsk_GRAYRelease);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYRelease()
	{
		GRAY_LeaveMesh();
		BaseTransceiver released = m_GRAYMonitorTx;
		m_GRAYMonitorTx = null;
		GRAY_ASIPRelease();
		SCR_PlayerController controller = this;
		controller.GRAY_ReleaseSites();
		GRAY_RackPTT.Changed(this, released);
		m_GRAYRivalReport = null;
		if (m_mGRAYRivalListeners)
		{
			foreach (int id, GRAY_RivalListener first : m_mGRAYRivalListeners)
			{
				for (GRAY_RivalListener item = first; item; item = item.Next)
				{
					if (item.Player && (!item.Speaker || item.Player.m_GRAYListenerId == item.Radio))
						item.Player.GRAY_TellRival(m_iGRAYTag, item.Radio, item.Index, item.KHz, GRAY_RivalMessage.SILENT);
				}
			}
			m_mGRAYRivalListeners.Clear();
		}
		m_mGRAYRivalPaths = null;
		m_GRAYExtraPath = null;
	}
}

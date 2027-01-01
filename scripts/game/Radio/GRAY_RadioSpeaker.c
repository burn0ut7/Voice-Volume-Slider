// Public controls travel on the physical item. No headset settings or
// player references are replicated. Zero means off, even dial zero at
// silent volume has a nonzero dial tag.
modded class SCR_RadioComponent
{
	[RplProp()]
	protected int m_iGRAYPublicDial;

	void GRAY_PublicOutput(GRAY_RadioSpeaker source)
	{
		if (!Replication.IsServer())
			return;
		GRAY_ActiveSpeaker = source;
		int state;
		if (source)
			state = ((source.Channel + 1) << 5) | source.Level;
		if (state == m_iGRAYPublicDial)
			return;
		m_iGRAYPublicDial = state;
		Replication.BumpMe();
	}

	static int GRAY_PublicLevel(BaseTransceiver dial)
	{
		if (!dial || !dial.GetRadio() || !dial.GetRadio().GetOwner())
			return -1;
		BaseRadioComponent radio = dial.GetRadio();
		SCR_RadioComponent gadget = SCR_RadioComponent.Cast(radio.GetOwner().FindComponent(SCR_RadioComponent));
		if (!gadget || !gadget.m_iGRAYPublicDial)
			return -1;
		int index = (gadget.m_iGRAYPublicDial >> 5) - 1;
		if (index < 0 || index >= radio.TransceiversCount() || radio.GetTransceiver(index) != dial)
			return -1;
		return gadget.m_iGRAYPublicDial & 31;
	}
}

// One explicitly enabled dial per physical radio.
class GRAY_RadioSpeaker
{
	BaseTransceiver Dial;
	GRAY_RackUnit Panel;
	GRAY_VehicleComms Cabin;
	int Channel;
	bool PanelBusy;
	SCR_PlayerController Carrier;
	bool CheckCarrier;
	IEntity Operator;
	int OperatorId;
	IEntity Anchor;
	RplId AnchorId;
	RplId ItemId;
	vector Position;
	int Kind;
	int Profile;
	int Level = 10;
	int PathId;
	int Fit;
	int Frequency;
	string Key;
	float RadiusSq;
	protected SCR_RadioComponent m_Gadget;
	protected GRAY_VehicleEndpoint m_Endpoint;

	//------------------------------------------------------------------------------------------------
	static bool Alive(IEntity body)
	{
		ChimeraCharacter soldier = ChimeraCharacter.Cast(body);
		return soldier && soldier.GetCharacterController() && soldier.GetCharacterController().GetLifeState() != ECharacterLifeState.DEAD
			&& !GRAY_SpectatorVoice.Active(body);
	}

	//------------------------------------------------------------------------------------------------
	// A rack speaker has one source across all authorized seats. Neither
	// position nor reception depends on who first switched the speaker on.
	bool SameRadio(BaseTransceiver dial, GRAY_RackUnit unit)
	{
		if (unit)
			return Panel == unit;
		return !Panel && Dial && Dial.GetRadio() == dial.GetRadio();
	}

	//------------------------------------------------------------------------------------------------
	bool SameDial(BaseTransceiver dial, GRAY_VehicleEndpoint endpoint)
	{
		if (Panel)
			return endpoint && endpoint.RackUnit() == Panel && Channel == endpoint.DialIndex(dial);
		return Dial == dial;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (Panel)
			Panel.SetSpeaker(null);
		if (m_Gadget && m_Gadget.GRAY_ActiveSpeaker == this)
			m_Gadget.GRAY_PublicOutput(null);
	}

	void SetOutput(int level)
	{
		Level = level;
		float reach = GRAY_SpeakerReceiver.Radius(Kind, Level);
		RadiusSq = reach * reach;
		if (m_Gadget)
			m_Gadget.GRAY_PublicOutput(this);
	}

	//------------------------------------------------------------------------------------------------
	protected bool PanelPosition()
	{
		if (!Panel || !Panel.Audible(Key))
			return false;
		float now = GetGame().GetWorld().GetWorldTime();
		PanelBusy = !GRAY_RadioDuplex.FullDuplex() && Panel.RackPTT.Keyed(now);
		Anchor = Panel.VehicleOwner();
		AnchorId = GRAY_SpeakerReceiver.DeviceId(Anchor);
		ItemId = AnchorId;
		int tuned = Panel.Frequency(Channel);
		if (Frequency != tuned || PanelBusy || !Level)
			CheckCarrier = true;
		Frequency = tuned;
		if (Carrier && (PanelBusy || !Carrier.GRAY_CarriesSpeaker(this, Carrier.GetControlledEntity(), now)))
			Carrier = null;
		return AnchorId != RplId.Invalid() && Frequency > 0 && Frequency <= 999999
			&& GRAY_SpeakerReceiver.Locate(Anchor, Anchor, Kind, Position, null, Cabin);
	}

	//------------------------------------------------------------------------------------------------
	bool Open(BaseTransceiver dial)
	{
		Dial = dial;
		IEntity item = dial.GetRadio().GetOwner();
		if (!item)
			return false;
		m_Endpoint = GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint));
		if (m_Endpoint)
		{
			Kind = GRAY_SpeakerReceiver.INTERCOM;
			if (m_Endpoint.m_bRack)
			{
				Kind = GRAY_SpeakerReceiver.RACK;
				Panel = m_Endpoint.RackUnit();
				if (!Panel || !m_Endpoint.Controls(Panel) || !dial.GetRadio().IsPowered())
					return false;
				Channel = m_Endpoint.DialIndex(dial);
				Key = Panel.Network();
				if (Channel < 0 || Channel >= 127 || !PanelPosition())
					return false;
				SetOutput(Panel.PanelLevel());
				ReadHardware();
				Profile |= GRAY_RadioKit.SpeechMode(dial, null) << 13;
				Panel.SetSpeaker(this);
				GRAY_RadioSpeaker other = Panel.OtherSpeaker();
				if (other)
					other.CheckCarrier = true;
				Operator = null;
				OperatorId = 0;
				m_Endpoint = null;
				Dial = null;
				return true;
			}
		}
		else
			m_Gadget = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
		IEntity requester = Operator;
		if (!Refresh() || Anchor != requester)
			return false;
		if (m_Gadget)
		{
			BaseRadioComponent radio = dial.GetRadio();
			while (Channel < radio.TransceiversCount() && radio.GetTransceiver(Channel) != dial)
				Channel++;
			if (Channel >= radio.TransceiversCount())
				return false;
		}
		SetOutput(Level);
		ReadHardware();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The rack kit is fixed. Portable power, aerial and mast changes notify us.
	void ReadHardware()
	{
		int model;
		bool mounted;
		Fit = GRAY_RadioKit.Read(Dial, model, mounted);
		int code = GRAY_RadioHardware.Code(model, Dial);
		Profile = Kind | GRAY_SpeakerReceiver.ModelBits(code) | (GRAY_RadioKit.Listen(Dial, 0) << 6);
		if (mounted)
			Profile |= 4;
	}

	//------------------------------------------------------------------------------------------------
	bool Refresh()
	{
		if (Kind == GRAY_SpeakerReceiver.RACK)
			return PanelPosition();
		if (!Dial || Dial.IsMuted())
			return false;
		BaseRadioComponent radio = Dial.GetRadio();
		if (!radio || !radio.IsPowered())
			return false;
		Key = radio.GetEncryptionKey();
		Frequency = Dial.GetFrequency();
		if (Key == GRAY_SpectatorVoice.KEY || Frequency < 1 || Frequency > 2479000)
			return false;

		IEntity item = radio.GetOwner();
		if (!item)
			return false;
		Anchor = item;
		if (item.GetParent())
		{
			while (Anchor && !ChimeraCharacter.Cast(Anchor))
				Anchor = Anchor.GetParent();
			// Only a portable follows a transfer. A crew line stays seat-bound.
			if (!Anchor || !Alive(Anchor))
				return false;
			if (Anchor != Operator)
			{
				if (!m_Gadget)
					return false;
				Operator = Anchor;
				OperatorId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(Anchor);
			}
			// A disconnected player's soldier can remain alive under AI control.
			// Only an unparented set may keep playing without its operator.
			if (OperatorId <= 0 || GetGame().GetPlayerManager().GetPlayerControlledEntity(OperatorId) != Anchor)
				return false;
		}
		if (m_Endpoint)
		{
			if (Anchor == item || !m_Endpoint.Allowed(Anchor))
				return false;
		}
		else if (!m_Gadget)
			return false;

		ItemId = GRAY_SpeakerReceiver.DeviceId(item);
		AnchorId = ItemId;
		PanelBusy = false;
		if (Anchor != item)
		{
			AnchorId = GRAY_SpeakerReceiver.DeviceId(Anchor);
			if (m_Gadget)
			{
				SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(OperatorId));
				PanelBusy = pc && pc.GRAY_KeysPortable(this, GetGame().GetWorld().GetWorldTime());
			}
		}
		return AnchorId != RplId.Invalid() && ItemId != RplId.Invalid() && GRAY_SpeakerReceiver.Locate(Anchor, item, Kind, Position, m_Gadget, Cabin);
	}

	//------------------------------------------------------------------------------------------------
	// Match the mixer's reduced radius before provisioning a private
	// listener. A blocked box cannot win over a nearby audible one.
	float EarDistanceSq(IEntity body, vector ear)
	{
		float d2 = vector.DistanceSq(ear, Position);
		if (d2 >= RadiusSq)
			return d2;
		float gain = GRAY_VehicleComms.AirPath(Cabin, Position, body, ear, Kind);
		if (gain <= 0)
			return float.MAX;
		return d2 / gain;
	}

	//------------------------------------------------------------------------------------------------
	bool Matches(BaseRadioComponent radio)
	{
		// A drop may precede the gadget removal callback. The box itself
		// must never suppress its own speaker as a personal receiver.
		if (!radio || (Dial && radio == Dial.GetRadio()) || !radio.IsPowered() || radio.GetEncryptionKey() != Key)
			return false;
		int count = radio.TransceiversCount();
		for (int i = 0; i < count; i++)
		{
			BaseTransceiver dial = radio.GetTransceiver(i);
			if (!dial || dial.GetFrequency() != Frequency)
				continue;
			// An unplugged passenger can still point at the rack controls.
			// Only a private listening path can suppress the cabin speaker.
			GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(dial);
			if (!terminal || (terminal.Connected(i) && terminal.Master(i)))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A muted personal dial still takes precedence over the speaker.
	bool AlreadyTuned(array<BaseRadioComponent> radios)
	{
		foreach (BaseRadioComponent radio : radios)
		{
			if (Matches(radio))
				return true;
		}
		return false;
	}
}

// Only the authority discovers listeners. Keep one short list, asleep between uses.
// There are no discovery requests, position updates or voice samples in script RPCs.
class GRAY_SpeakerNetwork
{
	static const int SOURCES = 16;
	static const int LISTENERS = 24;
	static const int STARTS = 4;
	protected SCR_BaseGameMode m_Mode;
	protected ref array<ref GRAY_RadioSpeaker> m_aSources = {};
	// The controller can vanish while the radio is still attached to a living soldier.
	protected ref array<GRAY_SpeakerReceiver> m_aListeners = {};
	protected ref array<int> m_aPlayers = {};
	protected ref array<ref GRAY_SpeakerDials> m_aNearby = {};
	protected bool m_bRunning;
	protected int m_iPass;
	protected int m_iStarts;

	// Weak, at most one entry per switched-on rack. Reuse the speaker pass and
	// player roster. Never schedule a timer or create a receiver per vehicle.
	protected ref array<GRAY_RackUnit> m_aStandby = {};
	protected int m_iNextPanel;

	//------------------------------------------------------------------------------------------------
	protected void StandBy(GRAY_RackUnit unit)
	{
		if (unit && unit.WantsSpeaker() && !m_aStandby.Contains(unit))
			m_aStandby.Insert(unit);
	}

	//------------------------------------------------------------------------------------------------
	// Broad phase only. The usual distance, hull and permission checks still
	// apply to each listener. Keep a margin on departure to avoid churn.
	protected bool InRange(PlayerManager players, vector position, float radius)
	{
		foreach (int id : m_aPlayers)
		{
			IEntity body = players.GetPlayerControlledEntity(id);
			if (body && vector.DistanceSqXZ(position, body.GetOrigin()) < radius * radius && GRAY_RadioSpeaker.Alive(body))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A convoy can bring several panels into range in one pass. Scan each
	// existing source at most once, even if every waiting panel needs room.
	protected bool MakeRoom(PlayerManager players, inout int cursor)
	{
		if (m_aSources.Count() < SOURCES)
			return true;
		while (cursor >= 0)
		{
			int slot = cursor--;
			GRAY_RadioSpeaker source = m_aSources[slot];
			if (!source.Panel || !source.Panel.WantsSpeaker())
				continue;
			if (source.Level && InRange(players, source.Position, GRAY_SpeakerReceiver.Radius(source.Kind, source.Level) + 3))
				continue;
			StandBy(source.Panel);
			source.Close();
			m_aSources.Remove(slot);
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool ResumePanels(PlayerManager players, GRAY_RadioWindow window)
	{
		bool resumed;
		int cursor = m_aSources.Count() - 1;
		int checks = Math.Min(STARTS, m_aStandby.Count());
		for (int i; i < checks; i++)
		{
			if (m_iNextPanel >= m_aStandby.Count())
				m_iNextPanel = 0;
			GRAY_RackUnit unit = m_aStandby[m_iNextPanel];
			if (!unit || !unit.WantsSpeaker() || unit.HasSpeaker())
			{
				m_aStandby.Remove(m_iNextPanel);
				continue;
			}
			m_iNextPanel++;
			if (m_aPlayers.IsEmpty() || !unit.PanelLevel() || !unit.Live())
				continue;
			vector position;
			if (!GRAY_SpeakerReceiver.Locate(unit.VehicleOwner(), null, GRAY_SpeakerReceiver.RACK, position)
				|| !InRange(players, position, GRAY_SpeakerReceiver.Radius(GRAY_SpeakerReceiver.RACK, unit.PanelLevel())))
				continue;
			if (!MakeRoom(players, cursor))
			{
				if (window)
					window.SpeakerLimited++;
				continue;
			}
			SetLS(m_Mode, unit, true);
			if (unit.HasSpeaker())
			{
				m_iNextPanel--;
				m_aStandby.Remove(m_iNextPanel);
				resumed = true;
			}
		}
		// Leave room for a newly switched portable when a parked panel can yield.
		MakeRoom(players, cursor);
		return resumed;
	}

	//------------------------------------------------------------------------------------------------
	// The server owns one slot per physical emitter, including unoccupied
	// vehicles. Reuse the existing audience, source limit and path ID pool.
	void SetLS(SCR_BaseGameMode mode, GRAY_RackUnit unit, bool active)
	{
		int occupied;
		for (int i = m_aSources.Count() - 1; i >= 0; --i)
		{
			GRAY_RadioSpeaker old = m_aSources[i];
			if (old.Panel != unit)
			{
				occupied |= 1 << (-old.PathId - 1);
				continue;
			}
			old.Close();
			m_aSources.Remove(i);
		}
		if (!active || m_aSources.Count() >= SOURCES)
		{
			StandBy(unit);
			if (!m_aStandby.IsEmpty())
				StartDiscovery(mode);
			return;
		}

		GRAY_RadioSpeaker source = new GRAY_RadioSpeaker();
		if (source.OpenLS(unit))
			Register(mode, source, occupied);
	}

	//------------------------------------------------------------------------------------------------
	int Toggle(SCR_BaseGameMode mode, IEntity body, BaseTransceiver dial, int level)
	{
		if (!Replication.IsServer() || !dial || !dial.GetRadio() || !GRAY_RadioSpeaker.Alive(body))
			return -1;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		GRAY_RackUnit panel;
		if (endpoint && endpoint.m_bRack)
		{
			panel = endpoint.RackUnit();
			if (!panel || !endpoint.Controls(panel) || !endpoint.Allowed(body))
				return -1;
			if (panel.ASIPMachine())
				return panel.ToggleLS(dial);
		}
		int occupied;
		for (int i = m_aSources.Count() - 1; i >= 0; i--)
		{
			GRAY_RadioSpeaker old = m_aSources[i];
			if (!old.SameRadio(dial, panel))
			{
				occupied |= 1 << (-old.PathId - 1);
				continue;
			}
			bool turningOff = old.SameDial(dial, endpoint);
			old.Close();
			m_aSources.Remove(i);
			if (turningOff)
				return 0;
		}
		if (m_aSources.Count() >= SOURCES)
			return -1;

		GRAY_RadioSpeaker source = new GRAY_RadioSpeaker();
		source.Operator = body;
		source.Level = level;
		source.OperatorId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body);
		if (!source.Open(dial))
			return -1;
		return Register(mode, source, occupied);
	}

	protected int Register(SCR_BaseGameMode mode, GRAY_RadioSpeaker source, int occupied)
	{
		// Reuse 16 negative keys instead of filling each transmitter's cache
		// with obsolete paths after repeated toggles. Matches checks both ends.
		int slot;
		while (occupied & (1 << slot))
			slot++;
		source.PathId = -1 - slot;
		m_aSources.Insert(source);
		Invalidate(source);
		StartDiscovery(mode);
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void StartDiscovery(SCR_BaseGameMode mode)
	{
		if (!m_bRunning)
		{
			m_bRunning = true;
			m_Mode = mode;
			mode.GetOnGameEnd().Insert(Stop);
			SCR_GadgetManagerComponent.GetOnGadgetInitDoneInvoker().Insert(GadgetsReady);
			GetGame().GetCallqueue().CallLater(Tick, 200, true);
		}
	}

	// The owning controller validated physical possession. An adjustment
	// must never enable a speaker or follow the operator after a drop.
	bool SetLevel(IEntity body, BaseTransceiver dial, int level)
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		foreach (GRAY_RadioSpeaker source : m_aSources)
		{
			if (source.Panel)
			{
				if (!source.SameDial(dial, endpoint) || !endpoint.Controls(source.Panel) || !endpoint.Allowed(body))
					continue;
				source.SetOutput(level);
				source.Panel.SetSpeaker(source);
				return true;
			}
			if (source.Dial != dial)
				continue;
			// A new carrier can turn the knob before the next discovery pass.
			if (source.Operator != body)
			{
				if (!source.Refresh() || source.Anchor != body)
					return false;
				Invalidate(source);
			}
			source.SetOutput(level);
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Invalidate(GRAY_RadioSpeaker source)
	{
		foreach (GRAY_SpeakerDials dials : m_aNearby)
			dials.Invalidate(source.PathId);
	}

	//------------------------------------------------------------------------------------------------
	// Initial loadouts can register after the first range test without
	// emitting individual additions. Only an existing watch needs a seed.
	protected void GadgetsReady(IEntity body, SCR_GadgetManagerComponent gadgets)
	{
		if (!body || m_aNearby.IsEmpty())
			return;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (mic && mic.GRAY_NearbyDials && mic.GRAY_NearbyDials.Gadgets == gadgets)
			mic.GRAY_NearbyDials.Seed();
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_SpeakerDials Dials(IEntity body)
	{
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (!mic || !GRAY_RadioSpeaker.Alive(body))
			return null;
		GRAY_SpeakerDials dials = mic.GRAY_NearbyDials;
		if (!dials)
		{
			dials = new GRAY_SpeakerDials();
			dials.Start(body, mic);
			m_aNearby.Insert(dials);
		}
		dials.Visit(m_iPass);
		return dials;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_RadioSpeaker Nearest(IEntity body, GRAY_RadioSpeaker current, SCR_PlayerController pc = null, float now = 0)
	{
		vector ear = body.GetOrigin();
		float best = float.MAX;
		bool haveEar;
		GRAY_SpeakerDials dials;
		GRAY_RadioSpeaker selected;
		GRAY_RadioSpeaker excluded;
		GRAY_RadioSpeaker suspended;
		foreach (GRAY_RadioSpeaker source : m_aSources)
		{
			// A keyed half-duplex set cannot feed its own panel. Preserve
			// an existing private receiver silently through a short press.
			if (source.PanelBusy && source != current)
				continue;
			// Two rack sets on one net may have different transmitters.
			if (source.Level == 0 || source.Anchor == body || (!source.Panel && excluded && !excluded.Panel && source.Frequency == excluded.Frequency && source.Key == excluded.Key))
				continue;
			// Ear height changes only Y. Distant players need no controller or stance reads.
			if (!haveEar)
			{
				if (vector.DistanceSqXZ(ear, source.Position) >= source.RadiusSq)
					continue;
				ear = GRAY_SpeakerReceiver.Ear(body);
				haveEar = true;
			}
			float distanceSq = source.EarDistanceSq(body, ear);
			if (distanceSq >= source.RadiusSq)
				continue;
			// Avoid retuning between two sets on the same table every tick.
			if (source == current)
				distanceSq *= 0.81;
			// Start just inside the quiet end of the fade. A listener swaying
			// across the cutoff should not keep spawning a private radio.
			else if (distanceSq >= source.RadiusSq * (0.97 * 0.97))
				continue;
			if (!dials)
			{
				dials = Dials(body);
				if (!dials)
					return null;
			}
			// One native listener per ear. At the same panel location,
			// favor a net in use and keep the old choice on a tie.
			bool prefer = false;
			if (source.Panel && selected && selected.Panel && source.Anchor == selected.Anchor)
			{
				if (selected.Carrier && !source.Carrier)
					continue;
				prefer = source.Carrier && !selected.Carrier;
			}
			if (!prefer && distanceSq >= best)
				continue;
			// A carried set can share the cabin frequency without receiving
			// the packet. Keep the LS return ready and deduplicate actual
			// receptions in the mixer. A plugged headset stays private.
			if (dials.Tuned(source) && !dials.CabinSpeaker(source, body) && (!pc || !pc.GRAY_MonitorSpeaker(source, body, now)))
			{
				excluded = source;
				continue;
			}
			if (source.PanelBusy)
			{
				suspended = source;
				continue;
			}
			selected = source;
			best = distanceSq;
		}
		if (!selected)
			return suspended;
		return selected;
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		if (!m_Mode || m_Mode != SCR_BaseGameMode.GRAY_FeatureOwner() || !Replication.IsServer() || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
		{
			Stop();
			return;
		}

		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		int started;
		bool audible;
		if (window)
			started = System.GetTickCount();
		PlayerManager players = GetGame().GetPlayerManager();
		m_aPlayers.Clear();
		players.GetPlayers(m_aPlayers);
		for (int i = m_aSources.Count() - 1; i >= 0; i--)
		{
			GRAY_RadioSpeaker source = m_aSources[i];
			int frequency = source.Frequency;
			string key = source.Key;
			if (!source.Refresh())
			{
				StandBy(source.Panel);
				source.Close();
				m_aSources.Remove(i);
				continue;
			}
			if (source.Level > 0)
				audible = true;
			if (source.Frequency != frequency || source.Key != key)
				Invalidate(source);
		}
		if (ResumePanels(players, window))
			audible = true;
		if (m_aSources.IsEmpty() && m_aStandby.IsEmpty())
			Stop();
		else if (audible || !m_aListeners.IsEmpty() || !m_aNearby.IsEmpty())
			Assign(window, audible);
		if (window)
		{
			window.SpeakerTicks++;
			window.SpeakerSources = Math.Max(window.SpeakerSources, m_aSources.Count());
			window.SpeakerStandby = Math.Max(window.SpeakerStandby, m_aStandby.Count());
			window.SpeakerMs += window.Measure(started);
			window.SpeakerPeak = Math.Max(window.SpeakerPeak, m_aListeners.Count());
		}
	}

	//------------------------------------------------------------------------------------------------
	// The first native packet can precede the next 200 ms pass. Reuse
	// the validated press to silence the keyed portable before the next pass.
	void KeyDown(SCR_PlayerController pc, float now)
	{
		if (!m_bRunning || !pc || !Replication.IsServer())
			return;
		foreach (GRAY_RadioSpeaker portable : m_aSources)
		{
			if (portable.Kind != GRAY_SpeakerReceiver.PORTABLE || portable.PanelBusy || !pc.GRAY_KeysPortable(portable, now))
				continue;
			portable.PanelBusy = true;
			foreach (GRAY_SpeakerReceiver listener : m_aListeners)
			{
				if (listener && listener.Listener && listener.Listener.GRAY_SpeakerSource == portable && listener.Listener.GRAY_HasListener())
					listener.Bind(portable, listener.Listener.GetControlledEntity());
			}
			break;
		}
		if (m_aSources.Count() > 1)
		{
			foreach (GRAY_RadioSpeaker source : m_aSources)
			{
				if (!source.Panel)
					continue;
				// A dial or knob can move twice between listener passes.
				if (source.PanelBusy || !source.Level || source.Frequency != source.Panel.Frequency(source.Channel))
				{
					source.CheckCarrier = true;
					continue;
				}
				if (!pc.GRAY_CarriesSpeaker(source, pc.GetControlledEntity(), now))
					continue;
				GRAY_RadioSpeaker other = source.Panel.OtherSpeaker();
				if (!other)
					continue;
				if (source.Carrier && source.Carrier != pc)
					source.CheckCarrier = true;
				source.Carrier = pc;
				if (other.Carrier)
					continue;
				foreach (GRAY_SpeakerReceiver receiver : m_aListeners)
				{
					if (!receiver || !receiver.Listener || receiver.Listener.GRAY_SpeakerSource != other || !receiver.Listener.GRAY_HasListener())
						continue;
					AssignPlayer(receiver.Listener, now, GRAY_RadioWindow.Active);
				}
			}
		}
		if (!pc.GRAY_HasListener())
			AssignPlayer(pc, now, GRAY_RadioWindow.Active, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void AssignPlayer(SCR_PlayerController pc, float now, GRAY_RadioWindow window, bool keyDown = false)
	{
		bool starting = !pc.GRAY_HasListener();
		if (starting && (m_aListeners.Count() >= LISTENERS || m_iStarts >= STARTS || !pc.GRAY_CanStartListener(now)))
			return;
		IEntity body = pc.GetControlledEntity();
		if (!ChimeraCharacter.Cast(body))
			return;
		GRAY_RadioSpeaker pick = Nearest(body, pc.GRAY_SpeakerSource, pc, now);
		if (!pick)
			return;
		if (keyDown)
		{
			// A drop or retune can fall between passes. Never start on a
			// stale position or leave other listeners' dial matches stale.
			int freq = pick.Frequency;
			string key = pick.Key;
			if (!pick.Refresh())
				return;
			if (freq != pick.Frequency || key != pick.Key)
			{
				Invalidate(pick);
				return;
			}
			if (pick.Anchor == body || pick.EarDistanceSq(body, GRAY_SpeakerReceiver.Ear(body)) >= pick.RadiusSq || !pc.GRAY_MonitorSpeaker(pick, body, now))
				return;
		}
		if (starting)
			m_iStarts++;
		GRAY_SpeakerReceiver receiver = pc.GRAY_ListenTo(pick, body);
		if (!receiver)
		{
			pc.GRAY_StopListening();
			return;
		}
		receiver.LastPass = m_iPass;
		if (starting)
		{
			m_aListeners.Insert(receiver);
			if (window)
				window.SpeakerStarts++;
		}
	}

	//------------------------------------------------------------------------------------------------
	// A crew member can tune into a transmission that started before
	// the second speaker was audible. Check the existing roster once at
	// that change, or after one of two overlapping callers releases.
	protected void FindCarrier(GRAY_RadioSpeaker source, PlayerManager players, float now)
	{
		if (!source.CheckCarrier || source.Carrier || source.PanelBusy || !source.Level || !source.Panel)
			return;
		source.CheckCarrier = false;
		if (!source.Panel.OtherSpeaker())
			return;
		foreach (int id : m_aPlayers)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
			if (pc && pc.GRAY_CarriesSpeaker(source, pc.GetControlledEntity(), now))
			{
				source.Carrier = pc;
				// Another caller may still be present at release.
				source.CheckCarrier = true;
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Assign(GRAY_RadioWindow window, bool audible = true)
	{
		m_iPass++;
		m_iStarts = 0;
		PlayerManager players = GetGame().GetPlayerManager();
		if (!audible)
			m_aPlayers.Clear();
		float now = GetGame().GetWorld().GetWorldTime();
		if (audible && m_aSources.Count() > 1)
		{
			foreach (GRAY_RadioSpeaker source : m_aSources)
			{
				if (source.CheckCarrier)
					FindCarrier(source, players, now);
			}
		}
		foreach (int id : m_aPlayers)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
			if (pc)
				AssignPlayer(pc, now, window);
		}
		// Keep subscriptions briefly across movement at the edge. A watch
		// never extends the lifetime or range of the private receiver.
		for (int k = m_aNearby.Count() - 1; k >= 0; k--)
		{
			GRAY_SpeakerDials dials = m_aNearby[k];
			if (dials.Voice && m_iPass - dials.LastPass < 10)
				continue;
			dials.Stop();
			m_aNearby.Remove(k);
		}
		for (int j = m_aListeners.Count() - 1; j >= 0; j--)
		{
			GRAY_SpeakerReceiver listener = m_aListeners[j];
			if (listener && listener.LastPass == m_iPass)
				continue;
			if (listener)
				listener.Release();
			m_aListeners.Remove(j);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Stop()
	{
		GetGame().GetCallqueue().Remove(Tick);
		SCR_GadgetManagerComponent.GetOnGadgetInitDoneInvoker().Remove(GadgetsReady);
		foreach (GRAY_SpeakerDials dials : m_aNearby)
			dials.Stop();
		m_aNearby.Clear();
		if (m_Mode)
			m_Mode.GetOnGameEnd().Remove(Stop);
		foreach (GRAY_SpeakerReceiver listener : m_aListeners)
		{
			if (listener)
				listener.Release();
		}
		m_aListeners.Clear();
		foreach (GRAY_RadioSpeaker source : m_aSources)
			source.Close();
		m_aSources.Clear();
		m_aStandby.Clear();
		m_iNextPanel = 0;
		m_aPlayers.Clear();
		m_iStarts = 0;
		m_bRunning = false;
		m_Mode = null;
	}
}

modded class SCR_BaseGameMode
{
	protected ref GRAY_SpeakerNetwork m_GRAYSpeakers;

	void GRAY_Loudspeaker(GRAY_RackUnit unit, bool active)
	{
		if (!Replication.IsServer() || !unit || !unit.ASIPMachine() || this != SCR_BaseGameMode.GRAY_FeatureOwner())
			return;
		if (!m_GRAYSpeakers)
			m_GRAYSpeakers = new GRAY_SpeakerNetwork();
		m_GRAYSpeakers.SetLS(this, unit, active);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_SpeakerKeyDown(SCR_PlayerController pc, float now)
	{
		if (m_GRAYSpeakers)
			m_GRAYSpeakers.KeyDown(pc, now);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_SetSpeakerLevel(IEntity body, BaseTransceiver dial, int level)
	{
		return Replication.IsServer() && m_GRAYSpeakers && m_GRAYSpeakers.SetLevel(body, dial, level);
	}

	//------------------------------------------------------------------------------------------------
	int GRAY_ToggleSpeaker(IEntity body, BaseTransceiver dial, int level = 10)
	{
		if (!Replication.IsServer() || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return -1;
		if (!m_GRAYSpeakers)
			m_GRAYSpeakers = new GRAY_SpeakerNetwork();
		return m_GRAYSpeakers.Toggle(this, body, dial, level);
	}
}

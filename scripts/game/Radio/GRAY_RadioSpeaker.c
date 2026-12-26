// One explicitly enabled dial per physical radio. Resolve its real parent again
// after a drop. Never follow a former operator into a different vehicle.
class GRAY_RadioSpeaker
{
	BaseTransceiver Dial;
	IEntity Operator;
	int OperatorId;
	IEntity Anchor;
	RplId AnchorId;
	RplId ItemId;
	vector Position;
	int Kind;
	int Profile;
	int PathId;
	int Fit;
	int Frequency;
	string Key;
	float RadiusSq;

	//------------------------------------------------------------------------------------------------
	static bool Alive(IEntity body)
	{
		ChimeraCharacter soldier = ChimeraCharacter.Cast(body);
		return soldier && soldier.GetCharacterController() && soldier.GetCharacterController().GetLifeState() != ECharacterLifeState.DEAD
			&& !GRAY_SpectatorVoice.Active(body);
	}

	//------------------------------------------------------------------------------------------------
	bool Refresh()
	{
		if (!Dial || !Dial.GetRadio() || !Dial.GetRadio().IsPowered() || Dial.IsMuted())
			return false;
		BaseRadioComponent radio = Dial.GetRadio();
		Key = radio.GetEncryptionKey();
		Frequency = Dial.GetFrequency();
		if (Key == GRAY_SpectatorVoice.KEY || Frequency < 1 || Frequency > 999999)
			return false;

		IEntity item = radio.GetOwner();
		if (!item)
			return false;
		Anchor = item;
		if (item.GetParent())
		{
			while (Anchor && !ChimeraCharacter.Cast(Anchor))
				Anchor = Anchor.GetParent();
			// A new owner must opt in again. Cargo storage is never a speaker.
			if (!Anchor || Anchor != Operator || !Alive(Anchor))
				return false;
			// A disconnected player's soldier can remain alive under AI control.
			// Only an unparented set may keep playing without its operator.
			if (OperatorId <= 0 || GetGame().GetPlayerManager().GetPlayerControlledEntity(OperatorId) != Anchor)
				return false;
		}
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(Dial);
		if (endpoint)
		{
			if (Anchor == item || !endpoint.Allowed(Anchor))
				return false;
			Kind = GRAY_SpeakerReceiver.INTERCOM;
			if (endpoint.m_bRack)
				Kind = GRAY_SpeakerReceiver.RACK;
		}
		else if (!item.FindComponent(SCR_RadioComponent))
			return false;

		AnchorId = GRAY_SpeakerReceiver.DeviceId(Anchor);
		ItemId = GRAY_SpeakerReceiver.DeviceId(item);
		if (AnchorId == RplId.Invalid() || ItemId == RplId.Invalid() || !GRAY_SpeakerReceiver.Locate(Anchor, item, Kind, Position))
			return false;
		int model;
		bool mounted;
		Fit = GRAY_RadioKit.Read(Dial, model, mounted);
		Profile = Kind | (model << 3) | (GRAY_RadioKit.Listen(Dial, 0) << 6);
		if (mounted)
			Profile |= 4;
		float radius = GRAY_SpeakerReceiver.Radius(Kind);
		RadiusSq = radius * radius;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Matches(BaseRadioComponent radio)
	{
		if (!radio || !radio.IsPowered() || radio.GetEncryptionKey() != Key)
			return false;
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			BaseTransceiver dial = radio.GetTransceiver(i);
			if (dial && dial.GetFrequency() == Frequency)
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
	protected ref array<BaseRadioComponent> m_aPersonal = {};
	protected bool m_bRunning;
	protected int m_iPass;

	//------------------------------------------------------------------------------------------------
	int Toggle(SCR_BaseGameMode mode, IEntity body, BaseTransceiver dial)
	{
		if (!Replication.IsServer() || !dial || !dial.GetRadio() || !GRAY_RadioSpeaker.Alive(body))
			return -1;
		int occupied;
		for (int i = m_aSources.Count() - 1; i >= 0; i--)
		{
			GRAY_RadioSpeaker old = m_aSources[i];
			if (!old.Dial || old.Dial.GetRadio() != dial.GetRadio())
			{
				occupied |= 1 << (-old.PathId - 1);
				continue;
			}
			bool turningOff = old.Dial == dial;
			m_aSources.Remove(i);
			if (turningOff)
				return 0;
		}
		if (m_aSources.Count() >= SOURCES)
			return -1;

		GRAY_RadioSpeaker source = new GRAY_RadioSpeaker();
		source.Operator = body;
		source.OperatorId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body);
		source.Dial = dial;
		if (!source.Refresh() || source.Anchor != body)
			return -1;
		// Reuse 16 negative keys instead of filling each transmitter's cache
		// with obsolete paths after repeated toggles. Matches checks both ends.
		int slot;
		while (occupied & (1 << slot))
			slot++;
		source.PathId = -1 - slot;
		m_aSources.Insert(source);
		if (!m_bRunning)
		{
			m_bRunning = true;
			m_Mode = mode;
			mode.GetOnGameEnd().Insert(Stop);
			GetGame().GetCallqueue().CallLater(Tick, 200, true);
		}
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddCarried(array<SCR_GadgetComponent> gadgets)
	{
		if (!gadgets)
			return;
		foreach (SCR_GadgetComponent gadget : gadgets)
		{
			SCR_RadioComponent radio = SCR_RadioComponent.Cast(gadget);
			if (radio)
				m_aPersonal.Insert(radio.GetRadioComponent());
		}
	}

	//------------------------------------------------------------------------------------------------
	// GetGadgetsByType returns a copy. Only request it once per nearby
	// character per pass, even if every radio on a table is on the same net.
	protected bool ReadDials(IEntity body)
	{
		m_aPersonal.Clear();
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (!mic || !GRAY_RadioSpeaker.Alive(body))
			return false;
		m_aPersonal.Insert(mic.GRAY_ResolveVehicleRadio(false, body));
		m_aPersonal.Insert(mic.GRAY_ResolveVehicleRadio(true, body));
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(body);
		if (gadgets)
		{
			AddCarried(gadgets.GetGadgetsByType(EGadgetType.RADIO));
			AddCarried(gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK));
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_RadioSpeaker Nearest(IEntity body, GRAY_RadioSpeaker current)
	{
		vector ear = GRAY_SpeakerReceiver.Ear(body);
		float best = float.MAX;
		bool checked;
		GRAY_RadioSpeaker selected;
		GRAY_RadioSpeaker excluded;
		foreach (GRAY_RadioSpeaker source : m_aSources)
		{
			// One matching personal dial rules out every set on that channel.
			if (source.Anchor == body || (excluded && source.Frequency == excluded.Frequency && source.Key == excluded.Key))
				continue;
			float distanceSq = vector.DistanceSq(ear, source.Position);
			if (distanceSq >= source.RadiusSq)
				continue;
			// Avoid retuning between two sets on the same table every tick.
			if (source == current)
				distanceSq *= 0.81;
			// Start just inside the quiet end of the fade. A listener swaying
			// across the cutoff should not keep spawning a private radio.
			else if (distanceSq >= source.RadiusSq * (0.97 * 0.97))
				continue;
			if (!checked)
			{
				if (!ReadDials(body))
					return null;
				checked = true;
			}
			if (distanceSq >= best)
				continue;
			if (source.AlreadyTuned(m_aPersonal))
			{
				excluded = source;
				continue;
			}
			selected = source;
			best = distanceSq;
		}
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
		if (window)
			started = System.GetTickCount();
		for (int i = m_aSources.Count() - 1; i >= 0; i--)
		{
			if (!m_aSources[i].Refresh())
				m_aSources.Remove(i);
		}
		if (m_aSources.IsEmpty())
			Stop();
		else
			Assign(window);
		if (window)
		{
			window.SpeakerTicks++;
			window.SpeakerMs += window.Measure(started);
			window.SpeakerPeak = Math.Max(window.SpeakerPeak, m_aListeners.Count());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Assign(GRAY_RadioWindow window)
	{
		m_iPass++;
		PlayerManager players = GetGame().GetPlayerManager();
		m_aPlayers.Clear();
		players.GetPlayers(m_aPlayers);
		float now = GetGame().GetWorld().GetWorldTime();
		int starts;
		foreach (int id : m_aPlayers)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
			if (!pc)
				continue;
			bool starting = !pc.GRAY_HasListener();
			if (starting && (m_aListeners.Count() >= LISTENERS || starts >= STARTS || !pc.GRAY_CanStartListener(now)))
				continue;
			IEntity body = pc.GetControlledEntity();
			if (!ChimeraCharacter.Cast(body))
				continue;
			GRAY_RadioSpeaker pick = Nearest(body, pc.GRAY_SpeakerSource);
			if (!pick)
				continue;
			if (starting)
				starts++;
			GRAY_SpeakerReceiver receiver = pc.GRAY_ListenTo(pick, body);
			if (!receiver)
			{
				pc.GRAY_StopListening();
				continue;
			}
			receiver.LastPass = m_iPass;
			if (starting)
			{
				m_aListeners.Insert(receiver);
				if (window)
					window.SpeakerStarts++;
			}
		}
		m_aPersonal.Clear();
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
		if (m_Mode)
			m_Mode.GetOnGameEnd().Remove(Stop);
		foreach (GRAY_SpeakerReceiver listener : m_aListeners)
		{
			if (listener)
				listener.Release();
		}
		m_aListeners.Clear();
		m_aSources.Clear();
		m_bRunning = false;
		m_Mode = null;
	}
}

modded class SCR_BaseGameMode
{
	protected ref GRAY_SpeakerNetwork m_GRAYSpeakers;

	//------------------------------------------------------------------------------------------------
	int GRAY_ToggleSpeaker(IEntity body, BaseTransceiver dial)
	{
		if (!Replication.IsServer() || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return -1;
		if (!m_GRAYSpeakers)
			m_GRAYSpeakers = new GRAY_SpeakerNetwork();
		return m_GRAYSpeakers.Toggle(this, body, dial);
	}
}

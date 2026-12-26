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
				Kind = GRAY_SpeakerReceiver.RACK;
		}
		else
			m_Gadget = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
		if (!Refresh() || Anchor != Operator)
			return false;
		float radius = GRAY_SpeakerReceiver.Radius(Kind);
		RadiusSq = radius * radius;
		if (m_Gadget)
			m_Gadget.GRAY_ActiveSpeaker = this;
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
		Profile = Kind | (model << 3) | (GRAY_RadioKit.Listen(Dial, 0) << 6);
		if (mounted)
			Profile |= 4;
	}

	//------------------------------------------------------------------------------------------------
	bool Refresh()
	{
		if (!Dial || Dial.IsMuted())
			return false;
		BaseRadioComponent radio = Dial.GetRadio();
		if (!radio || !radio.IsPowered())
			return false;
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
		if (m_Endpoint)
		{
			if (Anchor == item || !m_Endpoint.Allowed(Anchor))
				return false;
		}
		else if (!m_Gadget)
			return false;

		ItemId = GRAY_SpeakerReceiver.DeviceId(item);
		AnchorId = ItemId;
		if (Anchor != item)
			AnchorId = GRAY_SpeakerReceiver.DeviceId(Anchor);
		return AnchorId != RplId.Invalid() && ItemId != RplId.Invalid() && GRAY_SpeakerReceiver.Locate(Anchor, item, Kind, Position, m_Gadget);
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
	protected ref array<ref GRAY_SpeakerDials> m_aNearby = {};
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
		if (!source.Open(dial))
			return -1;
		// Reuse 16 negative keys instead of filling each transmitter's cache
		// with obsolete paths after repeated toggles. Matches checks both ends.
		int slot;
		while (occupied & (1 << slot))
			slot++;
		source.PathId = -1 - slot;
		m_aSources.Insert(source);
		Invalidate(source);
		if (!m_bRunning)
		{
			m_bRunning = true;
			m_Mode = mode;
			mode.GetOnGameEnd().Insert(Stop);
			SCR_GadgetManagerComponent.GetOnGadgetInitDoneInvoker().Insert(GadgetsReady);
			GetGame().GetCallqueue().CallLater(Tick, 200, true);
		}
		return 1;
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
		foreach (GRAY_RadioSpeaker source : m_aSources)
		{
			// One matching personal dial rules out every set on that channel.
			if (source.Anchor == body || (excluded && source.Frequency == excluded.Frequency && source.Key == excluded.Key))
				continue;
			// Ear height changes only Y. Distant players need no controller or stance reads.
			if (!haveEar)
			{
				if (vector.DistanceSqXZ(ear, source.Position) >= source.RadiusSq)
					continue;
				ear = GRAY_SpeakerReceiver.Ear(body);
				haveEar = true;
			}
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
			if (!dials)
			{
				dials = Dials(body);
				if (!dials)
					return null;
			}
			if (distanceSq >= best)
				continue;
			if (dials.Tuned(source) && (!pc || !pc.GRAY_MonitorSpeaker(source, body, now)))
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
			GRAY_RadioSpeaker source = m_aSources[i];
			int frequency = source.Frequency;
			string key = source.Key;
			if (!source.Refresh())
				m_aSources.Remove(i);
			else if (source.Frequency != frequency || source.Key != key)
				Invalidate(source);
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
			GRAY_RadioSpeaker pick = Nearest(body, pc.GRAY_SpeakerSource, pc, now);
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

// A weak reference follows the physical dial across tuning and menu rebuilds.
class GRAY_TransceiverMix
{
	static const int NORMAL_LEVEL = 10;
	BaseTransceiver Dial;
	GRAY_SpeakerReceiver Speaker;
	GRAY_MonitorReceiver Monitor;
	GRAY_VehicleEndpoint Endpoint;
	GRAY_ASIPConsole RackConsole;
	bool External;
	bool SpeakerEnabled;
	// Accumulated and consumed in one UpdateRadio pass. A single receiving
	// dial can have both individually routed and unidentified callers.
	bool IndividualReturn;
	bool SharedReturn;
	bool HeadsetOnly;
	// Scratch for the caller loop. Cleared with the return flags on every
	// UpdateRadio pass, including for inactive, muted and deleted dials.
	int ReceiveMaster = -1;
	int MixHeadset;
	int Frequency;
	int Level = NORMAL_LEVEL;
	GRAY_EarRouting Ear = GRAY_EarRouting.CENTER;
	float Until;

	// The LS-671 handset trim belongs to the shared box. Preserve the
	// listener's dial setting and ear balance across power and seat changes.
	int HeardLevel()
	{
		if (!RackConsole)
			return Level;
		int circuit = RackConsole.Circuit();
		if (!(circuit & GRAY_ASIPSpeaker.PRESENT))
			return Level;
		int gain = GRAY_ASIPSpeaker.Handset(circuit);
		return Math.ClampInt(Math.Round(Level * gain / 10.0), 0, GRAY_ListenerSettings.MAX_DIAL_LEVEL);
	}

	bool Active(float now)
	{
		return Dial && Until > now && Frequency == Dial.GetFrequency() && (!Endpoint || Endpoint.Routes(Dial));
	}

	// Prefer the actual LS-671 return to a duplicate on the same net.
	// An idle, muted or half-duplex speaker cannot take a private call.
	bool ReplacesDial(BaseTransceiver other, int khz, float now, IEntity listener)
	{
		if (!Speaker || !other || !other.GetRadio())
			return false;
		if (Speaker.Replaces(other, khz))
			return true;
		if (Speaker.Kind() != GRAY_SpeakerReceiver.RACK || Frequency != khz || !Active(now) || Dial == other
			|| !Dial.GetRadio() || !Dial.GetRadio().IsPowered() || Dial.IsMuted()
			|| Dial.GetRadio().GetEncryptionKey() != other.GetRadio().GetEncryptionKey())
			return false;
		return Speaker.CabinReceive(listener, Dial);
	}

	// The crew master trims the private return after the per-dial level.
	// A speaker's level remains a property of its physical amplifier.
	int ListeningLevel(bool useLevel, bool crewActive = false)
	{
		int level = NORMAL_LEVEL;
		if (useLevel)
			level = HeardLevel();
		if (!Endpoint)
			return level;
		int master = ReceiveMaster;
		if (master < 0)
			master = Endpoint.ListeningMaster(Dial);
		float gain = level * master * 0.1;
		// AM-1780 speech accent reduces monitored radio audio only. The
		// manual specifies the action, the 12 dB reduction is our mix setting.
		if (crewActive && Endpoint.Accent())
			gain *= 0.25;
		return Math.ClampInt(Math.Round(gain), 0, GRAY_ListenerSettings.MAX_DIAL_LEVEL);
	}

	// One small history per physical dial, only updated for spectator speech.
	protected int m_GapSender, m_GapCount;
	protected float m_LastReceive, m_WindowStart;

	void ObserveSpectator(int sender, int frequency, float now, bool overlap, bool marked)
	{
		float gap = now - m_LastReceive;
		m_LastReceive = now;
		if (frequency != Frequency || sender != m_GapSender || gap < 0 || gap > 900)
		{
			m_GapSender = sender;
			m_WindowStart = now;
			m_GapCount = 0;
			GRAY_ClientWindow.SpectatorPacket(0, false);
			return;
		}

		// These are callback gaps. Silence detection and natural pauses also cause them.
		if (gap < GRAY_RadioDuplex.MIX_MS)
		{
			GRAY_ClientWindow.SpectatorPacket(0, false);
			return;
		}
		bool expired = now >= Until;
		GRAY_ClientWindow.SpectatorPacket(Math.Round(gap), expired);
		if (now - m_WindowStart >= 10000)
		{
			m_WindowStart = now;
			m_GapCount = 0;
		}
		m_GapCount++;
		if (m_GapCount == 4)
			GRAY_VoiceLog.Warn("spectator.gaps", string.Format("Four callback gaps within 10 s. Last=%1 ms, level=%2, overlap=%3, marked=%4, pastMix=%5", Math.Round(gap), Level, overlap, marked, expired), sender);
	}
}

// When a chord fires several actions, keep the order used by the VON menu.
enum GRAY_EMixAction
{
	NONE,
	LANGUAGE,
	ROUTING,
	RADIO_VOLUME,
	VOICE_VOLUME
}

[ComponentEditorProps(category: "GameScripted/", description: "Local voice and radio mix")]
class Gray_VoiceSliderClass : ScriptComponentClass
{
}

class Gray_VoiceSlider : ScriptComponent
{
	protected static const ResourceName RADIO_ROUTE = "{91BA4B9699FD772E}sounds/VON/GRAY_RadioRoute.conf";
	protected static const ResourceName VARIABLES = "{7DF903C43659F103}sounds/VON/GRAY_LocalVariables_VON.conf";
	protected ref map<int, ref GRAY_SpeakerGain> m_Speakers;
	protected ref array<int> m_Players;
	protected ref array<GRAY_SpeakerGain> m_MarkedSpeakers;
	protected ref GRAY_DirectVoice m_DirectListener;
	// Distance, replicated attachment and audio readiness have no single
	// change event. Keep the existing sampling interval for these checks.
	protected static const int MIX_MS = 75;
	protected float m_NextMix;
	protected bool m_FrameRate;
	protected bool m_MixChanged;
	protected bool m_Recording;
	protected int m_Policy;
	protected InputManager m_Input;
	protected GRAY_EMixAction m_Action;
	protected int m_VolumeDelta;
	protected SCR_VONController m_LocalControl;
	protected GRAY_BabelComponent m_LocalBabel;
	protected static const ResourceName CONFIRM = "{684B53D2F63BA9C1}sounds/VON/GRAY_EarConfirm.acp";
	protected ref array<ref GRAY_TransceiverMix> m_Dials;
	protected GRAY_TransceiverMix m_LastDial;
	protected GRAY_TransceiverMix m_CrewMix;
	protected GRAY_TransceiverMix m_LastSharedDial;
	protected GRAY_TransceiverMix m_StandbySpeaker;
	protected float m_SpeakerTailUntil;
	protected GRAY_EarRouting m_AppliedEar = GRAY_EarRouting.CENTER;
	protected float m_Applied = 10;
	protected bool m_bPhoneReturn;
	protected float m_fSpeakerLeft = 1;
	protected float m_fSpeakerRight = 1;
	protected int m_CleanRadio = -1;
	protected int m_RadioTones = -1;
	protected float m_NextToneCheck;
	protected float m_NextRouteCheck;
	protected float m_OrdinaryUntil;
	protected float m_DirectMaster = -1;
	protected float m_RadioMaster = -1;
	protected float m_SpectatorMaster = -1;
	protected float m_UnmarkedMaster = -1;
	protected bool m_UnmarkedSpectator;
	protected SCR_InventoryStorageManagerComponent m_ListenerInventory;
	protected bool m_CheckHandhelds;
	protected SCR_InventoryStorageManagerComponent m_ObserverInventory;
	protected bool m_ObserverGearChanged;
	protected GRAY_MonitorReceiver m_WatchedFeed;
	protected int m_DirectFailures;
	protected float m_fVoiceBoost;
	protected ref map<int, ref GRAY_Incoming> m_Callers;
	protected ref GRAY_RadioDuplex m_Duplex;
	protected SCR_VONController m_KeyControl;
	protected bool m_HadCollision;
	protected int m_HudFrequency;
	protected BaseTransceiver m_AdjustedRadio;
	protected IEntity m_Listener;
	protected SCR_VoNComponent m_ListenerVoice;
	protected bool m_Mixing;
	protected ref GRAY_RadioField m_Field;
	protected int m_FieldMode;
	protected bool m_FieldSet;
#ifdef ENABLE_DIAG
	protected ref GRAY_RadioDiagnostics m_RadioDiagnostics;
#endif

	//------------------------------------------------------------------------------------------------
	// Listen to accepted controller transitions, including changes of set
	// during a press. A missing release is caught by the controller watch.
	void GRAY_KeyChanged(SCR_VONController controller, BaseTransceiver tx)
	{
		if (!m_Duplex || GetOwner() != GetGame().GetPlayerController())
			return;
		m_KeyControl = controller;
		if (!m_Duplex.Set(tx, GRAY_RadioDuplex.FullDuplex()))
			return;
		if (tx)
			SetFrameRate(true);
		RefreshDuplex();
	}

	void GRAY_CrewKey(BaseRadioComponent receiver, BaseRadioComponent aux = null)
	{
		if (m_Duplex && m_Duplex.Crew(receiver, aux))
			RefreshDuplex();
	}

	protected void RefreshDuplex()
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (m_Duplex.Inhibiting())
		{
			foreach (GRAY_TransceiverMix mix : m_Dials)
			{
				if (m_Duplex.BlocksDial(mix.Dial))
					mix.Until = 0;
			}
			if (m_Field)
				m_Field.Inhibit(m_Duplex, now);
		}
		UpdateRadio(now);
	}

	bool GRAY_DialInhibited(BaseTransceiver dial)
	{
		return m_Duplex && m_Duplex.BlocksDial(dial);
	}

	protected bool TrackCaller(int sender, BaseTransceiver dial, float now, int grace = GRAY_RadioDuplex.MIX_MS, bool rejected = false, GRAY_RepeatedSignal repeated = null)
	{
		if (sender <= 0)
			return true;
		GRAY_Incoming call = m_Callers.Get(sender);
		if (!call)
		{
			call = new GRAY_Incoming();
			m_Callers.Set(sender, call);
		}
		return call.Packet(dial, now, grace, rejected, repeated);
	}

	// An arriving, expired or competing stream on a private dial must
	// not ride an open mix. Other valid dials and direct voice still win.
	void GRAY_RejectReturn(int sender, BaseTransceiver dial)
	{
		if (!m_Duplex || !dial || !m_Callers)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		MixPacket(now, TrackCaller(sender, dial, now, GRAY_RadioDuplex.MIX_MS, true));
	}

	// Every callback extends its own route. Repeated packets on an unchanged
	// dial in the same world frame see the same capture and gain state.
	protected int m_LastPacketFrame = -1;

	protected void MixPacket(float now, bool changed)
	{
		int frame = GetGame().GetWorld().GetFrameNumber();
		if (!changed && m_LastPacketFrame == frame)
			return;
		m_LastPacketFrame = frame;
		UpdateRadio(now);
	}

	// Native delivery has already happened. Keep even a rejected packet in
	// the brief route history so it cannot ride an unrelated open receiver.
	void GRAY_RadioPacket(int sender, notnull BaseTransceiver dial, int frequency, float quality, GRAY_RepeatedSignal repeated = null)
	{
		if (!m_Duplex || !dial.GetRadio())
			return;
		int started;
		GRAY_ClientWindow window = GRAY_ClientWindow.Recording(started);
		// A late policy update can arrive during a press. Read the replicated
		// bit before judging this packet, without waiting for the player scan.
		if ((m_Duplex.Transmitting || m_Duplex.CrewKeyed) && m_Duplex.Full != GRAY_RadioDuplex.FullDuplex())
			GRAY_KeyChanged(m_KeyControl, m_Duplex.Key);
		if (!m_Duplex.Receive(dial) || (GRAY_MeshReceiver.Routed(dial, frequency)
			&& !GRAY_MeshReceiver.Find(sender, dial, frequency, GetGame().GetWorld().GetWorldTime())))
		{
			float now = GetGame().GetWorld().GetWorldTime();
			MixPacket(now, TrackCaller(sender, dial, now, GRAY_RadioDuplex.MIX_MS, false, repeated));
		}
		else
		{
			GRAY_ObserveRadio(sender, dial, frequency, quality, repeated);
			ReceiveFrequency(dial, sender, dial.GetRadio().GetEncryptionKey() == GRAY_SpectatorVoice.KEY, repeated);
		}
		if (window)
			window.Callback(started);
	}

	// Only the RF branch is ever closed by this flag. The direct gain,
	// Babel flag, spectator bank and player volume keep their own meanings.
	protected void RadioMarker(GRAY_SpeakerGain source, bool blocked, float scale = 1, int headset = 0)
	{
		if (!source)
			return;
		if (blocked || source.Spectator)
			scale = 1;
		if (source.RadioBlocked == blocked && source.RadioScale == scale && source.Headset == headset)
			return;
		source.Headset = headset;
		source.RadioScale = scale;
		source.RadioBlocked = blocked;
		if (source.NeedsMarker())
		{
			if (!m_MarkedSpeakers.Contains(source))
				m_MarkedSpeakers.Insert(source);
			source.Apply();
		}
		else
		{
			m_MarkedSpeakers.RemoveItem(source);
			source.Release();
		}
	}

	// The vehicle signal can be reset after this frame's mix. Restore only
	// the nearby speaker's existing local mix on delivery, even without a HUD.
	// Never substitute a radio packet or change the listener's player level.
	void GRAY_DirectPacket(int sender)
	{
		if (!m_Mixing || !m_Listener || !m_Speakers)
			return;
		GRAY_SpeakerGain source = m_Speakers.Get(sender);
		if (!source || !source.Speaker || !source.Body || source.Spectator || !source.Speaker.GRAY_OnIntercom())
			return;
		if (source.Body != GetGame().GetPlayerManager().GetPlayerControlledEntity(sender))
			return;
		// With acoustics active the HUD, packet and frame repair all use
		// the same head positions and door state from the last mixer pass.
		if (!m_DirectListener)
		{
			float gain = source.Speaker.GRAY_Gain(m_Listener.GetOrigin(), source.Body.GetOrigin());
			if (source.Gain != gain)
			{
				source.Gain = gain;
				source.Apply();
				return;
			}
		}

		if (source.NeedsMarker())
			source.Apply(false);
	}

	void GRAY_ObserveRadio(int sender, BaseTransceiver dial, int frequency, float quality, GRAY_RepeatedSignal repeated = null)
	{
#ifdef ENABLE_DIAG
		if (m_RadioDiagnostics)
			m_RadioDiagnostics.Observe(sender, dial, frequency, quality);
#endif
		if (!dial)
			return;
		BaseRadioComponent radio = dial.GetRadio();
		if (!radio)
			return;
		string key = radio.GetEncryptionKey();
		if (key == GRAY_SpectatorVoice.KEY)
			return;
		// Native packets and intercom wake the control clock at first arrival.
		if (!m_FrameRate)
			SetFrameRate(true);
		GRAY_TransceiverMix mix = DialMix(dial);
		if (mix.Monitor && mix.Monitor.Watching())
		{
			m_WatchedFeed = mix.Monitor;
			if (!m_FieldMode && GRAY_RadioField.GameplayMode())
				StartField(GRAY_RadioField.GameplayMode());
		}
		if (GRAY_V60Component.IsPhoneKey(key) || (mix.Endpoint && !mix.Endpoint.m_bRack) || (mix.Speaker && mix.Speaker.Kind() == GRAY_SpeakerReceiver.INTERCOM))
		{
			if (m_Field)
				m_Field.Intercom(GetGame().GetWorld().GetWorldTime(), dial);
			return;
		}
#ifdef ENABLE_DIAG
		if (m_RadioDiagnostics && m_RadioDiagnostics.Readout && !mix.External)
			m_RadioDiagnostics.Readout.Hear(sender, frequency, quality, GetGame().GetWorld().GetWorldTime());
#endif
		if (!m_FieldMode)
			return;
		if (!m_Field)
			m_Field = new GRAY_RadioField();
		m_Field.Observe(sender, dial, frequency, quality, GetGame().GetWorld().GetWorldTime(), mix.Speaker, repeated);
	}

	void GRAY_Hardware(int sender, BaseTransceiver dial, int freq, int equipment, vector position, vector speed, WorldTimestamp stamp, int fit = 0)
	{
		if (!m_FieldMode)
			return;
		int started;
		GRAY_ClientWindow window = GRAY_ClientWindow.Recording(started);
		if (!m_Field)
			m_Field = new GRAY_RadioField();
		ChimeraWorld world = GetGame().GetWorld();
		float delay = world.GetServerTimestamp().DiffMilliseconds(stamp);
		m_Field.Hardware(sender, dial, freq, equipment, position, speed, stamp, world.GetWorldTime(), delay, fit);
		if (window)
			window.Callback(started);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_Rival(int tag, BaseTransceiver dial, int freq, float dbm)
	{
		if (!m_FieldMode || !m_Field)
			return;
		int started;
		GRAY_ClientWindow window = GRAY_ClientWindow.Recording(started);
		m_Field.Rival(tag, dial, freq, dbm, GetGame().GetWorld().GetWorldTime());
		if (window)
			window.Callback(started);
	}

	protected void ResetField()
	{
		if (m_Field)
			m_Field.Clear();
		m_Field = null;
		m_FieldMode = 0;
		m_FieldSet = false;
	}

	// The radio stays closed between calls, so nothing plays before a call is judged.
	protected void StartField(int mode)
	{
		ResetField();
		m_FieldMode = mode;
		m_FieldSet = true;
		if (mode)
		{
			m_Field = new GRAY_RadioField();
			m_Field.Hush();
			return;
		}
		// Workbench can keep a closed radio from an interrupted session.
		if (!GRAY_RadioSignalBus.Load())
			return;
		GRAY_RadioSignalBus bus = new GRAY_RadioSignalBus(true, new GRAY_RadioSignalMeter());
		bus.Restore();
	}

	// False for a radio call that the simulation keeps silent.
	protected bool GRAY_Passes(int sender, BaseTransceiver dial, int frequency, float now)
	{
		if (dial && GRAY_MeshReceiver.Routed(dial, frequency) && !GRAY_MeshReceiver.Find(sender, dial, frequency, now))
			return false;
		if (!m_FieldMode || !m_Field || !dial || !dial.GetRadio() || dial.GetRadio().GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return true;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint && !endpoint.m_bRack)
			return true;
		return m_Field.Passes(sender, dial, frequency, now);
	}

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		// Dedicated controllers own no listener, UI or per-frame mixer state.
		if (System.IsConsoleApp())
			return;

		m_Speakers = new map<int, ref GRAY_SpeakerGain>();
		m_Players = {};
		m_MarkedSpeakers = {};
		m_Dials = {};
		m_Callers = new map<int, ref GRAY_Incoming>();
		m_Duplex = new GRAY_RadioDuplex();
		SCR_PlayerController pc = SCR_PlayerController.Cast(owner);
		if (pc)
		{
			pc.GetOnOwnershipChangedInvoker().Insert(MixerOwnership);
			pc.m_OnControlledEntityChanged.Insert(MixerBody);
		}
		GetGame().GetCallqueue().Call(SyncMixer);
	}

	// A listen server has a player controller for every peer. Only the local
	// one drives the mix. SP and the host do not get an ownership transfer,
	// so resolve once after creation and again when possession changes.
	protected void MixerOwnership(bool changing, bool becameOwner)
	{
		GetGame().GetCallqueue().Call(SyncMixer);
	}

	protected void MixerBody(IEntity previous, IEntity current)
	{
		GetGame().GetCallqueue().Call(SyncMixer);
	}

	protected void SyncMixer()
	{
		PlayerController pc = GetGame().GetPlayerController();
		IEntity current;
		if (pc && pc == GetOwner())
			current = pc.GetControlledEntity();
		if (m_Mixing && (!current || current != m_Listener))
		{
			m_Mixing = false;
			m_FrameRate = false;
			GetGame().GetCallqueue().Remove(UpdateSlider);
			ReleaseMix();
		}
		if (m_Mixing || !current)
			return;

		m_Mixing = true;
		m_Listener = current;
		m_ListenerInventory = SCR_InventoryStorageManagerComponent.Cast(current.FindComponent(SCR_InventoryStorageManagerComponent));
		if (m_ListenerInventory)
			m_ListenerInventory.m_OnItemRemovedInvoker.Insert(HandheldRemoved);
		m_ListenerVoice = SCR_VoNComponent.Cast(current.FindComponent(SCR_VoNComponent));
		m_LocalControl = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		m_LocalBabel = GRAY_BabelComponent.Cast(current.FindComponent(GRAY_BabelComponent));
		BindInput();
		GetGame().OnUserSettingsChangedInvoker().Insert(RefreshVoiceBoost);
		m_Applied = -1;
		RefreshVoiceBoost();
	}

	// Keep only one scheduled mixer. Re-arm on a transition, never per packet.
	protected void SetFrameRate(bool active)
	{
		if (!m_Mixing || active == m_FrameRate)
			return;
		m_FrameRate = active;
		GetGame().GetCallqueue().Remove(UpdateSlider);
		if (active)
			GetGame().GetCallqueue().CallLater(UpdateSlider, 0, true);
		else
			GetGame().GetCallqueue().CallLater(UpdateSlider, MIX_MS, true);
	}

	void GRAY_RefreshRoute()
	{
		m_MixChanged = true;
		m_NextMix = 0;
		SetFrameRate(true);
	}

	// The component lives on the character. Its replicated spectator binding
	// can change without a respawn, so never cache the answer itself.
	protected bool Observing()
	{
		if (!m_ListenerVoice && m_Listener)
			m_ListenerVoice = SCR_VoNComponent.Cast(m_Listener.FindComponent(SCR_VoNComponent));
		return m_ListenerVoice && m_ListenerVoice.GRAY_IsSpectator();
	}

	// Only a requested benchmark samples every frame while the receiver is idle.
	protected void UpdateSlider()
	{
		if (!m_Mixing)
			return;
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || pc != GetOwner() || !m_Listener || pc.GetControlledEntity() != m_Listener)
		{
			SyncMixer();
			return;
		}
		float now = GetGame().GetWorld().GetWorldTime();
		bool sample = !m_FrameRate || now >= m_NextMix;
		GRAY_ClientWindow window;
		int started;
		if (sample || m_Recording)
		{
			window = GRAY_ClientWindow.Frame(this);
			m_Recording = window != null;
			if (window)
				started = System.GetTickCount();
		}

		// PTT and live tools watch each frame. The receiver and its
		// strike indicator only change on the next RF control update.
		if (sample || WatchingControls() || (m_Field && m_Field.ControlDue(now)))
			Tick(window, now, sample);

		// The engine can reset body signals before native OnReceive.
		foreach (GRAY_SpeakerGain remote : m_MarkedSpeakers)
		{
			if (remote && remote.Body && remote.Body != m_Listener)
				remote.Apply(sample);
		}

		SetFrameRate(m_Recording || !m_MarkedSpeakers.IsEmpty() || (m_Field && m_Field.Busy) || WatchingControls());
		if (window)
			window.Spent(System.GetTickCount(started), m_Field, m_Duplex);
	}

	protected bool WatchingControls()
	{
#ifdef ENABLE_DIAG
		if (m_RadioDiagnostics && m_RadioDiagnostics.Live())
			return true;
#endif
		return m_Duplex.Transmitting;
	}

	protected void Tick(GRAY_ClientWindow window, float now, bool sample)
	{
		IEntity body = m_Listener;
		bool configure = sample;
#ifdef ENABLE_DIAG
		if (!m_RadioDiagnostics)
			m_RadioDiagnostics = new GRAY_RadioDiagnostics();
		configure = sample || m_RadioDiagnostics.Live();
		if (configure)
			m_RadioDiagnostics.Update(body, now);
#endif
		if (m_Duplex.Transmitting && (!m_KeyControl || !m_Duplex.Key || !m_KeyControl.RelayRadioActive(m_Duplex.Key)
			|| !m_Duplex.Key.GetRadio() || !m_Duplex.Key.GetRadio().IsPowered()))
			GRAY_KeyChanged(m_KeyControl, null);

		bool observing;
		if (configure)
		{
			// A binding can change without possession changing. Use one
			// sample for this update, never keep a spectator state between ticks.
			observing = Observing();
			int field = GRAY_RadioField.GameplayMode();
#ifdef ENABLE_DIAG
			if (GRAY_RadioDiagnostics.Listening())
				field = 0;
			if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_FIELD_SAVE))
			{
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_FIELD_SAVE, 0);
				if (m_Field)
					m_Field.Export(now);
				if (m_RadioDiagnostics)
					m_RadioDiagnostics.SaveCapture(now, m_Field, m_Duplex);
			}
#endif
			if (field && observing && !m_WatchedFeed)
				field = 0;
			if (field != m_FieldMode || !m_FieldSet)
				StartField(field);
		}

		int started;
		if (window)
			started = System.GetTickCount();
		bool receiving = m_Field && m_Field.Busy;
		if (receiving)
			m_Field.Update(body, now, m_FieldMode == 2);
		else if (sample && m_Field)
			m_Field.Rest(now);
		if (window)
			window.ReceiverMs += window.Lap(started);

		bool collision = m_Field && m_Field.Collision;
		bool changed = collision != m_HadCollision;
		m_HadCollision = collision;
#ifdef ENABLE_DIAG
		if (m_RadioDiagnostics.Readout && (configure || receiving))
			m_RadioDiagnostics.Readout.Update(m_Field, m_FieldMode > 0, now, m_Duplex);
		if (configure)
			m_RadioDiagnostics.ShowHardware(m_Field, now, m_Duplex);
		if (window)
			window.ReadoutMs += window.Lap(started);
#endif
		if (sample)
		{
			m_NextMix = now + MIX_MS;
			if (window)
				started = System.GetTickCount();
			if (!m_Input)
				BindInput();
			if (m_AdjustedRadio)
				TrackTuning(m_AdjustedRadio.GetFrequency());
			SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
			int policy = GRAY_Features.DEFAULT_OFF;
			if (mode)
				policy = mode.GRAY_DisabledFeatures();
			changed = changed || m_MixChanged || policy != m_Policy;
			m_MixChanged = false;
			m_Policy = policy;
			if (changed || m_DirectFailures || m_DirectMaster < 0)
				UpdateDirectMaster();
			bool hadSpeaker = m_StandbySpeaker != null;
			RefreshMix(body, observing, mode, window);
			// Preserve graph retries and the fallback for a disappearing speaker.
			if (changed || m_bPhoneReturn || GRAY_V60Component.Conversation() || hadSpeaker || m_StandbySpeaker || m_SpeakerTailUntil > 0 || !m_Callers.IsEmpty() || (m_LastDial && (!m_LastDial.Dial || m_LastDial.Until > 0))
				|| m_CleanRadio < 0 || m_Applied < 0 || m_RadioMaster < 0 || m_SpectatorMaster < 0 || m_UnmarkedMaster < 0)
				UpdateRadio(now);
			else if (m_RadioTones < 0 || (m_RadioTones == 0 && now >= m_NextToneCheck))
				SetRadioTones(observing, now);
			if (now >= m_NextRouteCheck && observing)
				CheckRadioRoute(now);
			if (window)
				window.MixMs += window.Lap(started);
		}
		else if (changed)
			UpdateRadio(now);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_RadioField GRAY_RelayField()
	{
		return m_Field;
	}

	protected void BindInput()
	{
		m_Input = GetGame().GetInputManager();
		if (!m_Input)
			return;
		m_Input.AddActionListener("GRAY_CycleLanguage", EActionTrigger.DOWN, OnLanguage);
		m_Input.AddActionListener("GRAY_RadioRoutingAction", EActionTrigger.DOWN, OnRouting);
		m_Input.AddActionListener("GRAY_RadioVolumeUp", EActionTrigger.PRESSED, OnRadioUp);
		m_Input.AddActionListener("GRAY_RadioVolumeDown", EActionTrigger.PRESSED, OnRadioDown);
		m_Input.AddActionListener("GRAY_VoiceVolumeUp", EActionTrigger.PRESSED, OnVoiceUp);
		m_Input.AddActionListener("GRAY_VoiceVolumeDown", EActionTrigger.PRESSED, OnVoiceDown);
	}

	protected void UnbindInput()
	{
		if (m_Input)
		{
			m_Input.RemoveActionListener("GRAY_CycleLanguage", EActionTrigger.DOWN, OnLanguage);
			m_Input.RemoveActionListener("GRAY_RadioRoutingAction", EActionTrigger.DOWN, OnRouting);
			m_Input.RemoveActionListener("GRAY_RadioVolumeUp", EActionTrigger.PRESSED, OnRadioUp);
			m_Input.RemoveActionListener("GRAY_RadioVolumeDown", EActionTrigger.PRESSED, OnRadioDown);
			m_Input.RemoveActionListener("GRAY_VoiceVolumeUp", EActionTrigger.PRESSED, OnVoiceUp);
			m_Input.RemoveActionListener("GRAY_VoiceVolumeDown", EActionTrigger.PRESSED, OnVoiceDown);
			m_Input = null;
		}
		GetGame().GetCallqueue().Remove(ApplyInput);
		m_Action = GRAY_EMixAction.NONE;
		m_VolumeDelta = 0;
	}

	protected void OnLanguage(float value, EActionTrigger reason)
	{
		QueueInput(GRAY_EMixAction.LANGUAGE);
	}

	protected void OnRouting(float value, EActionTrigger reason)
	{
		if (GRAY_Features.Enabled(GRAY_Features.EAR_ROUTING))
			QueueInput(GRAY_EMixAction.ROUTING);
	}

	protected void OnRadioUp(float value, EActionTrigger reason)
	{
		if (value != 0)
			QueueInput(GRAY_EMixAction.RADIO_VOLUME, 1);
	}

	protected void OnRadioDown(float value, EActionTrigger reason)
	{
		if (value != 0)
			QueueInput(GRAY_EMixAction.RADIO_VOLUME, -1);
	}

	protected void OnVoiceUp(float value, EActionTrigger reason)
	{
		if (value != 0)
			QueueInput(GRAY_EMixAction.VOICE_VOLUME, 1);
	}

	protected void OnVoiceDown(float value, EActionTrigger reason)
	{
		if (value != 0)
			QueueInput(GRAY_EMixAction.VOICE_VOLUME, -1);
	}

	// Relative axis magnitude varies with input processing. Keep one
	// direction per batch, allowing the next batch without a cooldown.
	protected void QueueInput(GRAY_EMixAction action, int delta = 0)
	{
		if (m_Action == GRAY_EMixAction.NONE)
			GetGame().GetCallqueue().Call(ApplyInput);
		else if (action > m_Action)
			return;
		m_Action = action;
		m_VolumeDelta = delta;
	}

	protected void ApplyInput()
	{
		GRAY_EMixAction action = m_Action;
		int delta = m_VolumeDelta;
		m_Action = GRAY_EMixAction.NONE;
		m_VolumeDelta = 0;
		PlayerController pc = GetGame().GetPlayerController();
		if (!m_Mixing || !m_Listener || !pc || pc != GetOwner() || pc.GetControlledEntity() != m_Listener)
			return;

		if (action == GRAY_EMixAction.LANGUAGE)
		{
			GRAY_BabelComponent speaker = GRAY_BabelComponent.Cast(m_Listener.FindComponent(GRAY_BabelComponent));
			if (speaker && !Observing())
				speaker.GRAY_CycleLanguage();
		}
		else if (action == GRAY_EMixAction.ROUTING)
		{
			BaseTransceiver target = AdjustmentTarget();
			if (target)
				CycleEar(target);
		}
		else if (action == GRAY_EMixAction.RADIO_VOLUME && delta)
			AdjustRadio(delta);
		else if (action == GRAY_EMixAction.VOICE_VOLUME && delta && !Observing() && m_ListenerVoice)
			m_ListenerVoice.ChangeVoiceIndex(delta);
	}

	// A removal can be a slot move or an entire bag leaving the character.
	// Check after the move so stowing a handheld preserves its listening level.
	protected void HandheldRemoved(IEntity item, BaseInventoryStorageComponent storage)
	{
		if (m_CheckHandhelds || m_Dials.IsEmpty())
			return;
		m_CheckHandhelds = true;
		GetGame().GetCallqueue().Call(CheckHandhelds);
	}

	protected void CheckHandhelds()
	{
		m_CheckHandhelds = false;
		if (!m_ListenerInventory || m_ListenerInventory.GetOwner() != m_Listener)
			return;

		foreach (GRAY_TransceiverMix mix : m_Dials)
		{
			if (mix.Level == GRAY_TransceiverMix.NORMAL_LEVEL)
				continue;
			GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.FromDial(mix.Dial);
			if (radio && !m_ListenerInventory.Contains(radio.GetOwner()))
				mix.Level = GRAY_TransceiverMix.NORMAL_LEVEL;
		}
	}

	protected GRAY_TransceiverMix DialMix(notnull BaseTransceiver dial)
	{
		if (m_LastDial && m_LastDial.Dial == dial)
			return m_LastDial;
		foreach (GRAY_TransceiverMix mix : m_Dials)
		{
			if (mix.Dial == dial)
				return mix;
		}

		GRAY_TransceiverMix created = new GRAY_TransceiverMix();
		created.Dial = dial;
		created.Speaker = GRAY_SpeakerReceiver.From(dial);
		created.Monitor = GRAY_MonitorReceiver.Cast(created.Speaker);
		created.External = created.Speaker && !created.Monitor;
		if (!created.External)
			created.Endpoint = GRAY_VehicleEndpoint.From(dial);
		if (created.Endpoint && !created.Endpoint.m_bRack)
			m_CrewMix = created;
		if (created.Endpoint && created.Endpoint.m_bRack)
			created.RackConsole = GRAY_ASIPConsole.Find(created.Endpoint.GetOwner());
		m_Dials.Insert(created);
		return created;
	}

	bool GRAY_Receiving(BaseTransceiver dial)
	{
		return dial && DialMix(dial).Active(GetGame().GetWorld().GetWorldTime());
	}

	int RadioLevel(notnull BaseTransceiver dial)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
			return 10;
		return DialMix(dial).Level;
	}

	protected bool GRAY_CrewSpeech(float now)
	{
		if (!m_ListenerVoice || !m_ListenerVoice.GRAY_OnIntercom())
			return false;
		return (m_CrewMix && m_CrewMix.Active(now)) || (m_LocalControl && m_LocalControl.GRAY_KeyingIntercom());
	}

	int GRAY_ListeningLevel(notnull BaseTransceiver dial)
	{
		return DialMix(dial).ListeningLevel(GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME), GRAY_CrewSpeech(GetGame().GetWorld().GetWorldTime()));
	}

	// Only wired intercom follows local volume after switch-on.
	// Portable and rack controls are stored on the equipment.
	void GRAY_SpeakerState(notnull BaseTransceiver dial, bool enabled, int sent)
	{
		GRAY_TransceiverMix selected = DialMix(dial);
		if (enabled)
		{
			foreach (GRAY_TransceiverMix mix : m_Dials)
			{
				if (mix.Dial && mix.Dial.GetRadio() == dial.GetRadio())
					mix.SpeakerEnabled = false;
			}
		}
		selected.SpeakerEnabled = enabled;
		// The operator may have moved the dial while the toggle was in flight.
		if (enabled && RadioLevel(dial) != sent)
			PublishSpeakerLevel(selected);
	}

	protected void PublishSpeakerLevel(GRAY_TransceiverMix mix)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (pc)
			pc.GRAY_RequestSpeaker(mix.Dial, true);
	}

	GRAY_EarRouting RadioEar(notnull BaseTransceiver dial)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.EAR_ROUTING))
			return GRAY_EarRouting.CENTER;
		return DialMix(dial).Ear;
	}

	void AdjustRadio(int delta)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
			return;
		bool highlighted;
		BaseTransceiver target = AdjustmentTarget(highlighted);
		if (!target)
			return;
		if (highlighted)
		{
			GRAY_WheelControls controls = new GRAY_WheelControls(target);
			if (controls.Volume(delta))
				return;
		}
		AdjustFrequency(target, delta, highlighted);
	}

	protected BaseTransceiver AdjustmentTarget(out bool highlighted = false)
	{
		SCR_VONController von = SCR_VONController.Cast(GetOwner().FindComponent(SCR_VONController));
		if (!von)
			return null;
		return von.GRAY_TargetTransceiver(highlighted);
	}

	void CycleEar(notnull BaseTransceiver dial)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.EAR_ROUTING))
			return;
		if (dial.GetFrequency() <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		GRAY_TransceiverMix mix = DialMix(dial);
		switch (mix.Ear)
		{
			case GRAY_EarRouting.CENTER:
				mix.Ear = GRAY_EarRouting.LEFT;
				break;
			case GRAY_EarRouting.LEFT:
				mix.Ear = GRAY_EarRouting.RIGHT;
				break;
			default:
				mix.Ear = GRAY_EarRouting.CENTER;
				break;
		}

		PreviewFrequency(mix);
		if (!Observing() && GRAY_Features.Enabled(GRAY_Features.EAR_CONFIRMATION) && PlayEarConfirmation(mix.Ear) == AudioHandle.Invalid)
			GRAY_VoiceLog.Warn("audio.confirm", "Could not play ear confirmation.");
	}

	// A local two-channel event keeps confirmation independent of ongoing speech.
	protected AudioHandle PlayEarConfirmation(GRAY_EarRouting ear)
	{
		return PlayFeedback("GRAY_EAR_CONFIRM", ear, 1);
	}

	void GRAY_ConfirmSelection(notnull BaseTransceiver dial)
	{
		if (!m_Mixing || !m_Listener || Observing())
			return;
		if (m_AdjustedRadio)
		{
			m_AdjustedRadio = null;
			GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
			if (display && display.IsRadioPreview())
				display.DismissRadioPreview();
		}
		if (!GRAY_Features.Enabled(GRAY_Features.EAR_CONFIRMATION))
			return;
		float gain = GRAY_FeedbackGain(dial);
		if (gain > 0 && PlayFeedback("GRAY_RADIO_SELECT", RadioEar(dial), gain) == AudioHandle.Invalid)
			GRAY_VoiceLog.Warn("audio.select", "Could not play radio selection.");
	}

	protected float GRAY_FeedbackGain(BaseTransceiver dial)
	{
		return GRAY_ListeningLevel(dial) * 0.1 * GRAY_ListenerSettings.Get().RadioPercent() * 0.01;
	}

	AudioHandle GRAY_PlayTransmissionTone(BaseTransceiver dial, bool begin)
	{
		string eventName = "GRAY_RADIO_STOP";
		if (begin)
		{
			BaseRadioComponent radio = dial.GetRadio();
			if (!radio || radio.TransceiversCount() == 0)
				return AudioHandle.Invalid;
			if (radio.GetTransceiver(0) == dial)
				eventName = "GRAY_RADIO_START";
			else
				eventName = "GRAY_RADIO_LOW";
		}
		return PlayFeedback(eventName, RadioEar(dial), GRAY_FeedbackGain(dial));
	}

	AudioHandle GRAY_EquipmentCue(BaseTransceiver dial, ResourceName project, string cue, float scale)
	{
		float gain = GRAY_FeedbackGain(dial) * scale;
		if (gain <= 0)
			return AudioHandle.Invalid;
		return PlayFeedback(cue, RadioEar(dial), gain, project);
	}

	protected AudioHandle PlayFeedback(string eventName, GRAY_EarRouting ear, float gain, ResourceName project = CONFIRM)
	{
		if (!m_Listener)
			return AudioHandle.Invalid;

		gain *= EarGain(ear);
		float left = gain;
		float right = gain;
		if (ear == GRAY_EarRouting.RIGHT)
			left = 0;
		if (ear == GRAY_EarRouting.LEFT)
			right = 0;
		vector mat[4];
		m_Listener.GetWorldTransform(mat);
		AudioSystem.PlayEventInitialize(project);
		if (!AudioSystem.SetVariableByName("GRAY_ConfirmLeft", left, VARIABLES))
			return AudioHandle.Invalid;
		if (!AudioSystem.SetVariableByName("GRAY_ConfirmRight", right, VARIABLES))
			return AudioHandle.Invalid;
		return AudioSystem.PlayEvent(project, eventName, mat);
	}

	void AdjustFrequency(notnull BaseTransceiver dial, int delta, bool highlighted = true, bool preview = true)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
			return;
		if (dial.GetFrequency() <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		GRAY_TransceiverMix mix = DialMix(dial);
		// Point at SPK to turn the shared knob. With the wheel centered,
		// the active radio still controls only this operator's headset.
		if (highlighted && ((mix.Endpoint && mix.Endpoint.SpeakerLevel(dial) >= 0)
			|| (!mix.Endpoint && SCR_RadioComponent.GRAY_PublicLevel(dial) >= 0)))
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
			if (pc && delta)
				pc.GRAY_RequestSpeaker(dial, true, Math.ClampInt(delta, -GRAY_ListenerSettings.MAX_DIAL_LEVEL, GRAY_ListenerSettings.MAX_DIAL_LEVEL));
			return;
		}
		int before = mix.Level;
		int maximum = GRAY_ListenerSettings.MAX_DIAL_LEVEL;
		if (GRAY_PRC343Component.Cast(GRAY_HandheldRadioComponent.FromDial(dial)))
			maximum = GRAY_TransceiverMix.NORMAL_LEVEL;
		mix.Level = Math.ClampInt(mix.Level + delta, 0, maximum);
		if (mix.SpeakerEnabled && mix.Level != before)
			PublishSpeakerLevel(mix);
		if (preview)
			PreviewFrequency(mix);
		else
			UpdateRadio(GetGame().GetWorld().GetWorldTime());
	}

	protected void PreviewFrequency(GRAY_TransceiverMix mix)
	{
		m_AdjustedRadio = mix.Dial;
		m_HudFrequency = m_AdjustedRadio.GetFrequency();
		float now = GetGame().GetWorld().GetWorldTime();
		if (!m_LastDial || m_LastDial.Until <= now)
			m_LastDial = mix;
		UpdateRadio(now);
		ShowFrequency(m_HudFrequency, false);
	}

	// Only follow the radio the player adjusted. Hover never selects a preview.
	protected void TrackTuning(int frequency)
	{
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if (!display || !display.IsRadioPreview())
		{
			m_AdjustedRadio = null;
			return;
		}
		if (frequency <= 0 || frequency == m_HudFrequency)
			return;

		m_HudFrequency = frequency;
		ShowFrequency(frequency, true);
	}

	protected void ShowFrequency(int frequency, bool refresh)
	{
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		int level = RadioLevel(m_AdjustedRadio);
		string label = GRAY_FrequencyEntry.TunedMHz(frequency) + " MHz";
		GRAY_ChannelRadioComponent plan = GRAY_ChannelRadioComponent.Cast(GRAY_HandheldRadioComponent.FromDial(m_AdjustedRadio));
		if (plan)
			label = plan.DialMHz(frequency) + " MHz";
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_AdjustedRadio);
		if (endpoint && !endpoint.m_bRack)
			label = "Intercom";
		else if (endpoint && endpoint.SpeakerLevel(m_AdjustedRadio) >= 0)
			label = "R" + (endpoint.Slot() + 1).ToString() + " " + label;
		if (display)
			display.ShowLevel(label, level, GRAY_ListenerSettings.MAX_DIAL_LEVEL, (level * 10).ToString() + "%", RadioEar(m_AdjustedRadio), refresh);
	}

	// The receiver provides a frequency even without a replicated speaker.
	void ReceiveFrequency(notnull BaseTransceiver dial, int sender = 0, bool spectator = false, GRAY_RepeatedSignal repeated = null)
	{
		int frequency = dial.GetFrequency();
		if (frequency <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		bool priorSpectator = m_UnmarkedSpectator;
		bool changedDial = !m_LastDial || m_LastDial.Dial != dial || m_LastDial.Until <= now;
		m_LastDial = DialMix(dial);
		// A spectator receiver may queue the first few voice frames. Keep
		// ear and per-caller gain together through that extra playout time.
		// This does not extend delivery, PTT or the RF carrier.
		int grace = GRAY_RadioDuplex.MIX_MS;
		if (Observing())
			grace += GRAY_RadioDuplex.MIX_MS;
		// Marked streams choose their own effect before OnReceive. Unmarked
		// audio keeps the last known route through pauses and queued audio.
		GRAY_SpeakerGain source = m_Speakers.Get(sender);
		bool marked = source && source.HasMarker();
		if (!marked)
			m_UnmarkedSpectator = spectator;
		if (spectator)
		{
			if (sender > 0)
				m_LastDial.ObserveSpectator(sender, frequency, now, now < m_OrdinaryUntil, marked);
		}
		else
			m_OrdinaryUntil = now + grace;
		m_LastDial.Frequency = frequency;
		m_LastDial.Until = now + grace;
		// The mix and its dial are weak references once the proxy leaves.
		m_SpeakerTailUntil = 0;
		if (m_LastDial.External)
			m_SpeakerTailUntil = m_LastDial.Until;
		bool changed = TrackCaller(sender, dial, now, grace, false, repeated);
		MixPacket(now, changed || changedDial || priorSpectator != m_UnmarkedSpectator);
		// Validate cached engine gains at call start, never on every packet.
		if (changedDial && !spectator && now >= m_NextRouteCheck)
			CheckRadioRoute(now);
	}

	// Only the fallback for streams without a speaker marker is shared.
	protected void SetCleanRadio(bool clean)
	{
		int target = 0;
		if (clean)
			target = 1;
		if (m_CleanRadio == target)
			return;
		m_CleanRadio = -1;
		string enable = "GRAY_RadioFX";
		string disable = "GRAY_RadioClean";
		if (clean)
		{
			enable = "GRAY_RadioClean";
			disable = "GRAY_RadioFX";
		}
		// Enable first so a failed write cannot silence both branches.
		if (!AudioSystem.SetVariableByName(enable, 1, RADIO_ROUTE))
		{
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp") || !AudioSystem.SetVariableByName(enable, 1, RADIO_ROUTE))
			{
				GRAY_VoiceLog.Warn("audio.mixer", enable + " unavailable after graph initialization.");
				return;
			}
		}
		if (AudioSystem.SetVariableByName(disable, 0, RADIO_ROUTE))
			m_CleanRadio = target;
		else
			GRAY_VoiceLog.Warn("audio.mixer", disable + " unavailable.");
	}

	// Local only. A graph reload can reset variables while our cached selections survive.
	protected void CheckRadioRoute(float now)
	{
		m_NextRouteCheck = now + 1000;
		float clean = AudioSystem.GetVariableValue("GRAY_RadioClean", RADIO_ROUTE);
		float fx = AudioSystem.GetVariableValue("GRAY_RadioFX", RADIO_ROUTE);
		int expected = 0;
		if (m_UnmarkedSpectator)
			expected = 1;
		if (clean != expected || fx != 1 - expected)
		{
			m_CleanRadio = -1;
			SetCleanRadio(m_UnmarkedSpectator);
			GRAY_VoiceLog.Warn("radio.route", string.Format("Unexpected mixer state clean=%1 fx=%2. Reapplied=%3", clean, fx, m_CleanRadio == expected));
		}

		if (m_Applied < 0)
			return;
		float left = AudioSystem.GetVariableValue("GRAY_RadioLeft", VARIABLES);
		float right = AudioSystem.GetVariableValue("GRAY_RadioRight", VARIABLES);
		float expectedLeft, expectedRight;
		RadioChannels(m_Applied, m_AppliedEar, expectedLeft, expectedRight, m_fSpeakerLeft, m_fSpeakerRight);
		if (Math.AbsFloat(left - expectedLeft) < 0.00001 && Math.AbsFloat(right - expectedRight) < 0.00001)
			return;
		float level = m_Applied;
		m_Applied = -1;
		ApplyRadio(level, m_AppliedEar, m_fSpeakerLeft, m_fSpeakerRight);
		GRAY_VoiceLog.Warn("radio.gain", string.Format("Unexpected stereo gain %1/%2, expected %3/%4. Reapplied=%5", left, right, expectedLeft, expectedRight, m_Applied >= 0));
	}

	// The listener stays a spectator even while monitoring a filtered field radio.
	// Gate both confirmation samples separately from voice and ear selection.
	protected void SetRadioTones(bool observing, float now)
	{
		int target = 1;
		if (observing)
			target = 0;
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_CONFIRMATION_TONES) || GRAY_ListenerSettings.Get().RadioTones != GRAY_RadioToneMode.REFORGER)
			target = 0;
		if (m_RadioTones == target)
		{
			if (target == 1 || now < m_NextToneCheck)
				return;
			m_NextToneCheck = now + 1000;
			if (AudioSystem.GetVariableValue("GRAY_RadioTones", RADIO_ROUTE) == target)
				return;
		}

		if (AudioSystem.SetVariableByName("GRAY_RadioTones", target, RADIO_ROUTE))
		{
			m_RadioTones = target;
			m_NextToneCheck = now + 1000;
		}
		else
		{
			m_RadioTones = -1;
			GRAY_VoiceLog.Warn("spectator.tones", "Radio confirmation mixer unavailable.");
		}
	}

	// A just-retuned or picked-up private radio can overlap the public
	// receiver until the next server assignment. It already has this net.
	protected bool PrivateCopy(GRAY_TransceiverMix box, float now)
	{
		BaseRadioComponent radio = box.Dial.GetRadio();
		if (!radio)
			return false;
		foreach (GRAY_TransceiverMix mix : m_Dials)
		{
			if (mix.External || !mix.Active(now) || mix.Frequency != box.Frequency || mix.Dial.IsMuted())
				continue;
			BaseRadioComponent personal = mix.Dial.GetRadio();
			if (personal && personal.IsPowered() && personal.GetEncryptionKey() == radio.GetEncryptionKey()
				&& !GRAY_DialInhibited(mix.Dial) && !box.ReplacesDial(mix.Dial, mix.Frequency, now, m_Listener))
				return true;
		}
		return false;
	}

	// Route each identified voice before the stereo sum. Only callers without
	// an individual return, spectators and loudspeakers need the common pair.
	protected void UpdateRadio(float now)
	{
		bool observing = Observing();
		if (!observing)
		{
			m_UnmarkedSpectator = false;
			m_LastSharedDial = null;
		}
		SetCleanRadio(m_UnmarkedSpectator);
		SetRadioTones(observing, now);
		int level = 10;
		GRAY_EarRouting ear = GRAY_EarRouting.CENTER;
		bool haveActive;
		GRAY_RadioDuplex inhibited;
		if (m_Duplex.Inhibiting())
			inhibited = m_Duplex;
		bool useLevel = GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME);
		bool useEar = GRAY_Features.Enabled(GRAY_Features.EAR_ROUTING);
		bool onWire = GRAY_CrewSpeech(now);
		int remotePercent = -1;
		bool conflictingLevels;
		bool capture = m_Field && m_Field.Collision;
		bool silentRemote, openRemote, closedMesh;
		GRAY_V60Component phone;
		if (!observing)
			phone = GRAY_V60Component.Conversation();
		bool receivingPhone;
		for (int j = m_Callers.Count() - 1; j >= 0; j--)
		{
			int sender = m_Callers.GetKey(j);
			GRAY_SpeakerGain source = m_Speakers.Get(sender);
			bool blocked;
			float share;
			BaseTransceiver selected;
			bool deniedMesh;
			GRAY_Incoming call = m_Callers.GetElement(j);
			// A single ordinary route has no competing dial. Keep its
			// current tuning, expiry and capture share. Every alternative
			// and special route still needs the complete Live search.
			bool live;
			if (!inhibited && !call.Next && !call.Mesh && !call.Rejected && !call.Repeated && !call.Terminal
				&& call.LastMix && call.Dial && call.LastMix.Dial == call.Dial)
			{
				live = now < call.Until && call.KHz == call.Dial.GetFrequency();
				blocked = false;
				selected = call.Dial;
				share = 1;
				if (live && capture)
				{
					share = m_Field.ShareFor(sender, selected, call.KHz, now, call.Link);
					if (!(share > 0))
					{
						share = 0;
						selected = null;
					}
				}
			}
			else
				live = call.Live(sender, inhibited, m_Field, now, blocked, share, selected, deniedMesh);
			if (!live)
			{
				RadioMarker(source, false);
				m_Callers.Remove(sender);
				continue;
			}
			blocked = blocked || GRAY_RadioCapture.Suppressed(share);
			GRAY_TransceiverMix route;
			int headset;
			if (selected && !blocked)
			{
				route = call.LastMix;
				if (!route || route.Dial != selected)
				{
					route = DialMix(selected);
					call.LastMix = route;
				}
				if (source && !source.Spectator && !route.External)
				{
					// The dial's headset trim and ear are common to this pass.
					// Each caller still applies its own gain, mute and language.
					headset = route.MixHeadset;
					if (!headset && route.Active(now) && !GRAY_V60Component.IsPhone(selected)
						&& (!route.Monitor || route.Monitor.Watching())
						&& !(m_StandbySpeaker && m_StandbySpeaker.ReplacesDial(selected, route.Frequency, now, m_Listener)))
					{
						int dialLevel = route.ListeningLevel(useLevel, onWire);
						GRAY_EarRouting dialEar = GRAY_EarRouting.CENTER;
						if (useEar)
							dialEar = route.Ear;
						headset = GRAY_SpeakerGain.HeadsetCode(dialLevel, dialEar);
						route.MixHeadset = headset;
					}
				}
			}
			if (source)
				RadioMarker(source, blocked, share, headset);
			if (!source || !source.HasMarker())
			{
				if (blocked && deniedMesh)
					closedMesh = true;
				if (blocked)
					silentRemote = true;
				else
				{
					openRemote = true;
					// The graph has a dedicated gain before the unmarked sum
					// joins marked speakers. It can honor one common preference.
					if (!conflictingLevels)
					{
						int percent = PlayerPercent(sender);
						conflictingLevels = remotePercent >= 0 && remotePercent != percent;
						remotePercent = percent;
					}
				}
			}
			else if (headset != 0)
			{
				route.IndividualReturn = true;
				continue;
			}
			if (!blocked && route)
				route.SharedReturn = true;
		}

		GRAY_TransceiverMix loudspeaker;
		for (int i = m_Dials.Count() - 1; i >= 0; --i)
		{
			GRAY_TransceiverMix mix = m_Dials[i];
			mix.HeadsetOnly = mix.IndividualReturn && !mix.SharedReturn;
			mix.ReceiveMaster = -1;
			mix.MixHeadset = 0;
			mix.IndividualReturn = false;
			mix.SharedReturn = false;
			if (!mix.Dial)
			{
				m_Dials.Remove(i);
				continue;
			}
			if (!mix.Active(now) || (inhibited && inhibited.BlocksDial(mix.Dial)))
			{
				mix.Until = 0;
				continue;
			}

			if (mix.External)
			{
				loudspeaker = mix;
				continue;
			}
			if (m_StandbySpeaker && m_StandbySpeaker.ReplacesDial(mix.Dial, mix.Frequency, now, m_Listener))
			{
				mix.Until = 0;
				continue;
			}
			if (mix.HeadsetOnly)
				continue;
			if (phone && phone.Receives(mix.Dial))
				receivingPhone = true;
			// Remember the actual shared return, including an unmarked
			// monitored caller. Marked headsets carry their own ear and level.
			if (observing && (!haveActive || mix == m_LastDial))
				m_LastSharedDial = mix;
			if (!haveActive)
			{
				level = mix.ListeningLevel(useLevel, onWire);
				ear = mix.Ear;
			}
			else
			{
				level = Math.Min(level, mix.ListeningLevel(useLevel, onWire));
				if (ear != mix.Ear)
					ear = GRAY_EarRouting.CENTER;
			}
			haveActive = true;
		}
		// An idle speaker must not open the bus for the set being keyed.
		bool closed = inhibited && !haveActive && !loudspeaker;
		// A packet can start rendering before OnReceive. Keep the idle
		// speaker positioned across pauses without extending speech, opening
		// the carrier or claiming a private call as an overlap.
		if (!observing && !haveActive && !loudspeaker && m_StandbySpeaker && m_StandbySpeaker.Dial)
			loudspeaker = m_StandbySpeaker;
		// A deleted listener can leave buffered voice behind. Never play
		// that tail at private volume while the last packet is still live.
		if (now >= m_SpeakerTailUntil)
			m_SpeakerTailUntil = 0;
		else if (!observing && !haveActive && !loudspeaker)
			closed = true;
		if (!haveActive && !loudspeaker)
		{
			GRAY_TransceiverMix idle = m_LastDial;
			if (observing)
				idle = m_LastSharedDial;
			if (idle && idle.Dial && !idle.External && (!observing || idle.Frequency == idle.Dial.GetFrequency()))
			{
				level = idle.ListeningLevel(useLevel, onWire);
				ear = idle.Ear;
			}
		}

		bool unresolved = conflictingLevels || (silentRemote && openRemote);
		if (unresolved && !m_Duplex.Unresolved)
		{
			m_Duplex.Mixed++;
			if (conflictingLevels)
				GRAY_VoiceLog.Warn("voice.shared-level", "Overlapping unmarked radio callers need different player levels. Using the listener master alone until the overlap ends.");
		}
		m_Duplex.Unresolved = unresolved;
		if (!useEar)
			ear = GRAY_EarRouting.CENTER;
		GRAY_ListenerSettings settings = GRAY_ListenerSettings.Get();
		float radio = Boosted(settings.RadioPercent());
		// Both marked and unmarked spectator speech use this one reference.
		float spectator = Boosted(settings.SpectatorPercent() * GRAY_ListenerSettings.SPECTATOR_REFERENCE);
		float unmarked = radio;
		if (m_UnmarkedSpectator)
			unmarked = spectator;
		// An unmarked native stream cannot be isolated from another
		// unmarked caller. Do not let a disconnected node ride that mix.
		if (closedMesh || (silentRemote && !openRemote))
			unmarked = 0;
		else if (remotePercent >= 0 && !conflictingLevels)
			unmarked *= remotePercent * 0.01;
		if (closed)
			level = 0;
		SetSpeechMaster("GRAY_RadioMaster", radio, m_RadioMaster);
		SetSpeechMaster("GRAY_SpectatorMaster", spectator, m_SpectatorMaster);
		SetSpeechMaster("GRAY_UnmarkedMaster", unmarked, m_UnmarkedMaster);
		// A loudspeaker and a caller without a body marker still share this
		// return. Individually routed headsets bypass its gain and direction.
		float left = 1;
		float right = 1;
		if (loudspeaker && !(haveActive && PrivateCopy(loudspeaker, now)))
		{
			if (!loudspeaker.Speaker || !loudspeaker.Dial.GetRadio() || !loudspeaker.Dial.GetRadio().IsPowered() || loudspeaker.Dial.IsMuted()
				|| !loudspeaker.Speaker.Channels(m_Listener, left, right))
			{
				left = 0;
				right = 0;
			}
			if (haveActive)
			{
				// Preserve the panel's energy when the shared bus must use
				// the private headset's direction.
				left = Math.Min(1, Math.Sqrt((left * left + right * right) * 0.5));
				right = left;
			}
		}
		// The handset has a physical receiver. Keep ordinary radios on
		// their marker-specific headset paths while a call is active.
		// Follow the receiver even between voice packets. Refresh once on hang-up
		// to release the phone gain before ordinary radio traffic resumes.
		m_bPhoneReturn = phone && (receivingPhone || (!haveActive && !loudspeaker));
		if (m_bPhoneReturn)
		{
			ear = GRAY_EarRouting.CENTER;
			phone.ListenChannels(left, right);
		}
		ApplyRadio(level, ear, left, right);
	}

	int PlayerPercent(int id)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!mode || id <= 0)
			return 100;
		return mode.GRAY_PlayerLevel(id);
	}

	// The speech graph multiplies samples by amplitude. In a matched playback
	// a raw value of 0.5 gave -6.09 dB on radio and -6.04 dB on direct.
	protected void SetSpeechMaster(string variable, float percent, inout float applied)
	{
		if (applied == percent)
			return;

		float gain = percent * 0.01;
		if (AudioSystem.SetVariableByName(variable, gain, VARIABLES))
			applied = percent;
		else if (m_DirectMaster >= 0)
			GRAY_VoiceLog.Warn("audio.master", variable + " is unavailable.");
	}

	protected void RefreshVoiceBoost()
	{
		m_fVoiceBoost = GRAY_VoiceBoost.Current();
		GRAY_RefreshRoute();
	}

	// Apply only the excess, once, on the same speech paths as the native row.
	// Raw listener preferences remain independent of the combined voice setting.
	protected float Boosted(float percent)
	{
		if (m_fVoiceBoost <= 1 || !GRAY_Features.Enabled(GRAY_Features.VOLUME_CONTROLS))
			return percent;
		return percent * m_fVoiceBoost;
	}

	protected void UpdateDirectMaster()
	{
		float direct = Boosted(GRAY_ListenerSettings.Get().DirectPercent());
		if (direct == m_DirectMaster)
			return;
		float gain = direct * 0.01;
		if (AudioSystem.SetVariableByName("GRAY_DirectMaster", gain, VARIABLES))
		{
			m_DirectMaster = direct;
			m_DirectFailures = 0;
		}
		// A newly joined client can reach this update before the graph loads.
		else if (++m_DirectFailures >= 14)
			GRAY_VoiceLog.Warn("audio.direct", "GRAY_DirectMaster still unavailable after 14 mixer updates.");
	}

	//------------------------------------------------------------------------------------------------
	//! Preserve summed stereo power when routing a mono signal to one ear.
	static float EarGain(GRAY_EarRouting ear)
	{
		if (ear == GRAY_EarRouting.LEFT || ear == GRAY_EarRouting.RIGHT)
			return 1.41421356;
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void RadioChannels(float level, GRAY_EarRouting ear, out float left, out float right, float speakerLeft = 1, float speakerRight = 1)
	{
		float gain = level * 0.1 * EarGain(ear);
		left = gain * speakerLeft;
		right = gain * speakerRight;
		if (ear == GRAY_EarRouting.LEFT)
			right = 0;
		else if (ear == GRAY_EarRouting.RIGHT)
			left = 0;
	}

	// The stereo bus uses channel gains. Feed each ear its final level.
	protected void ApplyRadio(float level, GRAY_EarRouting ear, float speakerLeft = 1, float speakerRight = 1)
	{
		if (level == m_Applied && ear == m_AppliedEar && speakerLeft == m_fSpeakerLeft && speakerRight == m_fSpeakerRight)
			return;

		float left, right;
		RadioChannels(level, ear, left, right, speakerLeft, speakerRight);

		if (!AudioSystem.SetVariableByName("GRAY_RadioLeft", left, VARIABLES))
		{
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp") || !AudioSystem.SetVariableByName("GRAY_RadioLeft", left, VARIABLES))
			{
				GRAY_VoiceLog.Warn("audio.mixer", "GRAY_RadioLeft unavailable after graph initialization.");
				return;
			}
		}
		if (!AudioSystem.SetVariableByName("GRAY_RadioRight", right, VARIABLES))
		{
			GRAY_VoiceLog.Warn("audio.mixer", "GRAY_RadioRight unavailable.");
			return;
		}

		m_Applied = level;
		m_AppliedEar = ear;
		m_fSpeakerLeft = speakerLeft;
		m_fSpeakerRight = speakerRight;
	}

	// The first audio block may precede OnReceive. Prime unmarked speech on
	// entry and when a monitoring receiver is inserted or removed. Inventory
	// events can fire before a move completes, so check on the next mix tick.
	protected void ObserverGearChanged(IEntity item, BaseInventoryStorageComponent storage)
	{
		if (!item || item.FindComponent(BaseRadioComponent))
		{
			m_ObserverGearChanged = true;
			GRAY_RefreshRoute();
		}
	}

	protected void ObserveRadios(IEntity body)
	{
		if (m_ObserverInventory && m_ObserverInventory.GetOwner() != body)
		{
			m_ObserverInventory.m_OnItemAddedInvoker.Remove(ObserverGearChanged);
			m_ObserverInventory.m_OnItemRemovedInvoker.Remove(ObserverGearChanged);
			m_ObserverInventory = null;
			m_WatchedFeed = null;
		}
		if (!body)
			return;
		if (!m_ObserverInventory)
		{
			m_ObserverInventory = SCR_InventoryStorageManagerComponent.Cast(body.FindComponent(SCR_InventoryStorageManagerComponent));
			if (!m_ObserverInventory)
				return;
			m_ObserverInventory.m_OnItemAddedInvoker.Insert(ObserverGearChanged);
			m_ObserverInventory.m_OnItemRemovedInvoker.Insert(ObserverGearChanged);
			m_ObserverGearChanged = true;
		}
		if (!m_ObserverGearChanged)
			return;

		m_ObserverGearChanged = false;
		m_WatchedFeed = null;
		m_UnmarkedSpectator = true;
		array<IEntity> items = {};
		m_ObserverInventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (!item)
				continue;
			BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
			GRAY_MonitorReceiver feed = GRAY_MonitorReceiver.Cast(item.FindComponent(GRAY_MonitorReceiver));
			if (feed && feed.Watching())
				m_WatchedFeed = feed;
			if (radio && radio.GetEncryptionKey() != GRAY_SpectatorVoice.KEY && (feed || !item.FindComponent(GRAY_SpeakerReceiver)))
			{
				m_UnmarkedSpectator = false;
				if (m_WatchedFeed)
					break;
			}
		}
	}

	// Poll even while inaudible. A silent stream may never reach OnReceive.
	protected int m_Sample;

	protected void RefreshMix(IEntity listener, bool observing, SCR_BaseGameMode mode, GRAY_ClientWindow window)
	{
		PlayerManager players = GetGame().GetPlayerManager();
		m_Players.Clear();
		players.GetPlayers(m_Players);
		if (!m_LocalControl)
			m_LocalControl = SCR_VONController.Cast(GetOwner().FindComponent(SCR_VONController));
		if (m_LocalControl)
		{
			m_LocalControl.GRAY_SyncVehicleEntries(m_ListenerVoice, listener);
			GRAY_KeyChanged(m_LocalControl, m_LocalControl.GRAY_KeyedSet());
		}
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		BaseTransceiver standby;
		if (pc)
		{
			// The replicated rack can arrive before its attachment.
			GRAY_CrewKey(pc.GRAY_KeyedRack(), pc.GRAY_KeyedRack(1));
			pc.GRAY_SyncWire(listener);
			standby = pc.GRAY_SyncListener(listener);
		}
		if (!standby)
			m_StandbySpeaker = null;
		else if (!m_StandbySpeaker || m_StandbySpeaker.Dial != standby)
			m_StandbySpeaker = DialMix(standby);
		if (observing)
			ObserveRadios(listener);
		else if (m_ObserverInventory)
			ObserveRadios(null);
		array<string> known;
		if (m_LocalBabel && !observing)
			known = m_LocalBabel.GRAY_Languages();

		if (window)
			window.Direct.Begin();
		RefreshSpeakers(players, listener, observing, mode, known);
		if (window)
			window.Direct.End(m_DirectListener != null);
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshSpeakers(PlayerManager players, IEntity listener, bool observing, SCR_BaseGameMode mode, array<string> known)
	{
		int kept;
		m_Sample++;
		vector origin = listener.GetOrigin();
		float now = GetGame().GetWorld().GetWorldTime();
		ChimeraCharacter ears = ChimeraCharacter.Cast(listener);
		if (ears && !observing && GRAY_Features.Enabled(GRAY_Features.DIRECT_VOICE_ACOUSTICS))
		{
			if (!m_DirectListener)
				m_DirectListener = new GRAY_DirectVoice();
			m_DirectListener.Sample(ears);
		}
		else
			m_DirectListener = null;

		bool translate = known && !known.IsEmpty();
		m_MarkedSpeakers.Clear();
		foreach (int playerId : m_Players)
		{
			IEntity body = players.GetPlayerControlledEntity(playerId);
			if (!body || body == listener)
				continue;

			GRAY_SpeakerGain entry = m_Speakers.Get(playerId);
			if (entry && (entry.Body != body || !entry.Speaker))
			{
				entry.Release();
				m_Speakers.Remove(playerId);
				entry = null;
			}
			if (!entry)
			{
				SCR_VoNComponent speaker = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
				if (!speaker || !speaker.GetVoice())
					continue;

				entry = new GRAY_SpeakerGain(body, speaker);
				m_Speakers.Set(playerId, entry);
			}

			kept++;
			entry.Sample = m_Sample;
			entry.Percent = 100;
			if (mode)
				entry.Percent = mode.GRAY_PlayerLevel(playerId);
			entry.SampleDirect(origin, m_DirectListener, now);
			bool spectator = entry.Speaker.GRAY_IsSpectator();
			entry.Spectator = spectator;
			// An equal master level still needs separate clean and filtered streams.
			entry.SeparateRadio = observing;
			if (spectator && !observing)
				entry.Percent = 0;
			entry.Unknown = false;
			if (translate && !spectator)
			{
				GRAY_BabelComponent babel = GRAY_BabelComponent.Cast(body.FindComponent(GRAY_BabelComponent));
				entry.Unknown = babel && GRAY_Language.Unknown(known, babel.GRAY_Spoken());
			}
			if (entry.NeedsMarker())
				m_MarkedSpeakers.Insert(entry);
			else
				entry.Release();
		}
		// Each ID gets one native body lookup. Sweep only when something
		// streamed out or disconnected since the last distance sample.
		if (kept == m_Speakers.Count())
			return;
		for (int i = m_Speakers.Count() - 1; i >= 0; i--)
		{
			int id = m_Speakers.GetKey(i);
			GRAY_SpeakerGain old = m_Speakers.Get(id);
			if (old.Sample == m_Sample)
				continue;
			old.Release();
			m_Speakers.Remove(id);
		}
	}

	protected void ReleaseMix()
	{
		UnbindInput();
		if (m_Recording)
			GRAY_ClientWindow.Release(this);
		m_Recording = false;
		ResetField();
#ifdef ENABLE_DIAG
		if (m_RadioDiagnostics)
		{
			m_RadioDiagnostics.Close();
			m_RadioDiagnostics = null;
		}
#endif
		foreach (int id, GRAY_SpeakerGain entry : m_Speakers)
			entry.Release();

		m_MarkedSpeakers.Clear();
		m_Speakers.Clear();
		m_DirectListener = null;
		m_NextRouteCheck = 0;
		m_OrdinaryUntil = 0;
		GetGame().OnUserSettingsChangedInvoker().Remove(RefreshVoiceBoost);
		m_fVoiceBoost = 0;
		SetCleanRadio(false);
		SetRadioTones(false, 0);
		if (m_LocalControl)
			m_LocalControl.GRAY_SyncVehicleEntries(null, null);
		m_LocalControl = null;
		m_LocalBabel = null;
		if (m_ListenerInventory)
			m_ListenerInventory.m_OnItemRemovedInvoker.Remove(HandheldRemoved);
		m_ListenerInventory = null;
		GetGame().GetCallqueue().Remove(CheckHandhelds);
		m_CheckHandhelds = false;
		m_Listener = null;
		m_ListenerVoice = null;
		m_Dials.Clear();
		m_Callers.Clear();
		m_Duplex.Reset();
		m_KeyControl = null;
		m_HadCollision = false;
		if (m_DirectMaster >= 0 && m_DirectMaster != 100)
			AudioSystem.SetVariableByName("GRAY_DirectMaster", 1, VARIABLES);
		m_DirectMaster = -1;
		ObserveRadios(null);
		m_UnmarkedSpectator = false;
		SetSpeechMaster("GRAY_RadioMaster", 100, m_RadioMaster);
		SetSpeechMaster("GRAY_SpectatorMaster", 100, m_SpectatorMaster);
		SetSpeechMaster("GRAY_UnmarkedMaster", 100, m_UnmarkedMaster);
		m_RadioMaster = -1;
		m_SpectatorMaster = -1;
		m_UnmarkedMaster = -1;
		m_DirectFailures = 0;
		m_LastDial = null;
		m_LastSharedDial = null;
		m_SpeakerTailUntil = 0;
		m_LastPacketFrame = -1;
		m_StandbySpeaker = null;
		m_HudFrequency = 0;
		m_AdjustedRadio = null;
		ApplyRadio(10, GRAY_EarRouting.CENTER);
	}

	override void OnDelete(IEntity owner)
	{
		if (m_Speakers)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(owner);
			if (pc)
			{
				pc.GetOnOwnershipChangedInvoker().Remove(MixerOwnership);
				pc.m_OnControlledEntityChanged.Remove(MixerBody);
			}
			GetGame().GetCallqueue().Remove(SyncMixer);
			if (m_Mixing)
			{
				GetGame().GetCallqueue().Remove(UpdateSlider);
				m_Mixing = false;
				ReleaseMix();
			}
		}
		super.OnDelete(owner);
	}
}

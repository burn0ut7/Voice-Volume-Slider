// A weak reference follows the physical dial across tuning and menu rebuilds.
class GRAY_TransceiverMix
{
	BaseTransceiver Dial;
	int Frequency;
	int Level = 10;
	GRAY_EarRouting Ear = GRAY_EarRouting.CENTER;
	float Until;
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
	protected float m_NextMix;
	protected static const ResourceName CONFIRM = "{684B53D2F63BA9C1}sounds/VON/GRAY_EarConfirm.acp";
	protected ref array<ref GRAY_TransceiverMix> m_Dials;
	protected GRAY_TransceiverMix m_LastDial;
	protected GRAY_EarRouting m_AppliedEar = GRAY_EarRouting.CENTER;
	protected float m_Applied = 10;
	protected int m_CleanRadio = -1;
	protected float m_SpectatorUntil;
	protected float m_OrdinaryUntil;
	protected int m_DirectMaster = -1;
	protected int m_DirectFailures;
	protected ref map<int, float> m_RemoteUntil;
	protected int m_HudFrequency;
	protected BaseTransceiver m_AdjustedRadio;
	protected IEntity m_Listener;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		// Dedicated controllers own no listener, UI or per-frame mixer state.
		if (System.IsConsoleApp())
			return;

		m_Speakers = new map<int, ref GRAY_SpeakerGain>();
		m_Players = {};
		m_Dials = {};
		m_RemoteUntil = new map<int, float>();
		GetGame().GetCallqueue().CallLater(UpdateSlider, 0, true);
	}

	protected void UpdateSlider()
	{
		PlayerController controller = GetGame().GetPlayerController();
		if (!controller || controller != GetOwner() || !controller.GetControlledEntity())
		{
			if (m_Listener || !m_Dials.IsEmpty() || m_Applied != 10 || m_AppliedEar != GRAY_EarRouting.CENTER || !m_Speakers.IsEmpty())
				ReleaseMix();
			return;
		}

		IEntity body = controller.GetControlledEntity();
		if (body != m_Listener)
		{
			ReleaseMix();
			m_Listener = body;
			m_Applied = -1;
			m_NextMix = 0;
		}

		InputManager input = GetGame().GetInputManager();
		if (input)
			ReadInput(input, body);

		float now = GetGame().GetWorld().GetWorldTime();
		if (now >= m_NextMix)
		{
			m_NextMix = now + 75;
			if (m_AdjustedRadio)
				TrackTuning(m_AdjustedRadio.GetFrequency());
			UpdateDirectMaster();
			RefreshMix(body);
			UpdateRadio(now);
		}

		// The game refreshes vehicle state between distance samples.
		// Reassert only audible markers each frame, including before first speech.
		foreach (int id, GRAY_SpeakerGain remote : m_Speakers)
		{
			if ((remote.Gain > 0 || remote.Unknown || remote.Percent != 100) && remote.Body && remote.Body != body)
				remote.Apply();
		}
	}

	protected void ReadInput(InputManager input, IEntity body)
	{
		if (input.GetActionTriggered("GRAY_CycleLanguage"))
		{
			GRAY_BabelComponent speaker = GRAY_BabelComponent.Cast(body.FindComponent(GRAY_BabelComponent));
			if (speaker && !GRAY_SpectatorVoice.Active(body))
				speaker.GRAY_CycleLanguage();
			return;
		}

		if (input.GetActionTriggered("GRAY_RadioRoutingAction"))
		{
			BaseTransceiver target = AdjustmentTarget();
			if (target)
				CycleEar(target);
			return;
		}

		float wheel = input.GetActionValue("GRAY_RadioVolumeAction");
		if (wheel > 0 || input.GetActionTriggered("GRAY_RadioVolumeUp"))
			AdjustRadio(1);
		else if (wheel < 0 || input.GetActionTriggered("GRAY_RadioVolumeDown"))
			AdjustRadio(-1);
		else
		{
			bool up = input.GetActionValue("GRAY_VoiceVolumeUp") != 0;
			if (!up && input.GetActionValue("GRAY_VoiceVolumeDown") == 0)
				return;

			SCR_VoNComponent voice = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
			if (voice && !voice.GRAY_IsSpectator())
			{
				if (up)
					voice.ChangeVoiceIndex(1);
				else
					voice.ChangeVoiceIndex(-1);
			}
		}
	}

	protected GRAY_TransceiverMix DialMix(notnull BaseTransceiver dial)
	{
		foreach (GRAY_TransceiverMix mix : m_Dials)
		{
			if (mix.Dial == dial)
				return mix;
		}

		GRAY_TransceiverMix created = new GRAY_TransceiverMix();
		created.Dial = dial;
		m_Dials.Insert(created);
		return created;
	}

	int RadioLevel(notnull BaseTransceiver dial)
	{
		return DialMix(dial).Level;
	}

	GRAY_EarRouting RadioEar(notnull BaseTransceiver dial)
	{
		return DialMix(dial).Ear;
	}

	void AdjustRadio(int delta)
	{
		BaseTransceiver target = AdjustmentTarget();
		if (target)
			AdjustFrequency(target, delta);
	}

	protected BaseTransceiver AdjustmentTarget()
	{
		SCR_VONController von = SCR_VONController.Cast(GetOwner().FindComponent(SCR_VONController));
		if (!von)
			return null;
		return von.GRAY_TargetTransceiver();
	}

	void CycleEar(notnull BaseTransceiver dial)
	{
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
		if (PlayEarConfirmation(mix.Ear) == AudioHandle.Invalid)
			GRAY_VoiceLog.Warn("audio.confirm", "Could not play ear confirmation.");
	}

	// A local two-channel event keeps confirmation independent of ongoing speech.
	protected AudioHandle PlayEarConfirmation(GRAY_EarRouting ear)
	{
		if (!m_Listener)
			return AudioHandle.Invalid;

		float left = 1;
		float right = 1;
		if (ear == GRAY_EarRouting.RIGHT)
			left = 0;
		if (ear == GRAY_EarRouting.LEFT)
			right = 0;
		vector mat[4];
		m_Listener.GetWorldTransform(mat);
		AudioSystem.PlayEventInitialize(CONFIRM);
		if (!AudioSystem.SetVariableByName("GRAY_ConfirmLeft", left, VARIABLES))
			return AudioHandle.Invalid;
		if (!AudioSystem.SetVariableByName("GRAY_ConfirmRight", right, VARIABLES))
			return AudioHandle.Invalid;
		return AudioSystem.PlayEvent(CONFIRM, "GRAY_EAR_CONFIRM", mat);
	}

	void AdjustFrequency(notnull BaseTransceiver dial, int delta)
	{
		if (dial.GetFrequency() <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		GRAY_TransceiverMix mix = DialMix(dial);
		mix.Level = Math.ClampInt(mix.Level + delta, 0, 10);
		PreviewFrequency(mix);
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
		int whole = frequency / 1000;
		string mhz = whole.ToString() + "." + (frequency % 1000).ToString(3);
		string label = mhz + " MHz";
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_AdjustedRadio);
		if (endpoint && !endpoint.m_bRack)
			label = "Intercom " + GRAY_VehicleEndpoint.ChannelName(frequency);
		if (display)
			display.ShowLevel(label, level, 10, (level * 10).ToString() + "%", RadioEar(m_AdjustedRadio), refresh);
	}

	// The receiver provides a frequency even without a replicated speaker.
	void ReceiveFrequency(notnull BaseTransceiver dial, int sender = 0, bool spectator = false)
	{
		if (dial.GetFrequency() <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		if (spectator)
			m_SpectatorUntil = now + 250;
		else
			m_OrdinaryUntil = now + 250;
		m_LastDial = DialMix(dial);
		m_LastDial.Frequency = dial.GetFrequency();
		m_LastDial.Until = now + 250;
		if (sender > 0)
			m_RemoteUntil.Set(sender, now + 250);
		UpdateRadio(now);
	}

	// Prime the clean route before the first spectator packet. The shared
	// stereo bus gives clean speech priority if both radio types overlap.
	protected void SetCleanRadio(bool clean)
	{
		int target = 0;
		if (clean)
			target = 1;
		if (m_CleanRadio == target)
			return;
		m_CleanRadio = -1;
		if (!AudioSystem.SetVariableByName("GRAY_RadioFX", 1 - target, RADIO_ROUTE))
		{
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp") || !AudioSystem.SetVariableByName("GRAY_RadioFX", 1 - target, RADIO_ROUTE))
			{
				GRAY_VoiceLog.Warn("audio.mixer", "GRAY_RadioFX unavailable after graph initialization.");
				return;
			}
		}
		if (AudioSystem.SetVariableByName("GRAY_RadioClean", target, RADIO_ROUTE))
			m_CleanRadio = target;
		else
			GRAY_VoiceLog.Warn("audio.mixer", "GRAY_RadioClean unavailable.");
	}

	// The radio voice bus is shared. Avoid packet-order volume flutter on overlap.
	protected void UpdateRadio(float now)
	{
		SetCleanRadio(GRAY_SpectatorVoice.Active(m_Listener) && (now < m_SpectatorUntil || now >= m_OrdinaryUntil));
		int level = 10;
		GRAY_EarRouting ear = GRAY_EarRouting.CENTER;
		bool haveActive;
		for (int i = m_Dials.Count() - 1; i >= 0; --i)
		{
			GRAY_TransceiverMix mix = m_Dials[i];
			if (!mix.Dial)
			{
				m_Dials.Remove(i);
				continue;
			}
			if (mix.Until <= now)
				continue;
			if (mix.Frequency != mix.Dial.GetFrequency())
			{
				mix.Until = 0;
				continue;
			}

			level = Math.Min(level, mix.Level);
			if (!haveActive)
				ear = mix.Ear;
			else if (ear != mix.Ear)
				ear = GRAY_EarRouting.CENTER;
			haveActive = true;
		}
		if (!haveActive && m_LastDial && m_LastDial.Dial)
		{
			level = m_LastDial.Level;
			ear = m_LastDial.Ear;
		}

		// A remote speaker without a character has no per-stream marker.
		// Never turn down an unrelated simultaneous talker on the shared bus.
		int count;
		int single;
		for (int j = m_RemoteUntil.Count() - 1; j >= 0; j--)
		{
			int sender = m_RemoteUntil.GetKey(j);
			if (now >= m_RemoteUntil.Get(sender))
				m_RemoteUntil.Remove(sender);
			else
			{
				count++;
				single = sender;
			}
		}
		float scaled = level * GRAY_ListenerSettings.Get().Radio * 0.01;
		if (count == 1 && !m_Speakers.Contains(single))
			scaled *= PlayerPercent(single) * 0.01;
		ApplyRadio(scaled, ear);
	}

	int PlayerPercent(int id)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!mode || id <= 0)
			return 100;
		return mode.GRAY_PlayerLevel(id);
	}

	protected void UpdateDirectMaster()
	{
		int direct = GRAY_ListenerSettings.Get().Direct;
		if (direct == m_DirectMaster)
			return;
		float gain = direct * 0.01;
		if (AudioSystem.SetVariableByName("GRAY_DirectMaster", gain * gain, VARIABLES))
		{
			m_DirectMaster = direct;
			m_DirectFailures = 0;
		}
		// A newly joined client can reach this update before the graph loads.
		else if (++m_DirectFailures >= 14)
			GRAY_VoiceLog.Warn("audio.direct", "GRAY_DirectMaster still unavailable after 14 mixer updates.");
	}

	// The stereo bus uses channel gains. Feed each ear its final level.
	protected void ApplyRadio(float level, GRAY_EarRouting ear)
	{
		if (level == m_Applied && ear == m_AppliedEar)
			return;

		// A 0.5 channel value measured about 0.71 of full amplitude.
		float gain = level * 0.1;
		float left = gain * gain;
		float right = left;
		if (ear == GRAY_EarRouting.LEFT)
			right = 0;
		else if (ear == GRAY_EarRouting.RIGHT)
			left = 0;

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
	}

	// Poll even while inaudible. A silent stream may never reach OnReceive.
	protected void RefreshMix(IEntity listener)
	{
		PlayerManager players = GetGame().GetPlayerManager();
		m_Players.Clear();
		players.GetPlayers(m_Players);
		for (int i = m_Speakers.Count() - 1; i >= 0; i--)
		{
			int id = m_Speakers.GetKey(i);
			GRAY_SpeakerGain old = m_Speakers.Get(id);
			if (old.Speaker && old.Body != listener && players.GetPlayerControlledEntity(id) == old.Body)
				continue;

			old.Release();
			m_Speakers.Remove(id);
		}

		GRAY_BabelComponent local = GRAY_BabelComponent.Cast(listener.FindComponent(GRAY_BabelComponent));
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(listener.FindComponent(SCR_VoNComponent));
		SCR_VONController control = SCR_VONController.Cast(GetOwner().FindComponent(SCR_VONController));
		if (control)
			control.GRAY_SyncVehicleEntries(mic, listener);
		bool observing = mic && mic.GRAY_IsSpectator();
		array<string> known;
		if (local)
			known = local.GRAY_Languages();

		foreach (int playerId : m_Players)
		{
			IEntity body = players.GetPlayerControlledEntity(playerId);
			if (!body || body == listener)
				continue;

			GRAY_SpeakerGain entry = m_Speakers.Get(playerId);
			if (!entry)
			{
				SCR_VoNComponent speaker = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
				if (!speaker || !speaker.GetVoice())
					continue;

				entry = new GRAY_SpeakerGain(body, speaker);
				m_Speakers.Set(playerId, entry);
			}

			entry.Percent = PlayerPercent(playerId);
			entry.Gain = entry.Speaker.GRAY_Gain(listener.GetOrigin(), body.GetOrigin());
			GRAY_BabelComponent babel = GRAY_BabelComponent.Cast(body.FindComponent(GRAY_BabelComponent));
			bool spectator = entry.Speaker.GRAY_IsSpectator();
			if (spectator && !observing)
				entry.Percent = 0;
			entry.Unknown = !spectator && babel && GRAY_Language.Unknown(known, babel.GRAY_Spoken());
			if (entry.Gain <= 0 && !entry.Unknown && entry.Percent == 100)
				entry.Release();
		}
	}

	protected void ReleaseMix()
	{
		foreach (int id, GRAY_SpeakerGain entry : m_Speakers)
			entry.Release();

		m_Speakers.Clear();
		m_SpectatorUntil = 0;
		m_OrdinaryUntil = 0;
		if (m_Listener)
		{
			SetCleanRadio(false);
			if (GetOwner())
			{
				SCR_VONController control = SCR_VONController.Cast(GetOwner().FindComponent(SCR_VONController));
				if (control)
					control.GRAY_SyncVehicleEntries(null, null);
			}
		}
		m_Listener = null;
		m_Dials.Clear();
		m_RemoteUntil.Clear();
		if (m_DirectMaster >= 0 && m_DirectMaster != 100)
			AudioSystem.SetVariableByName("GRAY_DirectMaster", 1, VARIABLES);
		m_DirectMaster = -1;
		m_DirectFailures = 0;
		m_LastDial = null;
		m_HudFrequency = 0;
		m_AdjustedRadio = null;
		ApplyRadio(10, GRAY_EarRouting.CENTER);
	}

	override void OnDelete(IEntity owner)
	{
		if (m_Speakers)
		{
			GetGame().GetCallqueue().Remove(UpdateSlider);
			ReleaseMix();
		}
		super.OnDelete(owner);
	}
}

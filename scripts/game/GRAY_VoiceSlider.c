[ComponentEditorProps(category: "GameScripted/", description: "Local voice and radio mix")]
class Gray_VoiceSliderClass : ScriptComponentClass
{
}

class Gray_VoiceSlider : ScriptComponent
{
	protected static const ResourceName RADIO_ROUTE = "{91BA4B9699FD772E}sounds/VON/GRAY_RadioRoute.conf";
	protected static const ResourceName VARIABLES = "{7DF903C43659F103}sounds/VON/GRAY_LocalVariables_VON.conf";
	protected ref map<int, ref GRAY_SpeakerGain> m_Speakers = new map<int, ref GRAY_SpeakerGain>();
	protected ref array<int> m_Players = {};
	protected float m_NextMix;
	protected ref map<int, int> m_Levels = new map<int, int>();
	protected ref map<int, float> m_Receiving = new map<int, float>();
	protected ref map<int, GRAY_EarRouting> m_Ears = new map<int, GRAY_EarRouting>();
	protected GRAY_EarRouting m_AppliedEar = GRAY_EarRouting.CENTER;
	protected float m_Applied = 10;
	protected int m_CleanRadio = -1;
	protected float m_SpectatorUntil;
	protected float m_OrdinaryUntil;
	protected int m_DirectMaster = -1;
	protected ref map<int, float> m_RemoteUntil = new map<int, float>();
	protected int m_LastFrequency;
	protected int m_HudFrequency;
	protected BaseTransceiver m_AdjustedRadio;
	protected IEntity m_Listener;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!System.IsConsoleApp())
			GetGame().GetCallqueue().CallLater(UpdateSlider, 0, true);
	}

	protected void UpdateSlider()
	{
		PlayerController controller = GetGame().GetPlayerController();
		if (!controller || controller != GetOwner() || !controller.GetControlledEntity())
		{
			if (m_Listener || !m_Receiving.IsEmpty() || m_Applied != 10 || m_AppliedEar != GRAY_EarRouting.CENTER || !m_Speakers.IsEmpty())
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
			CycleEar(AdjustmentTarget());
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

	int RadioLevel(int frequency)
	{
		if (m_Levels.Contains(frequency))
			return m_Levels.Get(frequency);

		return 10;
	}

	void AdjustRadio(int delta)
	{
		if (GetOwner() != GetGame().GetPlayerController())
			return;

		AdjustFrequency(AdjustmentTarget(), delta);
	}

	protected int AdjustmentTarget()
	{
		SCR_VONController von = SCR_VONController.Cast(GetOwner().FindComponent(SCR_VONController));
		if (!von)
			return 0;
		m_AdjustedRadio = von.GRAY_TargetTransceiver();
		if (!m_AdjustedRadio)
			return 0;
		return m_AdjustedRadio.GetFrequency();
	}

	GRAY_EarRouting RadioEar(int frequency)
	{
		if (m_Ears.Contains(frequency))
			return m_Ears.Get(frequency);

		return GRAY_EarRouting.CENTER;
	}

	void CycleEar(int frequency)
	{
		if (frequency <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		switch (RadioEar(frequency))
		{
			case GRAY_EarRouting.CENTER:
				m_Ears.Set(frequency, GRAY_EarRouting.LEFT);
				break;
			case GRAY_EarRouting.LEFT:
				m_Ears.Set(frequency, GRAY_EarRouting.RIGHT);
				break;
			default:
				m_Ears.Remove(frequency);
				break;
		}

		PreviewFrequency(frequency);
	}

	void AdjustFrequency(int frequency, int delta)
	{
		if (frequency <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		int level = Math.ClampInt(RadioLevel(frequency) + delta, 0, 10);
		if (level == 10)
			m_Levels.Remove(frequency);
		else
			m_Levels.Set(frequency, level);

		PreviewFrequency(frequency);
	}

	protected void PreviewFrequency(int frequency)
	{
		if (m_Receiving.IsEmpty())
			m_LastFrequency = frequency;
		UpdateRadio(GetGame().GetWorld().GetWorldTime());

		m_HudFrequency = frequency;
		ShowFrequency(frequency, false);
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
		int level = RadioLevel(frequency);
		int whole = frequency / 1000;
		string mhz = whole.ToString() + "." + (frequency % 1000).ToString(3);
		string label = mhz + " MHz";
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_AdjustedRadio);
		if (endpoint && !endpoint.m_bRack)
			label = "Intercom " + GRAY_VehicleEndpoint.ChannelName(frequency);
		if (display)
			display.ShowLevel(label, level, 10, (level * 10).ToString() + "%", RadioEar(frequency), refresh);
	}

	// The receiver provides a frequency even without a replicated speaker.
	void ReceiveFrequency(int frequency, int sender = 0, bool spectator = false)
	{
		if (frequency <= 0 || GetOwner() != GetGame().GetPlayerController())
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		if (spectator)
			m_SpectatorUntil = now + 250;
		else
			m_OrdinaryUntil = now + 250;
		m_LastFrequency = frequency;
		m_Receiving.Set(frequency, now + 250);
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
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp"))
				return;
			if (!AudioSystem.SetVariableByName("GRAY_RadioFX", 1 - target, RADIO_ROUTE))
				return;
		}
		if (AudioSystem.SetVariableByName("GRAY_RadioClean", target, RADIO_ROUTE))
			m_CleanRadio = target;
	}

	// The radio voice bus is shared. Avoid packet-order volume flutter on overlap.
	protected void UpdateRadio(float now)
	{
		SetCleanRadio(GRAY_SpectatorVoice.Active(m_Listener) && (now < m_SpectatorUntil || now >= m_OrdinaryUntil));
		int level = 10;
		GRAY_EarRouting ear = RadioEar(m_LastFrequency);
		bool haveActive;
		for (int i = m_Receiving.Count() - 1; i >= 0; --i)
		{
			int freq = m_Receiving.GetKey(i);
			if (now >= m_Receiving.Get(freq))
				m_Receiving.Remove(freq);
			else
			{
				level = Math.Min(level, RadioLevel(freq));
				// A single shared voice bus cannot pan two simultaneous streams
				// independently. Keep a stable centre until the overlap ends.
				if (!haveActive)
					ear = RadioEar(freq);
				else if (ear != RadioEar(freq))
					ear = GRAY_EarRouting.CENTER;
				haveActive = true;
			}
		}
		if (m_Receiving.IsEmpty())
			level = RadioLevel(m_LastFrequency);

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
			m_DirectMaster = direct;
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
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp"))
				return;
			if (!AudioSystem.SetVariableByName("GRAY_RadioLeft", left, VARIABLES))
				return;
		}
		if (!AudioSystem.SetVariableByName("GRAY_RadioRight", right, VARIABLES))
			return;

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
		m_Receiving.Clear();
		m_RemoteUntil.Clear();
		if (m_DirectMaster >= 0 && m_DirectMaster != 100)
			AudioSystem.SetVariableByName("GRAY_DirectMaster", 1, VARIABLES);
		m_DirectMaster = -1;
		m_LastFrequency = 0;
		m_HudFrequency = 0;
		m_AdjustedRadio = null;
		ApplyRadio(10, GRAY_EarRouting.CENTER);
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(UpdateSlider);
		ReleaseMix();
		super.OnDelete(owner);
	}
}

// The native receive event precedes listener mixing. Filter only the HUD so
// reception, radio arbitration and the local transmit indicator keep working.
modded class Gray_VoiceSlider
{
	protected float m_GRAYNextAudioCheck;
	protected bool m_GRAYVoiceMuted;

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_MutedInAudioSettings(float now)
	{
		if (now < m_GRAYNextAudioCheck)
			return m_GRAYVoiceMuted;

		m_GRAYNextAudioCheck = now + 75;
		m_GRAYVoiceMuted = false;
		UserSettings settings = GetGame().GetEngineUserSettings();
		if (settings)
		{
			BaseContainer audio = settings.GetModule("AudioSettings");
			float level;
			if (audio)
				m_GRAYVoiceMuted = (audio.Get("Volume", level) && level <= 0) || (audio.Get("VolumeVoiceChat", level) && level <= 0);
		}
		return m_GRAYVoiceMuted;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CanHear(int id, BaseTransceiver receiver, int frequency)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (!pc || pc != GetGame().GetPlayerController() || id <= 0 || id == pc.GetPlayerId())
			return true;

		IEntity listener = pc.GetControlledEntity();
		if (!listener)
			return false;
		float now = GetGame().GetWorld().GetWorldTime();
		if (GRAY_MutedInAudioSettings(now) || PlayerPercent(id) <= 0 || pc.GRAY_IsVoiceBlocked(id))
			return false;

		IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(id);
		if (!GRAY_AudibleRoute(id, listener, body, receiver, frequency, now))
			return false;
		return GRAY_Passes(id, receiver, frequency, now) || pc.GRAY_PlayingRelay(id, receiver, frequency);
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_AudibleRoute(int id, notnull IEntity listener, IEntity body, BaseTransceiver receiver, int frequency, float now)
	{
		SCR_VoNComponent speaker;
		if (body)
			speaker = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));

		GRAY_ListenerSettings mix = GRAY_ListenerSettings.Get();
		if (!receiver)
		{
			// A vanished radio must not turn its existing row into direct speech.
			if (frequency > 0 || !speaker || mix.DirectPercent() <= 0)
				return false;
			if (!GRAY_Features.Enabled(GRAY_Features.DIRECT_VOICE_ACOUSTICS))
				return GRAY_SpeakerGain.Audible(speaker.GRAY_Gain(listener.GetOrigin(), body.GetOrigin()));
			if (listener != m_Listener || !m_Speakers)
				return false;

			GRAY_SpeakerGain nearby = m_Speakers.Get(id);
			return nearby && nearby.Body == body && nearby.Speaker == speaker
				&& GRAY_SpeakerGain.Audible(nearby.Gain);
		}

		BaseRadioComponent radio = receiver.GetRadio();
		if (GRAY_DialInhibited(receiver) || !radio || !radio.IsPowered() || receiver.IsMuted() || receiver.GetFrequency() != frequency)
			return false;

		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(receiver);
		if (terminal && !GRAY_ListeningLevel(receiver))
			return false;

		// The crew can see their own audible rack. A bystander beside a
		// public speaker still gets no information about the caller.
		GRAY_SpeakerReceiver auxiliary = GRAY_SpeakerReceiver.From(receiver);
		if (auxiliary)
		{
			GRAY_MonitorReceiver watch = GRAY_MonitorReceiver.Cast(auxiliary);
			if (watch)
			{
				if (!watch.Watching() || !watch.Authorized(listener, false))
					return false;
			}
			else if (!auxiliary.CabinReceive(listener, receiver))
				return false;
		}

		// The receiving key still identifies the channel outside body replication.
		if (radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
		{
			if (!GRAY_SpectatorVoice.Active(listener) || mix.SpectatorPercent() <= 0)
				return false;
		}
		else if ((speaker && speaker.GRAY_IsSpectator()) || mix.RadioPercent() <= 0)
			return false;

		if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
			return true;

		// Marked headset calls bypass the shared return. A muted headset
		// must neither hide a different caller nor silence clean chat.
		GRAY_SpeakerGain source = m_Speakers.Get(id);
		bool privateRoute = source && source.HasMarker() && !source.Spectator && radio.GetEncryptionKey() != GRAY_SpectatorVoice.KEY;
		foreach (GRAY_TransceiverMix dial : m_Dials)
		{
			if (dial.ListeningLevel(true) > 0)
				continue;
			if (dial.Dial == receiver)
				return false;
			if (!privateRoute && !dial.HeadsetOnly && !dial.External && dial.Active(now) && !GRAY_DialInhibited(dial.Dial))
				return false;
		}
		return true;
	}

}

// Native display stores its formatted frequency as a float, which rounds
// the upper spectator channels. Keep exact kHz for eligibility checks.
modded class TransmissionData
{
	int m_GRAYReceiveFrequency;
}

modded class SCR_VonDisplay
{
	protected Gray_VoiceSlider m_GRAYListenerMix;
	protected float m_GRAYNextRowCheck;
	protected string m_GRAYTransmitName;

	// A rename or preset change can leave both the transmitter and kHz unchanged.
	override void OnCapture(BaseTransceiver transmitter)
	{
		string presetName;
		GRAY_PresetRadioComponent presets = GRAY_PresetRadioComponent.Cast(GRAY_HandheldRadioComponent.FromDial(transmitter));
		if (presets)
		{
			int memory = presets.LiveChannel(transmitter.GetFrequency());
			if (memory >= 0)
				presetName = presets.ChannelName(memory);
		}
		GRAY_ChannelRadioComponent channels = GRAY_ChannelRadioComponent.Cast(GRAY_HandheldRadioComponent.FromDial(transmitter));
		if (channels)
			presetName = channels.NetLabel();
		if (presetName != m_GRAYTransmitName)
		{
			m_GRAYTransmitName = presetName;
			if (m_OutTransmission)
				m_OutTransmission.m_bForceUpdate = true;
		}
		super.OnCapture(transmitter);
	}

	//------------------------------------------------------------------------------------------------
	// Check before allocation. Otherwise even a hidden talker occupies a slot
	// and can increment the native additional-speaker counter.
	override void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
	{
		if (!isSenderEditor && m_PlayerController)
		{
			// Stock overflow promotion passes its rounded float back to OnReceive.
			if (receiver && !m_aAdditionalSpeakers.IsEmpty())
			{
				TransmissionData first = m_aAdditionalSpeakers[0];
				if (first.m_iPlayerID == playerId && first.m_RadioTransceiver == receiver && !first.m_bIsActive && first.m_fFrequency == frequency)
					frequency = first.m_GRAYReceiveFrequency;
			}
			if (!m_GRAYListenerMix)
				m_GRAYListenerMix = Gray_VoiceSlider.Cast(m_PlayerController.FindComponent(Gray_VoiceSlider));
			// Native VoN can deliver a mouth packet and vehicle receiver packet
			// for the same talker. Keep their one display row on the live line.
			// The direct callback still reaches the mixer and ordinary listeners.
			if (!receiver && m_GRAYListenerMix)
			{
				TransmissionData live = m_aTransmissionMap.Get(playerId);
				if (live && live.m_bIsActive && !live.m_bIsSenderEditor && live.m_fActiveTimeout < 0.075
					&& live.m_RadioTransceiver
					&& m_GRAYListenerMix.GRAY_CanHear(playerId, live.m_RadioTransceiver, live.m_GRAYReceiveFrequency))
					return;
			}
			if (m_GRAYListenerMix && !m_GRAYListenerMix.GRAY_CanHear(playerId, receiver, frequency))
				return;
		}

		super.OnReceive(playerId, isSenderEditor, receiver, frequency, quality);
	}

	//------------------------------------------------------------------------------------------------
	// Native rows linger after callbacks stop. Recheck only current talkers,
	// including overflow, and let the stock display remove and promote rows.
	override void DisplayUpdate(IEntity owner, float timeSlice)
	{
		// Capture callbacks can pause during silence. Only the controller's
		// accepted native transmitter can start or sustain the outgoing row.
		if (m_VONController && m_OutTransmission && m_wRoot)
		{
			BaseTransceiver keyed = m_VONController.GRAY_KeyedSet();
			if (keyed && (!m_OutTransmission.m_bIsActive || m_OutTransmission.m_RadioTransceiver != keyed
				|| m_OutTransmission.m_fFrequency != keyed.GetFrequency() || m_OutTransmission.m_fActiveTimeout >= 0.5))
				OnCapture(keyed);
		}
		if (m_GRAYListenerMix && !m_aTransmissions.IsEmpty())
		{
			m_GRAYNextRowCheck -= timeSlice;
			if (m_GRAYNextRowCheck <= 0)
			{
				m_GRAYNextRowCheck = 0.075;
				foreach (TransmissionData row : m_aTransmissions)
				{
					if (row.m_bIsSenderEditor || (!row.m_bIsActive && !row.m_bVisible))
						continue;
					if (m_GRAYListenerMix.GRAY_CanHear(row.m_iPlayerID, row.m_RadioTransceiver, row.m_GRAYReceiveFrequency))
						continue;

					if (!row.m_bIsAdditional)
						row.HideTransmission();
					else
					{
						// The count widget belongs to every overflow speaker.
						row.m_bIsActive = false;
						row.m_bIsAnimating = false;
						row.m_bVisible = false;
					}
				}
			}
		}
		super.DisplayUpdate(owner, timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool UpdateTransmission(TransmissionData data, BaseTransceiver radioTransceiver, int frequency, bool IsReceiving)
	{
		// Stock rounds to 10 kHz and warns on every refresh below half
		// a step. These positive sub-step IDs are logical channels.
		const int DISPLAY_STEP_KHZ = 10;
		bool channel = radioTransceiver && frequency > 0 && frequency < DISPLAY_STEP_KHZ / 2;
		int display = frequency;
		if (channel)
			display = DISPLAY_STEP_KHZ;
		bool shown = super.UpdateTransmission(data, radioTransceiver, display, IsReceiving);
		if (shown && channel)
			data.m_fFrequency = frequency;
		// Native overflow rows return before storing the channel. Keep it for
		// the eligibility check and promotion back into a full row.
		if (shown && IsReceiving)
		{
			data.m_GRAYReceiveFrequency = frequency;
			if (data.m_bIsAdditional)
				data.m_fFrequency = frequency;
		}
		if (!shown || data.m_bIsAdditional || !data.m_Widgets)
			return shown;
		if (!IsReceiving && data == m_OutTransmission && !m_GRAYTransmitName.IsEmpty() && data.m_Widgets.m_wFrequency)
		{
			data.m_Widgets.m_wFrequency.SetText(m_GRAYTransmitName);
			return shown;
		}
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(radioTransceiver);
		if (radioTransceiver && data.m_Widgets.m_wFrequency && frequency >= 30000 && frequency <= 87975 && (!endpoint || endpoint.m_bRack))
			data.m_Widgets.m_wFrequency.SetText(GRAY_FrequencyEntry.TunedMHz(frequency, true) + " " + LABEL_FREQUENCY_UNITS);
		else if (endpoint && !endpoint.m_bRack && data.m_Widgets.m_wFrequency)
			data.m_Widgets.m_wFrequency.SetText(GRAY_VehicleEndpoint.ChannelName(frequency));
		else if (channel && data.m_Widgets.m_wFrequency)
			data.m_Widgets.m_wFrequency.SetText("CH " + frequency.ToString());
		return shown;
	}
}

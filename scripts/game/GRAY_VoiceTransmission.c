modded class SCR_VONController
{
	protected bool m_GRAYDirectHeld;
	protected bool m_GRAYRadioHeld;
	protected SCR_VONEntryRadio m_GRAYShortcut;

	// Stock health settings may allow DIRECT while incapacitated, including
	// radio fallback. Also cover the interval before the get-up animation ends.
	// A split-frequency key-down can outlive one server round trip.
	// The ordinary hold action and its key-up still own the request.
	protected SCR_VONEntryRadio m_GRAYPendingNet;
	protected EVONTransmitType m_eGRAYPendingType;
	protected int m_iGRAYPendingKHz;
	protected float m_fGRAYNetExpiry;

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CancelNet()
	{
		if (!m_iGRAYPendingKHz)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (pc && pc == GetGame().GetPlayerController())
			pc.GRAY_ReportRelease();
		if (m_GRAYPendingNet == m_GRAYShortcut)
			m_GRAYShortcut = null;
		m_GRAYPendingNet = null;
		m_iGRAYPendingKHz = 0;
		m_GRAYRadioHeld = false;
		m_sActiveHoldAction = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_FinishNet()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		SCR_VONEntryRadio entry = m_GRAYPendingNet;
		if (!pc || !entry || !m_VONComp || pc != GetGame().GetPlayerController() || m_bIsActive || m_bIsDisabled || m_bIsPauseDisabled
			|| GRAY_SpeechBlocked() || m_VONComp.GRAY_IsSpectator() || !entry.IsUsable() || !GRAY_AllowedEntry(entry)
			|| (!m_sActiveHoldAction.IsEmpty() && (!m_InputManager || !m_InputManager.GetActionTriggered(m_sActiveHoldAction)))
			|| !pc.GRAY_CanTune(entry.GetTransceiver()) || GRAY_ASIPMachine.Now() >= m_fGRAYNetExpiry
			|| (entry != m_GRAYShortcut && entry != GetEntryByTransmitType(m_eGRAYPendingType)))
		{
			GRAY_CancelNet();
			return;
		}
		GRAY_ASIPConsole panel = GRAY_ASIPConsole.From(entry.GetTransceiver());
		if (!pc.GRAY_NetReady(panel, m_iGRAYPendingKHz))
			return;
		if (!super.ActivateVON(entry, m_eGRAYPendingType))
		{
			GRAY_CancelNet();
			return;
		}
		m_GRAYPendingNet = null;
		m_iGRAYPendingKHz = 0;
		SyncRelayPress();
		if (!m_GRAYToneDial)
			GRAY_StartRadioTone(entry);
	}

	protected bool GRAY_SpeechBlocked()
	{
		if (m_bIsUnconscious || m_eLifeState == ECharacterLifeState.INCAPACITATED)
			return true;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (!pc)
			return false;
		ChimeraCharacter speaker = ChimeraCharacter.Cast(pc.GetControlledEntity());
		if (!speaker)
			return false;
		CharacterControllerComponent cc = speaker.GetCharacterController();
		return cc && (cc.IsUnconscious() || cc.GetLifeState() != ECharacterLifeState.ALIVE);
	}

	protected void GRAY_ReleaseSpeech()
	{
		m_GRAYRadioHeld = false;
		m_GRAYDirectHeld = false;
		m_fToggleOffDelay = 0;
		// The stock toggle setter can reject even a release on an unusable
		// entry. Clear the latch first so DeactivateVON cannot reopen capture.
		if (m_bIsToggledDirect)
		{
			m_bIsToggledDirect = false;
			m_OnVONActiveToggled.Invoke(false, false);
		}
		if (m_bIsActive || m_GRAYShortcut || m_eVONType != EVONTransmitType.NONE || !m_sActiveHoldAction.IsEmpty())
			DeactivateVON();
	}

	override protected void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState)
	{
		super.OnLifeStateChanged(previousLifeState, newLifeState);
		if (newLifeState != ECharacterLifeState.ALIVE)
			GRAY_ReleaseSpeech();
	}

	// Native double-tap only searches the active radio's dials, then calls
	// ActivateVON even for a one-dial set. Select the next usable menu radio
	// without opening capture. The next ordinary PTT uses the new selection.
	override protected void TransceiverCycle()
	{
		if (m_GRAYShortcut)
			return;
		if (!m_VONComp || m_VONComp.GRAY_IsSpectator() || m_bIsDisabled || m_bIsPauseDisabled || m_bIsUnconscious)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (!pc || pc != GetGame().GetPlayerController() || m_eLifeState != ECharacterLifeState.ALIVE)
			return;

		// Mirror native ActivateVON eligibility before offering a switch.
		bool localKeyOnly = !GetGame().GetVONCanTransmitCrossFaction() && !SCR_Global.IsAdmin();
		if (localKeyOnly)
			InitEncryptionKey();
		int count = m_aEntries.Count();
		int start = m_aEntries.Find(m_ActiveEntry);
		SCR_VONEntryRadio current = SCR_VONEntryRadio.Cast(m_ActiveEntry);
		for (int offset = 1; offset <= count; offset++)
		{
			SCR_VONEntryRadio next = SCR_VONEntryRadio.Cast(m_aEntries[(start + offset) % count]);
			if (!next || next == current)
				continue;
			BaseTransceiver dial = next.GetTransceiver();
			if (!pc.GRAY_CanTune(dial) || next.GetIsMuted() || dial.GetFrequency() <= 0)
				continue;
			if (current && current.GetTransceiver() == dial)
				continue;
			if (localKeyOnly && !m_sLocalEncryptionKey.IsEmpty() && dial.GetRadio().GetEncryptionKey() != m_sLocalEncryptionKey)
				continue;
			if (!GRAY_AllowedEntry(next))
				continue;
			GRAY_VehicleChannel rack = GRAY_VehicleChannel.Cast(next);
			if (rack)
				rack.RefreshControls(false);
			if (!next.IsUsable())
				continue;

			if (m_bIsActive && m_eVONType != EVONTransmitType.DIRECT)
				ActionVONBroadcast(0, EActionTrigger.UP);
			m_SavedEntry = null;
			SetEntryActive(next, true);
			Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(GetOwner().FindComponent(Gray_VoiceSlider));
			if (slider && GetActiveEntry() == next)
				slider.GRAY_ConfirmSelection(dial);
			return;
		}
	}

	// Keep the native DIRECT press/release lifecycle and the selected external
	// radio. Only the physical transmitter for this press changes.
	bool GRAY_KeyingIntercom()
	{
		if (!m_bIsActive || !m_VONComp || m_VONComp.GetCommMethod() != ECommMethod.SQUAD_RADIO)
			return false;
		BaseTransceiver tx = m_VONComp.GetTransmitRadio();
		return tx && GRAY_VehicleEndpoint.IsChannel(tx.GetFrequency());
	}

	//------------------------------------------------------------------------------------------------
	protected BaseTransceiver GRAY_IntercomTx()
	{
		if (!m_VONComp || !m_VONComp.GRAY_OnIntercom() || m_VONComp.GRAY_IsSpectator() || m_eLifeState != ECharacterLifeState.ALIVE)
			return null;
		foreach (SCR_VONEntry entry : m_aEntries)
		{
			SCR_VONEntryRadio candidate = SCR_VONEntryRadio.Cast(entry);
			if (!candidate)
				continue;
			BaseTransceiver tx = candidate.GetTransceiver();
			GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(tx);
			if (endpoint && !endpoint.m_bRack && endpoint.Routes(tx, true) && !m_VONComp.GRAY_ButtonMissing(tx) && endpoint.Allowed(GetGame().GetPlayerController().GetControlledEntity()))
				return tx;
		}
		return null;
	}

	// A borrowed phone and single-switch boxes use momentary speech.
	// LIVE allows the player's explicit native double tap. A selector never
	// starts capture, including when a new occupant inherits a box set to LIVE.
	protected int GRAY_TalkMode()
	{
		if (m_VONComp && m_VONComp.GRAY_OnIntercom())
		{
			IEntity body = GetGame().GetPlayerController().GetControlledEntity();
			GRAY_VehicleEndpoint panel = GRAY_CrewBox.Panel(body);
			if (panel)
			{
				int mode = GRAY_CrewBox.Value(panel.CrewSettings(), GRAY_ECrewControl.MODE);
				// A handset can never latch LIVE. PTT still routes only the WORK key.
				if (mode != GRAY_EIntercomMode.LIVE || panel.Handset() != GRAY_EHandsetPose.HELD)
					return mode;
			}
		}
		return GRAY_EIntercomMode.VOX;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_StationChanged(GRAY_VehicleEndpoint panel)
	{
		if (!panel || !m_VONComp || (!m_bIsActive && !m_bIsToggledDirect))
			return;
		BaseTransceiver tx = m_VONComp.GetTransmitRadio();
		bool ownKey = tx && GRAY_VehicleEndpoint.From(tx) == panel && m_VONComp.GetCommMethod() == ECommMethod.SQUAD_RADIO;
		bool canHold = panel.Connected(0, true) && GRAY_TalkMode() == GRAY_EIntercomMode.LIVE;
		if (!panel.m_bRack && m_bIsToggledDirect && m_VONComp.GRAY_OnIntercom() && !canHold)
		{
			m_bIsToggledDirect = false;
			m_fToggleOffDelay = 0;
			m_OnVONActiveToggled.Invoke(false, false);
			if (m_eVONType == EVONTransmitType.DIRECT)
			{
				GRAY_ReleaseSpeech();
				return;
			}
		}
		if (!ownKey)
			return;
		if (panel.Routes(tx, true) && (panel.m_bRack || m_eVONType != EVONTransmitType.DIRECT || GRAY_TalkMode() != GRAY_EIntercomMode.PTT))
			return;
		if (panel.m_bRack)
			GRAY_RackTaken(tx.GetRadio(), null);
		else if (!GRAY_KeepProximity(m_VONComp))
			GRAY_ReleaseSpeech();
	}

	//------------------------------------------------------------------------------------------------
	override protected void ActionVONProximityToggle(float value, EActionTrigger reason = EActionTrigger.UP)
	{
		if (m_GRAYShortcut || GRAY_SpeechBlocked())
			return;
		if (!m_VONComp || !m_VONComp.GRAY_OnIntercom() || (!m_GRAYRadioHeld && GRAY_TalkMode() == GRAY_EIntercomMode.LIVE && GRAY_IntercomTx()))
			super.ActionVONProximityToggle(value, reason);
	}

	override protected void ActionVONProximity(float value, EActionTrigger reason = EActionTrigger.UP)
	{
		if (m_GRAYShortcut || (reason != EActionTrigger.UP && GRAY_SpeechBlocked()))
			return;
		if (m_VONComp && m_VONComp.GRAY_OnIntercom())
		{
			m_GRAYDirectHeld = reason != EActionTrigger.UP;
			if (m_GRAYRadioHeld)
				return;
			if (!m_GRAYDirectHeld)
			{
				if (m_eVONType == EVONTransmitType.DIRECT && !m_bIsToggledDirect)
					DeactivateVON();
				return;
			}
		}
		super.ActionVONProximity(value, reason);
	}

	// An uninterrupted physical T press already owns capture. If its wire
	// drops, shed that transmitter without stopping the person's mouth.
	// Never start a mic, promote proximity onto a new lead or keep a latch.
	bool GRAY_KeepProximity(SCR_VoNComponent mic)
	{
		if (!mic || mic != m_VONComp || !m_bIsActive || m_eVONType != EVONTransmitType.DIRECT
			|| m_bIsToggledDirect || m_GRAYRadioHeld || m_GRAYShortcut || m_sActiveHoldAction != ACTION_DIRECT
			|| m_bIsDisabled || m_bIsPauseDisabled || mic.GRAY_IsSpectator() || GRAY_SpeechBlocked() || !GRAY_DirectPressed())
			return false;
		if (mic.GetCommMethod() == ECommMethod.SQUAD_RADIO)
		{
			GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(mic.GetTransmitRadio());
			if (!terminal || terminal.m_bRack || !m_DirectSpeechEntry)
				return false;
			super.SetActiveTransmit(m_DirectSpeechEntry);
		}
		if (mic.GetCommMethod() != ECommMethod.DIRECT || mic.GetTransmitRadio())
			return false;
		m_GRAYDirectHeld = mic.GRAY_OnIntercom();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_DirectPressed()
	{
		// IsActionActive only tells us whether the input context can receive T.
		return m_InputManager && m_InputManager.GetActionTriggered(ACTION_DIRECT);
	}

	override protected void ActionVONBroadcast(float value, EActionTrigger reason = EActionTrigger.UP)
	{
		if (m_GRAYShortcut || (reason != EActionTrigger.UP && GRAY_SpeechBlocked()))
			return;
		if (!m_VONComp || !m_VONComp.GRAY_OnIntercom())
		{
			super.ActionVONBroadcast(value, reason);
			return;
		}
		if (reason != EActionTrigger.UP)
		{
			// A disabled channel normally falls back to proximity. Do not
			// start an untracked intercom press on a failed radio request.
			if (m_eLifeState != ECharacterLifeState.ALIVE || (m_ActiveEntry && !m_ActiveEntry.IsUsable()))
				return;
			super.ActionVONBroadcast(value, reason);
			m_GRAYRadioHeld = m_iGRAYPendingKHz || (m_bIsActive && m_eVONType != EVONTransmitType.DIRECT);
			if (!m_GRAYRadioHeld && !m_GRAYDirectHeld && m_bIsActive)
				DeactivateVON();
			if (!m_GRAYRadioHeld && m_GRAYDirectHeld)
				m_sActiveHoldAction = ACTION_DIRECT;
			return;
		}
		if (!m_GRAYRadioHeld)
			return;
		m_GRAYRadioHeld = false;
		DeactivateVON();
		if (m_GRAYDirectHeld && GRAY_DirectPressed() && !m_bIsToggledDirect
			&& !m_bIsDisabled && !m_bIsPauseDisabled)
			super.ActionVONProximity(1, EActionTrigger.DOWN);
	}

	override void Update(float timeSlice)
	{
		if ((m_bIsActive || m_bIsToggledDirect) && GRAY_SpeechBlocked())
			GRAY_ReleaseSpeech();
		super.Update(timeSlice);
		if (m_iGRAYPendingKHz)
		{
			GRAY_FinishNet();
			if (m_iGRAYPendingKHz)
				return;
		}
		if (!m_GRAYRadioHeld && !m_GRAYDirectHeld)
			return;
		if (!m_bIsActive || !m_VONComp || !m_VONComp.GRAY_OnIntercom() || m_bIsDisabled || m_bIsPauseDisabled || m_bIsUnconscious)
		{
			GRAY_StopForRouteChange();
			return;
		}
		if (m_GRAYRadioHeld && m_GRAYDirectHeld && !GRAY_DirectPressed())
			m_GRAYDirectHeld = false;
	}

	void GRAY_StopForRouteChange()
	{
		GRAY_CancelNet();
		m_GRAYRadioHeld = false;
		m_GRAYDirectHeld = false;
		if (m_bIsActive || m_bIsToggledDirect || m_bIsLongRangeToggled)
			ResetVON();
	}

	// Both ordinary PTT and long-range switching can change the transmitter.
	// Another operator's key can win on the server while this terminal is
	// starting a press. Release only the losing rack, never another set or wire.
	void GRAY_RackTaken(BaseRadioComponent primary, BaseRadioComponent secondary)
	{
		BaseTransceiver active = GRAY_KeyedSet();
		if (!active || (active.GetRadio() != primary && active.GetRadio() != secondary))
			return;
		if (m_GRAYRadioHeld && m_VONComp && m_VONComp.GRAY_OnIntercom())
			ActionVONBroadcast(0, EActionTrigger.UP);
		else
			DeactivateVON();
	}

	// Phone channels are assigned by the exchange. They must not become a player's default radio.
	override void AddEntry(SCR_VONEntry entry)
	{
		SCR_VONEntryRadio radio = SCR_VONEntryRadio.Cast(entry);
		if (radio && GRAY_V60Component.IsPhone(radio.GetTransceiver()))
			return;
		super.AddEntry(entry);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_EndPhoneSpeech()
	{
		if (m_VONComp && m_bIsActive && m_eVONType == EVONTransmitType.DIRECT && GRAY_V60Component.IsPhone(m_VONComp.GetTransmitRadio()))
			GRAY_ReleaseSpeech();
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_AllowedEntry(SCR_VONEntry entry)
	{
		SCR_VONEntryRadio candidate = SCR_VONEntryRadio.Cast(entry);
		BaseTransceiver tx;
		if (candidate)
			tx = candidate.GetTransceiver();
		if (GRAY_V60Component.IsPhone(tx) || GRAY_SpeakerReceiver.From(tx))
			return false;
		if (m_VONComp && m_VONComp.GRAY_ButtonMissing(tx))
			return false;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(tx);
		if (endpoint)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (!pc || !endpoint.Routes(tx, true) || !endpoint.Allowed(pc.GetControlledEntity()))
				return false;
			return !endpoint.m_bRack || pc.GRAY_KeyedRack(endpoint.Slot()) != tx.GetRadio();
		}
		if (!m_VONComp || !m_VONComp.GRAY_IsSpectator())
			return !tx || !tx.GetRadio() || tx.GetRadio().GetEncryptionKey() != GRAY_SpectatorVoice.KEY;
		return candidate && candidate.GetVONMethod() == ECommMethod.SQUAD_RADIO && tx && tx.GetRadio() && tx.GetRadio().IsPowered() && tx.GetRadio() == m_VONComp.GRAY_SpectatorRadio();
	}

	override protected void SetVONProximityToggle(bool activate)
	{
		if (activate && (GRAY_SpeechBlocked() || (m_VONComp && m_VONComp.GRAY_IsSpectator())))
			return;
		super.SetVONProximityToggle(activate);
	}

	// A server-issued spectator radio belongs to its own voice group. Stock
	// ActivateVON otherwise falls back to proximity on faction-locked servers.
	override protected void InitEncryptionKey()
	{
		if (m_GRAYIntercomKey != string.Empty)
			m_sLocalEncryptionKey = m_GRAYIntercomKey;
		else if (m_VONComp && m_VONComp.GRAY_SpectatorRadio())
			m_sLocalEncryptionKey = GRAY_SpectatorVoice.KEY;
		else
			super.InitEncryptionKey();
	}

	protected string m_GRAYIntercomKey;

	protected BaseTransceiver m_GRAYToneDial;

	protected BaseTransceiver m_GRAYTimedDial;
	protected int m_iGRAYTimedSeconds;
	protected int m_iGRAYTimedPress;

	protected void GRAY_CancelTxTimeout()
	{
		if (m_iGRAYTimedSeconds && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(GRAY_ExpireTx);
		m_GRAYTimedDial = null;
		m_iGRAYTimedSeconds = 0;
	}

	override protected void Cleanup()
	{
		GRAY_CancelNet();
		super.Cleanup();
		GRAY_CancelTxTimeout();
	}

	// A duplicate activation or another key's release must not extend a live press.
	protected void GRAY_SyncTxTimeout(BaseTransceiver tx)
	{
		if (tx && tx == m_GRAYTimedDial)
			return;
		GRAY_CancelTxTimeout();
		GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.FromDial(tx);
		if (!radio)
			return;
		// Sample the setting once per press, including an unlimited press.
		m_GRAYTimedDial = tx;
		int seconds = radio.TransmitTimeout();
		if (seconds <= 0)
			return;

		m_iGRAYTimedSeconds = seconds;
		m_iGRAYTimedPress++;
		GetGame().GetCallqueue().CallLater(GRAY_ExpireTx, seconds * 1000, false, m_iGRAYTimedPress);
	}

	protected void GRAY_ExpireTx(int press)
	{
		if (press != m_iGRAYTimedPress || m_iGRAYTimedSeconds <= 0)
			return;
		BaseTransceiver tx = m_GRAYTimedDial;
		m_iGRAYTimedSeconds = 0;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (!tx || !pc || !GetGame() || pc != GetGame().GetPlayerController() || pc.FindComponent(SCR_VONController) != this)
			return;
		if (GRAY_KeyedSet() != tx || !pc.GRAY_CanTune(tx))
			return;
		GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.FromDial(tx);
		if (!radio)
			return;

		DeactivateVON();
		if (radio)
			radio.TellTimeout();
	}

	// Follow active radio PTT independently of microphone activity.
	protected void SyncRelayPress()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (!pc || pc != GetGame().GetPlayerController())
		{
			GRAY_CancelTxTimeout();
			return;
		}
		BaseTransceiver tx = GRAY_KeyedSet();
		GRAY_SyncTxTimeout(tx);
		Gray_VoiceSlider mix = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (mix)
			mix.GRAY_KeyChanged(this, tx);
		// A silent but keyed transmitter still occupies the channel.
		if (m_VONComp)
		{
			m_VONComp.GRAY_ControllerKey(this, tx);
			m_VONComp.GRAY_KeyButton(m_bIsActive);
		}
		pc.RelayCapture(tx);
	}

	// Only the actual broadcast input owns the pair. Channel selection,
	// direct speech and scripted spectator activations bypass this handler.
	override protected void SetVONBroadcast(bool activate, EVONTransmitType transmitType = EVONTransmitType.CHANNEL)
	{
		super.SetVONBroadcast(activate, transmitType);
		if (!activate || !m_bIsActive || m_GRAYToneDial || !m_VONComp || m_VONComp.GRAY_IsSpectator())
			return;
		if (m_eVONType != EVONTransmitType.CHANNEL && m_eVONType != EVONTransmitType.LONG_RANGE)
			return;

		SCR_VONEntryRadio accepted = SCR_VONEntryRadio.Cast(GetEntryByTransmitType(m_eVONType));
		GRAY_StartRadioTone(accepted);
	}

	protected void GRAY_StartRadioTone(SCR_VONEntryRadio accepted)
	{
		if (!accepted || m_iGRAYPendingKHz)
			return;
		BaseTransceiver dial = accepted.GetTransceiver();
		if (!dial || !dial.GetRadio() || dial.GetRadio().GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return;
		// Wait for the server to decide the talk group before sounding
		// the local start tone. A denied press gets one error cue.
		if (GRAY_MeshReceiver.Device(dial))
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint && !endpoint.m_bRack)
			return;
		if (GRAY_RadioTonePlayer.Play(SCR_PlayerController.Cast(GetOwner()), dial, true))
			m_GRAYToneDial = dial;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_MeshFeedback(BaseTransceiver dial, bool open)
	{
		if (!dial || GRAY_KeyedSet() != dial || !GRAY_MeshReceiver.Device(dial))
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (open)
		{
			if (!m_GRAYToneDial && GRAY_RadioTonePlayer.Play(pc, dial, true))
				m_GRAYToneDial = dial;
			return;
		}
		if (m_GRAYToneDial == dial)
			m_GRAYToneDial = null;
		GRAY_RackTaken(dial.GetRadio(), null);
		if (!pc || pc != GetGame().GetPlayerController() || !GRAY_Features.Enabled(GRAY_Features.RADIO_CONFIRMATION_TONES))
			return;
		GRAY_ListenerSettings settings = GRAY_ListenerSettings.Get();
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (settings.RadioTones != GRAY_RadioToneMode.OFF && settings.RadioPercent() && slider && slider.GRAY_ListeningLevel(dial))
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_RADIO_CHANGEFREQUENCY_ERROR);
	}

	override protected void DeactivateVON(EVONTransmitType transmitType = EVONTransmitType.NONE)
	{
		if (m_iGRAYPendingKHz && (transmitType == EVONTransmitType.NONE || transmitType == m_eGRAYPendingType))
			GRAY_CancelNet();
		if (transmitType == EVONTransmitType.NONE || transmitType == m_eVONType)
			m_GRAYShortcut = null;
		super.DeactivateVON(transmitType);
		SyncRelayPress();
		// Native deactivation ignores releases for another key.
		if (m_GRAYToneDial && (!m_bIsActive || m_eVONType == EVONTransmitType.DIRECT))
		{
			GRAY_RadioTonePlayer.Play(SCR_PlayerController.Cast(GetOwner()), m_GRAYToneDial, false);
			m_GRAYToneDial = null;
		}
	}

	// The native transmit radio can survive release. Require the controller's
	// accepted channel and operating state, independently of mic silence.
	BaseTransceiver GRAY_KeyedSet()
	{
		if (!m_bIsActive || !m_VONComp)
			return null;
		BaseTransceiver tx = m_VONComp.GetTransmitRadio();
		if (!RelayRadioActive(tx) || !tx.GetRadio() || !tx.GetRadio().IsPowered())
			return null;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(tx);
		if (endpoint && !endpoint.m_bRack)
			return null;
		return tx;
	}

	bool RelayRadioActive(BaseTransceiver tx)
	{
		return tx && m_bIsActive && !m_bIsDisabled && !m_bIsPauseDisabled && !m_bIsUnconscious && (m_eVONType == EVONTransmitType.CHANNEL || m_eVONType == EVONTransmitType.LONG_RANGE)
			&& m_VONComp && !m_VONComp.GRAY_IsSpectator() && m_VONComp.GetCommMethod() == ECommMethod.SQUAD_RADIO && m_VONComp.GetTransmitRadio() == tx;
	}

	override protected bool ActivateVON(notnull SCR_VONEntry entry, EVONTransmitType transmitType = EVONTransmitType.NONE)
	{
		if (m_iGRAYPendingKHz)
		{
			if (entry == m_GRAYPendingNet)
				return true;
			GRAY_CancelNet();
		}
		if (GRAY_SpeechBlocked() || !GRAY_AllowedEntry(entry))
			return false;
		if (entry == m_DirectSpeechEntry)
		{
			GRAY_V60Component phone = GRAY_V60Component.Conversation();
			if (phone && (!phone.Voice() || !m_VONComp || m_VONComp.GRAY_IsSpectator()))
				return false;
		}
		SCR_PlayerController primed;
		SCR_VONEntryRadio radioEntry = SCR_VONEntryRadio.Cast(entry);
		if (radioEntry)
		{
			GRAY_ASIPConsole panel = GRAY_ASIPConsole.From(radioEntry.GetTransceiver());
			if (panel && !panel.CanTransmit())
				return false;
			GRAY_HandheldRadioComponent handheld = GRAY_HandheldRadioComponent.FromDial(radioEntry.GetTransceiver());
			if (handheld && !handheld.PrepareTransmit())
				return false;
			if (panel && panel.Changeover())
			{
				primed = SCR_PlayerController.Cast(GetOwner());
				if (!primed)
					return false;
				if (m_bIsActive)
				{
					if (GRAY_KeyedSet() == radioEntry.GetTransceiver())
						return true;
					bool toggle = m_bIsToggledDirect;
					m_bIsToggledDirect = false;
					DeactivateVON();
					m_bIsToggledDirect = toggle;
				}
				if (!primed.GRAY_PrimeNet(panel))
					return false;
				if (!Replication.IsServer())
				{
					m_GRAYPendingNet = radioEntry;
					m_iGRAYPendingKHz = panel.Changeover();
					m_eGRAYPendingType = transmitType;
					if (m_eGRAYPendingType == EVONTransmitType.NONE)
						m_eGRAYPendingType = EVONTransmitType.CHANNEL;
					m_fGRAYNetExpiry = GRAY_ASIPMachine.Now() + 1500;
					return true;
				}
			}
			GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(radioEntry.GetTransceiver());
			if (endpoint && !endpoint.m_bRack)
				m_GRAYIntercomKey = radioEntry.GetTransceiver().GetRadio().GetEncryptionKey();
		}
		if (m_GRAYIntercomKey.IsEmpty() && (!m_VONComp || !m_VONComp.GRAY_IsSpectator()))
		{
			bool started = super.ActivateVON(entry, transmitType);
			if (started)
				SyncRelayPress();
			else if (primed)
				primed.GRAY_ReportRelease();
			return started;
		}

		string savedKey = m_sLocalEncryptionKey;
		bool activated = super.ActivateVON(entry, transmitType);
		m_GRAYIntercomKey = string.Empty;
		m_sLocalEncryptionKey = savedKey;
		if (activated)
			SyncRelayPress();
		return activated;
	}

	override protected void SetActiveTransmit(notnull SCR_VONEntry entry)
	{
		if (!GRAY_AllowedEntry(entry))
			return;
		// A momentary PTT uses the native transmitter without selecting
		// a new default dial or changing the stock long-range toggle.
		if (m_GRAYShortcut && entry == m_GRAYShortcut && m_VONComp)
		{
			m_VONComp.SetCommMethod(ECommMethod.SQUAD_RADIO);
			m_VONComp.SetTransmitRadio(m_GRAYShortcut.GetTransceiver());
			return;
		}
		if (entry == m_DirectSpeechEntry && m_VONComp && !m_VONComp.GRAY_IsSpectator())
		{
			GRAY_V60Component phone = GRAY_V60Component.Conversation();
			if (phone && phone.Voice())
			{
				m_VONComp.SetCommMethod(ECommMethod.SQUAD_RADIO);
				m_VONComp.SetTransmitRadio(phone.Voice());
				return;
			}
		}
		if (entry == m_DirectSpeechEntry && m_VONComp && m_VONComp.GRAY_OnIntercom() && GRAY_TalkMode() != GRAY_EIntercomMode.PTT)
		{
			// Seat state and the usable headset can arrive on different frames.
			// Never swallow proximity PTT or select a null radio during that gap.
			BaseTransceiver line = GRAY_IntercomTx();
			if (line)
			{
				m_VONComp.SetCommMethod(ECommMethod.SQUAD_RADIO);
				m_VONComp.SetTransmitRadio(line);
				return;
			}
		}
		super.SetActiveTransmit(entry);
	}

	bool GRAY_BeginSpectatorTransmission(int channel)
	{
		if (!m_VONComp || m_bIsActive || m_bIsDisabled || m_bIsUnconscious || m_bIsPauseDisabled)
			return false;
		BaseRadioComponent radio = m_VONComp.GRAY_SpectatorRadio();
		if (!radio || channel < 0 || channel >= radio.TransceiversCount())
			return false;
		foreach (SCR_VONEntry entry : m_aEntries)
		{
			SCR_VONEntryRadio candidate = SCR_VONEntryRadio.Cast(entry);
			if (candidate && candidate.GetTransceiver() == radio.GetTransceiver(channel) && candidate.IsUsable())
				return ActivateVON(entry, EVONTransmitType.CHANNEL);
		}
		return false;
	}

	void GRAY_EndSpectatorTransmission()
	{
		if (m_VONComp && m_VONComp.GRAY_IsSpectator() && m_bIsActive)
			DeactivateVON();
	}
}

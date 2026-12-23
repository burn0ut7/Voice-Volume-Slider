modded class SCR_VONController
{
	// Keep the native DIRECT press/release lifecycle and the selected external
	// radio. Only the physical transmitter for this press changes.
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
			if (endpoint && !endpoint.m_bRack && endpoint.Allowed(GetGame().GetPlayerController().GetControlledEntity()))
				return tx;
		}
		return null;
	}

	// The engine accepts one active transmitter. Give the radio priority
	// while Caps Lock is held and restore a still-held direct press on release.
	override protected void ActionVONBroadcast(float value, EActionTrigger reason = EActionTrigger.UP)
	{
		bool resume = reason == EActionTrigger.UP && m_bIsActive && m_eVONType != EVONTransmitType.DIRECT
			&& m_VONComp && m_VONComp.GRAY_OnIntercom() && m_InputManager && m_InputManager.IsActionActive(ACTION_DIRECT);
		super.ActionVONBroadcast(value, reason);
		if (resume && !m_bIsActive && !m_bIsDisabled && !m_bIsPauseDisabled && GRAY_IntercomTx())
			super.ActionVONProximity(1, EActionTrigger.DOWN);
	}

	void GRAY_StopForRouteChange()
	{
		if (m_bIsActive || m_bIsToggledDirect || m_bIsLongRangeToggled)
			ResetVON();
	}

	// Both ordinary PTT and long-range switching can change the transmitter.
	protected bool GRAY_AllowedEntry(SCR_VONEntry entry)
	{
		SCR_VONEntryRadio candidate = SCR_VONEntryRadio.Cast(entry);
		BaseTransceiver tx;
		if (candidate)
			tx = candidate.GetTransceiver();
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(tx);
		if (endpoint)
			return endpoint.Allowed(GetGame().GetPlayerController().GetControlledEntity());
		if (m_VONComp && m_VONComp.GRAY_OnIntercom() && entry == m_DirectSpeechEntry)
			return GRAY_IntercomTx() != null;
		if (!m_VONComp || !m_VONComp.GRAY_IsSpectator())
			return !tx || !tx.GetRadio() || tx.GetRadio().GetEncryptionKey() != GRAY_SpectatorVoice.KEY;
		return candidate && candidate.GetVONMethod() == ECommMethod.SQUAD_RADIO && tx && tx.GetRadio() && tx.GetRadio().IsPowered() && tx.GetRadio() == m_VONComp.GRAY_SpectatorRadio();
	}

	override protected void SetVONProximityToggle(bool activate)
	{
		if (activate && m_VONComp && m_VONComp.GRAY_IsSpectator())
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

	override protected bool ActivateVON(notnull SCR_VONEntry entry, EVONTransmitType transmitType = EVONTransmitType.NONE)
	{
		if (!GRAY_AllowedEntry(entry))
			return false;
		SCR_VONEntryRadio radioEntry = SCR_VONEntryRadio.Cast(entry);
		if (radioEntry)
		{
			GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(radioEntry.GetTransceiver());
			if (endpoint && !endpoint.m_bRack)
				m_GRAYIntercomKey = radioEntry.GetTransceiver().GetRadio().GetEncryptionKey();
		}
		if (m_GRAYIntercomKey.IsEmpty() && (!m_VONComp || !m_VONComp.GRAY_IsSpectator()))
			return super.ActivateVON(entry, transmitType);

		string savedKey = m_sLocalEncryptionKey;
		bool activated = super.ActivateVON(entry, transmitType);
		m_GRAYIntercomKey = string.Empty;
		m_sLocalEncryptionKey = savedKey;
		return activated;
	}

	override protected void SetActiveTransmit(notnull SCR_VONEntry entry)
	{
		if (!GRAY_AllowedEntry(entry))
			return;
		if (entry == m_DirectSpeechEntry && m_VONComp && m_VONComp.GRAY_OnIntercom())
		{
			m_VONComp.SetCommMethod(ECommMethod.SQUAD_RADIO);
			m_VONComp.SetTransmitRadio(GRAY_IntercomTx());
			return;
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

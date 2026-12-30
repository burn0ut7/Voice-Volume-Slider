// Bindings belong to the player's controls. Assignments belong only to
// the current VON entries and never travel with a dropped radio.
modded class SCR_VONEntryRadio
{
	int GRAY_PTTSlot;

	protected int m_iGRAYPosition = -1;
	protected int m_iGRAYTuned;

	// The native menu repaints on input, before a carried selector RPC can
	// arrive. Also compare the detent since two memories may share one kHz.
	void GRAY_RefreshDial()
	{
		GRAY_WheelControls controls = GRAY_Controls();
		if (!controls || (!controls.Presets && !controls.Plan))
			return;
		if (m_iGRAYTuned != m_RadioTransceiver.GetFrequency() || (controls.Presets && controls.Presets.Selected() != m_iGRAYPosition))
			Update();
	}

	override void Update()
	{
		GRAY_WheelControls controls = GRAY_Controls();
		GRAY_PresetRadioComponent presets;
		GRAY_ChannelRadioComponent plan;
		if (controls)
		{
			presets = controls.Presets;
			plan = controls.Plan;
		}
		if (presets || plan)
		{
			m_iGRAYTuned = m_RadioTransceiver.GetFrequency();
			m_iFrequency = m_iGRAYTuned;
		}
		if (plan)
		{
			SetChannelText(plan.NetLabel());
			SetFrequencyTextOverwrite(plan.DialMHz(m_RadioTransceiver.GetFrequency()) + " " + LABEL_FREQUENCY_UNITS);
		}
		if (presets)
		{
			int khz = m_RadioTransceiver.GetFrequency();
			m_iGRAYPosition = presets.Selected();
			string label = presets.LiveLabel(khz);
			if (presets.LiveChannel(khz) < 0)
			{
				string known = SCR_VONMenu.GetKnownChannel(khz);
				if (!known.IsEmpty())
					label = known;
			}
			if (controls.Groups() && presets.LiveChannel(khz) >= 0)
			{
				SetFrequencyTextOverwrite(presets.WheelPosition());
				SetChannelText(label);
			}
			else
			{
				if (presets.LiveChannel(khz) >= 0)
					label = presets.WheelPosition() + " " + label;
				SetChannelText(label);
				SetFrequencyTextOverwrite(GRAY_FrequencyEntry.TunedMHz(khz, true) + " " + LABEL_FREQUENCY_UNITS);
			}
		}
		super.Update();
		GRAY_ShowShortcut();
	}

	void GRAY_ShowShortcut()
	{
		if (!GRAY_PTTSlot)
			return;
		SCR_VONEntryComponent row = SCR_VONEntryComponent.Cast(m_EntryComponent);
		if (row)
			row.SetTransceiverText("PTT " + GRAY_PTTSlot.ToString());
	}
}

modded class SCR_VONController
{
	protected static const ref array<string> GRAY_SHORTCUTS = {
		"GRAY_RadioPTT1", "GRAY_RadioPTT2", "GRAY_RadioPTT3", "GRAY_RadioPTT4", "GRAY_RadioPTT5"
	};
	protected bool m_GRAYShortcutBound;

	override protected void ActionVONLongRangeToggle(float value, EActionTrigger reason = EActionTrigger.UP)
	{
		if (!m_GRAYShortcut)
			super.ActionVONLongRangeToggle(value, reason);
	}

	override protected void Init(IEntity owner)
	{
		bool local = !s_bIsInit && !System.IsConsoleApp();
		super.Init(owner);
		if (!local || !m_InputManager || m_GRAYShortcutBound)
			return;
		foreach (string action : GRAY_SHORTCUTS)
		{
			m_InputManager.AddActionListener(action, EActionTrigger.DOWN, GRAY_ShortcutKey);
			m_InputManager.AddActionListener(action, EActionTrigger.UP, GRAY_ShortcutKey);
		}
		m_GRAYShortcutBound = true;
	}

	override protected void Cleanup()
	{
		if (m_GRAYShortcutBound && m_InputManager)
		{
			foreach (string action : GRAY_SHORTCUTS)
			{
				m_InputManager.RemoveActionListener(action, EActionTrigger.DOWN, GRAY_ShortcutKey);
				m_InputManager.RemoveActionListener(action, EActionTrigger.UP, GRAY_ShortcutKey);
			}
		}
		m_GRAYShortcutBound = false;
		if (m_GRAYShortcut)
			DeactivateVON();
		super.Cleanup();
	}

	// Allocate once on registration. Retuning, cycling and opening the menu
	// never reassign a key. The native controller still owns selection.
	override void AddEntry(SCR_VONEntry entry)
	{
		super.AddEntry(entry);
		SCR_VONEntryRadio candidate = SCR_VONEntryRadio.Cast(entry);
		if (!candidate || candidate.GRAY_PTTSlot || GetOwner() != GetGame().GetPlayerController())
			return;
		BaseTransceiver dial = candidate.GetTransceiver();
		if (!dial || !dial.GetRadio() || GRAY_SpeakerReceiver.From(dial))
			return;
		BaseRadioComponent radio = dial.GetRadio();
		if (radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY || (m_VONComp && m_VONComp.GRAY_IsSpectator()))
			return;
		// Wired crew already has its own talk key. Allow explicit assignment only.
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint && !endpoint.m_bRack)
			return;

		int available;
		for (int slot = 1; slot <= GRAY_SHORTCUTS.Count(); slot++)
		{
			if (GRAY_SlotEntry(slot))
				continue;
			if (!available)
				available = slot;
			if (slot <= radio.TransceiversCount() && radio.GetTransceiver(slot - 1) == dial)
			{
				available = slot;
				break;
			}
		}
		candidate.GRAY_PTTSlot = available;
		candidate.GRAY_ShowShortcut();
	}

	override void RemoveEntry(SCR_VONEntry entry)
	{
		if (m_GRAYShortcut && entry == m_GRAYShortcut)
			DeactivateVON();
		SCR_VONEntryRadio radio = SCR_VONEntryRadio.Cast(entry);
		if (radio)
			radio.GRAY_PTTSlot = 0;
		super.RemoveEntry(entry);
	}

	protected SCR_VONEntryRadio GRAY_SlotEntry(int slot)
	{
		foreach (SCR_VONEntry item : m_aEntries)
		{
			SCR_VONEntryRadio entry = SCR_VONEntryRadio.Cast(item);
			if (entry && entry.GRAY_PTTSlot == slot)
				return entry;
		}
		return null;
	}

	// Swap occupied slots so reversing CH1 and CH2 takes one gesture.
	void GRAY_AssignPTT(SCR_VONEntryRadio entry, int slot)
	{
		if (!entry || slot < 1 || slot > GRAY_SHORTCUTS.Count() || !m_aEntries.Contains(entry) || m_bIsActive)
			return;
		if (!m_VONComp || m_VONComp.GRAY_IsSpectator() || !entry.GetTransceiver() || !GRAY_AllowedEntry(entry))
			return;
		SCR_VONEntryRadio old = GRAY_SlotEntry(slot);
		if (old)
		{
			if (old == entry)
				old.GRAY_PTTSlot = 0;
			else
				old.GRAY_PTTSlot = entry.GRAY_PTTSlot;
			old.Update();
		}
		if (old != entry)
		{
			entry.GRAY_PTTSlot = slot;
			entry.Update();
		}
	}

	protected bool GRAY_ShortcutReady(SCR_VONEntryRadio entry)
	{
		if (!entry || !m_VONComp || m_VONComp.GRAY_IsSpectator() || m_bIsDisabled || m_bIsPauseDisabled || m_bIsUnconscious || m_eLifeState != ECharacterLifeState.ALIVE)
			return false;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		BaseTransceiver dial = entry.GetTransceiver();
		if (!pc || pc != GetGame().GetPlayerController() || !dial || !dial.GetRadio() || dial.IsMuted() || !dial.GetRadio().IsPowered() || dial.GetFrequency() <= 0)
			return false;
		if (!GRAY_AllowedEntry(entry) || entry.GetIsMuted())
			return false;
		GRAY_VehicleChannel vehicle = GRAY_VehicleChannel.Cast(entry);
		if (vehicle)
			vehicle.RefreshControls(false);
		if (!entry.IsUsable())
			return false;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint && !endpoint.m_bRack)
			return GRAY_IntercomTx() == dial;
		if (!pc.GRAY_CanTune(dial))
			return false;
		// Native activation can fall back to direct speech on a key mismatch.
		if (!GetGame().GetVONCanTransmitCrossFaction() && !SCR_Global.IsAdmin())
		{
			InitEncryptionKey();
			if (!m_sLocalEncryptionKey.IsEmpty() && dial.GetRadio().GetEncryptionKey() != m_sLocalEncryptionKey)
				return false;
		}
		return true;
	}

	protected void GRAY_ShortcutKey(float value, EActionTrigger reason, string actionName)
	{
		if (reason == EActionTrigger.UP)
		{
			if (m_GRAYShortcut && m_sActiveHoldAction == actionName)
				DeactivateVON();
			return;
		}
		int index = GRAY_SHORTCUTS.Find(actionName);
		if (index >= 0)
			GRAY_BeginHold(GRAY_SlotEntry(index + 1), actionName);
	}

	//------------------------------------------------------------------------------------------------
	//! The side PTT shares the native channel checks and key-up watchdog with numbered shortcuts.
	bool GRAY_RadioWheelOpen()
	{
		return m_VONMenu && m_VONMenu.GetRadialMenu() && m_VONMenu.GetRadialMenu().IsOpened();
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_PanelPTT(BaseTransceiver dial, bool down)
	{
		if (!down)
		{
			if (m_GRAYShortcut && m_GRAYShortcut.GetTransceiver() == dial && (m_sActiveHoldAction == "MouseLeft" || m_sActiveHoldAction == "GRAY_PanelPress"))
				DeactivateVON();
			return;
		}
		if (!m_InputManager || !dial)
			return;
		string action = "MouseLeft";
		if (!m_InputManager.GetActionTriggered(action))
			action = "GRAY_PanelPress";
		if (!m_InputManager.GetActionTriggered(action))
			return;
		foreach (SCR_VONEntry item : m_aEntries)
		{
			SCR_VONEntryRadio entry = SCR_VONEntryRadio.Cast(item);
			if (entry && entry.GetTransceiver() == dial)
			{
				GRAY_BeginHold(entry, action);
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_BeginHold(SCR_VONEntryRadio entry, string actionName)
	{
		if (m_bIsActive || m_GRAYShortcut || !m_InputManager || (actionName != ACTION_CHANNEL && m_InputManager.GetActionTriggered(ACTION_CHANNEL))
			|| GRAY_RadioWheelOpen())
			return;
		if (!GRAY_ShortcutReady(entry))
			return;
		m_GRAYShortcut = entry;
		if (!ActivateVON(entry, EVONTransmitType.CHANNEL))
		{
			m_GRAYShortcut = null;
			return;
		}
		// Stock Update ends capture if chat or another context eats key-up.
		m_sActiveHoldAction = actionName;
		GRAY_StartRadioTone(entry);
	}
}

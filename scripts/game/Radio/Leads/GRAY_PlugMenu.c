//! The stock hint renderer owns key glyphs, device changes, size and visibility.
[BaseContainerProps()]
class GRAY_AudioActionHint : SCR_AvailableActionContext
{
	[Attribute("0", UIWidgets.ComboBox, "Audio cable action", "", ParamEnumArray.FromEnum(GRAY_EPlugAction))]
	int Operation;

	protected SCR_VONMenu m_Menu;
	protected string m_sCaption;

	//------------------------------------------------------------------------------------------------
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data, float timeSlice)
	{
		if (!super.IsAvailable(data, timeSlice))
			return false;
		if (!m_Menu)
		{
			PlayerController pc = GetGame().GetPlayerController();
			if (!pc)
				return false;
			SCR_VONController controls = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
			if (!controls)
				return false;
			m_Menu = controls.GetVONMenu();
		}
		if (!m_Menu)
			return false;

		SCR_VoNComponent mic;
		BaseTransceiver dial = m_Menu.GRAY_PlugTarget(mic);
		if (!dial)
			return false;
		bool plugged = mic.GRAY_PluggedInto(dial.GetRadio());
		if (Operation != GRAY_EPlugAction.LEAD && !plugged)
			return false;

		int gear = mic.GRAY_Headgear();
		bool crew = (gear & GRAY_AudioLead.STYLE) == GRAY_EHeadset.CREW;
		m_sCaption = m_sName;
		if (Operation == GRAY_EPlugAction.HEADSET)
		{
			m_sCaption = "#VVS-SwitchCrew";
			if (crew)
				m_sCaption = "#VVS-SwitchField";
		}
		else if (Operation == GRAY_EPlugAction.SWITCH)
		{
			if (!(gear & GRAY_AudioLead.LISTEN_ONLY))
				m_sCaption = "#VVS-UnplugPTT";
		}
		else if (plugged)
		{
			m_sCaption = "#VVS-UnplugField";
			if (crew)
				m_sCaption = "#VVS-UnplugCrew";
		}
		else if (gear)
			m_sCaption = "#VVS-MoveHeadset";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override string GetUIName()
	{
		return m_sCaption;
	}
}

[BaseContainerProps()]
modded class SCR_VONMenu
{
	protected static const ref array<string> GRAY_PLUG_KEYS = {
		"GRAY_PlugHeadset", "GRAY_PlugPTT", "GRAY_ChangeHeadset"
	};

	//------------------------------------------------------------------------------------------------
	override protected void OnOpenMenu(SCR_SelectionMenu menu)
	{
		super.OnOpenMenu(menu);
		InputManager input = GetGame().GetInputManager();
		foreach (string key : GRAY_PLUG_KEYS)
			input.AddActionListener(key, EActionTrigger.DOWN, GRAY_PlugKey);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCloseMenu(SCR_SelectionMenu menu)
	{
		InputManager input = GetGame().GetInputManager();
		foreach (string key : GRAY_PLUG_KEYS)
			input.RemoveActionListener(key, EActionTrigger.DOWN, GRAY_PlugKey);
		super.OnCloseMenu(menu);
	}

	//------------------------------------------------------------------------------------------------
	//! LB + D-pad left/right operates the leads without also changing the channel.
	override protected void ActionCycleChannel(float value, EActionTrigger reason)
	{
		InputManager input = GetGame().GetInputManager();
		if (value && (input.GetActionTriggered("GRAY_PlugPTT") || input.GetActionTriggered("GRAY_ChangeHeadset")))
		{
			SCR_VoNComponent mic;
			BaseTransceiver dial = GRAY_PlugTarget(mic);
			if (dial && mic.GRAY_PluggedInto(dial.GetRadio()))
				return;
		}
		super.ActionCycleChannel(value, reason);
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver GRAY_PlugTarget(out SCR_VoNComponent mic)
	{
		if (m_bIsDisabled || !m_VONController || !m_RadialMenu || !m_RadialMenu.IsOpened())
			return null;
		SCR_VONEntryRadio row = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		if (!row || row != m_SelectedEntry)
			return null;
		mic = m_VONController.GetVONComponent();
		if (!mic || mic.GRAY_IsSpectator())
			return null;
		BaseTransceiver dial = row.GetTransceiver();
		if (!dial || !GRAY_AudioLead.Eligible(mic.GRAY_Wearer(), dial.GetRadio()))
			return null;
		return dial;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_PlugKey(float value, EActionTrigger reason, string actionName)
	{
		SCR_VoNComponent mic;
		BaseTransceiver dial = GRAY_PlugTarget(mic);
		if (!dial)
			return;
		int operation = GRAY_PLUG_KEYS.Find(actionName);
		if (operation < 0 || (operation && !mic.GRAY_PluggedInto(dial.GetRadio())))
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && pc.GetControlledEntity() == mic.GRAY_Wearer())
			pc.GRAY_RequestPlug(dial, operation);
	}
}

//! The stock display first shifts the surviving labels and then fades the old
//! last rows. A key-up or selection change can show two contradictory sets of
//! plug controls. A context cannot retire its old row, so hide only the unused
//! rows previously filled by our three hints. All other fades remain native.
modded class SCR_AvailableActionsDisplay
{
	protected ref array<int> m_aGRAYPlugRows;

	//------------------------------------------------------------------------------------------------
	override protected int GetAvailableActions(notnull SCR_AvailableActionsConditionData data, array<ref SCR_AvailableActionContext> inActions, out array<SCR_AvailableActionContext> outActions, float timeSlice)
	{
		int count = super.GetAvailableActions(data, inActions, outActions, timeSlice);
		if (m_aGRAYPlugRows && !m_aGRAYPlugRows.IsEmpty())
		{
			foreach (int row : m_aGRAYPlugRows)
			{
				if (row >= count && m_aWidgets.IsIndexValid(row) && m_aWidgets[row])
					m_aWidgets[row].SetVisible(false);
			}
			m_aGRAYPlugRows.Clear();
		}
		if (count <= 0 || !GetGame().GetInputManager().IsActionActive("GRAY_PlugHeadset"))
			return count;

		foreach (int index, SCR_AvailableActionContext hint : outActions)
		{
			if (!GRAY_AudioActionHint.Cast(hint))
				continue;
			if (!m_aGRAYPlugRows)
				m_aGRAYPlugRows = {};
			m_aGRAYPlugRows.Insert(index);
		}
		return count;
	}
}

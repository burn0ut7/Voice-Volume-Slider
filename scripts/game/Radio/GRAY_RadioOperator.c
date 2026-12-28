[BaseContainerProps()]
class GRAY_CarriedRadioCondition : SCR_VONMenuActiveActionCondition
{
	[Attribute("0", UIWidgets.CheckBox, "Allow the power control on an installed radio")]
	bool IncludeRack;

	//------------------------------------------------------------------------------------------------
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		if (!super.IsAvailable(data) || !m_RadialMenu)
			return false;
		SCR_VONEntryRadio entry = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		if (!entry)
			return false;
		BaseTransceiver dial = entry.GetTransceiver();
		GRAY_HandheldRadioComponent handheld = GRAY_HandheldRadioComponent.FromDial(dial);
		if (handheld && handheld.UsesPhysicalSocket() && (!IncludeRack || !GRAY_RT1523Component.Cast(handheld)))
			return false;
		if (!entry.GetGadget())
		{
			GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
			if (!IncludeRack || !endpoint || !endpoint.m_bRack)
				return false;
		}
		return dial && dial.GetRadio() && dial.GetRadio().IsPowered() && dial.GetRadio().GetEncryptionKey() != GRAY_SpectatorVoice.KEY;
	}
}

[BaseContainerProps()]
class GRAY_RadioSpeakerCondition : SCR_VONMenuActiveActionCondition
{
	//------------------------------------------------------------------------------------------------
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS) || !super.IsAvailable(data) || !m_RadialMenu)
			return false;
		SCR_VONEntryRadio entry = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		if (!entry)
			return false;
		BaseTransceiver dial = entry.GetTransceiver();
		if (!dial || !dial.GetRadio() || !dial.GetRadio().IsPowered() || dial.GetRadio().GetEncryptionKey() == GRAY_SpectatorVoice.KEY || GRAY_SpectatorVoice.Active(SCR_PlayerController.GetLocalControlledEntity()))
			return false;
		if (!dial.IsMuted())
			return true;
		// The operator's headset mute does not disable a shared panel.
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		return endpoint && endpoint.m_bRack;
	}
}

// Follow the native tune and mute controls. Only a highlighted radio can
// change, and holding the key must not step a second time.
[BaseContainerProps()]
modded class SCR_VONMenu
{
	//------------------------------------------------------------------------------------------------
	override protected void OnOpenMenu(SCR_SelectionMenu menu)
	{
		super.OnOpenMenu(menu);
		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("GRAY_ToggleSpeaker", EActionTrigger.DOWN, GRAY_SwitchSpeaker);
		input.AddActionListener("GRAY_CyclePower", EActionTrigger.DOWN, GRAY_StepPower);
		input.AddActionListener("GRAY_CycleAntenna", EActionTrigger.DOWN, GRAY_StepAntenna);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCloseMenu(SCR_SelectionMenu menu)
	{
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener("GRAY_ToggleSpeaker", EActionTrigger.DOWN, GRAY_SwitchSpeaker);
		input.RemoveActionListener("GRAY_CyclePower", EActionTrigger.DOWN, GRAY_StepPower);
		input.RemoveActionListener("GRAY_CycleAntenna", EActionTrigger.DOWN, GRAY_StepAntenna);
		super.OnCloseMenu(menu);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_SwitchSpeaker(float value, EActionTrigger reason)
	{
		if (!m_RadialMenu || !m_RadialMenu.IsOpened())
			return;
		SCR_VONEntryRadio selected = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (selected && pc)
			pc.GRAY_RequestSpeaker(selected.GetTransceiver());
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StepPower(float value, EActionTrigger reason)
	{
		GRAY_StepRadio(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StepAntenna(float value, EActionTrigger reason)
	{
		GRAY_ASIPConsole console = GRAY_SelectedASIP();
		if (console)
			console.Request(GRAY_EASIPKey.BEND);
		else
			GRAY_StepRadio(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StepRadio(bool power)
	{
		if (!m_RadialMenu || !m_RadialMenu.IsOpened())
			return;
		SCR_VONEntryRadio selected = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (selected && pc)
			pc.GRAY_AdjustSet(selected.GetTransceiver(), power);
	}
}

// The operator requests a step, never a wattage or an antenna ID. Reuse the
// inventory, frequency and spectator checks in GRAY_RadioIdentity.
modded class SCR_PlayerController
{
	protected float m_fGRAYNextStep;

	//------------------------------------------------------------------------------------------------
	void GRAY_AdjustSet(BaseTransceiver dial, bool power)
	{
		if (this != GetGame().GetPlayerController() || !dial || !dial.GetRadio())
			return;
		GRAY_HandheldRadioComponent handheld = GRAY_HandheldRadioComponent.FromDial(dial);
		if (handheld && handheld.UsesPhysicalSocket())
			return;

		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint && (!power || !endpoint.m_bRack))
			return;
		BaseRadioComponent radio = dial.GetRadio();
		if (!GRAY_StillOwned(dial, GetControlledEntity(), dial.GetFrequency()) || radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return;

		RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return;
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			if (radio.GetTransceiver(i) != dial)
				continue;
			if (Replication.IsServer())
				RpcAsk_GRAYStep(node.Id(), i, dial.GetFrequency(), power);
			else
				Rpc(RpcAsk_GRAYStep, node.Id(), i, dial.GetFrequency(), power);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYStep(RplId radioId, int index, int freq, bool power)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (!Replication.IsServer() || now < m_fGRAYNextStep)
			return;
		m_fGRAYNextStep = now + 250;
		BaseTransceiver dial = GRAY_OwnedDial(radioId, index, freq);
		if (!dial)
			return;
		bool changed;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint)
		{
			if (!power || !endpoint.m_bRack || !endpoint.RackUnit())
				return;
			changed = endpoint.RackUnit().StepPower(endpoint, dial);
		}
		else
		{
			SCR_RadioComponent gadget = SCR_RadioComponent.Cast(dial.GetRadio().GetOwner().FindComponent(SCR_RadioComponent));
			if (!gadget)
				return;
			changed = gadget.GRAY_Cycle(dial, power);
		}
		int model;
		bool mounted;
		int fit = GRAY_RadioKit.Read(dial, model, mounted);
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYStep(radioId, index, freq, fit, power, changed);
		else
			Rpc(RpcDo_GRAYStep, radioId, index, freq, fit, power, changed);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYStep(RplId radioId, int index, int freq, int fit, bool power, bool changed)
	{
		if (this != GetGame().GetPlayerController() || !GRAY_OwnedDial(radioId, index, freq))
			return;
		GRAY_VoiceSliderDisplay hud = GRAY_VoiceSliderDisplay.GetInstance();
		if (!hud)
			return;

		string name = "Antenna";
		string value = GRAY_Antenna.Label(GRAY_RadioKit.Aerial(fit, 0, false));
		if (power)
		{
			name = "TX power";
			value = GRAY_RadioKit.PowerLabel(GRAY_RadioKit.Power(fit, 0));
		}
		if (!changed)
			name += " fixed";
		hud.ShowLevel(name, 0, 0, value);
	}
}

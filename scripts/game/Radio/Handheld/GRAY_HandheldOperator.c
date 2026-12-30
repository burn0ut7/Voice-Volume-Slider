enum GRAY_EPanelCommand
{
	UNSCREW,
	ATTACH,
	ATTACH_SHORT,
	ATTACH_GPS,
	DETACH_GPS,
	PRESET,
	STEP,
	FREQUENCY,
	NAME,
	POWER,
	SQUELCH,
	GROUP,
	POSITION
}

//! Send equipment changes through the existing player connection. Client UI never grants ownership.
modded class SCR_PlayerController
{
	protected ref GRAY_RelayBudget m_GRAYWheelBudget;

	// G reaches a stowed radio too. Accept one relative step only. Full
	// keypad, programming, attachments and power remain held-item actions.
	void GRAY_WheelStep(GRAY_HandheldRadioComponent radio, int step, bool group = false)
	{
		if (this != GetGame().GetPlayerController() || !radio || !GetControlledEntity())
			return;
		RplId user = GRAY_SpeakerReceiver.DeviceId(GetControlledEntity());
		RplId id = GRAY_SpeakerReceiver.DeviceId(radio.GetOwner());
		if (Replication.IsServer())
			RpcAsk_GRAYWheelStep(user, id, step, group);
		else
			Rpc(RpcAsk_GRAYWheelStep, user, id, step, group);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYWheelStep(RplId user, RplId id, int step, bool group)
	{
		if (!Replication.IsServer() || !user.IsValid() || !id.IsValid() || (step != 1 && step != -1))
			return;
		ChimeraCharacter body = ChimeraCharacter.Cast(GetControlledEntity());
		if (!body || user != GRAY_SpeakerReceiver.DeviceId(body) || !body.GetCharacterController()
			|| body.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return;
		if (!m_GRAYWheelBudget)
			m_GRAYWheelBudget = new GRAY_RelayBudget();
		if (!m_GRAYWheelBudget.Admit(GetGame().GetWorld().GetWorldTime(), 1, false, 24, 12))
			return;
		IEntity device = GRAY_SpeakerReceiver.Resolve(id);
		if (!device)
			return;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		if (!inventory || !inventory.Contains(device))
			return;
		GRAY_PresetRadioComponent memory = GRAY_PresetRadioComponent.Cast(device.FindComponent(GRAY_PresetRadioComponent));
		if (memory && GRAY_CanTune(memory.Dial()))
		{
			memory.Recall(step, group);
			return;
		}
		GRAY_ChannelRadioComponent plan = GRAY_ChannelRadioComponent.Cast(device.FindComponent(GRAY_ChannelRadioComponent));
		if (!group && plan && plan.SharedVolume() && GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME) && GRAY_CanTune(plan.Dial()))
			plan.StepVolume(step);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_Operate(GRAY_HandheldRadioComponent radio, int command, int index, int value, string label)
	{
		if (this != GetGame().GetPlayerController() || !radio)
			return;
		RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYOperate(node.Id(), command, index, value, label);
		else
			Rpc(RpcAsk_GRAYOperate, node.Id(), command, index, value, label);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYOperate(RplId id, int command, int index, int value, string label)
	{
		if (!Replication.IsServer() || label.Length() > GRAY_PRC152Component.NAME_LENGTH)
			return;
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (!node || !node.GetEntity())
			return;
		GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.Cast(node.GetEntity().FindComponent(GRAY_HandheldRadioComponent));
		if (!radio || !radio.HeldBy(this))
			return;
		if (label.Length() > 7 && !GRAY_PRC152Component.Cast(radio))
			return;

		if (!radio.ApplyCommand(this, command, index, value, label))
			GRAY_OperationFailed(radio, command);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_OperationFailed(GRAY_HandheldRadioComponent radio, int command)
	{
		if (!Replication.IsServer() || !radio || !radio.HeldBy(this))
			return;
		if (this == GetGame().GetPlayerController())
		{
			radio.CommandFailed(command);
			return;
		}

		RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
		if (node && node.Id() != RplId.Invalid())
			Rpc(RpcDo_GRAYOperateFailed, node.Id(), command);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYOperateFailed(RplId id, int command)
	{
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (!node || !node.GetEntity())
			return;
		GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.Cast(node.GetEntity().FindComponent(GRAY_HandheldRadioComponent));
		if (radio && radio.HeldBy(this))
			radio.CommandFailed(command);
	}
}

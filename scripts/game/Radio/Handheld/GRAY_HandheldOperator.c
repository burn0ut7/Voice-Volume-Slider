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

//! Use one native transceiver for listen and talk. A split net changes
//! frequency before capture. The normal radio key reports renew the lease,
//! and the normal release path (or its timeout) restores the receive net.
modded class SCR_PlayerController
{
	protected float m_fNextChangeover;
	protected int m_iNetPress;
	protected int m_iNetGranted;

	//------------------------------------------------------------------------------------------------
	bool GRAY_PrimeNet(GRAY_ASIPConsole panel)
	{
		if (!panel || !panel.CanTransmit() || this != GetGame().GetPlayerController())
			return false;
		int target = panel.Changeover();
		BaseTransceiver dial = panel.Dial();
		if (!target || !GRAY_CanTune(dial))
			return false;
		RplComponent node = RplComponent.Cast(panel.GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return false;
		if (Replication.IsServer())
			return PrimeNet(panel, target);

		// SetFrequency on a replica does not synchronously change its
		// native dial. Leave the radio on receive until the owner sees
		// both the server grant and the matching replicated tuning.
		m_iNetPress = m_iNetPress % 65535 + 1;
		m_iNetGranted = 0;
		Rpc(RpcAsk_GRAYPrimeNet, node.Id(), target, m_iNetPress);
		return true;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYPrimeNet(RplId id, int expected, int press)
	{
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (node && press > 0 && PrimeNet(GRAY_ASIPConsole.Find(node.GetEntity()), expected))
			Rpc(RpcDo_GRAYPrimedNet, press);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYPrimedNet(int press)
	{
		if (press == m_iNetPress)
			m_iNetGranted = press;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_NetReady(GRAY_ASIPConsole panel, int expected)
	{
		if (!panel || !panel.Dial() || !panel.CanTransmit() || !(panel.Controls() & GRAY_PackReceiver.SENDING))
			return false;
		return m_iNetGranted && m_iNetGranted == m_iNetPress && panel.Dial().GetFrequency() == expected;
	}

	//------------------------------------------------------------------------------------------------
	protected bool PrimeNet(GRAY_ASIPConsole panel, int expected)
	{
		if (!Replication.IsServer() || !panel || panel.Kind() != GRAY_EPackType.RT1796 || !expected || panel.Changeover() != expected)
			return false;
		float now = GRAY_ASIPMachine.Now();
		BaseTransceiver dial = panel.Dial();
		if (now < m_fNextChangeover || !GRAY_CanTune(dial) || !panel.Authorized(this) || !GRAY_RackPTT.CanKey(this, dial, now))
			return false;
		GRAY_FalconReceiver machine = GRAY_FalconReceiver.Cast(panel.Machine());
		if (!machine || machine.Changeover() != expected)
			return false;
		m_fNextChangeover = now + 100;
		if (m_ASIPSending && m_ASIPSending != machine)
			GRAY_ASIPRelease();
		m_ASIPSending = machine;
		machine.Transmission(now, now + GRAY_Rival.LIFE);
		machine.Commit();
		if (dial && dial.GetFrequency() == expected)
			return true;
		GRAY_ASIPRelease();
		return false;
	}
}

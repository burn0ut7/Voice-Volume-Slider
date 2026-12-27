// The station owns the physical transmitters. A wearer has separate radio
// endpoints for the two sets and a wired intercom outside this policy.
modded class SCR_PlayerController
{
	// Only the wearer learns that another crew member keyed a set. Use the
	// wearer's own endpoint ID so a late update cannot close a new rack.
	[RplProp(condition: RplCondition.OwnerOnly, onRplName: "GRAY_RackChanged")]
	protected RplId m_GRAYBusyRack = RplId.Invalid();

	[RplProp(condition: RplCondition.OwnerOnly, onRplName: "GRAY_RackChanged")]
	protected RplId m_GRAYBusyAuxRack = RplId.Invalid();

	//------------------------------------------------------------------------------------------------
	float GRAY_RackUntil(GRAY_RackPTT transmitter, int slot = 0)
	{
		if (!m_GRAYStation || !m_GRAYMonitorTx)
			return 0;
		BaseRadioComponent radio = GRAY_RackAt(slot);
		if (!radio || !radio.IsPowered() || m_GRAYMonitorTx.GetRadio() != radio)
			return 0;
		GRAY_RackUnit unit = m_GRAYStation.Unit(slot);
		if (!unit || unit.RackPTT != transmitter)
			return 0;
		return m_fGRAYMonitorUntil;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_RackBusy(bool busy, int slot = 0)
	{
		if (!Replication.IsServer())
			return;
		RplId id = RplId.Invalid();
		BaseRadioComponent radio = GRAY_RackAt(slot);
		if (busy && radio && radio.IsPowered() && radio.GetOwner())
		{
			RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
			if (node)
				id = node.Id();
		}
		if (slot == 0)
		{
			if (id == m_GRAYBusyRack)
				return;
			m_GRAYBusyRack = id;
		}
		else
		{
			if (id == m_GRAYBusyAuxRack)
				return;
			m_GRAYBusyAuxRack = id;
		}
		Replication.BumpMe();
		GRAY_RackChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RackChanged()
	{
		if (this != GetGame().GetPlayerController())
			return;
		BaseRadioComponent primary = GRAY_KeyedRack();
		BaseRadioComponent secondary = GRAY_KeyedRack(1);
		if (primary || secondary)
		{
			SCR_VONController control = SCR_VONController.Cast(FindComponent(SCR_VONController));
			if (control)
				control.GRAY_RackTaken(primary, secondary);
		}
		Gray_VoiceSlider mix = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (mix)
			mix.GRAY_CrewKey(primary, secondary);
	}

	//------------------------------------------------------------------------------------------------
	BaseRadioComponent GRAY_KeyedRack(int slot = 0)
	{
		RplId id = m_GRAYBusyRack;
		if (slot == 1)
			id = m_GRAYBusyAuxRack;
		if (id == RplId.Invalid())
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (!node || !node.GetEntity())
			return null;
		IEntity device = node.GetEntity();
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.Cast(device.FindComponent(GRAY_VehicleEndpoint));
		if (!endpoint || !endpoint.m_bRack || !GetControlledEntity() || device.GetParent() != GetControlledEntity())
			return null;
		BaseRadioComponent radio = BaseRadioComponent.Cast(device.FindComponent(BaseRadioComponent));
		if (!radio || !radio.IsPowered())
			return null;
		return radio;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_RackSignal(BaseTransceiver tx)
	{
		if (!m_GRAYStation || !tx || !tx.GetRadio())
			return;
		BaseRadioComponent radio = tx.GetRadio();
		int slot;
		if (radio != GRAY_RackAt(0))
		{
			if (radio != GRAY_RackAt(1))
				return;
			slot = 1;
		}
		GRAY_RackUnit unit = m_GRAYStation.Unit(slot);
		if (unit && unit.RackPTT)
			unit.RackPTT.Refresh(GetGame().GetWorld().GetWorldTime());
	}
}

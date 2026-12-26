// Resolve the station and the validated transmitter on the final controller.
modded class SCR_PlayerController
{
	// Only the wearer learns that another crew member keyed this endpoint.
	// Bind it to the issued radio so a late update cannot close a new rack.
	[RplProp(condition: RplCondition.OwnerOnly, onRplName: "GRAY_RackChanged")]
	protected RplId m_GRAYBusyRack = RplId.Invalid();

	[RplProp(condition: RplCondition.OwnerOnly, onRplName: "GRAY_RackChanged")]
	protected RplId m_GRAYBusyAuxRack = RplId.Invalid();

	//------------------------------------------------------------------------------------------------
	float GRAY_RackUntil(GRAY_RackPTT station)
	{
		if (!m_GRAYStation || station != m_GRAYStation.RackPTT || !m_GRAYRack || !m_GRAYRack.IsPowered()
			|| !m_GRAYMonitorTx || m_GRAYMonitorTx.GetRadio() != m_GRAYRack)
			return 0;
		return m_fGRAYMonitorUntil;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_RackBusy(bool busy)
	{
		if (!Replication.IsServer())
			return;
		RplId id = RplId.Invalid();
		if (busy && m_GRAYRack && m_GRAYRack.IsPowered())
		{
			RplComponent node = RplComponent.Cast(m_GRAYRack.GetOwner().FindComponent(RplComponent));
			if (node)
				id = node.Id();
		}
		if (id == m_GRAYBusyRack)
			return;
		m_GRAYBusyRack = id;
		Replication.BumpMe();
		GRAY_RackChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RackChanged()
	{
		if (this != GetGame().GetPlayerController())
			return;
		Gray_VoiceSlider mix = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (mix)
			mix.GRAY_CrewKey(GRAY_KeyedRack(), GRAY_KeyedRack(1));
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
		if (m_GRAYStation && m_GRAYStation.RackPTT && m_GRAYRack && tx.GetRadio() == m_GRAYRack)
			m_GRAYStation.RackPTT.Refresh(GetGame().GetWorld().GetWorldTime());
	}
}

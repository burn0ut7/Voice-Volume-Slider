modded class SCR_VoNComponent
{
	[RplProp()]
	protected RplId m_GRAYOutsideId = RplId.Invalid();

	[RplProp()]
	protected bool m_GRAYRackOutside;

	void GRAY_SetExternal(GRAY_VehicleStation station, bool rack)
	{
		if (!Replication.IsServer())
			return;
		RplId id = RplId.Invalid();
		if (station)
		{
			RplComponent node = RplComponent.Cast(station.GetOwner().FindComponent(RplComponent));
			if (node)
				id = node.Id();
		}
		if (id == m_GRAYOutsideId && rack == m_GRAYRackOutside)
			return;
		// One cable at a time. A vehicle connection replaces a ground antenna.
		if (station)
			GRAY_UnplugMast();
		m_GRAYOutsideId = id;
		m_GRAYRackOutside = rack;
		Replication.BumpMe();
	}

	GRAY_VehicleStation GRAY_ExternalStation()
	{
		if (m_GRAYOutsideId == RplId.Invalid())
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(m_GRAYOutsideId));
		if (!node || !node.GetEntity())
			return null;
		return GRAY_VehicleStation.Resolve(node.GetEntity());
	}

	bool GRAY_ExternalRack()
	{
		return m_GRAYRackOutside;
	}

	[RplProp(onRplName: "GRAY_CrewLeadChanged")]
	protected bool m_GRAYIntercom;

	void GRAY_SetIntercom(bool connected)
	{
		if (!Replication.IsServer() || m_GRAYIntercom == connected)
			return;
		m_GRAYIntercom = connected;
		GRAY_CrewLeadChanged();
		Replication.BumpMe();
	}

	protected void GRAY_CrewLeadChanged()
	{
		GRAY_RefreshBinding(true);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_OnIntercom()
	{
		return m_GRAYIntercom;
	}
}

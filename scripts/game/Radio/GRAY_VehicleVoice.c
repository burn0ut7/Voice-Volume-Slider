modded class SCR_VoNComponent
{
	[RplProp()]
	protected RplId m_GRAYOutsideId = RplId.Invalid();

	[RplProp()]
	protected bool m_GRAYRackOutside;

	void GRAY_SetExternal(GRAY_VehicleComms station, bool rack)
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
		m_GRAYOutsideId = id;
		m_GRAYRackOutside = rack;
		Replication.BumpMe();
	}

	GRAY_VehicleComms GRAY_ExternalStation()
	{
		if (m_GRAYOutsideId == RplId.Invalid())
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(m_GRAYOutsideId));
		if (!node || !node.GetEntity())
			return null;
		return GRAY_VehicleComms.Cast(node.GetEntity().FindComponent(GRAY_VehicleComms));
	}

	bool GRAY_ExternalRack()
	{
		return m_GRAYRackOutside;
	}

	[RplProp(onRplName: "GRAY_RouteChanged")]
	protected bool m_GRAYIntercom;

	void GRAY_SetIntercom(bool connected)
	{
		if (!Replication.IsServer() || m_GRAYIntercom == connected)
			return;
		m_GRAYIntercom = connected;
		GRAY_RouteChanged();
		Replication.BumpMe();
	}

	bool GRAY_OnIntercom()
	{
		return m_GRAYIntercom;
	}
}

modded class SCR_VONEntryRadio
{
	override void AdjustEntry(int modifier)
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (endpoint && !endpoint.m_bRack)
			AdjustEntryModif(modifier);
		else
			super.AdjustEntry(modifier);
	}

	override void AdjustEntryModif(int modifier)
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (!endpoint || endpoint.m_bRack)
		{
			if (endpoint)
				modifier *= 100;
			super.AdjustEntryModif(modifier);
			return;
		}
		bool cargo;
		GRAY_VehicleComms station = GRAY_VehicleComms.Connected(GetGame().GetPlayerController().GetControlledEntity(), cargo);
		if (!station)
			return;
		int index = m_RadioTransceiver.GetFrequency() - GRAY_VehicleEndpoint.BASE;
		index = Math.ClampInt(index + modifier, 0, station.Channels - 1);
		m_iFrequency = GRAY_VehicleEndpoint.BASE + index;
		if (modifier != 0 && IsUsable())
			m_RadioTransceiver.SetFrequency(m_iFrequency);
	}

	override void Update()
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (endpoint)
		{
			m_iFrequency = m_RadioTransceiver.GetFrequency();
			if (endpoint.m_bRack)
			{
				SetChannelText("Vehicle rack");
				SetFrequencyTextOverwrite((m_iFrequency / 1000).ToString() + "." + (m_iFrequency % 1000).ToString(3) + " MHz");
			}
			else
			{
				SetChannelText("Intercom");
				SetFrequencyTextOverwrite("Channel " + (m_iFrequency - GRAY_VehicleEndpoint.BASE + 1).ToString());
			}
		}
		super.Update();
	}
}

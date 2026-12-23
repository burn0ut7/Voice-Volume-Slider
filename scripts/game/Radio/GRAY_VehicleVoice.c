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
			if (endpoint && m_RadioTransceiver.GetFrequencyResolution() == 1)
				modifier *= 100;
			super.AdjustEntryModif(modifier);
			return;
		}
		bool cargo;
		GRAY_VehicleComms station = GRAY_VehicleComms.Connected(GetGame().GetPlayerController().GetControlledEntity(), cargo);
		if (!station)
			return;
		int index = m_RadioTransceiver.GetFrequency() - GRAY_VehicleEndpoint.BASE;
		index = Math.ClampInt(index + modifier, 0, GRAY_VehicleEndpoint.CHANNELS - 1);
		m_iFrequency = GRAY_VehicleEndpoint.BASE + index;
		m_sText = GRAY_VehicleEndpoint.ChannelName(m_iFrequency);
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
				SetFrequencyTextOverwrite(GRAY_VehicleEndpoint.ChannelName(m_iFrequency));
			}
		}
		super.Update();
		if (endpoint && !endpoint.m_bRack)
		{
			SCR_VONEntryComponent row = SCR_VONEntryComponent.Cast(m_EntryComponent);
			if (row)
				row.SetTransceiverText(string.Empty);
		}
	}
}

// Native transmit/receive overlays format the raw kHz value independently
// of the G menu. Keep all stock state, timing and visibility decisions.
modded class SCR_VonDisplay
{
	override protected bool UpdateTransmission(TransmissionData data, BaseTransceiver radioTransceiver, int frequency, bool IsReceiving)
	{
		bool shown = super.UpdateTransmission(data, radioTransceiver, frequency, IsReceiving);
		if (!shown || data.m_bIsAdditional || !data.m_Widgets)
			return shown;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(radioTransceiver);
		if (endpoint && !endpoint.m_bRack && data.m_Widgets.m_wFrequency)
			data.m_Widgets.m_wFrequency.SetText(GRAY_VehicleEndpoint.ChannelName(frequency));
		return shown;
	}
}

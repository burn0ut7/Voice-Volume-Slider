class GRAY_AudioChoice : GRAY_PanelChoices
{
	protected GRAY_AudioStorage m_Kit;
	protected IEntity m_User;
	protected BaseCompartmentSlot m_Seat;
	protected int m_Port;
	protected bool m_Alternate;
	protected bool m_Remote;
	protected ref array<IEntity> m_Items = {};

	static BaseCompartmentSlot Seat(IEntity body)
	{
		if (!body)
			return null;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access)
			return null;
		return access.GetCompartment();
	}

	override bool Valid()
	{
		return m_User && m_Kit && (m_Seat || m_Remote) && Seat(m_User) == m_Seat
			&& (!m_Remote || (m_Kit.Shared() && m_Kit.CanHandlePhone(m_User)) || (!m_Kit.Shared() && GRAY_LavPanel.Controls(m_Kit.GetOwner(), m_User))) && m_User == SCR_PlayerController.GetLocalControlledEntity()
			&& !m_Kit.Installed(m_Port) && GRAY_RadioSpeaker.Alive(m_User);
	}

	override void Choose(int index)
	{
		if (Valid() && m_Items.IsIndexValid(index) && m_Items[index])
			Submit(m_Items[index], false);
	}

	protected void Submit(IEntity item, bool remove)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && pc.GetControlledEntity() == m_User)
			pc.GRAY_FitDevice(m_Kit.GetOwner(), m_Port, item, remove, m_Alternate);
	}

	bool Open(GRAY_RadioPanel panel, GRAY_InstalledTarget jack)
	{
		if (!jack || (jack.Action != GRAY_EPlugAction.LEAD && jack.Action != GRAY_EPlugAction.INTERCOM))
			return false;
		m_User = SCR_PlayerController.GetLocalControlledEntity();
		m_Kit = GRAY_AudioStorage.Find(jack.Station);
		m_Seat = Seat(m_User);
		if (!m_Kit)
			return false;
		if (m_Kit.Shared() && jack.SocketIndex >= 0 && jack.SocketIndex < m_Kit.GetSlotsCount())
		{
			m_Port = jack.SocketIndex;
			IEntity receiver = m_Kit.Installed(m_Port);
			if (GRAY_AudioStorage.Phone(receiver))
			{
				if (m_Kit.CanHandlePhone(m_User))
					Submit(receiver, true);
				return true;
			}
			if (!jack.Endpoint)
			{
				m_Remote = true;
				return m_Kit.CanHandlePhone(m_User) && Offer(panel);
			}
		}
		m_Remote = GRAY_LavTarget.Cast(jack) != null;
		if (m_Remote)
		{
			if (!jack.Available(m_User))
				return false;
			m_Alternate = jack.Action == GRAY_EPlugAction.INTERCOM;
			m_Port = m_Kit.Port(GRAY_LavPanel.RearSeat(jack.Station), m_Alternate);
			return Offer(panel);
		}
		if (!m_Seat || !jack.Endpoint || !jack.Available(m_User))
			return false;
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(jack.Endpoint.GetTransceiver(0));
		if (!terminal || terminal.m_bRack != m_Kit.Shared() || terminal.Slot() > 0)
			return false;
		m_Alternate = jack.Action == GRAY_EPlugAction.INTERCOM;
		if (m_Kit.Shared())
			m_Port = jack.SocketIndex;
		else
			m_Port = m_Kit.Port(m_Seat, m_Alternate);
		return Offer(panel);
	}

	protected bool Offer(GRAY_RadioPanel panel)
	{
		if (m_Port < 0 || m_Port >= m_Kit.GetSlotsCount())
			return false;
		IEntity fitted = m_Kit.Installed(m_Port);
		if (fitted)
		{
			Submit(fitted, true);
			return true;
		}
		m_Kit.Choices(m_User, m_Port, m_Items);
		foreach (IEntity item : m_Items)
		{
			if (GRAY_AudioStorage.Phone(item))
				Add("H-250/U handset");
			else if (GRAY_AudioStorage.Style(item) == GRAY_EHeadset.FIELD)
				Add("Peltor headset");
			else
				Add("H-161 headset");
		}
		if (Count() == 1)
			Choose(0);
		else if (Count() > 1 && panel)
			panel.ShowChoices(this);
		return true;
	}
}

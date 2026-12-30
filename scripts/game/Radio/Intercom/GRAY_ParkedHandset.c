//! A parked set is one local prop per installed radio, including in an
//! empty vehicle. Only an active lead follows a character or runs physics.
class GRAY_ParkedHandset
{
	protected ref GRAY_MountedSet m_Housing;
	protected GRAY_LeadView m_View;
	protected int m_Port = -1;
	protected ref array<ref GRAY_StandbySet> m_Spares;

	void RefreshSpares(IEntity mount)
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(mount);
		if (!ports || !ports.Shared() || !m_Housing || !m_Housing.Radio)
			return;
		if (!m_Spares)
			m_Spares = {};
		int phone = ports.PhonePort();
		int kit = ports.KitPort();
		for (int i; i < ports.GetSlotsCount(); i++)
		{
			if (m_Spares.Count() <= i)
				m_Spares.Insert(new GRAY_StandbySet());
			if (i == phone || i == kit)
				m_Spares[i].Clear();
			else
				m_Spares[i].RestRack(mount, m_Housing, ports.Get(i), i);
		}
	}

	bool SourceChanged(IEntity mount)
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(mount);
		return ports && ports.Shared() && ports.PhonePort() != m_Port;
	}

	void MovePlug(int port, bool unplug)
	{
		if (m_Port == port && m_View)
		{
			if (m_View.MoveSocket(unplug) && unplug)
				m_View = null;
		}
		else if (m_Spares && m_Spares.IsIndexValid(port))
			m_Spares[port].MovePlug(unplug);
	}

	void ClearPhone()
	{
		if (m_View && !m_View.InUse())
			Lift();
	}

	//------------------------------------------------------------------------------------------------
	bool Fit(IEntity mount, bool away)
	{
		GRAY_LeadOutlet port = GRAY_LeadOutlet.Find(mount, GRAY_ELead.RACK, null);
		if (!port || !port.Cradle)
			return false;
		port.Init(mount);
		if (!m_Housing)
			m_Housing = GRAY_MountedSet.Acquire(mount, port, GRAY_ELead.RACK);
		if (!m_Housing || !m_Housing.Radio)
			return false;
		if (away || m_View)
			return true;
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(mount);
		if (ports && ports.Shared())
			m_Port = ports.PhonePort();
		vector socket[4], cradle[4];
		if (!m_Housing.HandsetSocket(socket))
			return false;
		port.Cradle.GetModelTransform(cradle);
		m_View = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, mount.GetWorld()));
		if (m_View && m_View.ParkAt(mount, socket, cradle))
			return true;
		Lift();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void CheckPower()
	{
		if (m_Housing && m_Housing.SpeakerPanel)
			m_Housing.SpeakerPanel.Sync();
	}

	//------------------------------------------------------------------------------------------------
	GRAY_LeadView Receiver()
	{
		return m_View;
	}

	protected void Lift()
	{
		if (!m_View)
			return;
		m_View.Release();
		delete m_View;
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		if (m_Spares)
		{
			foreach (GRAY_StandbySet spare : m_Spares)
				spare.Clear();
			m_Spares = null;
		}
		Lift();
		if (m_Housing)
			m_Housing.Release();
		m_Housing = null;
	}
}

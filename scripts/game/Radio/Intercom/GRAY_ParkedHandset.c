//! A parked set is one local prop per installed radio, including in an
//! empty vehicle. Only an active lead follows a character or runs physics.
class GRAY_ParkedHandset
{
	protected ref GRAY_MountedSet m_Housing;
	protected GRAY_LeadView m_View;
	protected ref GRAY_ShelfPanel m_Sight;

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
		if (!m_Sight && m_Housing.TwinJack && m_Housing.SpeakerPanel)
			m_Sight = GRAY_ShelfPanel.Installed(mount, true);
		if (away || m_View)
			return true;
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
		if (m_Sight && m_Housing)
		{
			IEntity user = SCR_PlayerController.GetLocalControlledEntity();
			if (!m_Housing.Covered() && user && m_Housing.Radio && vector.DistanceSq(user.GetOrigin(), m_Housing.Radio.GetOrigin()) < 16)
				m_Sight.RefreshPlate();
			else
				m_Housing.CloseShelf();
		}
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
		Lift();
		if (m_Sight)
			m_Sight.Remove();
		m_Sight = null;
		if (m_Housing)
			m_Housing.Release();
		m_Housing = null;
	}
}

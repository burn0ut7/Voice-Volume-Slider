//! Only the hardware is shared. Each occupant keeps their own authorized
//! receiver and click target, including seats whose handset is hidden.
class GRAY_MountedSet
{
	protected static ref array<GRAY_MountedSet> s_Active = {};
	protected IEntity m_Mount;
	protected GRAY_LeadOutlet m_Definition;
	protected bool m_bLocal;
	protected bool m_bPlaced;
	protected int m_iUsers;
	protected int m_iService;
	IEntity Radio;
	bool TwinJack;

	//------------------------------------------------------------------------------------------------
	static GRAY_MountedSet Acquire(IEntity mount, GRAY_LeadOutlet definition, int service)
	{
		foreach (GRAY_MountedSet old : s_Active)
		{
			if (old && old.m_Mount == mount && old.m_Definition == definition && old.m_iService == service && old.Radio)
			{
				old.m_iUsers++;
				return old;
			}
		}
		GRAY_MountedSet installation = new GRAY_MountedSet();
		if (!installation.Prepare(mount, definition, service))
			return null;
		installation.m_iUsers = 1;
		s_Active.Insert(installation);
		return installation;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Prepare(IEntity mount, GRAY_LeadOutlet definition, int service)
	{
		m_Mount = mount;
		m_Definition = definition;
		m_iService = service;
		vector pin[4];
		// Never cover native installed equipment with a second case.
		if (service == GRAY_ELead.RACK)
		{
			for (IEntity child = mount.GetChildren(); child; child = child.GetSibling())
			{
				if (child.GetPrefabData() && GRAY_LeadOutlet.Bone(child, "i_audio", pin))
				{
					Radio = child;
					break;
				}
			}
		}
		if (!Radio)
		{
			if (!definition || definition.Receiver.IsEmpty())
				return false;
			Radio = GRAY_LeadOutlet.Part(mount, definition.Receiver);
			if (!GRAY_LeadOutlet.Bone(Radio, "i_audio", pin))
			{
				if (Radio)
					delete Radio;
				return false;
			}
			m_bLocal = true;
			vector identity[4];
			Math3D.MatrixIdentity4(identity);
			if (definition.Supports)
			{
				foreach (ResourceName mesh : definition.Supports)
				{
					IEntity bracket = GRAY_LeadOutlet.Part(Radio, mesh);
					if (bracket)
						bracket.SetLocalTransform(identity);
				}
			}
			Place();
		}
		TwinJack = definition && definition.Receiver == "{AA10DBBF257CD5BE}Assets/Items/Equipment/Radios/RT1523/Radio_RT1523.xob";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool HandsetSocket(out vector pose[4])
	{
		return Radio && GRAY_LeadOutlet.SocketOn(Radio, "i_audio", m_Mount, pose);
	}

	//------------------------------------------------------------------------------------------------

	void Place()
	{
		if (!m_bLocal || !Radio || !m_Definition)
			return;
		if (m_bPlaced && m_Definition.Socket.GetBoneName().IsEmpty())
			return;
		m_bPlaced = true;
		vector pose[4];
		m_Definition.Socket.GetModelTransform(pose);
		Radio.SetLocalTransform(pose);
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		m_iUsers--;
		if (m_iUsers > 0)
			return;
		s_Active.RemoveItem(this);
		if (m_bLocal && Radio)
			SCR_EntityHelper.DeleteEntityAndChildren(Radio);
		Radio = null;
	}
}

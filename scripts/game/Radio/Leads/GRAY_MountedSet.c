//! Only the hardware is shared. Each occupant keeps their own authorized
//! receiver and click target, including seats whose handset is hidden.
class GRAY_MountedSet
{
	protected static ref array<GRAY_MountedSet> s_Active = {};
	protected IEntity m_Mount;
	protected GRAY_LeadOutlet m_Definition;
	protected bool m_bLocal;
	protected bool m_bCovered;
	protected bool m_bPlaced;
	protected int m_iUsers;
	protected int m_iService;
	IEntity Radio;
	bool TwinJack;
	protected IEntity m_Speaker;
	protected bool m_bJ2;
	ref GRAY_LS671Panel SpeakerPanel;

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
		// Keep local lead anchors independent of a removable receiver.
		// The fitted assembly owns the face while it occupies this shelf.
		if (service == GRAY_ELead.RACK)
		{
			for (IEntity child = mount.GetChildren(); child; child = child.GetSibling())
			{
				if (child.FindComponent(GRAY_ASIPHousing))
				{
					m_bCovered = true;
					continue;
				}
				// A stowed manpack also has i_audio, but its hidden inventory
				// transform is not the installed receiver's mounting frame.
				if (child.GetPrefabData() && !child.FindComponent(InventoryItemComponent) && GRAY_LeadOutlet.Bone(child, "i_audio", pin))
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
		if (service == GRAY_ELead.RACK && TwinJack)
		{
			GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
			if (fit && fit.LS671)
			{
				m_bJ2 = fit.LSHandset;
				m_Speaker = GRAY_LeadOutlet.Part(Radio, GRAY_LS671Panel.MODEL);
				if (m_Speaker)
				{
					vector origin[4];
					Math3D.MatrixIdentity4(origin);
					m_Speaker.SetLocalTransform(origin);
					if (fit.RackRadio != GRAY_VehicleStation.ASIP_ENDPOINT)
						SpeakerPanel = GRAY_LS671Panel.Install(m_Speaker, fit);
				}
			}
		}
		if (TwinJack && m_bLocal)
			Cover(m_bCovered);
		return true;
	}

	protected void Cover(bool fitted)
	{
		if (!m_bLocal || !TwinJack || !Radio || Radio.IsDeleted())
			return;
		m_bCovered = fitted;
		if (fitted)
			Radio.ClearFlags(EntityFlags.VISIBLE, true);
		else
		{
			// The carrier and handset stay behind when the receiver leaves.
			Radio.SetFlags(EntityFlags.VISIBLE, true);
			Radio.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}

	// Attachment and removal are infrequent. Only visit local installations,
	// without looking for nearby vehicles every frame.
	static void ReceiverFitted(IEntity vehicle, bool fitted)
	{
		if (vehicle.FindComponent(GRAY_HandsetRack))
		{
			// The fitted assembly supplies its own animated adapter.
			for (IEntity child = vehicle.GetChildren(); child; child = child.GetSibling())
			{
				if (!child.GetAnimation() || child.GetAnimation().GetBoneIndex("i_breaker") == -1)
					continue;
				if (fitted)
					child.ClearFlags(EntityFlags.VISIBLE, false);
				else
					child.SetFlags(EntityFlags.VISIBLE, false);
			}
			return;
		}
		foreach (GRAY_MountedSet item : s_Active)
		{
			if (item && item.m_Mount == vehicle && item.m_iService == GRAY_ELead.RACK)
				item.Cover(fitted);
		}
	}

	//------------------------------------------------------------------------------------------------
	// All three views use the same physical jack. The seated cord needs the
	// mating plane on its part, the parked and outside cords use mount space.
	int DevicePort(bool wired)
	{
		if (!TwinJack || m_iService != GRAY_ELead.RACK)
			return -1;
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(m_Mount);
		if (!ports || !ports.Shared())
			return -1;
		if (wired)
			return ports.KitPort();
		return ports.PhonePort();
	}

	IEntity JackOwner(int port)
	{
		if (port == GRAY_AudioStorage.SPEAKER)
			return m_Speaker;
		return Radio;
	}

	IEntity HandsetReceiver()
	{
		int port = DevicePort(false);
		if (port >= 0)
			return JackOwner(port);
		if (m_bJ2)
			return m_Speaker;
		return Radio;
	}

	//------------------------------------------------------------------------------------------------
	bool HandsetSocket(out vector pose[4], bool local = false, int port = -1)
	{
		if (port < 0)
			port = DevicePort(false);
		if (port >= 0)
		{
			IEntity source = JackOwner(port);
			vector pin[4];
			if (!source || !GRAY_AudioStorage.JackPose(source, port, pin))
				return false;
			if (local)
				Math3D.MatrixCopy(pin, pose);
			else
			{
				vector world[4], vehicle[4], at[4];
				source.GetWorldTransform(world);
				m_Mount.GetWorldTransform(vehicle);
				Math3D.MatrixMultiply4(world, pin, at);
				Math3D.MatrixInvMultiply4(vehicle, at, pose);
			}
			return true;
		}
		string joint = "i_audio";
		if (m_bJ2)
			joint = "i_headset";
		IEntity unit = HandsetReceiver();
		if (local)
			return GRAY_LeadOutlet.Bone(unit, joint, pose);
		return GRAY_LeadOutlet.SocketOn(unit, joint, m_Mount, pose);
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
		if (SpeakerPanel)
			SpeakerPanel.Detach();
		SpeakerPanel = null;
		if (m_Speaker)
			delete m_Speaker;
		if (m_bLocal && Radio)
			SCR_EntityHelper.DeleteEntityAndChildren(Radio);
		Radio = null;
	}
}

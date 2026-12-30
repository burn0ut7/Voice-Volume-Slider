//! Per-occupant presentation. The radio case is shared by all seats. The
//! crew box stays mounted when its lead is removed, including in cargo seats.
class GRAY_CabinPort
{
	protected IEntity m_Mount;
	protected BaseCompartmentSlot m_Seat;
	protected IEntity m_Body;
	protected GRAY_VehicleEndpoint m_Terminal;
	protected ref GRAY_MountedSet m_Case;
	protected IEntity m_Equipment;
	protected IEntity m_Tray;
	protected TNodeId m_Node = -1;
	protected ref GRAY_FixedPanel m_Panel;
	protected ref array<ref GRAY_FixedPanel> m_Extra;
	protected int m_KitPort = -1;
	protected int m_PhonePort = -1;
	protected ref GRAY_FixedPanel m_Master;
	protected IEntity m_Fascia;
	protected vector m_aFace[4];
	protected vector m_aPhone[4];
	protected vector m_aOther[4];
	protected vector m_aLocation[4];
	protected int m_iModel;
	protected int m_iStation;
	protected int m_iService;
	protected bool m_bOther;
	protected bool m_bMobile;
	protected ref GRAY_LavPanel m_LavFace;
	protected GRAY_VehicleComms m_PhoneHome;
	protected bool m_bPhoneElsewhere;
	protected bool m_bLocal;
	protected bool m_bNoOutlet;
	protected bool m_bRemote;
	protected GRAY_VehicleComms m_Shelf;
	protected GRAY_CabinPort m_PhonePanel;
	GRAY_LeadOutlet Definition;

	//------------------------------------------------------------------------------------------------
	bool Matches(IEntity mount, BaseCompartmentSlot seat, GRAY_VehicleEndpoint terminal)
	{
		return m_Mount == mount && m_Seat == seat && m_Terminal == terminal && m_Body
			&& m_bLocal == (m_Body == SCR_PlayerController.GetLocalControlledEntity())
			&& (!m_Case || (m_Case.Radio && m_Case.DevicePort(true) == m_KitPort && m_Case.DevicePort(false) == m_PhonePort)) && (m_bNoOutlet || Receiver(true)) && (m_iService != GRAY_ELead.HEADSET || m_iStation == GRAY_CrewBox.Model(m_Body));
	}

	//------------------------------------------------------------------------------------------------
	ResourceName Plug(bool wired)
	{
		if (m_iModel == GRAY_ECrewModel.FFCS)
			return GRAY_LeadOutlet.U329;
		return GRAY_LeadOutlet.U229;
	}

	//------------------------------------------------------------------------------------------------
	IEntity Receiver(bool wired)
	{
		if (m_Case && wired && m_KitPort >= 0 && !m_bRemote)
			return m_Case.JackOwner(m_KitPort);
		if (m_Case && !wired)
			return m_Case.HandsetReceiver();
		if (m_Case && !m_bRemote)
			return m_Case.Radio;
		return m_Equipment;
	}

	//------------------------------------------------------------------------------------------------
	//! A socket is expressed in the host vehicle's axes. Direct children
	//! take the cheap path. A turret child needs the current bone frame.
	void Relative(IEntity item, out vector local[4])
	{
		if (item.GetParent() == m_Mount)
		{
			item.GetLocalTransform(local);
			return;
		}
		vector vehicle[4], part[4];
		m_Mount.GetWorldTransform(vehicle);
		item.GetWorldTransform(part);
		Math3D.MatrixInvMultiply4(vehicle, part, local);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Location()
	{
		if ((!Definition || m_bRemote) && GRAY_CrewMount.Turret(m_Mount, m_Seat, m_aLocation, m_Node))
			return true;
		return GRAY_CrewMount.Location(m_Mount, m_Seat, m_aLocation);
	}

	//------------------------------------------------------------------------------------------------
	protected bool FitPanel(vector site[4], int model)
	{
		ResourceName mesh = GRAY_CrewMount.Mesh(model);
		if (m_iService == GRAY_ELead.HEADSET && Definition && !Definition.Receiver.IsEmpty())
			mesh = Definition.Receiver;
		IEntity support = m_Mount;
		if (m_Node != -1)
			support = m_Seat.GetOwner();
		if (m_PhoneHome && model == GRAY_ECrewModel.C2298)
		{
			m_LavFace = GRAY_LavPanel.Fit(m_Seat, m_Node, site, true);
			if (m_LavFace)
				m_Equipment = m_LavFace.Plate;
		}
		else
			m_Equipment = GRAY_LeadOutlet.Part(support, mesh, m_Node);
		if (!m_Equipment)
			return false;
		m_Equipment.SetLocalTransform(site);
		string pin = "i_audio";
		if (model)
			pin = "i_headset";
		if (!GRAY_LeadOutlet.Bone(m_Equipment, pin, m_aFace))
			return false;
		if (model == GRAY_ECrewModel.C2298 && !GRAY_LeadOutlet.Bone(m_Equipment, "i_intercom", m_aOther))
			return false;
		Math3D.MatrixCopy(m_aFace, m_aPhone);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool SharedRackOnly()
	{
		GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(m_Mount.FindComponent(GRAY_VehicleComms));
		return kit && kit.RackRadio == GRAY_VehicleStation.ASIP_ENDPOINT && !kit.GRAY_ASIPRemoteJacks;
	}

	protected bool FitCrew()
	{
		m_iStation = GRAY_CrewBox.Model(m_Body);
		GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(m_Mount.FindComponent(GRAY_VehicleComms));
		if (kit && kit.PhoneAt(m_Seat))
			m_PhoneHome = kit;
		else if (kit && kit.HasPhoneBox())
			m_bPhoneElsewhere = true;
		m_iModel = GRAY_CrewMount.Supported(m_iStation);
		if (!Definition && !m_iModel && SharedRackOnly())
		{
			m_bNoOutlet = true;
			return true;
		}
		if (m_iModel == GRAY_ECrewModel.FFCS)
			m_Shelf = GRAY_VehicleComms.Cast(m_Mount.FindComponent(GRAY_VehicleComms));
		if (!Location())
			return false;
		if (!Definition && m_iModel == GRAY_ECrewModel.C2298 && GRAY_LavPanel.BuiltIn(m_Mount, m_Seat))
		{
			GRAY_LavPanel.Jacks(m_aFace, m_aOther);
			Math3D.MatrixCopy(m_aFace, m_aPhone);
			// The same rotating face is driven by replicated crew settings
			// on nearby observers. Only the owner gets input in FixedPanel.
			m_LavFace = GRAY_LavPanel.Fit(m_Seat, m_Node, m_aLocation);
			if (!m_LavFace)
				return false;
			m_Equipment = m_LavFace.Plate;
			return m_Equipment != null;
		}
		if (Definition && Definition.Receiver.IsEmpty())
		{
			// A pre-existing author's bare socket denotes the actual mating
			// plane. Preserve that contract when adding the flush outlet.
			m_iModel = 0;
			m_aLocation[3] = m_aLocation[3] - m_aLocation[2] * 0.01762;
		}
		else if (Definition && Definition.Receiver != GRAY_CrewMount.Mesh(m_iModel))
			m_iModel = 0;
		if (!Definition && m_iModel && GRAY_CrewMount.Sloped(m_Mount, m_Seat, m_Node))
		{
			IEntity parent = m_Mount;
			if (m_Node != -1)
				parent = m_Seat.GetOwner();
			m_Tray = GRAY_LeadOutlet.Part(parent, GRAY_CrewMount.TRAY, m_Node);
			if (m_Tray)
				m_Tray.SetLocalTransform(m_aLocation);
			if (m_iModel == GRAY_ECrewModel.C2298)
				GRAY_CrewMount.RaiseOnTray(m_aLocation);
		}
		return FitPanel(m_aLocation, m_iModel);
	}

	//------------------------------------------------------------------------------------------------
	protected bool FitRack(bool intercom)
	{
		if (!Definition || !Definition.Receiver.IsEmpty())
			m_Case = GRAY_MountedSet.Acquire(m_Mount, Definition, m_iService);
		if (m_Case)
		{
			if (!GRAY_LeadOutlet.Bone(m_Case.Radio, "i_audio", m_aFace) || !m_Case.HandsetSocket(m_aPhone, true))
				return false;
			m_KitPort = m_Case.DevicePort(true);
			m_PhonePort = m_Case.DevicePort(false);
			if (m_KitPort >= 0)
				GRAY_AudioStorage.JackPose(m_Case.JackOwner(m_KitPort), m_KitPort, m_aFace);
			else if (m_Case.TwinJack)
				GRAY_HandsetRack.UpperJack(m_Case.Radio, m_aFace);
			// An intercom already provides the local sockets. Keep the
			// rack lead on the radio unless a separate outlet was authored.
			if (intercom || SharedRackOnly() || (!TurretCompartmentSlot.Cast(m_Seat) && vector.DistanceSq(m_Case.Radio.GetOrigin(), m_Seat.GetPosition()) < 1.0))
				return true;
			m_bRemote = true;
		}

		if ((intercom || SharedRackOnly()) && !Definition)
		{
			// Remember a logical rack with no physical sockets so the
			// observer does not search the vehicle again every update.
			m_bNoOutlet = true;
			return true;
		}
		if (Definition && Definition.Receiver.IsEmpty())
		{
			Definition.Socket.GetModelTransform(m_aLocation);
			m_aLocation[3] = m_aLocation[3] - m_aLocation[2] * 0.01762;
		}
		else
		{
			if (!Location())
				return false;
			if (m_iService == GRAY_ELead.SECOND)
				m_aLocation[3] = m_aLocation[3] + m_aLocation[0] * 0.056;
		}
		vector phone[4];
		Math3D.MatrixCopy(m_aPhone, phone);
		if (!FitPanel(m_aLocation, 0))
			return false;
		if (m_Case)
			Math3D.MatrixCopy(phone, m_aPhone);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void FitMaster(BaseRadioComponent radio)
	{
		if (m_Node == -1 || m_iModel != GRAY_ECrewModel.C2298 || !GRAY_CrewBox.HasMaster(m_Body))
			return;
		m_Fascia = GRAY_LeadOutlet.Part(m_Seat.GetOwner(), GRAY_CrewMount.MASTER, m_Node);
		if (!m_Fascia)
			return;
		vector face[4];
		GRAY_LeadOutlet.Face("0.326 0.743 0.0439", "-0.918 -0.395 0", face);
		m_Fascia.SetLocalTransform(face);
		m_Master = GRAY_FixedPanel.Master(m_Fascia, m_Mount, radio, m_Body, m_bLocal);
	}

	//------------------------------------------------------------------------------------------------
	bool Bind(int service, IEntity body, IEntity mount, BaseCompartmentSlot seat, GRAY_VehicleEndpoint terminal, bool intercom)
	{
		m_Mount = mount;
		m_Seat = seat;
		m_Body = body;
		m_bLocal = body == SCR_PlayerController.GetLocalControlledEntity();
		m_Terminal = terminal;
		m_iService = service;
		Definition = GRAY_LeadOutlet.Find(mount, service, seat);
		if (Definition)
		{
			Definition.Init(mount);
			m_bMobile = !Definition.Socket.GetBoneName().IsEmpty();
		}
		if (service == GRAY_ELead.HEADSET)
		{
			if (!FitCrew())
				return false;
		}
		else if (!FitRack(intercom))
			return false;

		if (!m_bNoOutlet && (m_bLocal || m_iModel))
		{
			BaseRadioComponent radio = BaseRadioComponent.Cast(terminal.GetOwner().FindComponent(BaseRadioComponent));
			if (!radio)
				return false;
			m_Panel = GRAY_FixedPanel.Socket(Receiver(true), mount, m_aFace, "", radio, body, Plug(true), GRAY_EPlugAction.LEAD, m_bLocal);
			GRAY_AudioStorage ports = GRAY_AudioStorage.Find(mount);
			if (m_bLocal && m_Case && ports && ports.Shared() && service == GRAY_ELead.RACK && !m_bRemote)
			{
				int primary = Math.Max(0, m_KitPort);
				m_Panel.BindPort(primary, primary == m_PhonePort);
				m_Extra = {};
				for (int index; index < ports.GetSlotsCount(); index++)
				{
					if (index == primary)
						continue;
					IEntity source = m_Case.JackOwner(index);
					vector pin[4];
					if (!source || !GRAY_AudioStorage.JackPose(source, index, pin))
						continue;
					GRAY_FixedPanel extra = GRAY_FixedPanel.Socket(source, mount, pin, "", radio, body);
					extra.BindPort(index, m_PhonePort == index);
					m_Extra.Insert(extra);
				}
			}
			if (m_bLocal && m_Case && m_Case.SpeakerPanel)
				m_Case.SpeakerPanel.Seat(body, radio);
			if (m_iModel)
			{
				m_Panel.Crew(m_iModel, m_LavFace && !m_LavFace.FullCase);
				FitMaster(radio);
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! In a traversing turret the physical box is the stable reference frame.
	//! Keeping the entire sleeping run on that child eliminates a frame of
	//! separation without polling a bone on every rendered frame.
	IEntity CableFrame(bool wired)
	{
		if (m_Node != -1 && Receiver(wired) == m_Equipment)
			return m_Equipment;
		return m_Mount;
	}

	//------------------------------------------------------------------------------------------------
	//! Use the same cached bone centres for hit testing and the rendered plug.
	void Socket(bool wired, out vector face[4], bool alternate = false, bool receiverSpace = false)
	{
		IEntity owner = Receiver(wired);
		if (!owner)
			return;
		vector local[4];
		if (receiverSpace)
			Math3D.MatrixIdentity4(local);
		else
			Relative(owner, local);
		if (m_iModel == GRAY_ECrewModel.C2298 && ((wired && alternate) || (!wired && !m_bOther)))
			Math3D.MatrixMultiply4(local, m_aOther, face);
		else if (wired)
			Math3D.MatrixMultiply4(local, m_aFace, face);
		else
			Math3D.MatrixMultiply4(local, m_aPhone, face);
	}

	//------------------------------------------------------------------------------------------------
	bool OtherJack()
	{
		return m_bOther;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the rack view owns the H-250, even while it is on FFCS J2.
	bool SharedPhone()
	{
		return m_Shelf && m_Shelf.LS671 && m_Shelf.LSHandset && m_Shelf.RackHandset;
	}

	void PhonePanel(GRAY_CabinPort panel)
	{
		m_PhonePanel = panel;
	}

	GRAY_CabinPort PhoneSource()
	{
		if (m_PhonePanel && m_PhonePanel.SharedPhone() && m_PhonePanel.Receiver(false))
			return m_PhonePanel;
		return this;
	}

	protected int MoveAction(bool held)
	{
		if (!held && (!SharedPhone() || !m_Shelf.Holding(m_Body, true)))
			return 0;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(m_Body);
		if (!mic || mic.GRAY_PluggedInto(BaseRadioComponent.Cast(m_Terminal.GetOwner().FindComponent(BaseRadioComponent))))
			return 0;
		if (m_iModel == GRAY_ECrewModel.C2298)
		{
			if (m_bOther)
				return GRAY_EPlugAction.PHONE_INT;
			return GRAY_EPlugAction.PHONE_RAD;
		}
		if (!SharedPhone())
			return 0;
		if (held)
			return GRAY_EPlugAction.PHONE_RACK;
		return GRAY_EPlugAction.PHONE_BOX;
	}

	bool Separate()
	{
		return m_iModel == GRAY_ECrewModel.C2298 || (m_Case && (m_Case.TwinJack || m_bRemote));
	}

	//------------------------------------------------------------------------------------------------
	void Check()
	{
		if (m_bMobile)
		{
			if (m_Case)
				m_Case.Place();
			else if (m_Equipment)
			{
				vector pose[4];
				Definition.Socket.GetModelTransform(pose);
				if (Definition.Receiver.IsEmpty())
					pose[3] = pose[3] - pose[2] * 0.01762;
				m_Equipment.SetLocalTransform(pose);
			}
		}
		if (m_iModel == GRAY_ECrewModel.C2298)
			m_bOther = GRAY_CrewBox.Read(m_Body, GRAY_ECrewControl.JACK) == 1;
	}

	//------------------------------------------------------------------------------------------------
	void Present(GRAY_LeadView view)
	{
		if (m_Master)
			m_Master.Fitted(null);
		if (m_Panel)
		{
			m_Panel.Fitted(view);
			if (m_bLocal && (m_iService == GRAY_ELead.HEADSET || !Separate()))
			{
				bool held = !m_bPhoneElsewhere && m_Terminal.Handset() == GRAY_EHandsetPose.HELD;
				if (!held && m_PhoneHome)
					m_Panel.Handset(true, m_PhoneHome.FreeJack() == 1);
				else
					m_Panel.Handset(held, m_bOther, MoveAction(held));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		if (m_Extra)
		{
			foreach (GRAY_FixedPanel extra : m_Extra)
				extra.Remove();
			m_Extra = null;
		}
		if (m_Panel)
			m_Panel.Remove();
		m_Panel = null;
		if (m_Master)
			m_Master.Remove();
		m_Master = null;
		if (m_Fascia)
			delete m_Fascia;
		if (m_Case)
		{
			if (m_bLocal && m_Case.SpeakerPanel)
				m_Case.SpeakerPanel.Unseat(m_Body);
			m_Case.Release();
		}
		m_Case = null;
		if (m_LavFace)
		{
			m_Equipment = null;
			m_LavFace = null;
		}
		else if (m_Equipment)
			delete m_Equipment;
		if (m_Tray)
			delete m_Tray;
	}
}

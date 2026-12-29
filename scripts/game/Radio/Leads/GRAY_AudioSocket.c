//! Portable audio jacks use model coordinates in metres. The optional joint replaces
//! the fixed pose when a receiver has an articulated socket, with local +Z out.
[BaseContainerProps()]
class GRAY_AudioSocket
{
	[Attribute("", UIWidgets.EditBox, "Optional audio joint (+Z out)")]
	string Joint;

	[Attribute("0 0 0", UIWidgets.Coords, "Socket face in the radio model")]
	vector Offset;

	[Attribute("0 1 0", UIWidgets.Coords, "Out from socket")]
	vector Direction;

	[Attribute("", UIWidgets.ResourceNamePicker, "Optional plug with an i_cable tail and +Z pointing away from the set", "xob")]
	ResourceName Plug;

	//------------------------------------------------------------------------------------------------
	bool Pose(IEntity item, out vector face[4])
	{
		if (!Joint.IsEmpty())
			return GRAY_LeadOutlet.Bone(item, Joint, face);
		if (Direction.LengthSq() < 0.01)
			return false;
		GRAY_LeadOutlet.Face(Offset, Direction, face);
		return true;
	}
}

//! Keep only one visual receiver. Use the actual gadget whenever the inventory displays it.
//! For virtual inventory the small shell is a mesh reference, never a second radio.
class GRAY_WornRadio
{
	protected static const ResourceName POCKET = "{AA9F9B3D7C75AD12}Assets/Items/Equipment/Radios/CommsWear/Pocket_Field.xob";
	protected SCR_RadioComponent m_Gadget;
	protected IEntity m_Radio;
	protected IEntity m_Shell;
	protected IEntity m_Plug;
	protected IEntity m_Pocket;
	protected IEntity m_Antenna;
	protected vector m_aFace[4];
	protected vector m_vTail;
	protected bool m_bDirect;
	ref GRAY_LeadWebbing Webbing;
	vector PanelSide;
	bool SideJack;
	bool Second;
	protected bool m_bSocket;
	protected float m_fTravel;
	protected bool m_bPull;
	protected bool m_bCaptive;
	protected vector m_vAcross;
	protected ResourceName m_sPlug;
	protected ResourceName m_sPrefab;

	//------------------------------------------------------------------------------------------------
	protected bool FindSocket(IEntity item, GRAY_AudioSocket jack, int model)
	{
		if (jack)
		{
			m_sPlug = jack.Plug;
			return jack.Pose(item, m_aFace);
		}
		if (GRAY_LeadOutlet.Bone(item, "i_audio", m_aFace))
			return true;
		if (model == GRAY_RadioHardware.R148)
		{
			// The R-148 has a captive cord. Its disconnect is on the lead, not a U-229.
			GRAY_LeadOutlet.Face("-0.0529 0.2406 0.00765", vector.Up, m_aFace);
			m_sPlug = "{9687735D7BD4A5F5}Assets/Items/Equipment/Radios/CommsWear/Boot_12.xob";
			m_bCaptive = true;
			return true;
		}
		if (model == GRAY_RadioHardware.PRC68)
		{
			GRAY_LeadOutlet.Face("0.025 0.220 0", vector.Up, m_aFace);
			m_sPlug = GRAY_LeadOutlet.U229;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void Bind(IEntity item, SCR_RadioComponent gadget, ResourceName prefab)
	{
		m_Radio = item;
		m_Gadget = gadget;
		m_sPrefab = prefab;
		if (!item || !gadget)
			return;
		GRAY_AudioSocket jack;
		if (gadget.m_GRAYRadioKit)
			jack = gadget.m_GRAYRadioKit.Audio;
		BaseRadioComponent radio = gadget.GetRadioComponent();
		int model;
		if (!jack && radio && radio.TransceiversCount())
			model = GRAY_RadioHardware.Resolve(radio.GetTransceiver(0));
		m_bSocket = FindSocket(item, jack, model);
	}

	//------------------------------------------------------------------------------------------------
	//! Stowed equipment is private in multiplayer. Read its public mesh, authored
	//! audio socket and stock antenna once. Never instantiate the radio prefab.
	protected IEntity CaseMesh(IEntity mount, IEntitySource source)
	{
		IEntityComponentSource mesh = SCR_BaseContainerTools.FindComponentSource(source, "MeshObject");
		ResourceName model;
		if (!mesh || !mesh.Get("Object", model))
			return null;
		return GRAY_LeadOutlet.Part(mount, model);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayAntenna(IEntitySource source)
	{
		IEntityComponentSource storage = SCR_BaseContainerTools.FindComponentSource(source, SCR_EquipmentStorageComponent);
		if (!storage)
			return;
		BaseContainerList slots = storage.GetObjectArray("InitialStorageSlots");
		if (!slots)
			return;
		for (int i = 0; i < slots.Count(); i++)
		{
			BaseContainer slot = slots.Get(i);
			ResourceName antenna;
			if (!slot || slot.GetName() != "Antenna" || !slot.Get("Prefab", antenna) || antenna.IsEmpty())
				continue;
			m_Antenna = CaseMesh(m_Shell, SCR_BaseContainerTools.FindEntitySource(Resource.Load(antenna)));
			if (!m_Antenna)
				return;
			vector pose[4], angles, offset;
			slot.Get("Angles", angles);
			slot.Get("Offset", offset);
			Math3D.AnglesToMatrix(angles, pose);
			pose[3] = offset;
			m_Antenna.SetLocalTransform(pose);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DisplayCase(IEntity mount)
	{
		if (m_sPrefab.IsEmpty())
			return;
		Resource resource = Resource.Load(m_sPrefab);
		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(resource);
		IEntityComponentSource gadget = SCR_BaseContainerTools.FindComponentSource(source, SCR_RadioComponent);
		if (!gadget)
			return;
		m_Shell = CaseMesh(mount, source);
		if (!m_Shell)
			return;
		ref GRAY_AudioSocket jack;
		BaseContainer kit = gadget.GetObject("m_GRAYRadioKit");
		if (kit)
		{
			BaseContainer audio = kit.GetObject("Audio");
			if (audio)
				jack = GRAY_AudioSocket.Cast(BaseContainerTools.CreateInstanceFromContainer(audio));
		}
		m_bSocket = FindSocket(m_Shell, jack, GRAY_RadioHardware.Match(m_sPrefab));
		if (!m_bSocket)
		{
			delete m_Shell;
			return;
		}
		DisplayAntenna(source);
	}

	//------------------------------------------------------------------------------------------------
	protected void Stow(IEntity mount)
	{
		if (!m_Radio)
			DisplayCase(mount);
		else if (m_bSocket && m_Gadget.GetType() != EGadgetType.RADIO_BACKPACK)
			m_Shell = GRAY_LeadOutlet.Visual(mount, m_Radio.GetVObject());
		if (!m_Shell)
			return;
		vector pose[4];
		if (Second)
			Math3D.AnglesToMatrix("27 0 10", pose);
		else
			Math3D.AnglesToMatrix("-27 0 -10", pose);
		// Size the pocket, never the receiver. Keep the controls above its lip.
		vector low, high;
		m_Shell.GetBounds(low, high);
		float width = high[0] - low[0];
		float across = Math.Max(0.046, high[0] - m_aFace[3][0] + 0.014);
		if (Second)
			across = -Math.Max(0.046, m_aFace[3][0] - low[0] + 0.014);
		float forward = Math.Max(0.046, high[2] - m_aFace[3][2] + 0.028);
		m_vAcross = Vector(across, 0, forward) * (1.0 / 0.078);
		float scale = Math.Clamp(width / 0.072, 0.92, 2.09);
		float padding = GRAY_WornHeadset.Padding(mount.GetParent());
		pose[3] = Webbing.Mount(scale, padding);
		m_Pocket = GRAY_LeadOutlet.Part(mount, POCKET);
		if (m_Pocket)
		{
			vector fit[4];
			for (int i = 0; i < 3; i++)
				fit[i] = pose[i] * scale;
			fit[3] = pose[3];
			m_Pocket.SetLocalTransform(fit);
			m_Pocket.Update();
		}
		float inset = 0.0042;
		if (m_aFace[3][1] > 0)
			inset = Math.Max(inset, 0.1055 * scale + 0.036 - m_aFace[3][1]);
		pose[3] = pose[3] + pose[1] * inset;
		m_Shell.SetLocalTransform(pose);
		if (!m_Radio)
			return;
		GRAY_RadioSocketComponent socket = GRAY_RadioSocketComponent.Cast(m_Radio.FindComponent(GRAY_RadioSocketComponent));
		if (!socket)
			return;
		IEntity whip = socket.Part();
		if (whip && whip.GetParent() == m_Radio)
		{
			m_Antenna = GRAY_LeadOutlet.Visual(m_Shell, whip.GetVObject());
			if (m_Antenna)
			{
				whip.GetLocalTransform(pose);
				m_Antenna.SetLocalTransform(pose);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void Present(IEntity mount, bool direct, bool insert)
	{
		Release();
		m_bDirect = direct;
		m_fTravel = 0;
		m_bPull = false;
		IEntity parent = m_Radio;
		if (!direct)
		{
			Stow(mount);
			parent = m_Shell;
		}
		m_vTail = vector.Zero;
		if (!parent || !m_bSocket || m_sPlug.IsEmpty())
			return;
		m_Plug = GRAY_LeadOutlet.Part(parent, m_sPlug);
		if (!m_Plug)
			return;
		vector pin[4];
		if (GRAY_LeadOutlet.Bone(m_Plug, "i_cable", pin))
			m_vTail = pin[3] - pin[2] * 0.001;
		if (insert && !m_bCaptive)
			m_fTravel = 1;
		vector entry[4];
		GRAY_PlugMotion.Pose(m_aFace, m_fTravel, GRAY_LeadOutlet.Locking(m_sPlug), entry);
		m_Plug.SetLocalTransform(entry);
	}

	//------------------------------------------------------------------------------------------------
	bool Seated()
	{
		return m_Plug && m_fTravel <= 0.5;
	}

	//------------------------------------------------------------------------------------------------
	bool Moving()
	{
		if (m_bPull)
			return m_fTravel < 1;
		return m_fTravel > 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Pull()
	{
		m_bPull = m_Plug != null && !m_bCaptive;
		return m_bPull;
	}

	//------------------------------------------------------------------------------------------------
	void Point(IEntity mount, float dt, out vector start, out vector exit)
	{
		// A hidden pack or third party radio without a declared socket routes under the webbing.
		PanelSide = vector.Zero;
		start = "-0.158 0.001 0.087";
		exit = "-0.032 0.010 0.007";
		if (Second)
		{
			start[0] = -start[0];
			exit[0] = -exit[0];
		}
		IEntity item = m_Shell;
		if (m_bDirect)
			item = m_Radio;
		if (!m_bSocket || !item || item.IsDeleted())
			return;
		vector pose[4], face[4];
		if (m_bDirect)
		{
			vector world[4], base[4];
			item.GetWorldTransform(world);
			mount.GetWorldTransform(base);
			Math3D.MatrixInvMultiply4(base, world, pose);
			if (pose[3].LengthSq() > 2.25)
				return;
		}
		else
			item.GetLocalTransform(pose);

		Math3D.MatrixMultiply4(pose, m_aFace, face);
		SideJack = Math.AbsFloat(m_aFace[2][1]) < 0.25;
		if (SideJack)
			PanelSide = -pose[1];
		else if (m_aFace[2][1] > 0.9)
		{
			// An upright set in webbing pays out over the front lip. In hand
			// use the nearest outside edge, leaving the keypad free.
			PanelSide = m_vAcross.Multiply3(pose);
			if (m_bDirect)
			{
				PanelSide = -pose[0];
				if (m_aFace[3][0] > 0.003)
					PanelSide = pose[0];
			}
		}
		start = face[3] + m_vTail.Multiply3(face);
		exit = face[2] * 0.026;
		if (!m_Plug || (!m_bPull && m_fTravel <= 0))
			return;
		if (m_bPull)
			m_fTravel = Math.Min(1, m_fTravel + dt / GRAY_PlugMotion.REMOVE);
		else
			m_fTravel = Math.Max(0, m_fTravel - dt / GRAY_PlugMotion.INSERT);
		vector plug[4];
		float travel = GRAY_PlugMotion.Pose(m_aFace, m_fTravel, GRAY_LeadOutlet.Locking(m_sPlug), plug);
		m_Plug.SetLocalTransform(plug);
		start += face[2] * travel;
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		if (m_Plug)
			delete m_Plug;
		if (m_Antenna)
			delete m_Antenna;
		if (m_Shell)
			delete m_Shell;
		if (m_Pocket)
			delete m_Pocket;
	}
}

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

	[Attribute("0 0 0", UIWidgets.Coords, "Optional plug local Y in radio coordinates at the locked detent")]
	vector KeyUp;

	[Attribute("", UIWidgets.ResourceNamePicker, "Optional plug with an i_cable tail and +Z pointing away from the set", "xob")]
	ResourceName Plug;

	[Attribute("", UIWidgets.EditBox, "Optional tethered cover joint")]
	string CapJoint;

	[Attribute("0 0 0", UIWidgets.Coords, "Arm from tether anchor to cover joint in bind axes (metres)")]
	vector CapArm;

	[Attribute("0", UIWidgets.EditBox, "Open angle about the cover joint's local Z (degrees)")]
	float CapSwing;

	//------------------------------------------------------------------------------------------------
	bool Pose(IEntity item, out vector face[4])
	{
		if (!Joint.IsEmpty())
			return GRAY_LeadOutlet.Bone(item, Joint, face);
		if (Direction.LengthSq() < 0.01)
			return false;
		vector axis = Direction.Normalized();
		if ((axis * KeyUp).LengthSq() > 0.0001)
		{
			Math3D.DirectionAndUpMatrix(axis, KeyUp.Normalized(), face);
			face[3] = Offset;
		}
		else
			GRAY_LeadOutlet.Face(Offset, Direction, face);
		return true;
	}
}

//! The inventory owns the only visible receiver, including any pouch attachments.
class GRAY_WornRadio
{
	protected IEntity m_Radio;
	protected IEntity m_Plug;
	protected ref GRAY_AudioSocket m_Cover;
	protected TNodeId m_CapBone = -1;
	protected float m_fOpen;
	protected vector m_aFace[4];
	protected vector m_vTail;
	protected vector m_vAxis;
	protected bool m_bDirect;
	ref GRAY_LeadWebbing Webbing;
	bool Second;
	protected bool m_bSocket;
	protected float m_fTravel;
	protected bool m_bPull;
	protected bool m_bCaptive;
	protected ResourceName m_sPlug;

	//------------------------------------------------------------------------------------------------
	protected bool FindSocket(IEntity item, GRAY_AudioSocket jack, int model)
	{
		if (jack)
		{
			if (!jack.CapJoint.IsEmpty())
				m_Cover = jack;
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
	void Bind(IEntity item, SCR_RadioComponent gadget)
	{
		m_Radio = item;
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
	// Rotate about the tether anchor, not the cap centre. The last part
	// of withdrawal leaves room for the cap to swing across the jack.
	protected void Cover(float open)
	{
		if (m_CapBone == -1 || open == m_fOpen || !m_Plug)
			return;
		IEntity item = m_Plug.GetParent();
		if (!item || !item.GetAnimation())
			return;
		float angle = open * m_Cover.CapSwing * Math.DEG2RAD;
		float c = Math.Cos(angle);
		float s = Math.Sin(angle);
		vector delta[4];
		delta[0] = Vector(c, s, 0);
		delta[1] = Vector(-s, c, 0);
		delta[2] = "0 0 1";
		delta[3] = m_Cover.CapArm.Multiply3(delta) - m_Cover.CapArm;
		item.GetAnimation().SetBoneMatrix(item, m_CapBone, delta);
		m_fOpen = open;
	}

	//------------------------------------------------------------------------------------------------
	protected void PlacePlug(out vector pose[4])
	{
		if (m_CapBone != -1)
			Cover(GRAY_PlugMotion.Ease((1 - m_fTravel) / 0.28));
		GRAY_PlugMotion.Pose(m_aFace, m_fTravel, GRAY_LeadOutlet.Locking(m_sPlug), pose);
		m_Plug.SetLocalTransform(pose);
	}

	//------------------------------------------------------------------------------------------------
	void Present(bool direct, bool insert)
	{
		Release();
		m_bDirect = direct;
		m_fTravel = 0;
		m_bPull = false;
		IEntity parent;
		if (direct)
			parent = m_Radio;
		m_vTail = vector.Zero;
		m_vAxis = "0 0 1";
		if (!parent || !m_bSocket || m_sPlug.IsEmpty())
			return;
		m_Plug = GRAY_LeadOutlet.Part(parent, m_sPlug);
		if (!m_Plug)
			return;
		vector pin[4];
		if (GRAY_LeadOutlet.Bone(m_Plug, "i_cable", pin))
		{
			m_vTail = pin[3];
			m_vAxis = pin[2].Normalized();
		}
		if (insert && !m_bCaptive)
			m_fTravel = 1;
		if (m_Cover && parent.GetAnimation())
			m_CapBone = parent.GetAnimation().GetBoneIndex(m_Cover.CapJoint);
		vector entry[4];
		PlacePlug(entry);
	}

	//------------------------------------------------------------------------------------------------
	// Sample the native child after the hand animation, including the
	// locking motion. The plug and its tail share this transform.
	bool Tip(IEntity mount, out vector tip)
	{
		if (!m_bDirect || !m_Plug || m_Plug.IsDeleted())
			return false;
		tip = mount.CoordToLocal(m_Plug.CoordToParent(m_vTail));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// A turn about the cable axis can leave the tip stationary.
	bool Turned(IEntity mount, vector key)
	{
		if (!m_bDirect || !m_Plug || m_Plug.IsDeleted() || key == vector.Zero)
			return false;
		vector frame[4];
		mount.GetWorldTransform(frame);
		return vector.DistanceSq(m_Plug.GetTransformAxis(0).InvMultiply3(frame).Normalized(), key) > 0.0004;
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
	void Point(IEntity mount, float dt, out vector start, out vector exit, GRAY_LeadPath path = null)
	{
		// A hidden pack or third party radio without a declared socket routes under the webbing.
		start = "-0.158 0.001 0.087";
		exit = vector.Zero;
		if (Second)
			start[0] = -start[0];
		IEntity item;
		if (m_bDirect)
			item = m_Radio;
		if (!m_bSocket || !item || item.IsDeleted())
		{
			if (path)
			{
				path.Receiver = null;
				path.SocketKey = vector.Zero;
			}
			return;
		}
		vector pose[4], face[4];
		vector world[4], base[4];
		item.GetWorldTransform(world);
		mount.GetWorldTransform(base);
		Math3D.MatrixInvMultiply4(base, world, pose);
		if (pose[3].LengthSq() > 2.25)
			return;

		// Sample the moving plug itself, including its locking rotation.
		// A captive gland or a stationary socket has no extra transform.
		if (m_Plug && (m_bPull || m_fTravel > 0))
		{
			if (m_bPull)
				m_fTravel = Math.Min(1, m_fTravel + dt / GRAY_PlugMotion.REMOVE);
			else
				m_fTravel = Math.Max(0, m_fTravel - dt / GRAY_PlugMotion.INSERT);
			vector plug[4];
			PlacePlug(plug);
			Math3D.MatrixMultiply4(pose, plug, face);
		}
		else
			Math3D.MatrixMultiply4(pose, m_aFace, face);
		// The bound case is a contact surface. The first free link can move
		// in any clear direction as the set rotates or leaves its pocket.
		if (path)
		{
			if (m_bDirect && m_Plug)
				path.SocketKey = face[0].Normalized();
			else
				path.SocketKey = vector.Zero;
			if (!path.Receiver)
				path.Receiver = new GRAY_LeadCase();
			path.Receiver.Place(item, pose, 0.003, false);
		}
		start = face[3] + m_vTail.Multiply3(face);
		exit = m_vAxis.Multiply3(face).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		Cover(0);
		m_CapBone = -1;
		m_fOpen = 0;
		if (m_Plug)
			delete m_Plug;
	}
}

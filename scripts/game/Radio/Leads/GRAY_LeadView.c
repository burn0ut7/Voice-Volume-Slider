[EntityEditorProps(category: "Voice Slider/Radio")]
class GRAY_LeadViewClass : GenericEntityClass
{
}

//! One non-replicated run, expressed in vehicle or mast axes. Parenting keeps a
//! settled run on a moving vehicle without script transform or mesh updates.
class GRAY_LeadView : GenericEntity
{
	protected static const ResourceName PHONE = "{3B1EA44027E34425}Assets/Items/Equipment/Radios/RT1523/Handset_H250.xob";

	protected ref GRAY_LeadPath m_Path = new GRAY_LeadPath();
	protected ref GRAY_LeadSkin m_Skin;
	protected IEntity m_Body;
	protected IEntity m_Mount;
	protected IEntity m_Device;
	protected BaseCompartmentSlot m_Seat;
	protected GRAY_VehicleEndpoint m_Terminal;
	protected GRAY_LeadOutlet m_Port;
	protected IEntity m_Receiver;
	protected IEntity m_Housing;
	protected vector m_aPanel[4];
	protected vector m_aJack[4];
	protected IEntity m_Plug;
	protected IEntity m_Phone;
	protected string m_sContext;
	protected int m_iService;
	protected vector m_aSocket[4];
	protected vector m_vPlugTail;
	protected vector m_vRoot;
	protected vector m_vDirection;
	protected vector m_vGrip;
	protected vector m_vPhoneTail;
	protected vector m_vFloorEnd;
	protected vector m_vVelocity;
	protected vector m_vAcceleration;
	protected bool m_bVelocity;
	protected bool m_bGround;
	protected bool m_bRunning;
	protected float m_fSeatSample;
	protected bool m_bPlaced;
	protected float m_fGrip;
	protected float m_fReach;
	protected vector m_vTurn;
	protected ref GRAY_LeadTether m_Contact;
	protected ref GRAY_LeadTurn m_Recoil;
	protected ref GRAY_LeadTurn m_Return;
	protected vector m_vFreeEnd;
	protected vector m_vReelEnd;
	protected vector m_vOperator;
	protected float m_fReel;
	protected float m_fBarrel;
	protected bool m_bDesk;
	protected bool m_bWired;
	protected float m_fWithdrawal;
	protected bool m_bWithdrawing;
	protected SCR_VoNComponent m_Wearer;
	protected CharacterControllerComponent m_Controller;
	protected GRAY_LeadView m_OtherRack;
	protected ref GRAY_LeadGrip m_Arm;
	protected ref GRAY_LeadGrip m_Lowering;
	protected vector m_aHand[4];
	protected vector m_aLastGrip[4];
	protected vector m_vPhoneUp;
	protected vector m_vPhoneFace;
	protected float m_fPass = 1;

	//------------------------------------------------------------------------------------------------
	protected IEntity Part(ResourceName model, IEntity parent = null)
	{
		if (!parent)
			parent = this;
		return GRAY_LeadOutlet.Part(parent, model);
	}

	//------------------------------------------------------------------------------------------------
	bool Matches(IEntity mount, BaseCompartmentSlot seat, IEntity device, GRAY_VehicleEndpoint terminal)
	{
		if (mount != m_Mount || seat != m_Seat || device != m_Device || terminal != m_Terminal)
			return false;
		if (terminal && m_bWired != (terminal.Handset() == GRAY_EHandsetPose.HEADSET))
			return false;
		return !terminal || m_sContext == terminal.Outlet();
	}

	//------------------------------------------------------------------------------------------------
	bool Wired()
	{
		return m_bWired;
	}

	//------------------------------------------------------------------------------------------------
	bool Bind(int service, IEntity body, IEntity mount, BaseCompartmentSlot seat, IEntity device, GRAY_VehicleEndpoint terminal)
	{
		m_Body = body;
		m_Mount = mount;
		m_Seat = seat;
		m_Device = device;
		m_Terminal = terminal;
		m_iService = service;
		m_bDesk = service == GRAY_ELead.RACK && mount.FindComponent(GRAY_HandsetRack) != null;
		m_bWired = terminal && terminal.Handset() == GRAY_EHandsetPose.HEADSET;
		if (m_bWired || service == GRAY_ELead.HEADSET)
			m_Wearer = GRAY_AudioLead.Wearer(body);
		if (terminal)
			m_sContext = terminal.Outlet();

		mount.AddChild(this, -1, EAddChildFlags.AUTO_TRANSFORM);
		if (GetParent() != mount || !Locate())
			return false;

		vector pin[4];
		if (service != GRAY_ELead.FEED)
		{
			m_Plug = Part(GRAY_LeadOutlet.U229);
			if (!GRAY_LeadOutlet.Bone(m_Plug, "i_cable", pin))
				return false;
			m_vPlugTail = pin[3];
		}
		if (!m_bWired && (m_bDesk || (terminal && terminal.m_bRack)))
		{
			m_Phone = Part(PHONE);
			if (!GRAY_LeadOutlet.Bone(m_Phone, "i_cable", pin))
				return false;
			m_vPhoneTail = pin[3];
			m_Skin = new GRAY_LeadCoil();
		}
		else if (m_Seat && m_Wearer)
		{
			GRAY_WearTube harness = new GRAY_WearTube();
			harness.Seated = true;
			m_Skin = harness;
		}
		else
		{
			GRAY_LeadTube tube = new GRAY_LeadTube();
			if (service == GRAY_ELead.FEED)
				tube.Radius = 0.005;
			else
				tube.Radius = 0.0024;
			m_Skin = tube;
		}
		if (!m_Skin.Bind(this))
			return false;
		float radius = 0.006;
		if (m_Phone)
			radius = 0.014;
		m_Path.Contacts = new GRAY_LeadContacts(mount, body, vector.Zero, radius);
		SetFlags(EntityFlags.ACTIVE);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Locate()
	{
		if (m_bDesk && m_bWired)
			return GRAY_HandsetRack.UpperJack(m_Mount, m_aSocket);
		if (m_bDesk)
			return GRAY_LeadOutlet.Bone(m_Mount, "i_audio", m_aSocket);
		if (m_iService == GRAY_ELead.FEED)
		{
			GRAY_GroundAntenna mast = GRAY_GroundAntenna.Of(m_Mount);
			if (!mast)
				return false;
			m_fReach = mast.Reach();
			if (!GRAY_LeadOutlet.Mast(m_Mount, m_aSocket, m_fBarrel))
				return false;
			if (mast.FeedCover[0] > 0)
				m_Path.Cover = new GRAY_LeadCover(m_aSocket[3], mast.FeedCover);
			return true;
		}

		if (!m_sContext.IsEmpty())
		{
			ActionsManagerComponent manager = ActionsManagerComponent.Cast(m_Mount.FindComponent(ActionsManagerComponent));
			if (!manager || !manager.GetContext(m_sContext))
				return false;
			vector point = m_Mount.CoordToLocal(manager.GetContext(m_sContext).GetOrigin());
			vector outwards = "1 0 0";
			if (point[0] < 0)
				outwards = "-1 0 0";
			if (Math.AbsFloat(point[2]) > 1.8 && Math.AbsFloat(point[0]) < 0.95)
				outwards = Vector(0, 0, point[2]).Normalized();
			if (m_iService == GRAY_ELead.SECOND)
				point[1] = point[1] - 0.17;
			GRAY_LeadOutlet.Face(point, outwards, m_aSocket);
			return true;
		}
		if (!m_Seat)
			return false;
		m_Port = GRAY_LeadOutlet.Find(m_Mount, m_iService, m_Seat);
		if (m_Port && m_Port.Cradle)
			m_Port.Cradle.Init(m_Mount);
		// An equipped vehicle supplies its own audio jack. Never create a
		// second radio over an installed set, or mistake our local shell for one.
		if (m_iService == GRAY_ELead.RACK && (!m_Port || !m_Port.Receiver.IsEmpty()))
		{
			for (IEntity child = m_Mount.GetChildren(); child; child = child.GetSibling())
			{
				if (child != this && child != m_Body && GRAY_LeadOutlet.SocketOn(child, "i_audio", m_Mount, m_aSocket))
				{
					m_Receiver = child;
					return true;
				}
			}
		}
		if (m_Port)
		{
			m_Port.Socket.Init(m_Mount);
			if (m_Port.Receiver.IsEmpty())
				return true;
			m_Housing = Part(m_Port.Receiver);
			if (!GRAY_LeadOutlet.Bone(m_Housing, "i_audio", m_aJack))
				return false;
			if (m_Port.Supports)
			{
				vector identity[4];
				Math3D.MatrixIdentity4(identity);
				foreach (ResourceName mesh : m_Port.Supports)
				{
					IEntity bracket = Part(mesh, m_Housing);
					if (bracket)
						bracket.SetLocalTransform(identity);
				}
			}
			return true;
		}
		GRAY_LeadOutlet.SeatJack(m_Mount, m_Seat, m_iService, m_aSocket);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Head bone axes in Reforger point left, up and back. Choose the ear facing the jack.
	protected bool Earpiece(vector start, out vector end, out vector exit)
	{
		if (m_Seat && m_Wearer && !m_Path.Torso)
			m_Path.Torso = new GRAY_LeadTorso();
		if (m_Wearer && m_Wearer.GRAY_AudioExit(m_Mount, end, exit, m_Path.Torso, start))
			return true;
		m_Path.Torso = null;
		vector head[4];
		if (!GRAY_LeadOutlet.SocketOn(m_Body, "Head", m_Mount, head))
			return false;
		vector side = head[0];
		if (vector.Dot(start - head[3], side) < 0)
			side = -side;
		end = head[3] + head[1] * 0.068 + side * 0.089;
		exit = side * 0.019 - head[1] * 0.045;
		vector arm[4];
		string bone = "LeftArm";
		if (vector.Dot(side, head[0]) < 0)
			bone = "RightArm";
		if (GRAY_LeadOutlet.SocketOn(m_Body, bone, m_Mount, arm))
			m_Path.Shoulder(arm[3] - start, arm[1], (side + head[2]).Normalized());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Feed(out vector end, out vector exit)
	{
		vector pin[4];
		if (m_Device && (m_Device.GetFlags() & EntityFlags.VISIBLE) && vector.DistanceSq(m_Body.GetOrigin(), m_Device.GetOrigin()) < 4)
		{
			if (GRAY_LeadOutlet.SocketOn(m_Device, "i_antenna", m_Mount, pin) || GRAY_LeadOutlet.SocketOn(m_Device, "i_rf", m_Mount, pin))
			{
				end = pin[3];
				exit = pin[1] * 0.052;
				return true;
			}
			GRAY_RadioSocketComponent socket = GRAY_RadioSocketComponent.Cast(m_Device.FindComponent(GRAY_RadioSocketComponent));
			if (socket && socket.Part())
			{
				end = m_Mount.CoordToLocal(socket.Part().GetOrigin());
				exit = "0 0.052 0";
				return true;
			}
		}
		// Stowed sets may be hidden or outside another client's inventory stream.
		if (!GRAY_LeadOutlet.SocketOn(m_Body, "Spine3", m_Mount, pin))
			return false;
		end = pin[3] + pin[0] * 0.18 + pin[2] * 0.16;
		// Breathing can move this hidden attachment a few millimetres. Keep
		// the settled span asleep until the carrier actually shifts position.
		if (m_Path.Sleeping() && vector.DistanceSq(end, m_vRoot + m_Path.End) < 0.000064)
			return false;
		exit = pin[0] * 0.055 + pin[1] * 0.035;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void PassTo(IEntity body, GRAY_VehicleEndpoint terminal)
	{
		if (m_Body == body && m_Terminal == terminal && (body || !m_Arm))
			return;
		if (m_Lowering)
			m_Lowering.Clear();
		m_Lowering = m_Arm;
		m_Arm = null;
		if (m_Body && body && m_fGrip > 0)
		{
			Math3D.MatrixCopy(m_aHand, m_aLastGrip);
			m_fPass = 0;
		}
		m_Recoil = null;
		m_Return = null;
		if (!body && m_fGrip >= 1 && m_Contact && m_Path.Winding())
		{
			// Keep this local, immutable route after its gameplay link ends.
			m_Recoil = m_Contact.Nearby();
			if (m_Body)
				m_vOperator = m_Body.GetOrigin();
			m_vReelEnd = m_Mount.CoordToParent(m_Path.End + m_vRoot);
		}
		m_Body = body;
		m_Controller = null;
		m_Terminal = terminal;
		if (m_bWired)
			m_Wearer = GRAY_AudioLead.Wearer(body);
		m_Path.Contacts.Ignore(body);
		m_Contact = null;
		m_Path.Wake();
	}

	//------------------------------------------------------------------------------------------------
	protected void Blend(vector from[4], vector to[4], float weight, out vector result[4])
	{
		if (weight >= 1)
		{
			Math3D.MatrixCopy(to, result);
			return;
		}
		GRAY_LeadGrip.RotateGrip(from, to, weight, result);
		result[3] = vector.Lerp(from[3], to[3], weight) + vector.Up * (Math.Min(0.32, vector.Distance(from[3], to[3]) * 0.4) * weight * (1 - weight));
		if (m_Path.Ledge)
			result[3] = m_vRoot + m_Path.Ledge.Carry(from[3] - m_vRoot, to[3] - m_vRoot, result[3] - m_vRoot, weight);
	}

	//------------------------------------------------------------------------------------------------
	//! The plug pulls free at the handset. The loose end runs back down the
	//! original winding. The handset takes the short way around the post.
	protected void Retract(vector start, vector cradle[4], vector phone[4], float f)
	{
		vector home = m_Mount.CoordToParent(cradle[3]);
		vector held = m_Mount.CoordToParent(m_aHand[3]);
		if (!m_Return)
		{
			m_Return = new GRAY_LeadTurn();
			m_Return.Avoid(m_Recoil.Center, m_Recoil.Radius + 0.095, home, held);
			if (m_Return.Angle <= 0)
				m_Return.Avoid(m_vOperator, 0.41, home, held);
		}
		vector back = vector.Lerp(home, held, f);
		if (m_Return.Angle > 0)
			back = m_Return.Point(home, held, f);
		// Let it drop below the line of sight as the hand opens. The
		// operator can be between the rack and the hand on the last lap.
		back -= vector.Up * (1.16 * f * f * (1 - f));
		phone[3] = m_Mount.CoordToLocal(back);

		// The loose end recoils ahead of the heavier receiver.
		float spring = Math.Max(0, 1 - (1 - m_fGrip) * 1.36);
		m_fReel = spring * spring * (3 - 2 * spring);
		vector tip = m_Recoil.Point(m_Mount.CoordToParent(start), m_vReelEnd, m_fReel);
		m_vFreeEnd = m_Mount.CoordToLocal(tip);
		float blend = Math.Clamp(1 - m_fReel * m_Recoil.Length / 0.28, 0, 1);
		m_vFreeEnd += (cradle[3] + m_vPhoneTail.Multiply3(cradle) - start) * blend;
	}

	//------------------------------------------------------------------------------------------------
	//! Both sets can belong to one operator in a command vehicle. The
	//! second handset only rises when keyed and takes the arm for that call.
	void Pair(GRAY_LeadView other)
	{
		m_OtherRack = other;
		if (other)
			other.m_OtherRack = this;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Raised()
	{
		return m_Terminal && m_Terminal.Handset() == GRAY_EHandsetPose.HELD;
	}

	//------------------------------------------------------------------------------------------------
	protected void YieldGrip()
	{
		if (m_Arm)
			m_Arm.Clear();
		m_Arm = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void DeskPose(out vector phone[4])
	{
		// Rest the two unequal cups diagonally on the case with the handle up.
		Math3D.DirectionAndUpMatrix("0.090371 -0.993896 -0.063278", "-0.814152 -0.110322 0.570075", phone);
		phone[3] = "0.001 0.081 -0.058";
	}

	//------------------------------------------------------------------------------------------------
	protected bool Handset(float dt, vector start, out vector end, out vector exit)
	{
		vector phone[4];
		if (m_bDesk)
			DeskPose(phone);
		else if (m_Port && m_Port.Cradle)
			m_Port.Cradle.GetModelTransform(phone);
		else
		{
			Math3D.MatrixCopy(m_aSocket, phone);
			phone[3] = m_aSocket[3] - phone[0] * 0.097 + phone[1] * 0.072 + phone[2] * 0.057;
		}

		// Desk changes commit in PassTo. A terminal can disappear a frame
		// earlier, while the arm and the last turn still belong to its holder.
		bool held = m_Body && (m_bDesk || Raised());
		if (held && m_iService == GRAY_ELead.RACK && m_OtherRack && m_OtherRack.Raised())
			held = false;
		if (held)
		{
			// The engine may still be slinging a rifle. Wait for the hand
			// before lifting the phone or applying an additive arm pose.
			if (!m_Controller)
				m_Controller = CharacterControllerComponent.Cast(m_Body.FindComponent(CharacterControllerComponent));
			held = m_Controller && !m_Controller.GetCurrentItemInHands() && !m_Controller.IsGadgetInHands() && m_Body.GetAnimation() != null;
		}
		if (m_Lowering && !m_Lowering.Lower(dt))
			m_Lowering = null;
		if (held)
		{
			if (!m_Arm)
			{
				if (m_OtherRack)
					m_OtherRack.YieldGrip();
				m_Arm = new GRAY_LeadGrip(m_Body);
				if (m_bDesk && m_Controller.GetStance() != ECharacterStance.PRONE)
				{
					if (m_fPass < 1)
						m_Arm.Reach(m_Mount, m_aLastGrip);
					else
						m_Arm.Reach(m_Mount, phone);
				}
			}
			m_fGrip = Math.Min(1, m_fGrip + dt / 0.334);
		}
		else
		{
			if (m_Arm && !m_Arm.Lower(dt))
				m_Arm = null;
			float speed = 3.3;
			if (m_Recoil)
				speed = 2.35;
			m_fGrip = Math.Max(0, m_fGrip - dt * speed);
			if (!m_fGrip)
			{
				m_fPass = 1;
				m_Recoil = null;
				m_Return = null;
			}
		}
		if (m_fGrip > 0)
		{
			if (held)
			{
				m_Arm.Pose(dt);
				vector aim[4];
				if (!m_Arm.SocketPose(m_Mount, aim))
					return false;
				if (m_fPass < 1)
				{
					m_fPass = Math.Min(1, m_fPass + dt * 3.6);
					Blend(m_aLastGrip, aim, m_fPass * m_fPass * (3 - 2 * m_fPass), m_aHand);
				}
				else
					Math3D.MatrixCopy(aim, m_aHand);
			}
			float phase = m_fGrip;
			if (held && m_Arm && m_bDesk && m_fGrip < 1 && m_fPass >= 1)
				phase = m_Arm.Approach(m_Mount, phone[3], m_aHand, phase);
			float f = phase * phase * (3 - 2 * phase);
			vector cradle[4];
			Math3D.MatrixCopy(phone, cradle);
			Blend(cradle, m_aHand, f, phone);
			if (m_Recoil)
				Retract(start, cradle, phone, f);
		}
		end = phone[3] + m_vPhoneTail.Multiply3(phone);
		exit = -phone[1] * 0.038;
		if (m_Recoil)
		{
			end = m_vFreeEnd;
			exit *= Math.Clamp(1 - m_fReel * 5, 0, 1);
		}
		// Only animate through mount space for pickup, passing or return.
		// Keep drawing the cable to the animated socket while the hand owns the phone.
		if (held && m_Arm && m_fGrip >= 1 && m_fPass >= 1 && m_Arm.Attach(m_Phone))
			return true;
		if (m_Phone.GetParent() != this)
		{
			IEntity parent = m_Phone.GetParent();
			if (parent)
				parent.RemoveChild(m_Phone, true);
			AddChild(m_Phone, -1, EAddChildFlags.AUTO_TRANSFORM);
			m_vPhoneUp = vector.Zero;
		}
		phone[3] = phone[3] - start;
		if (!m_bPlaced || vector.DistanceSq(phone[3], m_vGrip) > 0.000001 || vector.Dot(phone[1], m_vPhoneUp) < 0.99998 || vector.Dot(phone[2], m_vPhoneFace) < 0.99998)
		{
			m_Phone.SetLocalTransform(phone);
			m_vGrip = phone[3];
			m_vPhoneUp = phone[1];
			m_vPhoneFace = phone[2];
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected vector Force(float dt)
	{
		vector frame[4];
		m_Mount.GetWorldTransform(frame);
		vector gravity = "0 -9.81 0";
		Physics chassis = m_Mount.GetPhysics();
		if (!chassis || m_iService == GRAY_ELead.FEED)
			return gravity.InvMultiply3(frame);
		vector velocity = chassis.GetVelocity();
		if (m_bVelocity && dt > 0.001)
		{
			vector acceleration = (velocity - m_vVelocity) / dt;
			float strength = acceleration.Length();
			if (strength > 12)
				acceleration *= 12 / strength;
			m_vAcceleration = vector.Lerp(m_vAcceleration, acceleration, Math.Min(1, dt * 8));
		}
		m_bVelocity = true;
		m_vVelocity = velocity;
		return (gravity - m_vAcceleration).InvMultiply3(frame);
	}

	//------------------------------------------------------------------------------------------------
	void InsertPlug()
	{
		m_fWithdrawal = 1;
		m_bWithdrawing = false;
		m_Path.Wake();
		Run(true);
	}

	//------------------------------------------------------------------------------------------------
	void ResumePlug()
	{
		if (!m_bWithdrawing)
			return;
		m_bWithdrawing = false;
		m_Path.Wake();
		Run(true);
	}

	//------------------------------------------------------------------------------------------------
	bool WithdrawPlug()
	{
		if (!m_Body || !m_Plug || m_fWithdrawal >= 1)
			return false;
		m_bWithdrawing = true;
		m_Path.Wake();
		Run(true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool MovingPlug()
	{
		if (m_bWithdrawing)
			return m_fWithdrawal < 1;
		return m_fWithdrawal > 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Step(float dt)
	{
		if (m_Receiver)
			GRAY_LeadOutlet.SocketOn(m_Receiver, "i_audio", m_Mount, m_aSocket);
		else if (m_Housing)
		{
			m_Port.Socket.GetModelTransform(m_aPanel);
			Math3D.MatrixMultiply4(m_aPanel, m_aJack, m_aSocket);
		}
		else if (m_Port)
			m_Port.Socket.GetModelTransform(m_aSocket);

		bool moving = MovingPlug();
		if (moving)
		{
			if (m_bWithdrawing)
				m_fWithdrawal = Math.Min(1, m_fWithdrawal + dt / GRAY_PlugMotion.REMOVE);
			else
				m_fWithdrawal = Math.Max(0, m_fWithdrawal - dt / GRAY_PlugMotion.INSERT);
			m_Path.Wake();
		}
		vector plug[4];
		GRAY_PlugMotion.Pose(m_aSocket, m_fWithdrawal, true, plug);
		vector start = plug[3] + m_vPlugTail.Multiply3(plug);
		vector end, exit;
		float rest = 0.65;
		float travel = 0.36;
		if (m_iService == GRAY_ELead.FEED)
		{
			if (!Feed(end, exit))
				return;
		}
		else if (GRAY_LeadCoil.Cast(m_Skin))
		{
			// A child can vanish with its previous wearer between two checks.
			if (!m_Phone)
			{
				m_Phone = Part(PHONE);
				if (!m_Phone)
					return;
				m_vPhoneUp = vector.Zero;
			}
			if (!Handset(dt, start, end, exit))
				return;
			rest = 0.42;
			travel = 1.33;
		}
		else if (!Earpiece(start, end, exit))
			return;
		else if (!m_sContext.IsEmpty())
			rest = 1.45;

		if (m_Port && m_Port.Slack > 0)
			rest = m_Port.Slack;
		if (moving || !m_bPlaced || vector.DistanceSq(start, m_vRoot) > 0.000001 || vector.Dot(m_vDirection, m_aSocket[2]) < 0.99998)
		{
			m_vRoot = start;
			m_vDirection = m_aSocket[2];
			m_Path.Contacts.Origin = start;
			if (m_bDesk)
				m_Path.Ledge = GRAY_LeadLedge.Find(m_Mount, start);
			vector local[4];
			Math3D.MatrixIdentity4(local);
			local[3] = start;
			SetLocalTransform(local);
			if (m_Plug)
			{
				Math3D.MatrixCopy(plug, local);
				local[3] = plug[3] - start;
				m_Plug.SetLocalTransform(local);
			}
			if (m_Housing)
			{
				m_aPanel[3] = m_aPanel[3] - start;
				m_Housing.SetLocalTransform(m_aPanel);
				m_Path.Contacts.CaseAt(m_Housing, m_aPanel, true);
			}
			else if (m_bDesk || m_Receiver)
			{
				Math3D.MatrixIdentity4(local);
				IEntity radio = m_Mount;
				if (m_Receiver)
				{
					radio = m_Receiver;
					m_Receiver.GetLocalTransform(local);
				}
				local[3] = local[3] - start;
				m_Path.Contacts.CaseAt(radio, local, m_bDesk);
			}
			m_bPlaced = true;
		}
		vector tail = m_aSocket[2] * 0.042;
		vector state;
		bool exterior = m_bDesk || !m_sContext.IsEmpty() || m_iService == GRAY_ELead.FEED;
		if (exterior && (!m_Phone || m_fGrip > 0.1) && m_Body)
		{
			if (!m_Contact)
				m_Contact = new GRAY_LeadTether(m_Mount, m_Body, m_fBarrel, true);
			state = m_Contact.Follow(GetWorld(), m_Mount.CoordToParent(start), m_Mount.CoordToParent(end), m_vTurn);
		}
		else
			m_Contact = null;
		GRAY_LeadTurn near;
		if (m_Contact)
			near = m_Contact.Nearby();
		else if (m_Recoil)
		{
			near = m_Recoil;
			float through = m_Recoil.Progress(m_fReel);
			if (through > 0)
				state = m_Recoil.State(through);
		}
		float radius = 0.0048;
		if (m_Phone)
			radius = 0.00355;
		float span = m_Path.Route(this, state, end - start, tail, radius, m_Phone != null, near);
		if (m_iService == GRAY_ELead.FEED)
		{
			rest = Math.Min(m_fReach - 0.15, Math.Max(1.6, span + 0.62));
			if (!m_bGround || vector.DistanceSq(m_vFloorEnd, end) > 0.01)
			{
				m_Path.Ground(m_Mount, start, end);
				m_vFloorEnd = end;
				m_bGround = true;
			}
		}
		if (m_Path.Advance(vector.Zero, end - start, tail, exit, Force(dt), rest, dt, travel))
			m_Skin.Draw(m_Path);
	}

	//------------------------------------------------------------------------------------------------
	protected void Run(bool active)
	{
		if (m_bRunning == active)
			return;
		m_bRunning = active;
		m_fSeatSample = 0;
		if (active)
			SetEventMask(EntityEvent.POSTFRAME);
		else
			ClearEventMask(EntityEvent.POSTFRAME);
	}

	//------------------------------------------------------------------------------------------------
	void Check(bool close, vector turn)
	{
		if (m_vTurn != turn)
		{
			m_vTurn = turn;
			m_bGround = false;
			m_Path.Wake();
		}
		m_Path.Contacts.Close = close;
		if (m_Path.Ledge && m_Path.Ledge.Changed(m_Mount))
		{
			m_Path.Ledge = GRAY_LeadLedge.Find(m_Mount, m_vRoot);
			m_Path.Wake();
		}
		if (m_Path.Contacts.Changed())
			m_Path.Wake();
		if (!m_bRunning)
		{
			float elapsed = 0.09;
			if (close)
				elapsed = GRAY_LeadPath.STEP;
			Step(elapsed);
		}
		Run(close && (MovingPlug() || m_Arm || m_Lowering || !m_Path.Sleeping()));
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (!m_Mount || (!m_bDesk && (!m_Body || (m_iService != GRAY_ELead.FEED && !m_Terminal))))
		{
			Run(false);
			return;
		}
		if (m_Seat && m_Wearer)
		{
			m_fSeatSample += timeSlice;
			if (m_fSeatSample < GRAY_LeadPath.STEP)
				return;
			timeSlice = m_fSeatSample;
			m_fSeatSample = 0;
		}
		Step(timeSlice);
		if (!MovingPlug() && !m_Arm && !m_Lowering && m_Path.Sleeping())
			Run(false);
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		Run(false);
		YieldGrip();
		if (m_Lowering)
			m_Lowering.Clear();
		m_Path.ClearRoute();
		if (m_Housing)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Housing);
		if (m_Phone)
			delete m_Phone;
		if (m_Plug)
			delete m_Plug;
		if (m_Skin)
			m_Skin.Release();
		m_Skin = null;
	}
}

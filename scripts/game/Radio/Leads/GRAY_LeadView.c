[EntityEditorProps(category: "Voice Slider/Radio")]
class GRAY_LeadViewClass : GenericEntityClass
{
}

//! Only the plug changes sockets. The handset, fingers and existing cord
//! stay in place for the whole withdrawal, crossing and insertion.
class GRAY_HandsetPatch
{
	protected vector m_From[4];
	protected vector m_To[4];
	protected float m_fElapsed;

	void GRAY_HandsetPatch(vector start[4], vector end[4], float withdrawal)
	{
		// A reversal mid-stroke starts with the pins exactly where they were.
		m_fElapsed = 0.28 * Math.Clamp(withdrawal, 0, 1);
		Math3D.MatrixCopy(start, m_From);
		Math3D.MatrixCopy(end, m_To);
	}

	bool Advance(float dt, out vector pose[4], out float withdrawal)
	{
		m_fElapsed += dt;
		float cross = GRAY_PlugMotion.Ease((m_fElapsed - 0.28) / 0.22);
		withdrawal = Math.Clamp(Math.Min(m_fElapsed / 0.28, (0.82 - m_fElapsed) / 0.32), 0, 1);
		if (cross <= 0)
			Math3D.MatrixCopy(m_From, pose);
		else if (cross >= 1)
			Math3D.MatrixCopy(m_To, pose);
		else
		{
			GRAY_LeadGrip.RotateGrip(m_From, m_To, cross, pose);
			pose[3] = vector.Lerp(m_From[3], m_To[3], cross);
		}
		return m_fElapsed < 0.82;
	}
}

//! One non-replicated run, expressed in vehicle or mast axes. Parenting keeps a
//! settled run on a moving vehicle without script transform or mesh updates.
class GRAY_LeadView : GenericEntity
{
	static const float FULL_DISTANCE_SQ = 25;
	static const float RELEASE_DISTANCE_SQ = 196;
	static const ResourceName PHONE = "{3B1EA44027E34425}Assets/Items/Equipment/Radios/RT1523/Handset_H250.xob";

	protected ref GRAY_LeadPath m_Path = new GRAY_LeadPath();
	protected ref GRAY_LeadSkin m_Skin;
	protected IEntity m_Body;
	protected IEntity m_Host;
	protected IEntity m_Mount;
	protected IEntity m_Device;
	protected BaseCompartmentSlot m_Seat;
	protected GRAY_VehicleEndpoint m_Terminal;
	protected GRAY_LeadOutlet m_Port;
	protected GRAY_CabinPort m_Cabin;
	protected ref GRAY_MountedSet m_Rack;
	protected IEntity m_Housing;
	protected bool m_bAlternate;
	protected ref GRAY_HandsetPatch m_Patch;
	protected IEntity m_Plug;
	protected IEntity m_Phone;
	protected TNodeId m_HandsetKey = -1;
	protected bool m_bHandsetDown;
	protected string m_sContext;
	protected int m_iService;
	protected vector m_aSocket[4];
	protected vector m_vPlugTail;
	protected vector m_vPlugAxis = "0 0 1";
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
	protected bool m_bOutOfView;
	protected bool m_bWatchWrist;
	protected float m_fSampleTime;
	protected float m_fSampleCredit;
	protected float m_fHeldTime;
	protected GRAY_WearTube m_Harness;
	protected bool m_bPlaced;
	protected bool m_bSocketCurrent;
	protected bool m_bParked;
	protected float m_fGrip;
	protected float m_fReach;
	protected vector m_vTurn;
	protected ref GRAY_LeadTether m_Contact;
	protected ref GRAY_LeadSpan m_Carry;
	protected ref GRAY_LeadSpan m_ReturnPath;
	protected ref GRAY_LeadTurn m_Recoil;
	protected vector m_vReelEnd;
	protected float m_fReel;
	protected float m_fResume;
	protected float m_fBarrel;
	protected bool m_bDesk;
	protected bool m_bObserver;
	protected bool m_bWired;
	protected bool m_bHull;
	protected bool m_bReturning;
	protected bool m_bInstalled;
	protected float m_fReturnStall;
	protected GRAY_VehicleComms m_Hook;
	protected vector m_aCradle[4];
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
		if (!m_Mount || mount != m_Host || seat != m_Seat || device != m_Device || terminal != m_Terminal)
			return false;
		if (!m_Cabin && terminal && m_bWired != (terminal.Handset() == GRAY_EHandsetPose.HEADSET))
			return false;
		return !terminal || m_sContext == terminal.Outlet();
	}

	//------------------------------------------------------------------------------------------------
	bool ChangingJack()
	{
		return m_Cabin && m_bWired && m_bAlternate != m_Cabin.OtherJack();
	}

	//------------------------------------------------------------------------------------------------
	//! A socket has a full-sized hit shape only while the plug is seated.
	//! Keep the source and destination distinct until the pins actually clear.
	bool Seated()
	{
		return m_bWired && m_Plug && m_fWithdrawal <= 0.5;
	}

	//------------------------------------------------------------------------------------------------
	bool Alternate()
	{
		return m_bAlternate;
	}

	//------------------------------------------------------------------------------------------------
	bool Wired()
	{
		return m_bWired;
	}

	//------------------------------------------------------------------------------------------------
	bool Bind(int service, IEntity body, IEntity mount, BaseCompartmentSlot seat, IEntity device, GRAY_VehicleEndpoint terminal, GRAY_CabinPort cabin = null, bool wired = false)
	{
		if (m_bInstalled)
		{
			if (InUse() || m_Host != mount || m_iService != service || wired || !m_Phone || !m_Plug)
				return false;
			// Reversing an unfinished return keeps the last accepted grip.
			if (m_bReturning && m_fGrip > 0)
			{
				Math3D.MatrixCopy(m_aHand, m_aLastGrip);
				m_fPass = 0;
			}
			if (m_Lowering)
				m_Lowering.Clear();
			m_Lowering = null;
			m_bReturning = false;
			m_bPlaced = false;
			m_bSocketCurrent = false;
			m_bVelocity = false;
			m_fReturnStall = 0;
			m_Recoil = null;
			m_Path.Wake();
			if (m_Rack)
				m_Rack.Release();
			m_Rack = null;
			m_Port = null;
		}
		m_Body = body;
		m_Host = mount;
		m_Mount = mount;
		m_Seat = seat;
		m_Device = device;
		m_Terminal = terminal;
		m_iService = service;
		m_bDesk = service == GRAY_ELead.RACK && mount.FindComponent(GRAY_HandsetRack) != null;
		m_Cabin = cabin;
		if (cabin)
		{
			if (!m_bInstalled)
				m_Mount = cabin.CableFrame(wired);
			if (!m_Mount)
				return false;
			m_bWired = wired;
			m_bAlternate = cabin.OtherJack();
		}
		else
			m_bWired = terminal && terminal.Handset() == GRAY_EHandsetPose.HEADSET;
		bool phone = !m_bWired && (m_bDesk || (terminal && (terminal.m_bRack || Raised())));
		m_bObserver = phone && body && body != SCR_PlayerController.GetLocalControlledEntity();
		if (!phone && (m_bWired || service == GRAY_ELead.HEADSET))
			m_Wearer = GRAY_AudioLead.Wearer(body);
		if (terminal)
			m_sContext = terminal.Outlet();

		if (GetParent() != m_Mount)
			m_Mount.AddChild(this, -1, EAddChildFlags.AUTO_TRANSFORM);
		if (GetParent() != m_Mount || !Locate())
			return false;

		if (!m_bInstalled && !Hardware(phone))
			return false;
		BindHandsetKey(true);
		float radius = 0.006;
		if (m_Phone)
			radius = 0.014;
		// The station and the operator turn together inside the turret.
		// Use its headset contacts there. The vehicle's coarse hull closes
		// the visible turret ring and would block a lift to the ear.
		bool turretPhone = m_Cabin && service == GRAY_ELead.HEADSET && m_Mount != m_Host;
		bool checkHull = m_Phone && !m_bDesk && !turretPhone;
		m_Path.Contacts = new GRAY_LeadContacts(m_Mount, body, vector.Zero, radius, m_Harness || checkHull);
		if (checkHull)
		{
			m_Path.CableSpan = new GRAY_LeadSpan(body, false, m_bObserver);
			m_Path.CableSpan.SeedFrom(m_Carry);
		}
		if (m_bWired && m_Wearer)
			m_Wearer.GRAY_MountedPlug(this);
		SetFlags(EntityFlags.ACTIVE);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Hardware(bool phone)
	{
		vector pin[4];
		if (m_iService != GRAY_ELead.FEED)
		{
			ResourceName plug = GRAY_LeadOutlet.U229;
			if (m_Cabin)
				plug = m_Cabin.Plug(m_bWired);
			m_Plug = Part(plug);
			if (!GRAY_LeadOutlet.Bone(m_Plug, "i_cable", pin))
				return false;
			m_vPlugTail = pin[3];
			m_vPlugAxis = pin[2].Normalized();
		}
		if (phone)
		{
			m_Phone = Part(PHONE);
			if (!GRAY_LeadOutlet.Bone(m_Phone, "i_cable", pin))
				return false;
			m_vPhoneTail = pin[3];
			// An empty rack, a seated caller and a caller outside all
			// share one physical cord. Resolve its reach before binding.
			if (m_iService == GRAY_ELead.RACK && !m_bDesk && !m_bHull && m_fReach <= 0)
			{
				vector origin;
				m_fReach = GRAY_CabinRoute.Source(m_Host, origin);
			}
			GRAY_LeadCoil coil = new GRAY_LeadCoil();
			coil.Extended = m_fReach > 2.5;
			// A parked installation can become a seated run without rebuilding
			// its mesh. Enable native visibility tracking from the first draw.
			coil.Seated = m_bInstalled || m_Seat != null;
			m_Skin = coil;
		}
		else if (m_Seat && m_Wearer)
		{
			GRAY_WearTube harness = new GRAY_WearTube();
			harness.Seated = true;
			m_Skin = harness;
			m_Harness = harness;
			m_Path.Seated = true;
		}
		else
		{
			GRAY_LeadTube tube = new GRAY_LeadTube();
			if (m_iService == GRAY_ELead.FEED)
				tube.Radius = 0.005;
			else
				tube.Radius = 0.0024;
			m_Skin = tube;
		}
		return m_Skin.Bind(this);
	}

	//------------------------------------------------------------------------------------------------
	//! Build a parked hook once. The owner controls visibility and lifetime.
	//! After fitting, the resting lead needs no further work.
	bool ParkAt(IEntity mount, vector socket[4], vector cradle[4], int service = GRAY_ELead.RACK)
	{
		if (!mount || m_Mount)
			return false;
		m_Host = mount;
		m_Mount = mount;
		m_iService = service;
		m_Hook = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		m_bInstalled = m_Hook != null;
		m_bHull = service == GRAY_ELead.HEADSET;
		mount.AddChild(this, -1, EAddChildFlags.AUTO_TRANSFORM);
		if (GetParent() != mount || !Hardware(true))
			return false;
		Settle(socket, cradle);
		return true;
	}

	bool InUse()
	{
		return m_Body || m_Terminal;
	}

	// Test in cradle space even while the handset is carried. The empty
	// hook remains the same size as the receiver for the return action.
	float HookHit(vector start, vector end)
	{
		if (!m_Phone)
			return -1;
		vector low, high;
		m_Phone.GetBounds(low, high);
		return Math3D.IntersectionRayBox(start, end, low, high);
	}

	bool AtRest()
	{
		return m_bParked && !m_bReturning && !InUse();
	}

	//! The same receiver remains in the scene through lift, carry and return.
	void Settle(vector socket[4], vector cradle[4])
	{
		if (!m_Phone || !m_Plug || !m_Mount || !m_Skin)
			return;
		Math3D.MatrixCopy(socket, m_aSocket);
		Math3D.MatrixCopy(cradle, m_aCradle);
		vector local[4];
		m_vRoot = socket[3] + m_vPlugTail.Multiply3(socket);
		Math3D.MatrixIdentity4(local);
		local[3] = m_vRoot;
		SetLocalTransform(local);
		Math3D.MatrixCopy(socket, local);
		local[3] = socket[3] - m_vRoot;
		m_Plug.SetLocalTransform(local);
		Math3D.MatrixCopy(cradle, local);
		m_bPlaced = false;
		PlacePhone(m_vRoot, local, false);
		m_Path.End = cradle[3] - m_vRoot + m_vPhoneTail.Multiply3(cradle);
		m_Path.Nodes[0] = vector.Zero;
		m_Path.Nodes[GRAY_LeadPath.LINKS] = m_Path.End;
		m_Path.SocketAxis = m_vPlugAxis.Multiply3(socket);
		m_Path.SocketKey = socket[0].Normalized();
		m_Path.PlugAxis = m_Path.SocketAxis;
		m_Path.EndAxis = -cradle[1];
		m_Path.FitHook(m_Mount, m_vRoot, m_vRoot + m_Path.End, m_Path.EndAxis);
		m_Path.Park(socket, 0, m_fReach > 2.5, m_bHull);
		m_Skin.Draw(m_Path);
		m_bParked = true;
		m_bPlaced = true;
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
			if (GRAY_CabinRoute.Find(m_Mount, m_sContext))
			{
				// The action grants access. Only the hardware determines the
				// cable origin. Both endpoints stay in the same frame for life.
				GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(m_Mount.FindComponent(GRAY_VehicleComms));
				if (m_bWired || !fit || fit.CableLength <= 0)
					return false;
				m_fReach = fit.CableLength;
				m_Carry = new GRAY_LeadSpan(m_Body, false, m_bObserver);
				m_Carry.Pickup(m_Mount.CoordToLocal(manager.GetContext(m_sContext).GetOrigin()));
				m_Port = GRAY_LeadOutlet.Find(m_Mount, m_iService, null);
				if (m_Port)
					m_Port.Init(m_Mount);
				m_Rack = GRAY_MountedSet.Acquire(m_Mount, m_Port, m_iService);
				if (m_Rack)
					return m_Rack.HandsetSocket(m_aSocket);
				if (!m_Port || !m_Port.Receiver.IsEmpty())
					return false;
				m_Port.Socket.GetModelTransform(m_aSocket);
				return true;
			}
			m_bHull = GRAY_HullPhone.Pose(m_Mount, m_sContext, m_aSocket, m_aCradle);
			if (m_bHull)
			{
				// Sweep the handset tail from its cradle through the opening.
				// A straight pose blend can trap the first cable link in the jamb.
				if (!m_bWired)
				{
					m_Carry = new GRAY_LeadSpan(m_Body, false, m_bObserver);
					if (GRAY_LavPanel.DoorPhone(m_Mount, m_sContext))
						m_Carry.Pickup(GRAY_LavPanel.PASSAGE);
				}
				return true;
			}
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
		if (!m_Seat || !m_Cabin)
			return false;
		// A passenger reaching across the bench lifts the installed phone,
		// not a second handset at their own headset jack.
		if (m_bInstalled && m_bHull)
		{
			m_bAlternate = m_Hook.FreeJack() == 1;
			return m_Hook.PhonePose(m_aSocket, m_aCradle);
		}
		m_Port = m_Cabin.Definition;
		m_Housing = m_Cabin.Receiver(m_bWired);
		m_Cabin.Socket(m_bWired, m_aSocket, m_bAlternate, m_Host != m_Mount);
		return m_Housing != null;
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
		// An absent visual gives us an attachment point but no ferrule.
		exit = vector.Zero;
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
				exit = pin[1];
				return true;
			}
			GRAY_RadioSocketComponent socket = GRAY_RadioSocketComponent.Cast(m_Device.FindComponent(GRAY_RadioSocketComponent));
			if (socket && socket.Part())
			{
				vector frame[4];
				socket.Part().GetWorldTransform(pin);
				m_Mount.GetWorldTransform(frame);
				end = (pin[3] - frame[3]).InvMultiply3(frame);
				exit = pin[1].InvMultiply3(frame).Normalized();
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
		exit = vector.Zero;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! One local switch follows the actual borrower, including desk handoffs.
	protected void BindHandsetKey(bool attach)
	{
		if (!m_Phone || !m_Body || m_Body != SCR_PlayerController.GetLocalControlledEntity())
			return;
		if (attach && !Raised() && !m_bDesk)
			return;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(m_Body);
		if (mic)
			mic.GRAY_FitHandsetKey(this, attach);
	}

	//------------------------------------------------------------------------------------------------
	void HandsetKey(bool down)
	{
		if (!m_Phone || m_bHandsetDown == down || (down && !Raised() && !m_bDesk))
			return;
		Animation anim = m_Phone.GetAnimation();
		if (!anim)
			return;
		if (m_HandsetKey == -1)
			m_HandsetKey = anim.GetBoneIndex("i_ptt");
		if (m_HandsetKey == -1)
			return;
		// In the imported i_ptt joint +Z points inward, toward the grip.
		vector delta[4];
		Math3D.MatrixIdentity4(delta);
		if (down)
			delta[3] = "0 0 0.00146";
		anim.SetBoneMatrix(m_Phone, m_HandsetKey, delta);
		m_bHandsetDown = down;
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
		m_bOutOfView = false;
		m_bWatchWrist = false;
		if (m_Body && body && m_fGrip > 0)
		{
			Math3D.MatrixCopy(m_aHand, m_aLastGrip);
			m_fPass = 0;
		}
		if (m_bDesk && !body && m_fGrip >= 1)
			KeepPath();
		m_Recoil = null;
		if (!body && m_fGrip >= 1 && m_Contact && m_Path.Winding())
		{
			// Keep this local, immutable route after its gameplay link ends.
			m_Recoil = m_Contact.Nearby();
			m_vReelEnd = m_Mount.CoordToParent(m_Path.End + m_vRoot);
		}
		BindHandsetKey(false);
		HandsetKey(false);
		if (body && m_Phone)
			m_bObserver = body != SCR_PlayerController.GetLocalControlledEntity();
		m_Body = body;
		m_Controller = null;
		m_Terminal = terminal;
		BindHandsetKey(true);
		if (m_bWired)
		{
			m_Wearer = GRAY_AudioLead.Wearer(body);
			if (m_Wearer)
				m_Wearer.GRAY_MountedPlug(this);
		}
		m_Path.Contacts.Ignore(body);
		if (m_Path.CableSpan && !m_bReturning && (body || !m_ReturnPath))
		{
			m_Path.CableSpan.Observer = m_bObserver;
			m_Path.CableSpan.Ignore(body);
		}
		m_Contact = null;
		m_Path.Wake();
	}

	//------------------------------------------------------------------------------------------------
	static bool RaisedBy(GRAY_VehicleEndpoint terminal)
	{
		return terminal && (terminal.Handset() == GRAY_EHandsetPose.HELD || terminal.Handset() == GRAY_EHandsetPose.STATION);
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
	//! Use one distance for the receiver and the cable. Unwind a post
	//! first, then retrace the saved bends inside the vehicle. Only the
	//! last part of the movement leaves this line to mate with the clip.
	protected void Retract(vector start, vector cradle[4], vector phone[4], float f)
	{
		vector home = cradle[3] + m_vPhoneTail.Multiply3(cradle);
		vector at;
		float paid;
		float inside;
		if (m_ReturnPath)
			inside = m_ReturnPath.Length;
		if (m_Recoil)
		{
			float fraction = m_Recoil.Before / Math.Max(0.0001, m_Recoil.Before + m_Recoil.Around + m_Recoil.After);
			float straight = m_Recoil.Length * fraction;
			if (!m_ReturnPath)
				inside = straight;
			paid = (inside + m_Recoil.Length - straight) * f;
			m_fReel = Math.Clamp((paid - inside + straight) / m_Recoil.Length, 0, 1);
			at = m_Mount.CoordToLocal(m_Recoil.Point(m_Mount.CoordToParent(start), m_vReelEnd, m_fReel));
		}
		else
			paid = inside * f;
		if (m_ReturnPath && m_ReturnPath.Length > 0.001)
		{
			m_Path.CableSpan.Reel(m_ReturnPath, paid);
			if (paid <= inside)
				at = m_ReturnPath.At(paid / inside);
			start = m_ReturnPath.Point(0);
		}
		float seat = Math.Clamp(1 - paid / Math.Max(0.001, Math.Min(inside, 0.30)), 0, 1);
		at += (home - start) * (seat * seat * (3 - 2 * seat));
		phone[3] = at - m_vPhoneTail.Multiply3(phone);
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
		return RaisedBy(m_Terminal);
	}

	//------------------------------------------------------------------------------------------------
	// Re-enter cable range with the phone already at the ear.
	bool ResumeGrip(GRAY_LeadGrip grip)
	{
		if (!m_Phone || !Holding())
			return false;
		m_Arm = grip;
		m_fGrip = 1;
		m_Carry = null;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Holding()
	{
		if (!m_Body || (!m_bDesk && !Raised()))
			return false;
		if (m_iService == GRAY_ELead.RACK && m_OtherRack && m_OtherRack.Raised())
			return false;
		if (!m_Controller)
			m_Controller = CharacterControllerComponent.Cast(m_Body.FindComponent(CharacterControllerComponent));
		return GRAY_HandsetRack.CanCarry(m_Controller) && m_Body.GetAnimation() != null;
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
	protected bool Handset(float dt, vector start, out vector end, out vector exit, out vector phone[4], out bool held)
	{
		if (m_bDesk)
			DeskPose(phone);
		else if (m_bHull)
			Math3D.MatrixCopy(m_aCradle, phone);
		else if (m_Port && m_Port.Cradle)
			m_Port.Cradle.GetModelTransform(phone);
		else
		{
			Math3D.MatrixCopy(m_aSocket, phone);
			phone[3] = m_aSocket[3] - phone[0] * 0.097 + phone[1] * 0.072 + phone[2] * 0.057;
		}

		if (m_bHull || (!m_bDesk && m_Port && m_Port.Cradle))
			m_Path.FitHook(m_Mount, start, phone[3] + m_vPhoneTail.Multiply3(phone), -phone[1]);

		// Desk changes commit in PassTo. A terminal can disappear a frame
		// earlier, while the arm and the last turn still belong to its holder.
		// A loose set has no cradle to sweep from. The live cable still
		// checks the path from its real socket to the lifting hand.
		bool loose = m_Cabin && !m_bHull && (!m_Port || !m_Port.Cradle);
		held = Holding();
		// A seated set can keep its endpoint and just change handset
		// pose. Use the same path capture as an external loan ending.
		if (!held && m_fGrip == 1)
			KeepPath();
		if (m_Lowering && !m_Lowering.Lower(dt))
			m_Lowering = null;
		if (held)
		{
			if (!m_Arm)
			{
				if (m_OtherRack)
					m_OtherRack.YieldGrip();
				m_Arm = new GRAY_LeadGrip(m_Body);
				bool onHook = m_bDesk || m_bHull || (m_Port && m_Port.Cradle);
				if (onHook && m_Controller.GetStance() != ECharacterStance.PRONE)
				{
					if (m_fPass < 1)
						m_Arm.Reach(m_Mount, m_aLastGrip);
					else
						m_Arm.Reach(m_Mount, phone);
				}
			}
			if (m_fGrip <= 0 && !loose && !m_Carry && m_Path.CableSpan && m_Seat)
				m_Carry = new GRAY_LeadSpan(m_Body, false, m_bObserver);
			// Match the wrist timing regardless of the cord length.
			m_fGrip = Math.Min(1, m_fGrip + dt / m_Arm.GripDuration());
		}
		else
		{
			if (m_Arm && !m_Arm.Lower(dt))
				m_Arm = null;
			float speed = 3.3;
			if (m_Recoil || m_Carry || m_ReturnPath)
				speed = 2.5;
			m_fGrip = Math.Max(0, m_fGrip - dt * speed);
			if (!m_fGrip)
			{
				m_fPass = 1;
				m_Recoil = null;
				m_ReturnPath = null;
				if (m_Carry && m_Carry.Length > 0.001)
					m_Carry = null;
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
			// A loose intercom or rack phone has no hook to leave. The hand
			// is already lifting it. Blending from a fictitious resting point
			// can strand the receiver behind the panel or inside the turret.
			if (held && loose)
				phase = 1;
			if (held && m_Arm && !loose && m_fGrip < 1 && m_fPass >= 1)
				phase = m_Arm.Approach(phone[3], m_aHand, phase);
			float f = phase * phase * (3 - 2 * phase);
			vector cradle[4];
			Math3D.MatrixCopy(phone, cradle);
			Blend(cradle, m_aHand, f, phone);
			// Sweep the pickup against the same physical obstacles. On the
			// way back, follow the existing cord instead of finding a new exit.
			if (m_Carry)
			{
				// If released mid-lift, play the accepted portion in reverse.
				// This path starts at the cradle. The cable starts at the plug.
				if (held)
				{
					vector rest = cradle[3] + m_vPhoneTail.Multiply3(cradle);
					m_Carry.Update(m_Mount, rest, m_aHand[3] + m_vPhoneTail.Multiply3(m_aHand));
				}
				if (held && !m_Carry.Ready())
					return false;
				phone[3] = m_Carry.At(f) - m_vPhoneTail.Multiply3(phone);
			}
			if (m_Recoil || m_ReturnPath)
			{
				Retract(start, cradle, phone, f);
				if (!held)
					m_fResume = f;
				else if (m_ReturnPath)
				{
					// A seated operator can raise the phone again before
					// it lands. Retrace the same bends, blending only the
					// change in hand position since the release.
					float part = Math.Clamp((f - m_fResume) / Math.Max(0.0001, 1 - m_fResume), 0, 1);
					vector now = m_aHand[3] + m_vPhoneTail.Multiply3(m_aHand);
					vector prior = m_ReturnPath.Point(m_ReturnPath.Contacts() + 1);
					phone[3] = phone[3] + (now - prior) * (part * part * (3 - 2 * part));
				}
			}
		}
		end = phone[3] + m_vPhoneTail.Multiply3(phone);
		// On the H-250 i_cable is a location marker with identity rotation.
		// Its actual moulded sleeve runs down the receiver's local -Y.
		exit = -phone[1];

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void PlacePhone(vector start, vector phone[4], bool held)
	{
		if (held && m_fGrip >= 1)
		{
			m_Carry = null;
			m_ReturnPath = null;
		}

		// Only animate through mount space for pickup, passing or return.
		// Keep drawing the cable to the animated socket while the hand owns the phone.
		if (held && m_Arm && m_fGrip >= 1 && m_fPass >= 1 && m_Arm.Attach(m_Phone))
			return;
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
	}

	//------------------------------------------------------------------------------------------------
	protected vector Force(float dt)
	{
		vector frame[4];
		m_Mount.GetWorldTransform(frame);
		vector gravity = "0 -9.81 0";
		Physics chassis = m_Host.GetPhysics();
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
	bool Leaving(IEntity body, GRAY_VehicleEndpoint next)
	{
		return body == m_Body && m_Mount && m_Terminal && next != m_Terminal && WithdrawPlug();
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
		return m_fWithdrawal > 0 || m_Patch != null;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPhoneJack()
	{
		vector target[4];
		if (m_bInstalled && m_bHull)
		{
			bool other = m_Hook.FreeJack() == 1;
			if (other == m_bAlternate || !m_Hook.PhonePose(target, m_aCradle))
				return;
			m_bAlternate = other;
		}
		else
		{
			GRAY_CabinPort source = m_Cabin.PhoneSource();
			IEntity housing = source.Receiver(false);
			if (!housing || (m_Housing == housing && m_bAlternate == source.OtherJack()))
				return;
			m_Housing = housing;
			m_bAlternate = source.OtherJack();
			source.Socket(false, target, m_bAlternate, m_Host != m_Mount);
		}
		if (m_bPlaced && m_Path.Contacts.Close && m_fGrip > 0)
			m_Patch = new GRAY_HandsetPatch(m_aSocket, target, m_fWithdrawal);
		else
		{
			m_Patch = null;
			Math3D.MatrixCopy(target, m_aSocket);
		}
		m_Path.Wake();
	}

	//------------------------------------------------------------------------------------------------
	protected void Step(float dt)
	{
		bool moving = MovingPlug();
		float frame = dt;
		bool attached = !moving && m_Seat && m_Arm && m_fGrip == 1 && m_fPass >= 1 && m_Phone
			&& !m_bReturning && !m_Lowering && !m_Carry && !m_ReturnPath && !m_Recoil
			&& m_Phone.GetParent() == m_Body && Holding();
		if (attached)
		{
			// Always animate the hand. Only the flexible lead runs on the
			// cable clock. The receiver is already a child of the wrist.
			m_Arm.Pose(frame);
			if (m_bOutOfView)
				return;
			if (m_bRunning && !m_bObserver && !Sample(dt, GRAY_LeadPath.STEP))
			{
				// A fast turn can move the steering hand through the cable
				// before the next regular tick. Spend only the elapsed time.
				if (!m_Path.CableSpan || !m_Path.CableSpan.Sleeve || !m_Path.CableSpan.Sleeve.Closing())
					return;
				dt = m_fSampleTime;
				m_fSampleTime = 0;
				m_fSampleCredit = 0;
			}
			if (!m_Arm.SocketPose(m_Mount, m_aHand))
				return;
			dt += m_fHeldTime;
			if (dt < 0.09 && m_bRunning && m_Path.Sleeping() && m_Path.CableSpan
				&& vector.DistanceSq(m_aHand[3] + m_vPhoneTail.Multiply3(m_aHand) - m_vRoot, m_Path.End) < 0.00000009
				&& vector.DistanceSq(-m_aHand[1], m_Path.EndAxis) < 0.0004 && m_Path.CableSpan.Resting())
			{
				m_fHeldTime = dt;
				return;
			}
		}
		m_fHeldTime = 0;
		if (m_Patch)
		{
			float strokeTime = dt;
			if (m_bReturning)
				strokeTime *= 2.4;
			if (!m_Patch.Advance(strokeTime, m_aSocket, m_fWithdrawal))
			{
				m_Patch = null;
				m_fWithdrawal = 0;
			}
			m_Path.Wake();
		}
		else if (m_Cabin && !m_bHull && m_Host == m_Mount && !m_bSocketCurrent)
		{
			GRAY_CabinPort port = m_Cabin;
			if (m_Phone)
				port = m_Cabin.PhoneSource();
			port.Socket(m_bWired, m_aSocket, m_bAlternate);
			// The station updates direct, rigid children on Check. Keep
			// sampling any animated pivot or independently moving case.
			m_bSocketCurrent = m_Housing && m_Housing.GetParent() == m_Mount && m_Housing.GetPivot() == -1;
		}
		if (moving && !m_Phone)
		{
			if (m_bWithdrawing)
				m_fWithdrawal = Math.Min(1, m_fWithdrawal + dt / GRAY_PlugMotion.REMOVE);
			else
				m_fWithdrawal = Math.Max(0, m_fWithdrawal - dt / GRAY_PlugMotion.INSERT);
			m_Path.Wake();
		}
		vector plug[4];
		if (m_fWithdrawal == 0)
			Math3D.MatrixCopy(m_aSocket, plug);
		else
		{
			// The underside jack has less room above the console.
			float stroke = 0.054;
			if (m_Cabin && (m_iService == GRAY_ELead.HEADSET || m_Phone) && m_aSocket[2][1] < -0.75)
				stroke = 0.022;
			GRAY_PlugMotion.Pose(m_aSocket, m_fWithdrawal, true, plug, stroke);
		}
		vector start = plug[3] + m_vPlugTail.Multiply3(plug);
		vector outlet = m_vPlugAxis.Multiply3(plug);
		m_Path.SocketKey = plug[0].Normalized();
		vector end, exit;
		vector phone[4];
		bool held;
		float beforeGrip = m_fGrip;
		float beforePass = m_fPass;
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
				m_bHandsetDown = false;
				BindHandsetKey(true);
				m_vPhoneUp = vector.Zero;
			}
			if (attached)
			{
				held = true;
				end = m_aHand[3] + m_vPhoneTail.Multiply3(m_aHand);
				exit = -m_aHand[1];
			}
			else if (!Handset(frame, start, end, exit, phone, held))
			{
				m_fGrip = beforeGrip;
				m_fPass = beforePass;
				return;
			}
			rest = 0.42;
			travel = 1.33;
		}
		else if (!Earpiece(start, end, exit))
			return;
		else if (!m_sContext.IsEmpty())
		{
			rest = 1.45;
			if (m_bDesk)
				rest = 0.86;
		}

		if (m_Phone && m_fReach > 0)
		{
			// A longer spring has more turns, with both leads free to bend.
			rest = Math.Min(0.65, m_fReach * 0.34);
			travel = Math.Max(0.05, m_fReach - rest);
		}
		else if (m_Port && m_Port.Slack > 0)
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
			if (m_bDesk || m_Housing || (m_Rack && m_Rack.Radio))
			{
				Math3D.MatrixIdentity4(local);
				IEntity radio = m_Mount;
				if (m_Rack && m_Rack.Radio)
				{
					radio = m_Rack.Radio;
					radio.GetLocalTransform(local);
				}
				else if (m_Housing)
				{
					radio = m_Housing;
					if (radio != m_Mount)
						m_Cabin.Relative(radio, local);
				}
				local[3] = local[3] - start;
				m_Path.Contacts.CaseAt(radio, local, m_bDesk || m_Phone != null);
			}
			m_bPlaced = true;
		}
		vector state;
		bool exterior = m_bDesk || !m_sContext.IsEmpty() || m_iService == GRAY_ELead.FEED;
		if (m_bObserver && exterior && m_Body)
			state = m_vTurn;
		else if (exterior && (!m_Phone || m_fGrip > 0.1) && m_Body)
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
		float span = m_Path.Route(this, state, end - start, outlet, radius, m_Phone != null, near);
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
		if (m_bParked && m_fGrip > 0)
		{
			m_bParked = false;
			m_Path.Wake();
		}
		// Keep the bend acquired on lift as the handset passes behind the set.
		// Parked receivers and body-worn patches need no extra queries.
		if (m_bDesk)
		{
			bool track = (held && m_fGrip > 0) || m_ReturnPath != null;
			if (m_bWired)
				track = m_Body && !m_Path.Winding() && !MovingPlug();
			if (track && !m_Path.CableSpan)
				m_Path.CableSpan = new GRAY_LeadSpan(m_Body, false, m_bObserver);
			else if (!track && m_Path.CableSpan)
			{
				m_Path.CableSpan = null;
				m_Path.Reset();
			}
		}
		if (m_Phone && (held || m_Path.Cuff))
		{
			GRAY_LeadSleeve sleeve = GRAY_LeadSleeve.Cast(m_Path.Cuff);
			if (!m_bObserver && m_Body && (held || m_fGrip > 0))
			{
				if (!sleeve)
				{
					sleeve = new GRAY_LeadSleeve();
					sleeve.Seated = m_Seat != null;
				}
				if (!sleeve.Track(m_Body, m_Mount, start))
					sleeve = null;
			}
			else
				sleeve = null;
			if (m_Path.CableSpan)
				m_Path.CableSpan.Sleeve = sleeve;
			if (m_Path.Cuff != sleeve || (sleeve && sleeve.Moved))
				m_Path.Wake();
			m_Path.Cuff = sleeve;
		}
		bool draw = m_Path.Advance(vector.Zero, end - start, outlet, exit, Force(dt), rest, dt, travel);
		if (m_Phone)
		{
			// Wrist animation and the validated carry path have already advanced.
			// Retrying one rejected coil sample forever leaves the hand empty.
			bool blocked = m_Path.CableSpan && !m_Path.CableSpan.Ready();
			if (blocked && !held)
			{
				m_fGrip = beforeGrip;
				m_fPass = beforePass;
				return;
			}
			if (!attached)
				PlacePhone(start, phone, held);
			if (blocked)
				return;
		}
		bool hook = m_bHull || ((m_Cabin || m_Rack || m_bReturning) && m_Port && m_Port.Cradle);
		if (m_Phone && hook && m_fGrip < 0.34 && !m_Recoil)
		{
			m_Path.Park(m_aSocket, m_fGrip, m_fReach > 2.5, m_bHull && m_iService == GRAY_ELead.HEADSET);
			m_bParked = m_fGrip <= 0;
			draw = true;
		}
		if (draw)
			m_Skin.Draw(m_Path);
	}

	//------------------------------------------------------------------------------------------------
	protected void Run(bool active)
	{
		if (m_bRunning == active)
			return;
		m_bRunning = active;
		m_fSampleTime = 0;
		m_fSampleCredit = 0;
		m_fHeldTime = 0;
		if (active)
			SetEventMask(EntityEvent.POSTFRAME);
		else
			ClearEventMask(EntityEvent.POSTFRAME);
	}

	//------------------------------------------------------------------------------------------------
	void Check(bool close, vector turn)
	{
		if (m_bParked && !Raised() && !m_Arm && !m_Lowering)
			return;
		m_Path.Contacts.Close = close;
		m_bSocketCurrent = false;
		if (m_Cabin && m_Phone)
			CheckPhoneJack();

		// Reuse the station check. A lift, exchange, plug movement
		// or return always runs through to its final pose.
		if (m_Seat && (m_Harness || m_Phone))
		{
			bool held = m_Arm && m_fGrip >= 1 && m_fPass >= 1 && !m_Lowering && Raised()
				&& m_Phone && m_Phone.GetParent() == m_Body;
			bool hidden = m_bPlaced && (m_Harness || held) && !MovingPlug() && !m_Skin.InView(this);
			if (hidden != m_bOutOfView)
			{
				m_bOutOfView = hidden;
				m_fHeldTime = 0;
				// Never treat velocity accumulated offscreen as a one-frame impulse.
				m_bVelocity = false;
				m_vAcceleration = vector.Zero;
				if (held && !hidden)
				{
					m_fSampleTime = 0;
					m_fSampleCredit = GRAY_LeadPath.STEP;
				}
				// Advance compares current pins, force and contacts to
				// the saved pose. A camera turn alone costs no redraw.
			}
			// A resting lead may still touch a moving hand. Only the
			// local, visible patch needs to catch a fast steering motion
			// between station samples.
			m_bWatchWrist = !hidden && close && m_Harness && m_Path.Torso
				&& m_Body == SCR_PlayerController.GetLocalControlledEntity();
			if (hidden && m_Harness)
			{
				Run(false);
				return;
			}
		}
		if (m_vTurn != turn)
		{
			m_vTurn = turn;
			m_bGround = false;
			m_Path.Wake();
		}
		if (m_Path.Ledge && m_Path.Ledge.Changed(m_Mount))
		{
			m_Path.Ledge = GRAY_LeadLedge.Find(m_Mount, m_vRoot);
			m_Path.Wake();
		}
		if (m_Path.Contacts.Changed())
			m_Path.Wake();
		if (!m_bRunning || (m_bWatchWrist && m_Path.Sleeping()))
		{
			float elapsed = 0.09;
			if (close)
				elapsed = GRAY_LeadPath.STEP;
			Step(elapsed);
		}
		Run(close && (MovingPlug() || m_Arm || m_Lowering || m_bWatchWrist || !m_Path.Sleeping()));
	}

	//------------------------------------------------------------------------------------------------
	// Keep any fractional credit across frames. A delayed sample always
	// receives the actual elapsed time, including when the frame rate dips.
	protected bool Sample(inout float elapsed, float period)
	{
		m_fSampleTime += elapsed;
		if (m_fSampleTime + m_fSampleCredit < period)
			return false;

		elapsed = m_fSampleTime;
		m_fSampleCredit = Math.Min(period * 0.5, m_fSampleCredit + elapsed - period);
		m_fSampleTime = 0;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (m_bReturning)
		{
			if (!m_Hook || !m_Mount || !m_Phone)
			{
				Run(false);
				GetGame().GetCallqueue().Call(FinishReturn, this);
				return;
			}
			if (!m_Path.Contacts.Close && !Sample(timeSlice, 2 * GRAY_LeadPath.STEP))
				return;
			float before = m_fGrip;
			Step(timeSlice);
			// A blocked final span must not leave a detached hand in the air.
			if (m_fGrip < before || m_Patch)
				m_fReturnStall = 0;
			else
				m_fReturnStall += timeSlice;
			if ((m_fGrip <= 0 && !m_Patch) || m_fReturnStall >= 0.18)
				Land();
			return;
		}
		if (!m_Host || !m_Mount || (!m_bDesk && (!m_Body || (m_iService != GRAY_ELead.FEED && !m_Terminal))))
		{
			Run(false);
			return;
		}
		// The observer's receiver is a native wrist child between samples.
		if (m_bObserver && !Sample(timeSlice, 2 * GRAY_LeadPath.STEP))
			return;
		if (m_Harness)
		{
			if (!MovingPlug() && m_bPlaced && !m_Harness.Rendered())
			{
				Run(false);
				return;
			}
			if (!Sample(timeSlice, GRAY_LeadPath.STEP))
				return;
			if (m_bWatchWrist && m_Path.Sleeping() && !MovingPlug()
				&& (!m_Path.Torso || !m_Path.Torso.WristMoved()))
				return;
		}
		Step(timeSlice);
		if (!m_bWatchWrist && !MovingPlug() && !m_Arm && !m_Lowering && m_Path.Sleeping())
			Run(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void KeepPath()
	{
		if (m_ReturnPath || m_Carry || !m_Path.CableSpan || m_fGrip < 1)
			return;
		// A hidden cord can sleep for the entire lift while the engine
		// continues carrying the receiver on the wrist. Start the return
		// from the actual hand and refresh its line once before reeling.
		if (m_Seat && m_Phone && m_Body && m_Phone.GetParent() == m_Body)
		{
			vector mount[4], handset[4];
			m_Mount.GetWorldTransform(mount);
			m_Phone.GetWorldTransform(handset);
			Math3D.MatrixInvMultiply4(mount, handset, m_aHand);
			vector tail = m_aHand[3] + m_vPhoneTail.Multiply3(m_aHand);
			m_Path.CableSpan.Update(m_Mount, m_vRoot, tail);
			if (!m_Path.CableSpan.Ready())
				return;
		}
		if (m_Path.CableSpan.Length <= 0.001 || (m_bDesk && !m_Path.CableSpan.Contacts()))
			return;
		m_ReturnPath = m_Path.CableSpan;
		m_Path.CableSpan = new GRAY_LeadSpan(m_Body, false, m_bObserver);
	}

	//------------------------------------------------------------------------------------------------
	//! The loan ends now. The installed receiver finishes moving in vehicle space.
	bool LowerToHook()
	{
		if (!m_Phone || m_bDesk || !m_Body || !m_Host || !m_Mount || !m_Plug || !m_Path.Contacts)
			return false;
		bool rack = m_iService == GRAY_ELead.RACK;
		if (!m_bInstalled && (!m_bHull || m_fGrip <= 0))
			return false;
		GRAY_VehicleComms owner = GRAY_VehicleComms.Cast(m_Host.FindComponent(GRAY_VehicleComms));
		if (!owner)
			return false;
		// Medium-distance views normally run on the station timer. That
		// timer goes away with the loan. Finish the visible return locally
		// at 30 Hz, but never resurrect a view retired by the range check.
		vector eye[4];
		GetWorld().GetCurrentCamera(eye);
		float distance = vector.DistanceSq(eye[3], m_Body.GetOrigin());
		if (distance >= RELEASE_DISTANCE_SQ)
			return false;
		m_Path.Contacts.Close = distance < FULL_DISTANCE_SQ;
		m_Hook = owner;
		if (m_bInstalled && m_bHull && m_Cabin)
			CheckPhoneJack();
		KeepPath();
		// Return the shared cable to LS-671 J2 before the parked view takes over.
		if (rack && owner.LS671 && owner.LSHandset && m_Cabin && m_Cabin.Receiver(false)
			&& (m_Patch || m_Housing != m_Cabin.Receiver(false)))
		{
			vector home[4];
			m_Cabin.Socket(false, home);
			m_Patch = new GRAY_HandsetPatch(m_aSocket, home, m_fWithdrawal);
		}
		m_bReturning = true;
		PassTo(null, null);
		m_Cabin = null;
		m_Housing = null;
		m_OtherRack = null;
		m_Device = null;
		m_Seat = null;
		Run(true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Land()
	{
		Run(false);
		if (!m_bInstalled || (m_iService == GRAY_ELead.RACK && !m_Hook.ExclusiveRackHandset && m_Hook.RackInUse()))
		{
			GetGame().GetCallqueue().Call(FinishReturn, this);
			return;
		}
		m_bReturning = false;
		m_fGrip = 0;
		m_fPass = 1;
		m_Carry = null;
		m_ReturnPath = null;
		m_Recoil = null;
		if (m_Lowering)
			m_Lowering.Clear();
		m_Lowering = null;
		if (m_Rack)
			m_Rack.Release();
		m_Rack = null;
		m_Path.ClearRoute();
		m_Path = new GRAY_LeadPath();
		if (m_bHull)
			m_Hook.PhonePose(m_aSocket, m_aCradle);
		Settle(m_aSocket, m_aCradle);
	}

	//------------------------------------------------------------------------------------------------
	protected static void FinishReturn(GRAY_LeadView view)
	{
		if (!view)
			return;
		view.Release();
		delete view;
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		Run(false);
		BindHandsetKey(false);
		YieldGrip();
		if (m_Lowering)
			m_Lowering.Clear();
		m_Lowering = null;
		m_Path.ClearRoute();
		if (m_Rack)
		{
			m_Rack.Release();
			m_Rack = null;
		}
		m_Housing = null;
		m_Cabin = null;
		if (m_Phone)
			delete m_Phone;
		if (m_Plug)
			delete m_Plug;
		if (m_Skin)
			m_Skin.Release();
		m_Skin = null;
	}
}

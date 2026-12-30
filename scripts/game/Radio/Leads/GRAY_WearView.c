//! A bend between two bones only needs an updated end pose when it is visible.
//! Render callbacks flag visibility. Change the geometry after animation, outside
//! the render callback, with no physics tick on a resting wearable.
class GRAY_CollarViewClass : GenericEntityClass
{
}

class GRAY_CollarView : GenericEntity
{
	protected GRAY_WearView m_Wear;
	protected bool m_bSeen;
	protected bool m_bPosting;
	protected float m_fAge;
	protected float m_fQuiet;
	float Interval = 0.068;

	//------------------------------------------------------------------------------------------------
	void Track(GRAY_WearView wear)
	{
		m_Wear = wear;
		SetFlags(EntityFlags.ACTIVE);
		SetEventMask(EntityEvent.VISIBLE);
	}

	//------------------------------------------------------------------------------------------------
	void FollowHead(bool enabled)
	{
		if (enabled)
		{
			SetEventMask(EntityEvent.VISIBLE);
			return;
		}
		m_bPosting = false;
		m_bSeen = false;
		ClearEventMask(EntityEvent.VISIBLE | EntityEvent.POSTFRAME);
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnVisible(IEntity owner, int frameNumber)
	{
		if (m_bSeen || !m_Wear)
			return;
		m_bSeen = true;
		if (!m_bPosting)
		{
			m_bPosting = true;
			m_fAge = Interval;
			m_fQuiet = 0;
			SetEventMask(EntityEvent.POSTFRAME);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (!m_bSeen || !m_Wear)
		{
			m_bPosting = false;
			ClearEventMask(EntityEvent.POSTFRAME);
			return;
		}
		m_bSeen = false;
		// Track a turning head at up to 60 Hz. A stationary collar only
		// needs to notice movement, even on a high refresh rate display.
		float period = Interval;
		if (m_fQuiet >= 0.25)
			period = Math.Max(period, 1.0 / 30);
		m_fAge += timeSlice;
		if (m_fAge < period)
			return;
		if (m_Wear.PinEar(m_fAge))
			m_fQuiet = 0;
		else
			m_fQuiet += period;
		m_fAge = Math.Min(m_fAge - period, period * 0.5);
	}
}

//! A single client-local presentation for a connected wearer. The body moves the
//! stowed run through skeletal parenting. Only brief interactions request frames.
class GRAY_WearViewClass : GenericEntityClass
{
}

class GRAY_WearView : GenericEntity
{
	protected IEntity m_Body;
	protected LoadoutSlotInfo m_HeadSlot;
	protected BaseLoadoutManagerComponent m_Loadout;
	protected float m_fPadding;
	protected SCR_CharacterCameraHandlerComponent m_Camera;
	protected IEntity m_Radio;
	protected SCR_RadioComponent m_Gadget;
	protected int m_iGear;
	protected ref GRAY_WornRadio m_Set;
	protected ref GRAY_WornHeadset m_Headset;
	protected ref GRAY_WearTube m_Lower;
	protected vector m_vLastSocket;
	protected ref GRAY_WearSkin m_Upper;
	protected ref GRAY_LeadPath m_CollarPath;
	protected GRAY_CollarView m_Collar;
	protected ref GRAY_LeadPath m_Path;
	protected vector m_vEar;
	protected bool m_bActive;
	protected float m_fSettle;
	protected float m_fSample;
	protected bool m_bHand;
	protected bool m_bDirect;
	protected bool m_bClose;
	protected bool m_bPlaced;
	protected bool m_bFirst;
	protected bool m_bPressed;
	protected bool m_bInsert;
	protected bool m_bWithdraw;
	protected bool m_bFitted;
	protected float m_fReleaseAt;
	protected bool m_bCaseOnly;
	protected bool m_bSecondary;
	bool Dual;
	protected ResourceName m_sPrefab;

	//------------------------------------------------------------------------------------------------
	bool Bind(IEntity body, IEntity device, int fit, bool portable, ResourceName prefab, bool insert, bool twin = false, GRAY_WornHeadset shared = null)
	{
		if (!body || !body.GetAnimation())
			return false;
		TNodeId spine = body.GetAnimation().GetBoneIndex("Spine5");
		if (spine == -1)
			return false;
		m_Body = body;
		m_Radio = device;
		m_iGear = fit;
		m_bInsert = insert;
		m_bCaseOnly = portable && !device;
		m_sPrefab = prefab;
		body.AddChild(this, spine, EAddChildFlags.AUTO_TRANSFORM);
		if (GetParent() != body)
			return false;
		vector frame[4];
		Math3D.MatrixIdentity4(frame);
		SetLocalTransform(frame);
		ClearFlags(EntityFlags.TRACEABLE);

		m_Loadout = BaseLoadoutManagerComponent.Cast(body.FindComponent(BaseLoadoutManagerComponent));
		if (m_Loadout)
			m_Loadout.m_OnLoadoutChangedInvoker.Insert(ClothesChanged);
		m_fPadding = GRAY_WornHeadset.Padding(body);
		Dual = twin;
		m_bSecondary = shared != null;
		m_Headset = shared;
		if (!m_bSecondary)
		{
			m_Headset = new GRAY_WornHeadset();
			SCR_CharacterInventoryStorageComponent gear = SCR_CharacterInventoryStorageComponent.Cast(body.FindComponent(SCR_CharacterInventoryStorageComponent));
			if (gear)
				m_HeadSlot = gear.GetSlotFromArea(LoadoutHeadCoverArea);
			if (m_HeadSlot)
			{
				m_HeadSlot.GetAttachedEntityInvoker().Insert(HeadChanged);
				m_HeadSlot.GetDetachedEntityInvoker().Insert(HeadChanged);
			}
			if (body == SCR_PlayerController.GetLocalControlledEntity())
			{
				m_Camera = SCR_CharacterCameraHandlerComponent.Cast(body.FindComponent(SCR_CharacterCameraHandlerComponent));
				if (m_Camera)
					m_Camera.GetThirdPersonSwitchInvoker().Insert(Perspective);
			}
			m_Headset.Bind(body, this, fit, m_HeadSlot, prefab, twin);
			m_CollarPath = new GRAY_LeadPath();
			m_CollarPath.Seated = true;
			m_CollarPath.Collar = true;
			vector camera[4];
			GetWorld().GetCurrentCamera(camera);
			m_bClose = vector.DistanceSq(camera[3], body.GetOrigin()) < GRAY_LeadView.FULL_DISTANCE_SQ;
			if (!RebuildCollar(m_bClose))
				return false;
		}

		if (portable)
		{
			if (device)
			{
				m_Gadget = SCR_RadioComponent.Cast(device.FindComponent(SCR_RadioComponent));
				if (!m_Gadget)
					return false;
			}
			m_Set = new GRAY_WornRadio();
			m_Set.Second = m_bSecondary;
			m_Set.Bind(device, m_Gadget, prefab);
			m_Path = new GRAY_LeadPath();
			FitWebbing();
			m_Lower = new GRAY_WearTube();
			if (!m_Lower.Bind(this))
				return false;
			if (m_Gadget)
			{
				m_Gadget.GRAY_WornView = this;
			}
		}
		SetFlags(EntityFlags.ACTIVE);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// A change in ring count needs a matching skeleton and bind box.
	// Fit the replacement before retiring the current visible rig. Carry
	// the particles and their velocities through the change untouched.
	protected bool RebuildCollar(bool close)
	{
		GRAY_CollarView next = GRAY_CollarView.Cast(GetGame().SpawnEntity(GRAY_CollarView, GetWorld()));
		if (!next)
			return false;
		AddChild(next, -1, EAddChildFlags.AUTO_TRANSFORM);
		GRAY_WearSkin skin = new GRAY_WearSkin();
		if (next.GetParent() != this || !skin.BindCollar(next, close))
		{
			delete next;
			return false;
		}
		if (m_vEar != vector.Zero)
			skin.Draw(m_CollarPath);
		if (m_Collar)
		{
			m_Collar.FollowHead(false);
			delete m_Collar;
		}
		m_Collar = next;
		m_Upper = skin;
		m_Collar.Track(this);
		if (m_bFirst)
			m_Collar.FollowHead(false);
		if (close)
			m_Collar.Interval = GRAY_LeadPath.STEP;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_WornHeadset Headset()
	{
		return m_Headset;
	}

	//------------------------------------------------------------------------------------------------
	protected void FitWebbing()
	{
		m_Set.Webbing = new GRAY_LeadWebbing();
		m_Set.Webbing.Fit(m_Body, this, m_fPadding, m_bSecondary);
		m_Path.Webbing = null;
		if (m_Set.Webbing.Base > 0 || m_Set.Webbing.Front > 0)
			m_Path.Webbing = m_Set.Webbing;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClothesChanged(BaseLoadoutManagerComponent loadout)
	{
		GetGame().GetCallqueue().Remove(RefitClothes);
		GetGame().GetCallqueue().Call(RefitClothes);
	}

	//------------------------------------------------------------------------------------------------
	protected void RefitClothes()
	{
		if (m_bWithdraw || !m_Body || !m_Headset)
			return;
		float padding = GRAY_WornHeadset.Padding(m_Body);
		bool changed = Math.AbsFloat(m_fPadding - padding) > 0.001;
		if (changed)
		{
			if (!m_bSecondary)
				m_Headset.Shift(m_fPadding, padding);
			m_fPadding = padding;
			m_vEar = vector.Zero;
		}
		if (m_Set)
		{
			float level = m_Set.Webbing.Base;
			FitWebbing();
			if (changed || Math.AbsFloat(level - m_Set.Webbing.Base) > 0.005)
			{
				m_bPlaced = false;
				m_bInsert = false;
				m_Path.Reset();
			}
		}
		Inspect(m_bClose);
	}

	//------------------------------------------------------------------------------------------------
	protected void HeadChanged(IEntity item)
	{
		// A swap detaches the old cover before the slot points to the new one.
		GetGame().GetCallqueue().Remove(Refit);
		GetGame().GetCallqueue().Call(Refit);
	}

	//------------------------------------------------------------------------------------------------
	protected void Refit()
	{
		if (!m_bWithdraw && m_Body && m_Headset && m_Headset.FitHead(m_Body, m_HeadSlot))
		{
			m_vEar = vector.Zero;
			Inspect(m_bClose);
		}
	}

	//------------------------------------------------------------------------------------------------
	bool Seated()
	{
		return m_Set && m_Set.Seated();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetControl(bool fitted)
	{
		if (m_bFitted == fitted)
			return;
		m_bFitted = fitted;
		GRAY_HandheldRadioComponent handheld = GRAY_HandheldRadioComponent.Cast(m_Gadget);
		if (handheld && handheld.m_GRAYJackTarget)
			handheld.m_GRAYJackTarget.Fitted(fitted);
	}

	//------------------------------------------------------------------------------------------------
	void Key(bool down)
	{
		if (m_bPressed == down || (m_iGear & GRAY_AudioLead.LISTEN_ONLY))
			return;
		m_bPressed = down;
		// The key travels inside the housing. Neither cable gland moves.
		m_Headset.Press(down, m_bSecondary);
	}

	//------------------------------------------------------------------------------------------------
	//! The electrical change takes effect immediately. Finish the short mechanical
	//! pull only on an intact set still worn by this player.
	bool Withdraw()
	{
		if (m_bWithdraw)
			return m_Radio && m_bClose && m_Set.Moving() && GetWorld().GetWorldTime() < m_fReleaseAt;
		if (!m_bClose || !m_Set || !m_Gadget || !m_Radio || m_Radio.IsDeleted())
			return false;
		if (!GRAY_RadioSpeaker.Alive(m_Body) || !GRAY_AudioLead.Carried(m_Body, m_Radio) || !m_Set.Pull())
			return false;
		m_bWithdraw = true;
		m_fReleaseAt = GetWorld().GetWorldTime() + 1000 * GRAY_PlugMotion.REMOVE + 100;
		Wake();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool WithdrawIfFree(SCR_VoNComponent mic)
	{
		return m_Gadget && !mic.GRAY_PluggedInto(m_Gadget.GetRadioComponent()) && Withdraw();
	}

	//------------------------------------------------------------------------------------------------
	bool Matches(IEntity item, int fit, bool portable, ResourceName prefab)
	{
		return !m_bWithdraw && m_Radio == item && m_iGear == fit && portable == (m_Lower != null)
			&& m_bCaseOnly == (portable && !item) && m_sPrefab == prefab;
	}

	//------------------------------------------------------------------------------------------------
	//! Character spine axes are +X right, +Z forward. Head joint axes face the other way.
	protected void Receiver(out vector point, out vector exit)
	{
		m_Headset.Lower(point, exit, m_bSecondary);
	}

	//------------------------------------------------------------------------------------------------
	protected void Perspective()
	{
		// Hide the ear cups before the camera reaches the head. The next normal
		// distance check also covers free cameras and camera collision.
		if (!m_Collar || !m_Headset || !m_Camera)
			return;
		bool third = m_Camera.IsInThirdPerson();
		Collar(third, !third);
	}

	//------------------------------------------------------------------------------------------------
	protected void FirstPerson(bool first)
	{
		m_Headset.Show(!first);
		if (m_bFirst == first)
			return;
		m_bFirst = first;
		m_vEar = vector.Zero;
		m_Collar.FollowHead(!first);
	}

	//------------------------------------------------------------------------------------------------
	bool PinEar(float dt)
	{
		if (!m_Body || m_bFirst)
			return false;
		return Collar(true, false, dt);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Collar(bool third = false, bool first = false, float dt = GRAY_LeadPath.STEP)
	{
		vector ear, direction, join, entry;
		if (!m_Headset.Upper(m_Body, this, ear, direction, join, entry))
			return false;
		if (!third && !first && m_bClose)
		{
			vector eye[4];
			GetWorld().GetCurrentCamera(eye);
			first = vector.DistanceSq(eye[3], CoordToParent(ear)) < 0.0529;
		}
		if (!third || m_bFirst)
			FirstPerson(first);
		// Use the same free links up to the ear. Only the first person
		// view tucks the hidden end under the strap to clear the camera.
		if (first && m_vEar != vector.Zero)
			return false;
		bool seed = m_vEar == vector.Zero;
		if (seed)
			m_CollarPath.Reset();
		if (first)
		{
			ear = "-0.109 0.275 0.061";
			direction = vector.Zero;
		}
		float tolerance = 0.000016;
		if (m_bClose)
			tolerance = 0.00000064;
		if (!seed && m_CollarPath.Sleeping() && vector.DistanceSq(ear, m_vEar) < tolerance
			&& vector.DistanceSq(direction, m_CollarPath.PlugAxis) < 0.0004
			&& vector.DistanceSq(entry, m_CollarPath.EndAxis) < 0.0004
			&& vector.DistanceSq(join, m_CollarPath.End) < tolerance)
			return false;

		vector frame[4];
		GetWorldTransform(frame);
		float rest = 0.25;
		if (first)
			rest = vector.Distance(ear, join) + 0.018;
		if (!m_CollarPath.Advance(ear, join, direction, entry, Vector(0, -9.81, 0).InvMultiply3(frame), rest, dt, 0.26))
			return false;
		m_Upper.Draw(m_CollarPath);
		m_vEar = ear;
		return !first;
	}

	//------------------------------------------------------------------------------------------------
	bool TerminateAt(IEntity mount, out vector point, out vector exit, GRAY_LeadTorso torso, vector start)
	{
		vector local, direction;
		Receiver(local, direction);
		vector frame[4], base[4], pose[4];
		GetWorldTransform(frame);
		mount.GetWorldTransform(base);
		Math3D.MatrixInvMultiply4(base, frame, pose);
		if (torso)
			torso.Fit(pose, start, m_fPadding, m_Body, this);
		point = pose[3] + local.Multiply3(pose);
		exit = direction.Multiply3(pose);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Animate(bool active)
	{
		if (active == m_bActive)
			return;
		m_bActive = active;
		if (active)
			SetEventMask(EntityEvent.POSTFRAME);
		else
			ClearEventMask(EntityEvent.POSTFRAME);
	}

	//------------------------------------------------------------------------------------------------
	protected void Step(float dt, float frameTime = 0)
	{
		if (!m_Path || (!m_bCaseOnly && !m_Radio))
			return;
		vector point, exit, start, tail;
		Receiver(point, exit);
		m_Set.Point(this, dt, start, tail, m_Path);
		SetControl(m_Set.Seated());
		m_vLastSocket = start;
		vector frame[4];
		GetWorldTransform(frame);
		float rest = 0.32;
		if (m_bHand)
		{
			rest = 0.522;
			if (m_Path.Cuff && !m_Path.Cuff.Fit(m_Body, this))
				m_Path.Cuff = null;
		}
		bool solved = m_Path.Advance(start, point, tail, exit, Vector(0, -9.81, 0).InvMultiply3(frame), rest, dt, 0.42);
		if (m_bHand && frameTime > 0)
			m_Lower.Follow(m_Path, start, frameTime, solved);
		else if (solved)
			m_Lower.Draw(m_Path);
		else if (m_bHand)
			m_Lower.Pin(start);
	}

	//------------------------------------------------------------------------------------------------
	void Wake()
	{
		if (!m_Path)
			return;
		m_fSettle = 0.63;
		m_fSample = 0;
		m_Path.Wake();
		Step(GRAY_LeadPath.STEP);
		Animate(m_bClose);
	}

	//------------------------------------------------------------------------------------------------
	bool TrackingHand()
	{
		return m_bHand && m_bClose;
	}

	//------------------------------------------------------------------------------------------------
	void ChangedMode()
	{
		GetGame().GetCallqueue().Remove(FollowMode);
		GetGame().GetCallqueue().Call(FollowMode);
	}

	//------------------------------------------------------------------------------------------------
	protected void FollowMode()
	{
		if (!m_bWithdraw && m_Body && m_Gadget && m_Gadget.GRAY_WornView == this)
			Inspect(m_bClose);
	}

	//------------------------------------------------------------------------------------------------
	void Inspect(bool close)
	{
		bool nearChanged = close != m_bClose;
		m_bClose = close;
		if (m_Collar && m_Upper.Detailed() != close)
		{
			// Keep the detailed rig until six metres on the way out.
			// Sway at the five metre threshold must not churn entities.
			vector camera[4];
			GetWorld().GetCurrentCamera(camera);
			if (close || vector.DistanceSq(camera[3], m_Body.GetOrigin()) >= 36)
				RebuildCollar(close);
		}
		// Seed a new or refitted collar once. Its visibility callback owns
		// subsequent posing. Only a camera inside the head can hide the
		// whole assembly, so keep a cheap proximity check for that case.
		if (m_Collar && (m_vEar == vector.Zero || m_bFirst || nearChanged))
			Collar();
		else if (m_Collar && close)
		{
			vector eye[4];
			GetWorld().GetCurrentCamera(eye);
			if (vector.DistanceSq(eye[3], GetOrigin()) < 0.49)
				Collar();
		}
		if (m_Set && m_bCaseOnly && !m_bPlaced)
		{
			m_Set.Present(this, false, false);
			m_bPlaced = true;
			Step(GRAY_LeadPath.STEP);
		}
		if (!m_Set || !m_Gadget || !m_Radio)
			return;
		bool hand = m_Gadget.GetMode() == EGadgetMode.IN_HAND;
		bool direct = hand || (m_Gadget.GetMode() == EGadgetMode.IN_SLOT && (m_Radio.GetFlags() & EntityFlags.VISIBLE));
		if (hand != m_bHand || direct != m_bDirect || !m_bPlaced)
		{
			bool insert = !m_bPlaced && close && m_bInsert;
			bool moving = m_bPlaced || direct || insert;
			m_Set.Present(this, direct, insert);
			if (hand && !m_bHand)
			{
				m_Path.Cuff = new GRAY_LeadCuff();
				if (close)
					m_Path.LiftTime = 0.46;
			}
			else if (!hand)
			{
				m_Path.Cuff = null;
				m_Path.LiftTime = 0;
			}
			m_bHand = hand;
			m_bDirect = direct;
			m_bPlaced = true;
			m_Path.Reset();
			if (close && moving)
				Wake();
			else
				Step(GRAY_LeadPath.STEP);
		}
		else if (nearChanged && !close && m_bActive)
		{
			// Complete any pending insertion before going to the distant pose.
			Animate(false);
			m_Path.LiftTime = 0;
			Step(GRAY_PlugMotion.INSERT);
		}
		else if (nearChanged && close && hand)
			Wake();
		else if (hand && close && m_bActive && (m_fSettle <= 0 || m_Path.Sleeping()))
		{
			// Check pure roll on the existing inspection tick, only while idle.
			if (m_Set.Turned(this, m_Path.SocketKey))
			{
				m_fSettle = 0.32;
				m_Path.Wake();
			}
		}
		else if (m_bDirect && !m_bActive)
		{
			vector start, tail;
			m_Set.Point(this, 0, start, tail);
			float moved = vector.DistanceSq(start, m_vLastSocket);
			if (moved > 0.0003 || vector.DistanceSq(tail, m_Path.PlugAxis) > 0.0025)
				Wake();
			else if (moved > 0.000009)
				Step(0);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (!m_Body || !m_Radio || !m_Path || !m_bClose)
		{
			Animate(false);
			return;
		}
		m_fSample += timeSlice;
		// The hand can turn long after the lift has settled. Sample the
		// plug at render rate, even while the chain sleeps. Large moves
		// go straight to Advance, which owns the fixed physics clock.
		vector tip;
		bool tracking = m_bHand && m_Set.Tip(this, tip);
		if (tracking)
		{
			float shift = vector.DistanceSq(tip, m_Path.Start);
			if (shift > 0.000004)
				m_fSettle = 0.32;
			bool quiet = !m_Set.Moving() && (m_fSettle <= 0 || (m_Path.Sleeping() && shift <= 0.000004));
			if (quiet)
				m_Path.LiftTime = 0;
			if (quiet || (m_fSample < GRAY_LeadPath.STEP && shift < 0.000225))
			{
				m_Lower.Follow(m_Path, tip, timeSlice, false);
				m_fSample = Math.Min(m_fSample, GRAY_LeadPath.STEP);
				return;
			}
		}
		else if (m_fSample < GRAY_LeadPath.STEP)
			return;
		m_fSettle -= m_fSample;
		Step(m_fSample, timeSlice);
		m_fSample = 0;
		if (!tracking && !m_Set.Moving() && (m_fSettle <= 0 || m_Path.Sleeping()))
			Animate(false);
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		Animate(false);
		if (m_Loadout)
			m_Loadout.m_OnLoadoutChangedInvoker.Remove(ClothesChanged);
		GetGame().GetCallqueue().Remove(RefitClothes);
		if (m_Camera)
			m_Camera.GetThirdPersonSwitchInvoker().Remove(Perspective);
		if (m_HeadSlot)
		{
			m_HeadSlot.GetAttachedEntityInvoker().Remove(HeadChanged);
			m_HeadSlot.GetDetachedEntityInvoker().Remove(HeadChanged);
		}
		GetGame().GetCallqueue().Remove(Refit);
		GetGame().GetCallqueue().Remove(FollowMode);
		if (m_Gadget && m_Gadget.GRAY_WornView == this)
		{
			m_Gadget.GRAY_WornView = null;
			SetControl(false);
		}
		if (m_Set)
			m_Set.Release();
		if (m_Headset && !m_bSecondary)
			m_Headset.Release();
		else if (m_Headset && m_bPressed)
			m_Headset.Press(false, true);
		m_Headset = null;
		if (m_Lower)
			m_Lower.Release();
		if (m_Upper)
			m_Upper.Release();
		if (m_Collar)
			delete m_Collar;
	}
}

//! The manager has no remote visibility callback for an existing gadget moving
//! between slot and hand. Only an attached, currently visible lead observes it.
modded class SCR_RadioComponent
{
	GRAY_WearView GRAY_WornView;

	//------------------------------------------------------------------------------------------------
	override void ModeSwitch(EGadgetMode mode, IEntity charOwner)
	{
		super.ModeSwitch(mode, charOwner);
		if (GRAY_WornView)
			GRAY_WornView.ChangedMode();
		else if (mode == EGadgetMode.IN_HAND && charOwner)
		{
			// A third receiver costs no additional worn rig. Let it take
			// the second physical output while the user inspects it.
			SCR_VoNComponent mic = GRAY_AudioLead.Wearer(charOwner);
			if (mic && mic.GRAY_PluggedInto(GetRadioComponent()))
				mic.GRAY_LeadsChanged();
		}
	}
}

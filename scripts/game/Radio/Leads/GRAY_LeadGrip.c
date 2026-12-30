//! Use Slider's two-bone arm pose only when the operator has a free hand.
//! Use the visible wrist itself as the reference. The unarmed animation can
//! move LeftHandProp independently of the hand during a camera or stance change.
class GRAY_LeadGrip : GRAY_RadioPose
{
	// Centre of the earpiece in the imported H-250, in metres.
	protected static const vector EAR_CAP = "0 0.069 0.0274";
	protected vector m_aMount[4];
	protected vector m_aWrist[4];
	protected TNodeId m_aFingers[12];
	protected float m_fCurl;
	protected float m_fLift = 1;
	protected vector m_aPickup[4];
	protected bool m_bReaching;

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadGrip(IEntity body)
	{
		m_Prop = m_Hand.Bone;
		m_fRaiseDuration = 0.22;
		// Keep the grip rigid. Derive the required wrist from an earpiece
		// position and the handset orientation in the character's head frame.
		Math3D.AnglesToMatrix("-174.378 30.0385 76.9131", m_aMount);
		m_aMount[3] = "-0.00539 0.08813 -0.02401";
		vector phone[4], inverse[4], identity[4];
		Math3D.DirectionAndUpMatrix(Vector(-0.959, -0.065, 0.257).Normalized(), Vector(0.273, 0.321, 0.907).Normalized(), phone);
		phone[3] = Vector(0.099, 0.037, -0.009) - EAR_CAP.Multiply3(phone);
		Math3D.MatrixIdentity4(identity);
		Math3D.MatrixInvMultiply4(m_aMount, identity, inverse);
		Math3D.MatrixMultiply4(phone, inverse, m_aWrist);
		Configure(vector.Zero, vector.Zero, vector.Zero, 0);
		// Bias the elbow down in standing and let the sleeve plant in prone.
		SetRemote("-12 24 0");
		UseFixedGrip();
		Animation anim = body.GetAnimation();
		string fingers[4] = {"LeftHandIndex", "LeftHandMiddle", "LeftHandRing", "LeftHandPinky"};
		for (int i = 0; i < 4; i++)
		{
			for (int j = 0; j < 3; j++)
				m_aFingers[i * 3 + j] = anim.GetBoneIndex(fingers[i] + (j + 2).ToString());
		}
	}

	//------------------------------------------------------------------------------------------------
	static vector CableExit(ChimeraCharacter body)
	{
		vector frame[4];
		body.GetWorldTransform(frame);
		// The server has no cosmetic hand pose. Estimate the cord outlet
		// beside the cheek in body space, independent of a client's camera.
		vector exit = "-0.094 -0.055 0.142";
		return body.EyePosition() + exit.Multiply3(frame);
	}

	//------------------------------------------------------------------------------------------------
	void Reach(IEntity mount, vector pickup[4])
	{
		vector base[4], world[4], phone[4], inverse[4], identity[4];
		mount.GetWorldTransform(base);
		Math3D.MatrixMultiply4(base, pickup, world);
		m_Body.GetWorldTransform(base);
		Math3D.MatrixInvMultiply4(base, world, phone);
		// A side or rear hook can be outside the arm's working space.
		// Let the receiver travel the remaining distance to an open palm.
		Math3D.MatrixIdentity4(identity);
		Math3D.MatrixInvMultiply4(m_aMount, identity, inverse);
		Math3D.MatrixMultiply4(phone, inverse, m_aPickup);
		m_bReaching = true;
		m_fLift = 0;
	}

	//------------------------------------------------------------------------------------------------
	float GripDuration()
	{
		return m_fRaiseDuration;
	}

	//------------------------------------------------------------------------------------------------
	static void RotateGrip(vector from[4], vector to[4], float weight, out vector result[4])
	{
		float a[4], b[4], q[4];
		Math3D.MatrixToQuat(from, a);
		Math3D.MatrixToQuat(to, b);
		if (Math3D.QuatDot(a, b) < 0)
			Math3D.QuatScale(b, -1);
		Math3D.QuatLerp(q, a, b, weight);
		Math3D.QuatNormalize(q);
		Math3D.QuatToMatrix(q, result);
	}

	//------------------------------------------------------------------------------------------------
	override protected void AdjustMount(vector head[4], vector mount[4])
	{
		if (m_fLift >= 1)
		{
			Math3D.MatrixMultiply4(head, m_aWrist, mount);
			return;
		}

		// Let the receiver tip into the palm. Turn it upright while it is
		// still out in front, before drawing the elbow back to the ribs.
		float t = m_fLift * m_fLift * (3 - 2 * m_fLift);
		vector target[4];
		Math3D.MatrixMultiply4(head, m_aWrist, target);
		vector shoulder = m_Arm.Pose[3];
		vector reach = m_aPickup[3] - shoulder;
		reach[0] = Math.Clamp(reach[0], -0.29, 0.33);
		reach[1] = Math.Clamp(reach[1], -0.38, 0.22);
		reach[2] = Math.Max(0.32, reach[2]);
		// Leave a little elbow bend even at the limit of the stock arm.
		float length = vector.Distance(shoulder, m_Forearm.Pose[3]) + vector.Distance(m_Forearm.Pose[3], m_Hand.Pose[3]);
		float limit = Math.Max(0.05, length - 0.065);
		if (reach.LengthSq() > limit * limit)
			reach = reach.Normalized() * limit;
		// Aim the knuckles along the reach. Keep the back of the hand
		// facing up and out even if a hook presents the phone upside down.
		vector palm[4], catchPose[4];
		palm[1] = (reach + Vector(0.08, 0.14, 0)).Normalized();
		palm[0] = (palm[1] * Vector(-0.42, 1, 0)).Normalized();
		palm[2] = palm[0] * palm[1];
		RotateGrip(palm, m_aPickup, 0.22, catchPose);
		float roll = t + 0.48 * t * (1 - t);
		RotateGrip(catchPose, target, roll, mount);
		float sweep = Math.Clamp(0.075 + reach[0] * 0.16, 0.03, 0.12);
		vector arc = Vector(-sweep, 0.03, 0.045);
		mount[3] = vector.Lerp(shoulder + reach, target[3], t) + arc * (4 * t * (1 - t));
	}

	//------------------------------------------------------------------------------------------------
	//! The wrist is still down at the operator's waist during the first
	//! half of the reach. Bring the receiver to the intended contact point
	//! and let the fingers take over as they close around it.
	float Approach(vector cradle, vector phone[4], float progress)
	{
		if (m_fLift > 0 || progress >= 1)
			return progress;
		float delay = Math.Clamp(0.72 - vector.Distance(cradle, phone[3]) * 0.7, 0.08, 0.6);
		return Math.Clamp((progress - delay) / (0.9 - delay), 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Curl(float weight)
	{
		if (weight == m_fCurl || !m_Body || !m_Body.GetAnimation())
			return;
		Animation anim = m_Body.GetAnimation();
		m_fCurl = weight;
		vector local[4];
		for (int i = 0; i < 3; i++)
		{
			float angle = 25;
			if (i == 1)
				angle = 41;
			else if (i == 2)
				angle = 15;
			local[3] = vector.Zero;
			for (int j = i; j < 12; j += 3)
			{
				// The middle and ring fingers catch first. The index settles last.
				float curl = weight;
				if (m_bReaching)
				{
					float lag = Math.AbsFloat(j / 3 - 1.25) * 0.1 + i * 0.045;
					if (j < 3)
						lag += 0.1;
					float u = Math.Clamp((weight - lag) / 0.68, 0, 1);
					curl = u * u * (3 - 2 * u);
				}
				Math3D.AnglesToMatrix(Vector(0, angle * curl, 0), local);
				if (m_aFingers[j] != -1)
					anim.SetBoneMatrix(m_Body, m_aFingers[j], local);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Clear()
	{
		// Streaming can destroy the wearer before its components release the grip.
		if (!m_Body || m_Body.IsDeleted())
			return;
		Curl(0);
		super.Clear();
	}

	//------------------------------------------------------------------------------------------------
	bool Lower(float dt)
	{
		if (!m_Body)
			return false;
		Update(dt, false, vector.Zero, null);
		if (m_bReaching)
			Curl(Math.Min(m_fCurl, Math.Max(0, (m_fBlend - 0.55) / 0.45)));
		else
			Curl(m_fBlend);
		return m_fBlend > 0;
	}

	//------------------------------------------------------------------------------------------------
	void Pose(float dt)
	{
		if (m_fBlend >= 1 && m_fLift < 1)
			m_fLift = Math.Min(1, m_fLift + dt / 0.20);
		Update(dt, true, vector.Zero, null);
		if (m_bReaching)
			Curl(Math.Clamp((m_fBlend - 0.68) / 0.32, 0, 1));
		else
			Curl(m_fBlend * m_fBlend);
	}

	//------------------------------------------------------------------------------------------------
	//! Let the engine carry the receiver through animation and render interpolation.
	bool Attach(IEntity phone)
	{
		if (phone.GetParent() == m_Body && phone.GetPivot() == m_Hand.Bone)
			return true;
		IEntity parent = phone.GetParent();
		if (parent)
			parent.RemoveChild(phone, true);
		m_Body.AddChild(phone, m_Hand.Bone, EAddChildFlags.AUTO_TRANSFORM);
		if (phone.GetParent() != m_Body)
			return false;
		phone.SetLocalTransform(m_aMount);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! SetBoneMatrix queues the arm solve for render. GetBoneMatrix still
	//! returns the previous solve in POSTFRAME. Once the wrist has full
	//! weight, use the queued pose so the cable and its child render together.
	bool SocketPose(IEntity mount, out vector phone[4])
	{
		if (!m_bAnchored || !m_Body || !mount)
			return false;
		vector frame[4], rack[4], local[4], wrist[4];
		m_Body.GetWorldTransform(frame);
		mount.GetWorldTransform(rack);
		frame[3] = frame[3] - rack[3];
		rack[3] = vector.Zero;
		Math3D.MatrixInvMultiply4(rack, frame, local);
		if (m_bReaching || m_fBlend >= 1)
			Math3D.MatrixMultiply4(local, m_Hand.Goal, wrist);
		else
			Math3D.MatrixMultiply4(local, m_Hand.Pose, wrist);
		Math3D.MatrixMultiply4(wrist, m_aMount, phone);
		return true;
	}
}

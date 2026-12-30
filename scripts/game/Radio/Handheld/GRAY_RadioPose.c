//! Apply only rotational corrections to the holding arm. Each joint keeps its animation's translation.
class GRAY_RadioJoint
{
	TNodeId Bone;
	vector Pose[4];
	vector Base[4];
	vector Goal[4];
	protected vector m_Delta[4];

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioJoint(Animation anim, string name)
	{
		Bone = anim.GetBoneIndex(name);
		Math3D.MatrixIdentity4(m_Delta);
	}

	//------------------------------------------------------------------------------------------------
	bool Read(Animation anim, GRAY_RadioJoint parent)
	{
		if (!anim.GetBoneMatrix(Bone, Pose))
			return false;

		// Undo last frame's additive rotation before solving this frame's underlying animation.
		vector inverse[4], local[4];
		Math3D.MatrixGetInverse3(m_Delta, inverse);
		if (parent)
			Math3D.MatrixInvMultiply3(parent.Pose, Pose, local);
		else
			Math3D.MatrixCopy(Pose, local);
		Math3D.MatrixMultiply3(local, inverse, Base);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Aim(vector axis, vector rollAxis)
	{
		Goal[1] = axis.Normalized();
		Goal[2] = (rollAxis * Goal[1]).Normalized();
		Goal[0] = Goal[1] * Goal[2];
	}

	//------------------------------------------------------------------------------------------------
	void Apply(IEntity body, Animation anim, GRAY_RadioJoint parent, float weight)
	{
		vector local[4], delta[4];
		if (parent)
			Math3D.MatrixInvMultiply3(parent.Goal, Goal, local);
		else
			Math3D.MatrixCopy(Goal, local);
		Math3D.MatrixInvMultiply3(Base, local, delta);
		float a[4], b[4], q[4];
		Math3D.QuatIdentity(a);
		Math3D.MatrixToQuat(delta, b);
		if (Math3D.QuatDot(a, b) < 0)
			Math3D.QuatScale(b, -1);
		Math3D.QuatLerp(q, a, b, weight);
		Math3D.QuatNormalize(q);
		Math3D.QuatToMatrix(q, m_Delta);
		m_Delta[3] = vector.Zero;
		anim.SetBoneMatrix(body, Bone, m_Delta);
	}

	//------------------------------------------------------------------------------------------------
	void Clear(IEntity body, Animation anim)
	{
		Math3D.MatrixIdentity4(m_Delta);
		anim.SetBoneMatrix(body, Bone, m_Delta);
	}
}

//! Two-bone solve with a left elbow pole and an invariant hand-to-prop grip.
class GRAY_RadioPose
{
	protected ref GRAY_RadioJoint m_Arm;
	protected ref GRAY_RadioJoint m_Forearm;
	protected ref GRAY_RadioJoint m_Hand;
	protected TNodeId m_Prop;
	protected IEntity m_Body;
	protected float m_fBlend;
	protected float m_fRaiseDuration = 0.34;
	protected float m_fSwingEnd;

	void Swing()
	{
		m_fSwingEnd = m_Body.GetWorld().GetWorldTime() + 650;
	}
	protected TNodeId m_Head;
	protected vector m_View[4];
	protected vector m_Turn;
	protected float m_fRoll;
	protected bool m_bAnchored;
	protected bool m_bReturning;
	protected float m_fSettle;
	protected bool m_bRemote;
	protected vector m_Bearing;
	protected vector m_GripAngles;
	protected vector m_GripOffset;
	protected vector m_Keypad;
	protected float m_fPivot;
	protected ref GRAY_RadioJoint m_Twist;
	protected float m_fPalmYaw;

	// A compact set can reach every control without rolling it through the fingers.
	void UseFixedGrip(float frontYaw = 0)
	{
		m_fPalmYaw = m_GripAngles[0] - frontYaw;
		Animation anim = m_Body.GetAnimation();
		m_Twist = new GRAY_RadioJoint(anim, "LeftForeArmTwist");
	}

	//------------------------------------------------------------------------------------------------
	void Configure(vector angles, vector offset, vector keypad, float pivot)
	{
		m_GripAngles = angles;
		m_GripOffset = offset;
		m_Keypad = keypad;
		m_fPivot = pivot;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioPose(IEntity body)
	{
		m_Body = body;
		Animation anim = body.GetAnimation();
		m_Arm = new GRAY_RadioJoint(anim, "LeftArm");
		m_Forearm = new GRAY_RadioJoint(anim, "LeftForeArm");
		m_Hand = new GRAY_RadioJoint(anim, "LeftHand");
		m_Head = anim.GetBoneIndex("Head");
		m_Prop = anim.GetBoneIndex("LeftHandProp");
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		if (!m_Body || !m_fBlend)
			return;
		Animation anim = m_Body.GetAnimation();
		if (anim)
		{
			m_Arm.Clear(m_Body, anim);
			m_Forearm.Clear(m_Body, anim);
			if (m_Twist)
				m_Twist.Clear(m_Body, anim);
			m_Hand.Clear(m_Body, anim);
		}
		m_bAnchored = false;
		m_bReturning = false;
		m_fSettle = 0;
		m_fBlend = 0;
	}

	//------------------------------------------------------------------------------------------------
	vector Bearing()
	{
		if (!m_bAnchored)
			return vector.Zero;
		return Math3D.MatrixToAngles(m_View);
	}

	//------------------------------------------------------------------------------------------------
	void SetRemote(vector aim)
	{
		m_bRemote = true;
		m_Bearing = aim;
	}

	//------------------------------------------------------------------------------------------------
	// Recover the short eye-to-hand vector before either end is rounded to terrain
	// coordinates. The world camera remains authoritative for viewing direction.
	vector EyeToGrip()
	{
		if (!m_Body || m_bRemote || !m_bAnchored)
			return vector.Zero;
		Animation anim = m_Body.GetAnimation();
		vector head[4], prop[4], model[4];
		if (!anim || !anim.GetBoneMatrix(m_Head, head) || !anim.GetBoneMatrix(m_Prop, prop))
			return vector.Zero;
		vector eye = head[3] + head[1] * 0.03 - head[2] * 0.07;
		vector grip = prop[3] + prop[0] * m_GripOffset[0] + prop[1] * m_GripOffset[1] + prop[2] * m_GripOffset[2];
		vector offset = grip - eye;
		m_Body.GetWorldTransform(model);
		return model[0] * offset[0] + model[1] * offset[1] + model[2] * offset[2];
	}

	//------------------------------------------------------------------------------------------------
	void RestGrip(InventoryStorageSlot slot)
	{
		vector rest[4];
		Math3D.AnglesToMatrix(m_GripAngles, rest);
		rest[3] = m_GripOffset;
		slot.SetAdditiveTransformLS(rest);
		m_fRoll = 0;
	}

	//------------------------------------------------------------------------------------------------
	// A handset may choose another target while retaining the same wrist attachment and elbow solve.
	protected void AdjustMount(vector head[4], vector mount[4])
	{
	}

	//------------------------------------------------------------------------------------------------
	void Update(float dt, bool raised, vector turn, InventoryStorageSlot slot)
	{
		if (!m_Body)
			return;
		if (raised)
			m_fSwingEnd = 0;
		float left = m_fSwingEnd - m_Body.GetWorld().GetWorldTime();
		bool swinging = left > 0;
		if (!raised && !swinging && m_fBlend <= 0)
			return;
		if (swinging)
			m_fBlend = Math.Clamp(Math.Min((650 - left) / 170, left / 215), 0.001, 1);
		else if (raised)
			m_fBlend = Math.Min(1, m_fBlend + dt / m_fRaiseDuration);
		else if (m_fBlend <= dt / 0.26)
		{
			if (slot && m_fRoll)
				RestGrip(slot);
			Clear();
			return;
		}
		else
			m_fBlend -= dt / 0.26;

		Animation anim = m_Body.GetAnimation();
		vector prop[4], camera[4], model[4], view[4];
		if (!anim || !anim.GetBoneMatrix(m_Prop, prop) || !m_Arm.Read(anim, null) || !m_Forearm.Read(anim, m_Arm))
			return;
		GRAY_RadioJoint parent = m_Forearm;
		if (m_Twist && m_Twist.Read(anim, m_Forearm))
			parent = m_Twist;
		if (!m_Hand.Read(anim, parent))
			return;

		if (!m_bRemote)
		{
			m_Body.GetWorldTransform(model);
			m_Body.GetWorld().GetCurrentCamera(camera);
			// Subtract the origins before rotating to keep precision on large terrains.
			camera[3] = camera[3] - model[3];
			model[3] = vector.Zero;
			Math3D.MatrixInvMultiply4(model, camera, view);
		}

		// Keep a body-space target while the head looks away. In third person use the character's
		// eye position for the grip, never the external camera position.
		vector head[4], eye[4];
		if (anim.GetBoneMatrix(m_Head, head))
		{
			Math3D.AnglesToMatrix("180 0 0", eye);
			eye[3] = "0 0.03 -0.07";
			vector localEye[4];
			Math3D.MatrixMultiply4(head, eye, localEye);
			if (m_bRemote || vector.DistanceSq(head[3], view[3]) > 0.09)
				Math3D.MatrixCopy(localEye, view);
			else
			{
				// Use the stock first-person head offset directly in model space. A round
				// trip through world coordinates quantizes small idle movements.
				float separation = vector.Distance(localEye[3], view[3]);
				float blend = Math.Clamp((separation - 0.01) / 0.02, 0, 1);
				view[3] = vector.Lerp(localEye[3], view[3], blend);
			}
		}

		// Allow the initial inspection animation to settle, then leave the sight free
		// to move across the keys. Keep this reference until the arm is fully down.
		if (!m_bAnchored)
			Math3D.MatrixCopy(view, m_View);
		if (m_bRemote && raised)
			Math3D.AnglesToMatrix(m_Bearing, m_View);
		else if (raised && m_fSettle < 0.10)
		{
			float follow = 1 - Math.Pow(0.5, dt / 0.028);
			m_View[2] = vector.Lerp(m_View[2], view[2], follow).Normalized();
			m_View[0] = (view[1] * m_View[2]).Normalized();
			m_View[1] = m_View[2] * m_View[0];
			m_fSettle += dt;
		}

		// Dampen sub-centimetre head noise without trailing a crouch or a lean.
		float distance = vector.Distance(view[3], m_View[3]);
		float response = Math.Max(1 - Math.Pow(0.5, dt / 0.012), Math.Min(1, distance / 0.009));
		m_View[3] = vector.Lerp(m_View[3], view[3], response);
		Math3D.MatrixCopy(m_View, view);
		m_bAnchored = true;

		// A quick re-raise starts with the wrist still turned from the previous view.
		if (!raised)
			m_bReturning = true;
		else if (m_bReturning)
		{
			m_Turn = vector.Lerp(m_Turn, turn, 1 - Math.Pow(0.5, dt / 0.042));
			m_bReturning = vector.DistanceSq(m_Turn, turn) > 0.01;
		}
		else
			m_Turn = turn;
		float wrist = Math.Clamp(m_Turn[0], -58, 56);
		float excess = m_Turn[0] - wrist;
		if (m_Twist)
			wrist = Math.Clamp(m_Turn[0] - m_fPalmYaw, -58, 56);
		else if (slot && excess != m_fRoll)
		{
			vector roll[4];
			Math3D.AnglesToMatrix(m_GripAngles + Vector(excess, 0, 0), roll);
			roll[3] = m_GripOffset;
			slot.SetAdditiveTransformLS(roll);
			m_fRoll = excess;
		}

		vector mount[4], grip[4], offset[4], target[4];
		Math3D.MatrixInvMultiply4(prop, m_Hand.Pose, grip);
		Math3D.AnglesToMatrix(Vector(wrist, -4 + m_Turn[1], 0), offset);
		if (m_Twist)
		{
			// Tilt around the radio's horizontal axis, then align the supporting hand.
			vector face[4], support[4];
			Math3D.AnglesToMatrix(Vector(wrist + m_fPalmYaw, -4 + m_Turn[1], 0), face);
			Math3D.AnglesToMatrix(Vector(-m_fPalmYaw, 0, 0), support);
			Math3D.MatrixMultiply3(face, support, offset);
		}
		// Pivot at the keypad so it does not arc out of sight during a tilt.
		float side = Math.AbsFloat(wrist) / 58;
		offset[3] = m_Keypad + Vector(0.01 * side, 0, 0.028 * side) - offset[1] * m_fPivot;
		// Leave room for the extended switch pack as the screw turns into view.
		if (m_Twist)
			offset[3] = offset[3] + Vector(0, 0.024, 0.016) * Math.Clamp((-m_Turn[0] - 12) / 50, 0, 1);
		float swingPhase;
		if (swinging)
		{
			// Cock the elbow out by the left shoulder. Sweep the fist over
			// the target in an arc while the battery stays directly below the grip.
			float drive = Math.Clamp((480 - left) / 145, 0, 1);
			swingPhase = drive * drive * (1.65 - 0.65 * drive);
			vector start = "-0.226 0.067 0.277";
			vector crest = "-0.060 0.206 0.301";
			vector contact = "-0.009 0.008 0.304";
			vector rising = vector.Lerp(start, crest, swingPhase);
			vector falling = vector.Lerp(crest, contact, swingPhase);
			float recoil = Math.Clamp((312 - left) / 85, 0, 1);
			float rebound = recoil * (2 - recoil);
			Math3D.AnglesToMatrix(Vector(-24 + 31 * swingPhase, 0, 0), offset);
			offset[3] = vector.Lerp(rising, falling, swingPhase) + Vector(0.026, 0.028, -0.012) * rebound;
		}
		Math3D.MatrixMultiply4(view, offset, mount);
		AdjustMount(head, mount);
		Math3D.MatrixMultiply4(mount, grip, target);
		Math3D.MatrixCopy(target, m_Hand.Goal);

		vector shoulder = m_Arm.Pose[3];
		float upper = vector.Distance(shoulder, m_Forearm.Pose[3]);
		float lower = vector.Distance(m_Forearm.Pose[3], m_Hand.Pose[3]);
		if (upper < 0.08 || lower < 0.08 || upper > 0.6 || lower > 0.6)
		{
			Clear();
			return;
		}

		vector reach = target[3] - shoulder;
		float reachLimit = upper + lower - 0.001;
		if (swinging)
			reachLimit = (upper + lower) * 0.87;
		float span = Math.Clamp(reach.Length(), 0.06, reachLimit);
		vector axis = reach.Normalized();
		float along = (upper * upper - lower * lower + span * span) / (2 * span);
		float bend = Math.Sqrt(Math.Max(0, upper * upper - along * along));
		vector pole = -view[0] * 0.82 - view[1] + view[2] * 0.32;
		if (swinging)
			pole = -view[0] * (1.25 - 0.75 * swingPhase) - view[1] - view[2] * 0.2;
		vector elbow = axis * along + (pole - axis * vector.Dot(axis, pole)).Normalized() * bend;
		vector forearm = axis * span - elbow;
		vector cuff;
		if (m_Twist)
		{
			// The elbow hinge is upper-arm Z and forearm X in the bind pose.
			// Use the bend plane instead of projecting an unrelated animated axis.
			m_Arm.Aim(elbow, -forearm);
			// Recover the cuff axis from the LeftHand bind rotation, and
			// distribute the turn across the forearm and its twist bone.
			cuff = m_Hand.Goal[2] * 0.91717 + m_Hand.Goal[1] * 0.20794 - m_Hand.Goal[0] * 0.33994;
			vector hinge = (elbow * forearm).Normalized();
			m_Forearm.Aim(forearm, vector.Lerp(hinge, cuff, 0.36));
		}
		else
		{
			m_Arm.Aim(elbow, m_Arm.Base[0]);
			vector rawForearm[4];
			Math3D.MatrixMultiply3(m_Arm.Base, m_Forearm.Base, rawForearm);
			m_Forearm.Aim(forearm, rawForearm[0]);
		}

		float w = m_fBlend * m_fBlend * (3 - 2 * m_fBlend);
		m_Arm.Apply(m_Body, anim, null, w);
		m_Forearm.Apply(m_Body, anim, m_Arm, w);
		if (parent == m_Twist)
		{
			m_Twist.Aim(m_Forearm.Goal[1], cuff);
			m_Twist.Apply(m_Body, anim, m_Forearm, w);
		}
		m_Hand.Apply(m_Body, anim, parent, w);
	}
}

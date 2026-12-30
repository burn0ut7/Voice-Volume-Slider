//! Compact supports follow the sleeve, knuckles and extended thumb. Built
//! only for a raised radio and sampled only while the cord itself is moving.
class GRAY_LeadCuff
{
	protected vector m_vWrist;
	protected vector m_vElbow;
	protected vector m_vPalm;
	protected vector m_vThumb;
	protected vector m_vOut;
	protected float m_fSleeve;
	protected float m_fPalm;

	//------------------------------------------------------------------------------------------------
	bool Fit(IEntity body, IEntity mount)
	{
		vector wrist[4], elbow[4], hand[4], thumb[4];
		if (!GRAY_LeadOutlet.SocketOn(body, "LeftHand", mount, wrist)
			|| !GRAY_LeadOutlet.SocketOn(body, "LeftForeArm", mount, elbow)
			|| !GRAY_LeadOutlet.SocketOn(body, "LeftHandMiddle2", mount, hand))
			return false;
		m_vWrist = wrist[3];
		m_vElbow = elbow[3] - m_vWrist;
		m_vPalm = hand[3] - m_vWrist;
		m_fSleeve = 1 / Math.Max(0.0001, m_vElbow.LengthSq());
		m_fPalm = 1 / Math.Max(0.0001, m_vPalm.LengthSq());
		m_vOut = vector.Zero;
		if (GRAY_LeadOutlet.SocketOn(body, "LeftHandThumb4", mount, thumb))
		{
			m_vThumb = thumb[3] - m_vWrist;
			vector side = m_vThumb - m_vPalm;
			if (side.LengthSq() > 0.0001)
				m_vOut = side.Normalized();
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Pin on the existing side of the arm. Extra clearance covers the span
	//! between nodes and the smoothing of the displayed centreline.
	protected vector Outside(vector delta, vector axis, float inverse, float radius)
	{
		float t = Math.Clamp(vector.Dot(delta, axis) * inverse, 0, 1);
		vector normal = delta - axis * t;
		float d = normal.LengthSq();
		if (d >= radius * radius)
			return delta;
		if (d < 0.00000001)
			return delta - Vector(0, 0, radius);
		return delta + normal * (radius / Math.Sqrt(d) - 1);
	}

	//------------------------------------------------------------------------------------------------
	vector Project(vector p)
	{
		vector delta = p - m_vWrist;
		delta = Outside(delta, m_vElbow, m_fSleeve, 0.068);
		if (delta.LengthSq() >= 0.04)
			return m_vWrist + delta;
		delta = Outside(delta, m_vPalm, m_fPalm, 0.065);

		// The thumb lies against the case. Slide across the exposed side of
		// the knuckle rather than allowing a shortcut between it and the set.
		vector tip = delta - m_vThumb;
		if (tip.LengthSq() < 0.0049 && m_vOut != vector.Zero)
		{
			float lateral = vector.Dot(tip, m_vOut);
			float offset = 0.043 * 0.043 - (tip.LengthSq() - lateral * lateral);
			if (offset > 0)
				delta += m_vOut * Math.Max(0, Math.Sqrt(offset) - lateral);
		}
		return m_vWrist + delta;
	}
}

//! Cache only the selected arm's three joint IDs. The two cables use
//! different frames, but each needs just one relative transform per pose.
class GRAY_LeadArm
{
	protected IEntity m_Wearer;
	protected TNodeId m_Elbow;
	protected TNodeId m_Wrist;
	protected TNodeId m_Hand;
	protected bool m_bLeft;
	protected vector m_vRest;

	//------------------------------------------------------------------------------------------------
	bool WristMoved(float thresholdSq = 0.000025)
	{
		if (!m_Wearer || m_Wrist == -1)
			return false;
		Animation anim = m_Wearer.GetAnimation();
		vector pose[4];
		return anim && anim.GetBoneMatrix(m_Wrist, pose) && vector.DistanceSq(pose[3], m_vRest) > thresholdSq;
	}

	//------------------------------------------------------------------------------------------------
	bool Read(IEntity body, IEntity mount, bool left, out vector forearm, out vector palm, out vector fingers)
	{
		Animation anim = body.GetAnimation();
		if (!anim)
			return false;
		if (body != m_Wearer || left != m_bLeft)
		{
			m_Wearer = body;
			m_bLeft = left;
			string side = "Right";
			if (left)
				side = "Left";
			m_Elbow = anim.GetBoneIndex(side + "ForeArm");
			m_Wrist = anim.GetBoneIndex(side + "Hand");
			m_Hand = anim.GetBoneIndex(side + "HandMiddle2");
		}
		vector wrist[4], elbow[4], hand[4];
		if (m_Elbow == -1 || m_Wrist == -1 || m_Hand == -1 || !anim.GetBoneMatrix(m_Wrist, wrist)
			|| !anim.GetBoneMatrix(m_Elbow, elbow) || !anim.GetBoneMatrix(m_Hand, hand))
			return false;
		vector base[4], frame[4], local[4];
		body.GetWorldTransform(base);
		mount.GetWorldTransform(frame);
		Math3D.MatrixInvMultiply4(frame, base, local);
		m_vRest = wrist[3];
		forearm = elbow[3].Multiply4(local);
		palm = wrist[3].Multiply4(local);
		fingers = hand[3].Multiply4(local);
		return true;
	}
}

//! The grip hand has to be excluded from world traces. The other arm
//! remains a moving support, even when the wearer is also the driver.
class GRAY_LeadSleeve : GRAY_LeadCuff
{
	protected ref GRAY_LeadArm m_Arm = new GRAY_LeadArm();
	protected vector m_vOrigin;
	protected vector m_vMiddle;
	protected float m_fExtent;
	protected float m_fFree;
	bool Moved;
	bool Seated;

	//------------------------------------------------------------------------------------------------
	bool WristMoved()
	{
		return m_Arm.WristMoved(0.000004);
	}

	//------------------------------------------------------------------------------------------------
	// Reuse distances from the last contact pass. At speed a distant
	// hand has more room before a fresh solve is needed between ticks.
	bool Closing()
	{
		float allowance = 0.003 + 0.55 * m_fFree;
		return m_Arm.WristMoved(allowance * allowance);
	}

	//------------------------------------------------------------------------------------------------
	bool Track(IEntity body, IEntity mount, vector origin)
	{
		vector p, up, down;
		if (!m_Arm.Read(body, mount, false, up, p, down))
			return false;
		up -= p;
		down -= p;
		m_vOrigin = origin;
		Moved = vector.DistanceSq(p, m_vWrist) > 0.000004 || vector.DistanceSq(up, m_vElbow) > 0.000004
			|| vector.DistanceSq(down, m_vPalm) > 0.000004;
		if (!Moved)
			return true;
		m_fFree = 0.030;
		m_vWrist = p;
		m_vElbow = up;
		m_vPalm = down;
		m_fSleeve = 1 / Math.Max(0.0001, up.LengthSq());
		m_fPalm = 1 / Math.Max(0.0001, down.LengthSq());
		m_vMiddle = p + (up + down) * 0.5;
		m_fExtent = Math.Max(vector.Distance(up, down) * 0.5, vector.Distance(p, m_vMiddle)) + 0.063;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Closest points of two finite segments. Clamp at the elbow and
	// knuckles, then recompute the point on the cord for that end cap.
	protected float Touch(vector start, vector dir, float lengthSq, vector bone, float inverse, float radius, float limit, inout vector normal)
	{
		float along = vector.Dot(bone, dir);
		float distance = vector.Dot(dir, start);
		float height = vector.Dot(bone, start);
		float det = lengthSq - along * along * inverse;
		float t;
		if (det > 0.00000001)
			t = Math.Clamp((along * height * inverse - distance) / det, 0, 1);
		float u = Math.Clamp((height + along * t) * inverse, 0, 1);
		t = Math.Clamp((along * u - distance) / lengthSq, 0, 0.99999);
		if (t >= limit)
			return limit;
		vector offset = start + dir * t - bone * u;
		float d = offset.LengthSq();
		if (m_fFree > 0 && d < (radius + m_fFree) * (radius + m_fFree))
			m_fFree = Math.Max(0, Math.Sqrt(d) - radius);
		if (d >= radius * radius)
			return limit;
		normal = offset.Normalized();
		return t;
	}

	//------------------------------------------------------------------------------------------------
	float Hit(vector a, vector b, float radius, float limit, out vector normal)
	{
		float reach = m_fExtent + radius + m_fFree;
		if (Math3D.PointLineSegmentDistanceSqr(m_vMiddle, a, b) > reach * reach)
			return limit;
		vector start = a - m_vWrist;
		vector dir = b - a;
		float lengthSq = dir.LengthSq();
		limit = Touch(start, dir, lengthSq, m_vElbow, m_fSleeve, 0.061 + radius, limit, normal);
		return Touch(start, dir, lengthSq, m_vPalm, m_fPalm, 0.052 + radius, limit, normal);
	}

	//------------------------------------------------------------------------------------------------
	vector ClearTurn(vector point)
	{
		if (vector.DistanceSq(point, m_vMiddle) > (m_fExtent + 0.025) * (m_fExtent + 0.025))
			return point;
		vector delta = Outside(point - m_vWrist, m_vElbow, m_fSleeve, 0.080);
		return m_vWrist + Outside(delta, m_vPalm, m_fPalm, 0.071);
	}

	//------------------------------------------------------------------------------------------------
	override vector Project(vector p)
	{
		return ClearTurn(m_vOrigin + p) - m_vOrigin;
	}
}

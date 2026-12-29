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

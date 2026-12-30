//! The inboard jack can be behind a seated wearer. Carry the free span
//! around the torso, under a steering arm or outside a sleeve resting on the lap.
class GRAY_LeadTorso
{
	protected ref GRAY_LeadArm m_Arm = new GRAY_LeadArm();
	protected vector m_aSpine[4];
	protected vector m_vPalm;
	protected float m_fHand;
	protected float m_fTravel;
	protected vector m_vElbow;
	protected vector m_vSleeve;
	protected float m_fSpan;
	protected float m_fSpread;
	protected float m_fFront;
	protected float m_fSide;
	protected bool m_bElbow;
	protected bool m_bOver;
	protected vector m_vOutside;
	bool Moved;

	//------------------------------------------------------------------------------------------------
	bool WristMoved()
	{
		return m_bElbow && m_Arm.WristMoved();
	}

	//------------------------------------------------------------------------------------------------
	void Fit(vector pose[4], vector start, float padding, IEntity body, IEntity mount)
	{
		Math3D.MatrixCopy(pose, m_aSpine);
		m_aSpine[3] = pose[3] - start;
		m_fSpread = 0.244 / (0.168 + padding * 0.4);
		m_fFront = 0;
		if (GRAY_LeadWebbing.Rise(padding) > 0.008)
			m_fFront = 0.247 + padding;
		vector socket = (-m_aSpine[3]).InvMultiply3(m_aSpine);
		m_fSide = 1;
		if (socket[0] < 0)
			m_fSide = -1;

		// A dashboard lead can touch the wrist well below the shoulder.
		// Check the animated arm on the jack side, including the palm.
		vector elbow, wrist, knuckle;
		bool found = m_Arm.Read(body, mount, m_fSide < 0, elbow, wrist, knuckle);
		bool over = found && socket[2] >= 0.09 && socket[1] > 0.05 && socket[1] > elbow[1] + 0.025;
		Moved = found != m_bElbow || over != m_bOver;
		m_bElbow = found;
		m_bOver = over;
		if (!found)
			return;
		// Keep the fitted pose for sub-centimetre changes. On a fast
		// turn cover some travel between samples, then ease the extra
		// margin away as the steering hand stops.
		vector grip = m_vElbow + m_vSleeve;
		float travel = Math.Max(vector.DistanceSq(wrist, grip), vector.DistanceSq(knuckle, grip + m_vPalm));
		travel = Math.Max(travel, vector.DistanceSq(elbow, m_vElbow));
		if (!Moved && travel < 0.0001)
		{
			if (m_fTravel > 0)
			{
				m_fTravel = Math.Max(0, m_fTravel - 0.003);
				Moved = true;
			}
			return;
		}
		m_fTravel = 0;
		if (!Moved)
			m_fTravel = Math.Min(0.016, Math.Sqrt(travel) * 0.58);
		Moved = true;
		m_vElbow = elbow;
		m_vSleeve = wrist - elbow;
		m_vPalm = knuckle - wrist;
		m_fHand = 1 / Math.Max(0.0001, m_vPalm.LengthSq());
		m_fSpan = 1 / Math.Max(0.001, m_vSleeve.LengthSq());
		// A horizontal or lowered hand leaves no space between sleeve and
		// seat. Route around the forearm on that side, with hysteresis.
		if (m_bOver)
			m_vOutside = vector.Up;
		else if (socket[2] < 0.09 && (m_vSleeve[1] < -0.045 || (m_vOutside != vector.Zero && m_vSleeve[1] < 0.01)))
			m_vOutside = Vector(m_vSleeve[2], 0, -m_vSleeve[0]).Normalized() * m_fSide;
		else
			m_vOutside = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	// At the side of a moving sleeve a purely vertical projection can
	// kick a whole link below the arm in one step. Slide away from the
	// bone, favouring the established side on close contact.
	protected vector Slide(vector delta, float radius, vector side)
	{
		float gap = radius * radius - delta.LengthSq();
		if (gap <= 0)
			return vector.Zero;
		vector normal = delta + side * Math.Max(radius * 0.3, radius * 0.25 - vector.Dot(delta, side));
		normal.Normalize();
		float offset = vector.Dot(normal, delta);
		return normal * (Math.Sqrt(offset * offset + gap) - offset);
	}

	//------------------------------------------------------------------------------------------------
	vector Project(vector point)
	{
		vector p = (point - m_aSpine[3]).InvMultiply3(m_aSpine);
		if (p[1] < -0.26 || p[1] > 0.27)
			return point;
		// Allow for the curve between the control points. The top of a
		// magazine pouch pushes the return forwards as it drops below the belt.
		float z = p[2] - 0.013;
		float d = p[0] * p[0] + z * z * m_fSpread * m_fSpread;
		if (d < 0.244 * 0.244)
		{
			if (d < 0.0001)
				p[0] = m_fSide * 0.244;
			else
			{
				float grow = 0.244 / Math.Sqrt(d);
				p[0] = p[0] * grow;
				p[2] = 0.013 + z * grow;
			}
		}
		if (m_fFront > 0)
			p[2] = GRAY_LeadWebbing.Forward(p, m_fFront);
		if (m_bElbow && p[0] * m_fSide > -0.023)
		{
			vector axis = m_vOutside;
			if (axis == vector.Zero)
				axis = "0 -1 0";
			vector arm = p - m_vElbow;
			float t = Math.Clamp(vector.Dot(arm, m_vSleeve) * m_fSpan, 0, 1);
			float radius = 0.110;
			if (m_bOver)
				radius = 0.091 - t * 0.021;
			p += Slide(arm - m_vSleeve * t, radius + m_fTravel, axis);
			arm = p - m_vElbow - m_vSleeve;
			if (arm.LengthSq() < 0.053)
			{
				t = Math.Clamp(vector.Dot(arm, m_vPalm) * m_fHand, 0, 1);
				p += Slide(arm - m_vPalm * t, 0.085 + 1.4 * m_fTravel, axis);
			}
		}
		return p.Multiply4(m_aSpine);
	}
}

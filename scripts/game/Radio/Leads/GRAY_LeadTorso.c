//! The inboard jack can be behind a seated wearer. Carry the free span
//! around the torso, under a steering arm or outside a sleeve resting on the lap.
class GRAY_LeadTorso
{
	protected vector m_aSpine[4];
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
		string bone = "RightForeArm";
		string end = "RightHand";
		if (socket[0] < 0)
		{
			m_fSide = -1;
			bone = "LeftForeArm";
			end = "LeftHand";
		}
		// A low dashboard lead hangs below the driver's reach. A short
		// overhead lead can fall directly onto a raised arm at the controls.
		bool forward = socket[2] >= 0.09;
		bool nearArm = !forward || (socket[1] > 0.045 && socket[2] < 0.52);
		vector elbow[4], wrist[4];
		bool found = nearArm && GRAY_LeadOutlet.SocketOn(body, bone, mount, elbow)
			&& GRAY_LeadOutlet.SocketOn(body, end, mount, wrist);
		bool over = found && forward && socket[1] > elbow[3][1] + 0.025;
		Moved = found != m_bElbow || over != m_bOver;
		m_bElbow = found;
		m_bOver = over;
		if (!found)
			return;
		// Keep the fitted arm until it moves a centimetre. Steering can wake
		// an otherwise stationary patch, even when its two ends stay pinned.
		if (!Moved && vector.DistanceSq(elbow[3], m_vElbow) < 0.0001
			&& vector.DistanceSq(wrist[3], m_vElbow + m_vSleeve) < 0.0001)
			return;
		Moved = true;
		m_vElbow = elbow[3];
		m_vSleeve = wrist[3] - m_vElbow;
		m_fSpan = 1 / Math.Max(0.001, m_vSleeve.LengthSq() - m_vSleeve[1] * m_vSleeve[1]);
		// A horizontal or lowered hand leaves no space between sleeve and
		// seat. Route around the forearm on that side, with hysteresis.
		if (m_bOver)
			m_vOutside = vector.Up;
		else if (m_vSleeve[1] < -0.045 || (m_vOutside != vector.Zero && m_vSleeve[1] < 0.01))
			m_vOutside = Vector(m_vSleeve[2], 0, -m_vSleeve[0]).Normalized() * m_fSide;
		else
			m_vOutside = vector.Zero;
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
			vector arm = p - m_vElbow;
			float t = Math.Clamp((arm[0] * m_vSleeve[0] + arm[2] * m_vSleeve[2]) * m_fSpan, 0, 1);
			arm -= m_vSleeve * t;
			// Retain the side of contact. A radial correction can abruptly
			// flip the cord from below a steering arm to above it.
			vector axis = m_vOutside;
			if (axis == vector.Zero)
			{
				axis = "0 -1 0";
				// A taut span can run from behind the elbow to part way
				// down the forearm between two adjacent nodes. Ease it
				// below the elbow early to keep that chord clear.
				if (t == 0 && arm[2] < 0)
					arm[2] = arm[2] * 0.55;
			}
			float away = vector.Dot(arm, axis);
			float radius = 0.104;
			if (m_bOver)
				radius = 0.091 - t * 0.026;
			float r2 = radius * radius - (arm - axis * away).LengthSq();
			if (r2 > 0 && away > -0.16 && away < radius)
				p += axis * Math.Max(0, Math.Sqrt(r2) - away);
		}
		return p.Multiply4(m_aSpine);
	}
}

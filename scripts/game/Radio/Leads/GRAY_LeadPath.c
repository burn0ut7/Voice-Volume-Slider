//! Short, non-interactive cable in its mount's coordinate system. Endpoints are always pinned.
//! The two short tails are outside the solver so strain relief stays aligned with the plugs.
class GRAY_LeadPath
{
	static const int LINKS = 12;
	static const int COUNT = LINKS + 1;
	static const float STEP = 1.0 / 60.0;

	vector Start;
	vector End;
	vector Nodes[COUNT];
	ref GRAY_LeadContacts Contacts;
	ref GRAY_LeadSpan Span;
	ref GRAY_LeadCover Cover;
	ref GRAY_LeadCuff Cuff;
	GRAY_LeadWebbing Webbing;
	ref GRAY_LeadTorso Torso;
	ref GRAY_LeadLedge Ledge;
	protected ref GRAY_LeadWrap m_Wrap;
	protected vector m_aBefore[COUNT];
	protected float m_fRemainder;
	protected float m_fStill;
	protected float m_fQuiet;
	protected bool m_bValid;
	protected bool m_bAsleep;
	protected vector m_vForce;
	protected float m_fRest;
	protected float m_fTension;
	protected float m_fFloor[COUNT];
	protected bool m_bGround;
	protected bool m_bShoulder;
	protected vector m_vShoulder;
	protected vector m_vSleeve;
	protected vector m_vBack;
	protected vector m_vAxis;
	protected vector m_vCenter;
	protected float m_fClearance;

	//------------------------------------------------------------------------------------------------
	GRAY_LeadWrap Winding()
	{
		return m_Wrap;
	}

	//------------------------------------------------------------------------------------------------
	//! The spring can graze the post even before its straight chord catches it.
	//! Keep the same analytic support through approach, catch and reversal.
	vector Outside(vector p, float extra = 0)
	{
		if (m_fClearance <= 0)
			return p;
		vector delta = p - m_vCenter;
		delta -= m_vAxis * vector.Dot(delta, m_vAxis);
		float distance = delta.LengthSq();
		float radius = m_fClearance + extra;
		if (distance >= radius * radius || distance < 0.00000001)
			return p;
		return p + delta * (radius / Math.Sqrt(distance) - 1);
	}

	//------------------------------------------------------------------------------------------------
	float Route(IEntity visual, vector state, vector end, vector exit, float radius, bool coiled = false, GRAY_LeadTurn near = null)
	{
		m_fClearance = 0;
		if (near)
		{
			vector basis[4];
			visual.GetWorldTransform(basis);
			vector center = near.Center;
			center[1] = basis[3][1];
			m_vCenter = (center - basis[3]).InvMultiply3(basis);
			m_vAxis = vector.Up.InvMultiply3(basis);
			m_fClearance = near.Radius;
		}
		if (state[1] != 0)
		{
			if (!m_Wrap)
				m_Wrap = new GRAY_LeadWrap();
			if (m_Wrap.Update(visual, state, end, exit, radius, coiled, Cover))
				return m_Wrap.Length;
		}
		ClearRoute();
		return end.Length();
	}

	//------------------------------------------------------------------------------------------------
	void ClearRoute()
	{
		if (!m_Wrap)
			return;
		m_Wrap.Release();
		m_Wrap = null;
		Wake();
	}

	//------------------------------------------------------------------------------------------------
	void Shoulder(vector center, vector sleeve, vector back)
	{
		if (m_bShoulder && vector.DistanceSq(center, m_vShoulder) < 0.000025 && vector.Dot(sleeve, m_vSleeve) > 0.999)
			return;
		m_bShoulder = true;
		m_vShoulder = center;
		m_vSleeve = sleeve;
		m_vBack = (back - sleeve * vector.Dot(back, sleeve)).Normalized();
		m_bAsleep = false;
		m_fQuiet = 0;
		m_fStill = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The handset sits in a clip to the side of the controls. Ease the
	//! coil back into its hanging loop on return and start the next lift
	//! from that same shape with no stored velocity. Coordinates are in
	//! the radio's frame, so an idle loop costs nothing on a moving vehicle.
	void Park(vector socket[4], float grip)
	{
		vector side = -socket[0];
		vector down = -socket[1];
		vector a = Nodes[0];
		vector b = Nodes[LINKS];
		vector low = side * 0.062 + down * 0.080 + socket[2] * 0.047;
		float weight = Math.Clamp(1 - grip / 0.34, 0, 1);
		weight *= weight * (3 - 2 * weight);
		for (int n = 1; n < LINKS; n++)
		{
			vector goal;
			if (n <= 5)
				goal = Bend(a, a + socket[2] * 0.034 + down * 0.054, low - side * 0.039, low, n / 5.0);
			else
				goal = Bend(low, low + side * 0.089, b + side * 0.060 + down * 0.042, b, (n - 5) / 7.0);
			Nodes[n] = vector.Lerp(Nodes[n], goal, weight);
			m_aBefore[n] = vector.Lerp(m_aBefore[n], goal, weight);
		}
		if (grip <= 0)
		{
			m_bAsleep = true;
			m_fRemainder = 0;
			m_fTension = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected vector Bend(vector a, vector b, vector c, vector d, float t)
	{
		float u = 1 - t;
		return a * (u * u * u) + b * (3 * u * u * t) + c * (3 * u * t * t) + d * (t * t * t);
	}

	//------------------------------------------------------------------------------------------------
	//! Normalised visual strain. It never exerts a force on a player or a vehicle.
	float Tension()
	{
		return m_fTension;
	}

	//------------------------------------------------------------------------------------------------
	bool Sleeping()
	{
		return m_bAsleep;
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_bValid = false;
		m_fRemainder = 0;
		Wake();
	}

	//------------------------------------------------------------------------------------------------
	void Wake()
	{
		m_bAsleep = false;
		m_fStill = 0;
		m_fQuiet = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Sample only while paying out a field cable. Cache support heights between moves.
	void Ground(IEntity mount, vector start, vector end)
	{
		BaseWorld world = mount.GetWorld();
		vector from = start;
		if (m_Wrap)
			from += m_Wrap.Pivot;
		for (int i = 1; i < LINKS; i++)
		{
			vector point = mount.CoordToParent(vector.Lerp(from, end, i * (1.0 / LINKS)));
			point[1] = world.GetSurfaceY(point[0], point[2]) + 0.009;
			vector local = mount.CoordToLocal(point);
			m_fFloor[i] = local[1] - start[1];
		}
		m_bGround = true;
		m_bAsleep = false;
		m_fStill = 0;
		m_fQuiet = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Preserve the full relaxed length until slack runs out. A coiled cord has
	//! considerably more travel than a straight headset lead. The return pulls
	//! transverse motion towards the line between the pins as strain builds.
	protected float Extension(float span, float rest, float travel)
	{
		float strain = Math.Max(0, span - rest) / Math.Max(0.05, travel);
		m_fTension = 1 - 1 / (1 + strain * (4 + 8 * strain));
		return Math.Max(span, rest);
	}

	//------------------------------------------------------------------------------------------------
	protected void Drape(vector a, vector b, float length, vector gravity)
	{
		vector d = b - a;
		vector down = gravity.Normalized();
		// Give the outgoing and returning sides of a short U different starting
		// tangents. Coincident anchors otherwise make a doubled straight segment.
		vector side = d - down * vector.Dot(d, down);
		float horiz = side.Length();
		if (horiz < 0.0001)
			side = "1 0 0";
		else
			side.Normalize();
		float fold = Math.Max(0, length * 0.23 - horiz) * 0.9;
		float depth = 0.64 * Math.Sqrt(Math.Max(0, length * length - d.LengthSq()));
		for (int i = 0; i <= LINKS; i++)
		{
			float t = i * (1.0 / LINKS);
			vector p = a + d * t + (down * depth + side * (fold * (2 * t - 1))) * (4 * t * (1 - t));
			if (m_bShoulder)
				p += m_vBack * (depth * 3.2 * t * (1 - t));
			if (Torso && i > 0 && i < LINKS)
				p = Torso.Project(p);
			if (m_bGround && i > 0 && i < LINKS)
				p[1] = Math.Max(p[1], m_fFloor[i]);
			Nodes[i] = p;
			m_aBefore[i] = Nodes[i];
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Alternating sweep direction prevents a persistent bias towards one end.
	protected void Solve(float segment, vector gravity)
	{
		vector pull = gravity * (STEP * STEP * 0.25);
		float spring = m_fTension * (0.012 + m_fTension * 0.064);
		// A caught boot can otherwise leave a doubled loop when the player
		// flips a radio in the hand. A little jacket memory draws the slack
		// back into a U. Gravity and the contact constraints still act on it.
		float retention = 0.96 - spring * 0.95;
		if (Cuff)
		{
			spring = Math.Max(spring, 0.004);
			retention -= 0.058;
		}
		vector chord = (Nodes[LINKS] - Nodes[0]) / LINKS;
		for (int i = 1; i < LINKS; i++)
		{
			vector point = Nodes[i];
			vector drift = (point - m_aBefore[i]) * retention;
			Nodes[i] = point + drift + pull + (Nodes[0] + chord * (i * 1.0) - point) * spring;
			m_aBefore[i] = point;
		}

		for (int pass = 0; pass < 2; pass++)
		{
			for (int j = 0; j < LINKS; j++)
			{
				int k = j;
				if (pass & 1)
					k = LINKS - 1 - j;
				vector delta = Nodes[k + 1] - Nodes[k];
				float actual = delta.Length();
				if (actual < 0.00001)
					continue;
				vector offset = delta * (1 - segment / actual);
				if (k == 0)
					Nodes[1] = Nodes[1] - offset;
				else if (k == LINKS - 1)
					Nodes[k] = Nodes[k] + offset;
				else
				{
					Nodes[k] = Nodes[k] + offset * 0.5;
					Nodes[k + 1] = Nodes[k + 1] - offset * 0.5;
				}
			}
		}

		// A soft three-point bend constraint at ordinary curvature, stiffer at a
		// tight fold. This keeps an unloaded cord supple without allowing creases.
		float movement;
		bool project = Contacts && Contacts.Active();
		float bendScale = 1 / Math.Max(0.000001, segment * segment);
		for (int n = 1; n < LINKS; n++)
		{
			vector bend = (Nodes[n - 1] + Nodes[n + 1]) * 0.5 - Nodes[n];
			vector fixedPoint = Nodes[n] + bend * (0.027 + Math.Min(0.27, bend.LengthSq() * bendScale));
			if (m_bGround && fixedPoint[1] < m_fFloor[n])
			{
				fixedPoint[1] = m_fFloor[n];
				m_aBefore[n] = vector.Lerp(m_aBefore[n], fixedPoint, 0.6);
			}
			if (m_bShoulder)
			{
				// A short upper-arm capsule keeps the return behind the sleeve.
				float along = Math.Clamp(vector.Dot(fixedPoint - m_vShoulder, m_vSleeve), 0, 0.23);
				vector arm = m_vShoulder + m_vSleeve * along;
				vector deltaArm = fixedPoint - arm;
				float back = vector.Dot(deltaArm, m_vBack);
				if (back < 0.13 && back > -0.21)
				{
					float radiusSq = 0.0169 - (deltaArm - m_vBack * back).LengthSq();
					if (radiusSq > 0)
						fixedPoint += m_vBack * Math.Max(0, Math.Sqrt(radiusSq) - back);
				}
			}
			if (project || m_fClearance > 0 || Cover || Ledge || Cuff || Webbing || Torso)
			{
				vector support = fixedPoint;
				if (project)
					support = Contacts.Project(fixedPoint);
				if (Ledge)
					support = Ledge.Project(support);
				if (m_fClearance > 0)
					support = Outside(support);
				if (Cover)
					support = Cover.Project(support);
				if (Torso)
					support = Torso.Project(support);
				if (Webbing)
					support = Webbing.Project(support);
				if (Cuff)
					support = Cuff.Project(support);
				if (vector.DistanceSq(support, fixedPoint) > 0.000000001)
				{
					// Remove inward velocity, retain tangential sliding with mild friction.
					vector normal = (support - fixedPoint).Normalized();
					vector velocity = fixedPoint - m_aBefore[n];
					vector slide = velocity - normal * vector.Dot(normal, velocity);
					m_aBefore[n] = support;
					if (slide.LengthSq() > 0.00000025)
						m_aBefore[n] = support - slide * 0.76;
					fixedPoint = support;
				}
			}
			Nodes[n] = fixedPoint;
			movement = Math.Max(movement, vector.DistanceSq(fixedPoint, m_aBefore[n]));
		}
		if (movement < 0.00000004)
			m_fStill += STEP * 0.5;
		else
			m_fStill = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Advance(vector start, vector end, vector exitA, vector exitB, vector gravity, float rest, float dt, float travel = 1.33)
	{
		float prefix;
		if (Span && Contacts && Contacts.Mount())
		{
			vector origin = Contacts.Origin;
			vector first = end + exitB;
			if (m_Wrap)
				first = m_Wrap.TurnPoint(0);
			if (Span.Update(Contacts.Mount(), origin + start + exitA, origin + first))
				Wake();
			if (!Span.Ready())
				return false;
			if (Span.Contacts())
				prefix = Math.Max(0, Span.Length - vector.Distance(start + exitA, first));
		}
		if (m_Wrap)
		{
			prefix += m_Wrap.Prefix;
			// Keep paying for the desk rim on the way to the first tangent.
			if (Ledge)
				prefix += Ledge.Route(exitA, m_Wrap.TurnPoint(0));
			start = m_Wrap.Pivot;
			exitA = (end - start).Normalized() * 0.022;
		}
		else if (Ledge)
		{
			Ledge.Route(exitA, end);
			prefix = Ledge.Prefix;
			if (prefix > 0)
			{
				start = Ledge.Lower;
				exitA = (end - start).Normalized() * Math.Min(0.018, vector.Distance(start, end) * 0.5);
			}
		}
		vector a = start + exitA;
		vector b = end + exitB;
		float shift = Math.Max(vector.DistanceSq(a, Nodes[0]), vector.DistanceSq(b, Nodes[LINKS]));
		bool moved = shift > 0.000004 || vector.DistanceSq(start, Start) > 0.000004 || vector.DistanceSq(end, End) > 0.000004;
		moved = moved || (Torso && Torso.Moved) || vector.DistanceSq(m_vForce, gravity) > 0.0625 || Math.AbsFloat(m_fRest - rest) > 0.002;
		if (m_bAsleep && !moved)
			return false;

		if (moved)
		{
			m_bAsleep = false;
			m_fStill = 0;
			m_fQuiet = 0;
			m_vForce = gravity;
			m_fRest = rest;
		}

		Start = start;
		End = end;
		float length = Extension(vector.Distance(a, b) + prefix, rest, travel) - prefix;
		if (!m_bValid || shift > 0.36 || dt > 0.24 || (Cuff && shift > 0.0169))
		{
			Drape(a, b, length, gravity);
			if (Contacts)
			{
				Contacts.Begin(this, true);
				if (Contacts.Active())
				{
					for (int n = 1; n < LINKS; n++)
					{
						Nodes[n] = Contacts.Project(Nodes[n], true);
						m_aBefore[n] = Nodes[n];
					}
				}
			}
			m_bValid = true;
			m_fRemainder = 0;
			m_fStill = 0;
			m_fQuiet = 0;
			for (int settle = 0; settle < 4; settle++)
				Solve(length / LINKS, gravity);
			return true;
		}

		m_fRemainder = Math.Min(m_fRemainder + dt, STEP * 3);
		int steps = m_fRemainder / STEP;
		if (!steps && !moved)
			return false;
		if (steps && Contacts)
			Contacts.Begin(this, false);

		vector oldA = Nodes[0];
		vector oldB = Nodes[LINKS];
		// A taut span follows its moving pins even on a render frame between
		// solver steps. Carry both Verlet positions so this motion does not
		// inject a false kick into the short free tail at the last tangent.
		if (m_fTension > 0.2 && shift > 0.00000001)
		{
			float carry = Math.Min(1, (m_fTension - 0.2) / 0.66);
			vector moveA = (a - oldA) * carry;
			vector moveB = (b - oldB) * carry;
			for (int j = 1; j < LINKS; j++)
			{
				vector offset = vector.Lerp(moveA, moveB, j * (1.0 / LINKS));
				Nodes[j] = Nodes[j] + offset;
				m_aBefore[j] = m_aBefore[j] + offset;
			}
			oldA += moveA;
			oldB += moveB;
		}
		for (int i = 1; i <= steps * 2; i++)
		{
			float t = i * 0.5 / steps;
			Nodes[0] = vector.Lerp(oldA, a, t);
			Nodes[LINKS] = vector.Lerp(oldB, b, t);
			Solve(length / LINKS, gravity);
			m_fRemainder -= STEP * 0.5;
		}
		Nodes[0] = a;
		Nodes[LINKS] = b;
		// A tight fold or a trapped contact can sustain sub-visible oscillations.
		// Bound the settling work even when two plugs occupy the same point.
		m_fQuiet += steps * STEP;
		m_bAsleep = m_fStill >= 0.32 || m_fQuiet >= 2.5;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Half-step Catmull-Rom samples keep the visual smoother than the simulated chain.
	vector Sample(int index)
	{
		vector point = SampleFree(index);
		if (Torso && index > 0 && index < LINKS * 2 + 2)
			point = Torso.Project(point);
		if (Contacts && Contacts.Active() && index > 0 && index < LINKS * 2 + 2 && (m_fTension > 0.2 || !(index & 1) || index == 1 || index == LINKS * 2 + 1))
			point = Contacts.Project(point);
		if (Ledge && index > 0 && index < LINKS * 2 + 2)
			point = Ledge.Project(point);
		if (m_fClearance > 0 && index > 0 && index < LINKS * 2 + 2)
			point = Outside(point);
		if (Cover && index > 0 && index < LINKS * 2 + 2)
			point = Cover.Project(point);
		return point;
	}

	//------------------------------------------------------------------------------------------------
	protected vector SampleFree(int index)
	{
		if (index <= 0)
			return Start;
		if (index >= LINKS * 2 + 2)
			return End;
		if (index == 1)
			return Nodes[0] * 0.64 + (Start + Nodes[1]) * 0.18;
		if (index == LINKS * 2 + 1)
			return Nodes[LINKS] * 0.64 + (End + Nodes[LINKS - 1]) * 0.18;
		int i = (index - 1) / 2;
		if (index & 1)
			return Nodes[i];
		vector a = Start;
		vector b = End;
		if (i > 0)
			a = Nodes[i - 1];
		if (i + 2 <= LINKS)
			b = Nodes[i + 2];
		return (Nodes[i] + Nodes[i + 1]) * 0.5625 - (a + b) * 0.0625;
	}
}

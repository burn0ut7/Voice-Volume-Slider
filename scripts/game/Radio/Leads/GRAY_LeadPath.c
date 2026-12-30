//! Short, non-interactive cable in its mount's coordinate system. Endpoints are always pinned.
//! Pin the boot tips. Gravity, contact and tension act on both adjacent links.
class GRAY_LeadPath
{
	static const int LINKS = 12;
	static const int COUNT = LINKS + 1;
	static const float STEP = 1.0 / 60.0;

	vector Start;
	vector End;
	vector Nodes[COUNT];
	ref GRAY_LeadContacts Contacts;
	ref GRAY_LeadSpan CableSpan;
	bool Supported;
	bool Seated;
	bool Collar;
	vector Sag;
	vector DrawnSag;
	protected vector m_vSagSpeed;
	ref GRAY_LeadCover Cover;
	ref GRAY_LeadCase Receiver;
	float LiftTime;
	ref GRAY_LeadCuff Cuff;
	GRAY_LeadWebbing Webbing;
	ref GRAY_LeadTorso Torso;
	ref GRAY_LeadLedge Ledge;
	protected ref GRAY_LeadWrap m_Wrap;
	protected bool m_bCoiled = true;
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
	protected bool m_bHookChecked;
	protected vector m_vHookNormal;
	protected vector m_vHookPoint;
	vector PlugAxis;
	vector SocketAxis;
	vector SocketKey;
	protected vector m_vKeySeen;
	protected vector m_vBend;
	protected float m_fSpin;
	vector EndAxis;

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
	float Route(IEntity visual, vector state, vector end, vector normal, float radius, bool coiled = false, GRAY_LeadTurn near = null)
	{
		m_bCoiled = coiled;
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
			if (m_Wrap.Update(visual, state, end, normal, radius, coiled, Cover))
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
	//! The hook can be just above the console. Fit its actual support once.
	void FitHook(IEntity mount, vector origin, vector tip, vector down)
	{
		if (m_bHookChecked)
			return;
		m_bHookChecked = true;
		TraceSphere probe = new TraceSphere();
		probe.Radius = GRAY_LeadSpan.RADIUS;
		probe.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		probe.TargetLayers = GRAY_LeadSpan.SOLIDS;
		probe.Start = mount.CoordToParent(tip);
		probe.End = mount.CoordToParent(tip + down * 0.16);
		float hit = mount.GetWorld().TraceMove(probe, null);
		// The resting loop travels with the host. Do not bake a passing
		// character into its pose.
		if (hit < 0 || hit >= 1 || !probe.TraceEnt || probe.TraceEnt.GetRootParent() != mount.GetRootParent())
			return;
		vector frame[4];
		mount.GetWorldTransform(frame);
		vector normal = probe.TraceNorm.InvMultiply3(frame);
		float slope = -vector.Dot(down, normal);
		if (slope < 0.15)
			return;
		m_vHookNormal = normal;
		m_vHookPoint = mount.CoordToLocal(probe.ContactPoint) - origin;
	}

	//------------------------------------------------------------------------------------------------
	//! The handset sits in a clip to the side of the controls. Ease the
	//! coil back into its hanging loop on return and start the next lift
	//! from that same shape with no stored velocity. Coordinates are in
	//! the radio's frame, so an idle loop costs nothing on a moving vehicle.
	void Park(vector socket[4], float grip, bool extended = false, bool intercom = false)
	{
		vector side = -socket[0];
		vector down = -socket[1];
		vector a = Nodes[0];
		vector b = Nodes[LINKS];
		// A downward-facing intercom socket needs a loop between the
		// actual cable ends, on whichever side the receiver hangs.
		if (intercom)
		{
			down = socket[2];
			vector across = b - a - down * vector.Dot(b - a, down);
			if (across.LengthSq() > 0.000001)
				side = across.Normalized();
		}
		// A second bank of turns needs another half-loop's worth
		// of room. Keep adjacent jackets apart at the hook.
		float reach = 0.047;
		if (extended)
			reach = 0.205;
		vector low = side * 0.062 + down * 0.080 + socket[2] * reach;
		if (intercom)
			low = (a + b) * 0.5 + down * (0.055 + Math.AbsFloat(vector.Dot(b - a, down)) * 0.5);
		float weight = Math.Clamp(1 - grip / 0.34, 0, 1);
		weight *= weight * (3 - 2 * weight);
		for (int n = 1; n < LINKS; n++)
		{
			vector goal;
			if (n <= 5)
				goal = Bend(a, a + socket[2] * 0.034 + down * 0.054, low - side * 0.039, low, n / 5.0);
			else if (intercom)
				goal = Bend(low, low + side * 0.039, b + down * 0.045, b, (n - 5) / 7.0);
			else
				goal = Bend(low, low + side * 0.089, b + side * 0.060 + down * 0.042, b, (n - 5) / 7.0);
			if (m_vHookNormal != vector.Zero)
			{
				float depth = 0.012 - vector.Dot(goal - m_vHookPoint, m_vHookNormal);
				if (depth > 0)
				{
					vector forward = socket[2] - m_vHookNormal * vector.Dot(m_vHookNormal, socket[2]);
					goal += (m_vHookNormal + forward) * depth;
				}
			}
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
	//! The length over which the jacket yields to the free chain. Its end
	//! tangent follows the connector. There is no fixed straight section.
	float FlexLength()
	{
		return 0.094 - 0.049 * m_fTension;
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
		Supported = false;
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
	//! Only stop a free link if it would double back through the ferrule.
	//! The tangent is determined by the pull, with no extra pinned length.
	protected vector ClearBoot(vector point, vector tip, vector normal)
	{
		vector offset = point - tip;
		float through = vector.Dot(offset, normal);
		if (through >= 0)
			return point;

		vector along = offset - normal * through;
		if (along.LengthSq() < 0.00000001)
		{
			along = normal * vector.Up;
			if (along.LengthSq() < 0.0001)
				along = normal * "1 0 0";
		}
		return tip + along.Normalized() * offset.Length();
	}

	//------------------------------------------------------------------------------------------------
	// Express the first bend in the keyed plug's own cross-section. Two
	// samples on opposite sides of the angular seam can be almost identical.
	// Resist the shortest turn, yielding faster as the jacket takes load.
	protected vector ResistTurn(vector point)
	{
		vector arm = point - Nodes[0];
		vector across = PlugAxis * SocketKey;
		vector radial = Vector(vector.Dot(arm, SocketKey), vector.Dot(arm, across), 0);
		float radius = radial.Length();
		if (radius < 0.002)
		{
			// A straight lead has no observable bend angle.
			m_fSpin = 0;
			return point;
		}
		radial *= 1 / radius;
		if (m_vBend == vector.Zero)
		{
			m_vBend = radial;
			return point;
		}

		float sine = m_vBend[0] * radial[1] - m_vBend[1] * radial[0];
		float angle = Math.Atan2(sine, vector.Dot(m_vBend, radial));
		float dt = STEP * 0.5;
		if (Seated)
			dt = STEP;
		float rate = 3.4 + 8 * m_fTension;
		float desired = Math.Clamp(angle * (18 + 15 * m_fTension), -rate, rate);
		m_fSpin += (desired - m_fSpin) * (dt / (0.012 + dt));
		float change = m_fSpin * dt;
		float c = Math.Cos(change);
		float s = Math.Sin(change);
		m_vBend = Vector(c * m_vBend[0] - s * m_vBend[1], s * m_vBend[0] + c * m_vBend[1], 0).Normalized();
		vector turn = (m_vBend - radial) * radius;
		return point + SocketKey * turn[0] + across * turn[1];
	}

	//------------------------------------------------------------------------------------------------
	//! Alternating sweep direction prevents a persistent bias towards one end.
	protected void Solve(float segment, vector gravity, float allowance = 0)
	{
		vector pull = gravity * (STEP * STEP * 0.25);
		float spring = m_fTension * (0.012 + m_fTension * 0.064);
		// A caught boot can otherwise leave a doubled loop when the player
		// flips a radio in the hand. A little jacket memory draws the slack
		// back into a U. Gravity and the contact constraints still act on it.
		float retention = 0.96 - spring * 0.95;
		if (Seated)
		{
			if (!Collar)
				pull *= 2;
			retention -= 0.13;
		}
		if (Cuff)
		{
			spring = Math.Max(spring, 0.004);
			retention -= 0.058;
		}
		// Bending moment from the moulded sleeve, applied only at the two
		// adjacent free particles. A pull shortens the bend and wins over
		// the small restoring force. Neither particle has a prescribed pose.
		float elastic = Math.Min(0.00084, segment * 0.026) * (1 - 0.68 * m_fTension);
		// A short headset drop has less hanging mass per link. Spread the
		// bending moment over the next link too so the slack rounds the
		// chest plug instead of folding immediately behind its tip.
		if (Collar)
			elastic = segment * 0.17 * (1 - 0.8 * m_fTension);
		vector chord = (Nodes[LINKS] - Nodes[0]) / LINKS;
		for (int i = 1; i < LINKS; i++)
		{
			vector point = Nodes[i];
			vector drift = (point - m_aBefore[i]) * retention;
			if (i == 1)
				drift += PlugAxis * elastic;
			else if (i == LINKS - 1)
				drift += EndAxis * elastic;
			else if (Collar && i == 2)
				drift += PlugAxis * (elastic * 0.3);
			else if (Collar && i == LINKS - 2)
				drift += EndAxis * (elastic * 0.3);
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

		// A slack loop can fold back over a single link as its plug
		// swings past. Spread the legs of a tight turn before collision
		// projection, without moving either connector.
		float widthLimitSq = 2 * segment * segment;
		for (int link = 0; link < LINKS - 1; link++)
		{
			vector across = Nodes[link + 2] - Nodes[link];
			float widthSq = across.LengthSq();
			if (widthSq >= widthLimitSq || widthSq < 0.000000001)
				continue;
			vector spread = across * (0.45 * (Math.Sqrt(widthLimitSq / widthSq) - 1));
			if (link > 0)
				Nodes[link] = Nodes[link] - spread;
			if (link + 2 < LINKS)
				Nodes[link + 2] = Nodes[link + 2] + spread;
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
			// Resolve contacts after twist so a case or a hand can still
			// displace the lead. A wrapped chain starts at the contact.
			if (n == 1 && SocketKey != vector.Zero && PlugAxis != vector.Zero && LiftTime <= 0)
				fixedPoint = ResistTurn(fixedPoint);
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
			vector previous = m_aBefore[n];
			bool pressed;
			if (project || m_fClearance > 0 || Cover || Ledge || Cuff || Webbing || Torso || Receiver || n == 1 || n == LINKS - 1)
			{
				vector support = fixedPoint;
				if (project)
					support = Contacts.Project(fixedPoint, false, Seated, m_aBefore[n]);
				if (Ledge)
					support = Ledge.Project(support);
				if (m_fClearance > 0)
					support = Outside(support);
				if (Cover)
					support = Cover.Project(support);
				if (Torso)
				{
					vector clear = Torso.Project(support);
					pressed = Torso.Moved && vector.DistanceSq(clear, support) > 0.000001;
					support = clear;
				}
				if (Webbing)
					support = Webbing.Project(support);
				if (Cuff)
					support = Cuff.Project(support);
				if (Receiver && Cuff)
					support = Receiver.ProjectHeld(support, previous, Nodes[n - 1]);
				else if (Receiver)
					support = Receiver.Project(support);
				if (n == 1)
					support = ClearBoot(support, Nodes[0], PlugAxis);
				else if (n == LINKS - 1)
					support = ClearBoot(support, Nodes[LINKS], EndAxis);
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
			// Ease slack over several steps. A moving sleeve must be
			// able to push the cord its full distance in the current tick.
			if (!pressed && allowance > 0 && vector.DistanceSq(fixedPoint, previous) > allowance * allowance)
			{
				fixedPoint = previous + (fixedPoint - previous).Normalized() * allowance;
				m_aBefore[n] = vector.Lerp(previous, fixedPoint, 0.65);
			}
			Nodes[n] = fixedPoint;
			movement = Math.Max(movement, vector.DistanceSq(fixedPoint, m_aBefore[n]));
		}
		// Two substeps per tick on a wearable lead. Assist only the initial
		// draw, after the set leaves the pocket. Later motion is free.
		if (LiftTime > 0 && Receiver && Cuff)
		{
			LiftTime -= STEP * 0.5;
			if (LiftTime < 0.37)
				Receiver.Lift(PlugAxis, Nodes, m_aBefore);
		}
		if (Seated && movement < 0.00000016)
			m_fStill += STEP;
		else if (movement < 0.00000004)
			m_fStill += STEP * 0.5;
		else
			m_fStill = 0;
	}

	//------------------------------------------------------------------------------------------------
	// A taut vehicle lead already has a collision-tested route. Integrating
	// another chain on the straight line between its ends makes that chain
	// fight the occupant and kick the visible spring. Integrate only the
	// remaining bow. The skin tests it against each supported section.
	protected bool SettleBow(vector a, vector b, vector gravity, float dt, bool moved)
	{
		float sag = 0.095 * (1 - m_fTension) + 0.004;
		sag *= Math.Min(1, CableSpan.Length * CableSpan.Length / 0.42);
		vector target = gravity * (sag / 9.81);
		vector shift = (a - Nodes[0]) + (b - Nodes[LINKS]);
		if (!Supported || dt > 0.18 || shift.LengthSq() > 0.36)
		{
			Sag = target;
			// Inherit the free chain's bow when tension first takes up the
			// slack. A gentle pull must never reseed an unrelated curve.
			if (m_bValid && !Supported && !CableSpan.Contacts() && dt <= 0.18 && shift.LengthSq() < 0.04)
				Sag = Nodes[LINKS / 2] - (Nodes[0] + Nodes[LINKS]) * 0.5;
			m_vSagSpeed = vector.Zero;
		}
		else
		{
			// Implicit, critically damped spring. A tug displaces the
			// flexible section, never the socket or the hand.
			Sag -= shift * 0.13;
			float rate = 14 + 15 * m_fTension;
			float k = rate * dt;
			m_vSagSpeed = (m_vSagSpeed + (target - Sag) * (rate * k)) / ((1 + k) * (1 + k));
			Sag += m_vSagSpeed * dt;
			if (Sag.LengthSq() > 4 * sag * sag)
				Sag = Sag.Normalized() * (2 * sag);
		}
		Supported = true;
		m_bValid = false;
		Nodes[0] = a;
		Nodes[LINKS] = b;
		if (!moved && vector.DistanceSq(target, Sag) < 0.00000016 && m_vSagSpeed.LengthSq() < 0.000025)
			m_fStill += dt;
		else
			m_fStill = 0;
		m_bAsleep = m_fStill >= 0.16;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Advance(vector start, vector end, vector plugNormal, vector endNormal, vector gravity, float rest, float dt, float travel = 1.33)
	{
		// A ledge or a winding moves the free-chain origin. The real
		// connector still sets the tangent before the first contact.
		vector socket = plugNormal;
		float prefix;
		vector first = end;
		if (m_Wrap)
			first = m_Wrap.TurnPoint(0);
		vector freeStart = start;
		if (Ledge)
		{
			prefix = Ledge.Route(first, CableSpan != null);
			if (Ledge.Prefix > 0)
			{
				freeStart = Ledge.Lower;
				if (Ledge.Under)
					first = Ledge.Project(first);
				if (!m_Wrap)
				{
					prefix = Ledge.Prefix;
					start = freeStart;
					plugNormal = vector.Zero;
				}
			}
		}
		if (CableSpan && Contacts && Contacts.Mount())
		{
			// Check the incoming leg just clear of the cylinder. The full
			// width sweep would otherwise rediscover the winding as a new
			// obstacle. Only the query moves, never the rendered tangent.
			if (m_Wrap)
				first = Outside(first, GRAY_LeadSpan.RADIUS + GRAY_LeadSpan.SKIN - GRAY_LeadTether.WRAP_MARGIN);
			vector origin = Contacts.Origin;
			if (CableSpan.Update(Contacts.Mount(), origin + freeStart, origin + first))
				Wake();
			if (!CableSpan.Ready())
				return false;
			if (CableSpan.Contacts())
				prefix += Math.Max(0, CableSpan.Length - vector.Distance(freeStart, first));
		}
		if (m_Wrap)
		{
			prefix += m_Wrap.Prefix;
			start = m_Wrap.Pivot;
			plugNormal = vector.Zero;
		}
		vector a = start;
		vector b = end;
		if (Ledge && Ledge.Under && !m_Wrap)
			b = first;
		float shift = Math.Max(vector.DistanceSq(a, Nodes[0]), vector.DistanceSq(b, Nodes[LINKS]));
		float turn = Math.Max(vector.DistanceSq(plugNormal, PlugAxis), vector.DistanceSq(endNormal, EndAxis));
		if (m_Wrap || Ledge)
			turn = Math.Max(turn, vector.DistanceSq(socket, SocketAxis));
		bool moved = shift > 0.000004 || turn > 0.0025;
		if (Collar || (Contacts && Contacts.Close))
			moved = shift > 0.00000064 || turn > 0.0004;
		if (Supported && shift > 0.00000009)
			moved = true;
		moved = moved || (Torso && Torso.Moved) || vector.DistanceSq(m_vForce, gravity) > 0.0625 || Math.AbsFloat(m_fRest - rest) > 0.002;
		if (SocketKey != vector.Zero && vector.DistanceSq(SocketKey, m_vKeySeen) > 0.0004)
			moved = true;
		if (m_bAsleep && !moved)
			return false;

		if (moved)
		{
			m_bAsleep = false;
			m_fStill = 0;
			m_fQuiet = 0;
			m_vForce = gravity;
			m_vKeySeen = SocketKey;
			m_fRest = rest;
		}

		Start = start;
		End = end;
		SocketAxis = socket;
		// A draw, a different termination or a wrap can replace the first
		// free link. Start its bend from the new pose when it is free again.
		if (LiftTime > 0 || SocketKey == vector.Zero || plugNormal == vector.Zero)
		{
			m_vBend = vector.Zero;
			m_fSpin = 0;
		}
		PlugAxis = plugNormal;
		EndAxis = endNormal;
		float length = Extension(vector.Distance(a, b) + prefix, rest, travel) - prefix;
		if (CableSpan && !m_Wrap && (CableSpan.Observer || CableSpan.Contacts() || (m_bCoiled && m_fTension > 0.22)))
			return SettleBow(a, b, gravity, dt, moved);
		bool releasing = Supported && !m_Wrap && shift < 0.04 && dt <= 0.18;
		Supported = false;
		if (!m_bValid || shift > 0.36 || dt > 0.24 || (Cuff && shift > 0.0169))
		{
			m_vBend = vector.Zero;
			m_fSpin = 0;
			if (releasing)
			{
				// Continue from the last collision-cleared bow. A fresh
				// drape has zero slack here and would jump to the chord.
				for (int j = 0; j <= LINKS; j++)
				{
					float u = j * (1.0 / LINKS);
					Nodes[j] = vector.Lerp(a, b, u) + DrawnSag * (4 * u * (1 - u));
					m_aBefore[j] = Nodes[j];
				}
			}
			else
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
			if (releasing)
				return true;
			for (int settle = 0; settle < 4; settle++)
				Solve(length / LINKS, gravity);
			return true;
		}

		m_fRemainder = Math.Min(m_fRemainder + dt, STEP * 3);
		int steps = m_fRemainder / STEP;
		// Carry a contact between fixed ticks without advancing time.
		if (!steps && Torso && Torso.Moved)
		{
			for (int link = 1; link < LINKS; link++)
			{
				vector free = Torso.Project(Nodes[link]);
				m_aBefore[link] = m_aBefore[link] + (free - Nodes[link]);
				Nodes[link] = free;
			}
		}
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
		// Short seat leads take one damped constraint pass per fixed tick.
		// A medium-distance viewer needs only the newest pose.
		float allowance;
		int iterations = steps * 2;
		if (Seated)
		{
			iterations = steps;
			if (Contacts && !Contacts.Close && steps > 1)
				iterations = 1;
			// One jacket diameter of free motion plus the larger pin movement.
			allowance = 0.0048 + Math.Sqrt(shift) / Math.Max(1, iterations);
		}
		else if (Cuff && LiftTime <= 0)
		{
			// The knuckle and case can push in opposite directions in a
			// single pass. Carry the hand motion, but pay out the remaining
			// displacement over successive substeps instead of catapulting slack.
			allowance = 0.012 + Math.Sqrt(shift) / Math.Max(1, iterations);
		}
		for (int i = 1; i <= iterations; i++)
		{
			float t = i * 1.0 / iterations;
			Nodes[0] = vector.Lerp(oldA, a, t);
			Nodes[LINKS] = vector.Lerp(oldB, b, t);
			Solve(length / LINKS, gravity, allowance);
		}
		m_fRemainder -= steps * STEP;
		Nodes[0] = a;
		Nodes[LINKS] = b;
		// A tight fold or a trapped contact can sustain sub-visible oscillations.
		// Bound the settling work even when two plugs occupy the same point.
		m_fQuiet += steps * STEP;
		if (Seated)
			m_bAsleep = m_fStill >= 0.18 || m_fQuiet >= 1.25;
		else
			m_bAsleep = m_fStill >= 0.32 || m_fQuiet >= 2.5;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Half-step Catmull-Rom samples keep the visual smoother than the simulated chain.
	vector Sample(int index)
	{
		if (index <= 0)
			return Start;
		if (index >= LINKS * 2)
			return End;

		int i = index / 2;
		vector point = Nodes[i];
		if (index & 1)
		{
			// Extrapolate the free link at each end for a continuous tangent.
			vector a = Start * 2 - Nodes[1];
			vector b = End * 2 - Nodes[LINKS - 1];
			if (i > 0)
				a = Nodes[i - 1];
			if (i < LINKS - 1)
				b = Nodes[i + 2];
			point = (Nodes[i] + Nodes[i + 1]) * 0.5625 - (a + b) * 0.0625;
		}
		if (m_bCoiled && Cuff)
			point = Cuff.Project(point);
		if (Torso)
			point = Torso.Project(point);
		if (Contacts && Contacts.Active() && (m_fTension > 0.2 || (index & 1) || i == 1 || i == LINKS - 1))
			point = Contacts.Project(point);
		if (Ledge)
			point = Ledge.Project(point);
		if (m_fClearance > 0)
			point = Outside(point);
		if (Cover)
			point = Cover.Project(point);
		return point;
	}
}

// Continuous strain relief between solved particles. The displacement is
// zero at the pin, starts tangent to its axis, and fades to zero with zero
// slope at the free end. Every sample follows the current cord and load.
class GRAY_LeadFlex
{
	static vector CurvePoint(vector point, vector pin, vector normal, float reach, float arc = 0)
	{
		vector d = point - pin;
		float sq = d.LengthSq();
		if (normal == vector.Zero || arc >= reach || sq >= reach * reach || sq < 0.0000000001)
			return point;
		float s = Math.Sqrt(sq);
		float t = Math.Max(s, arc) / reach;
		float w = (1 - t) * (1 - t) * (1 + t);
		return point + (normal * s - d) * w;
	}

	//------------------------------------------------------------------------------------------------
	static void End(inout vector points[], int last, bool reverse, vector normal, float reach)
	{
		if (normal == vector.Zero)
			return;
		int index = 0;
		int step = 1;
		if (reverse)
		{
			index = last;
			step = -1;
		}
		// Fall off along the unbent jacket. A slack loop can pass close
		// to the socket again without inheriting a second bend.
		vector pin = points[index];
		vector previous = pin;
		float arc;
		for (int i = 1; i < last / 2; i++)
		{
			index += step;
			vector point = points[index];
			arc += vector.Distance(point, previous);
			if (arc >= reach)
				break;
			points[index] = CurvePoint(point, pin, normal, reach, arc);
			previous = point;
		}
	}
}

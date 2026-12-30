//! A moving collider can extend outside its owner's broad-phase bounds.
//! In that region even a hit through the middle of a solid panel may be
//! culled before a world trace reaches it. Use the shape's live physics
//! pose, including its parent body, for the missing narrow-phase test.
class GRAY_LeadPanel
{
	IEntity Owner;
	int Collider;
	vector Half;
	float Bound;
	vector Frame[4];

	//------------------------------------------------------------------------------------------------
	bool Place(vector mount[4])
	{
		// An explicit case is already fixed in the local frame.
		if (Collider == -1)
			return true;
		if (!Owner)
			return false;
		Physics body = Owner.GetPhysics();
		if (!body || Collider >= body.GetNumGeoms() || !(body.GetGeomInteractionLayer(Collider) & EPhysicsLayerDefs.VehicleComplex))
			return false;
		vector lo, hi, min, max;
		Owner.GetWorldBounds(lo, hi);
		body.GetGeomWorldBounds(Collider, min, max);
		if (min[0] >= lo[0] && min[1] >= lo[1] && min[2] >= lo[2] && max[0] <= hi[0] && max[1] <= hi[1] && max[2] <= hi[2])
			return false;
		return Relative(body, Collider, mount, Frame);
	}

	//------------------------------------------------------------------------------------------------
	static bool Relative(Physics body, int index, vector mount[4], out vector pose[4])
	{
		if (!body || index < 0 || index >= body.GetNumGeoms())
			return false;
		vector local[4], root[4], world[4];
		body.GetDirectWorldTransform(root);
		body.GetGeomDirectTransform(index, local);
		Math3D.MatrixMultiply4(root, local, world);
		Math3D.MatrixInvMultiply4(mount, world, pose);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	float Intersect(vector a, vector b, float radius, float limit, out vector normal)
	{
		// A guide can finish its correction before the last panel.
		// Skip zero-length segments before the native distance test.
		if (vector.DistanceSq(a, b) < 0.0000000001)
			return limit;
		// Most panels on a vehicle are on the other side of the cab.
		// Inflate the enclosing sphere by the box margin on all axes.
		float reach = Bound + 1.733 * radius;
		if (Math3D.PointLineSegmentDistanceSqr(Frame[3], a, b) > reach * reach)
			return limit;
		vector u = (a - Frame[3]).InvMultiply3(Frame);
		vector v = (b - Frame[3]).InvMultiply3(Frame);
		vector size = Half + Vector(radius, radius, radius);
		float t = Math3D.IntersectionRayBox(u, v, -size, size);
		if (t < 0 || t >= limit)
			return limit;
		vector p = vector.Lerp(u, v, t);
		int axis;
		float gap = size[0] - Math.AbsFloat(p[0]);
		for (int i = 1; i < 3; i++)
		{
			float d = size[i] - Math.AbsFloat(p[i]);
			if (d < gap)
			{
				gap = d;
				axis = i;
			}
		}
		normal = Frame[axis];
		if (p[axis] < 0)
			normal = -normal;
		return t;
	}
}

//! The shortest supported portion of a pulled cord. Contacts live in the
//! mount frame. Only the plug and the moving receiver are constraints supplied
//! by the caller. Every bend must be justified by a physical obstruction.
class GRAY_LeadSpan
{
	protected static const int CAPACITY = 16;
	// The relaxed radius plus jacket is 9.96 mm. Leave a little room
	// for skin interpolation and the contact margin on animated shapes.
	static const float RADIUS = 0.019;
	protected static const float PANEL_RADIUS = 0.0115;
	static const float SKIN = 0.003;
	// Detail shapes cover the glass, seats, and animated limbs. The
	// vehicle's solid colliders also close seams in thin moving panels.
	static const int SOLIDS = EPhysicsLayerDefs.FireGeometry | EPhysicsLayerDefs.VehicleComplex | EPhysicsLayerDefs.Terrain | EPhysicsLayerDefs.Static | EPhysicsLayerDefs.Dynamic;
	protected int m_iPanels;
	protected ref TraceSphere m_Test;
	protected ref TraceParam m_Line;
	protected TraceParam m_Hit;
	protected ref array<ref GRAY_LeadPanel> m_aPanels;
	protected bool m_bChecked;
	protected bool m_bRack;
	GRAY_LeadSleeve Sleeve;
	protected vector m_vPanelNormal;
	protected float m_fSample;
	protected BaseWorld m_World;
	protected vector m_aFrame[4];
	protected vector m_aPoint[CAPACITY];
	protected float m_aPaid[CAPACITY];
	protected vector m_aSafe[CAPACITY];
	protected IEntity m_aSupport[CAPACITY];
	protected IEntity m_aPrevious[CAPACITY];
	protected vector m_aLocal[CAPACITY];
	// Bit i marks a turn that had a live owner when the route was
	// accepted. Its weak reference can go null before the next sample.
	protected int m_iBound;
	protected bool m_bRejected;
	protected int m_iRetreat;
	protected float m_fRetry;
	protected vector m_vAttempt;
	protected vector m_vOldStart;
	protected vector m_vOldEnd;
	protected vector m_vPickup;
	protected bool m_bPickup;
	protected bool m_bReeling;
	protected int m_iLast = 1;
	protected int m_iBudget;
	protected float m_fRefresh;
	protected float m_fSlide;
	protected float m_fContactUntil;
	// Other clients have the endpoints, but may never have seen the pickup.
	bool Observer;
	bool Returning;
	protected float m_fNextProbe;
	protected bool m_bMeasure;
	protected bool m_bValid;
	protected bool m_bDirty;
	protected int m_iRelax;
	protected int m_iSettled;
	protected bool m_bLoose;
	protected float m_fTakeUp;
	float Length;

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadSpan(IEntity user, bool measure = false, bool observer = false)
	{
		Observer = observer;
		m_bMeasure = measure;
		m_Line = new TraceParam();
		m_Line.Exclude = user;
		m_Line.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		m_Line.TargetLayers = SOLIDS;
		m_Test = new TraceSphere();
		m_Test.Exclude = user;
		m_Test.Flags = m_Line.Flags;
		m_Test.TargetLayers = SOLIDS;
	}

	//------------------------------------------------------------------------------------------------
	int Contacts()
	{
		return m_iLast - 1;
	}

	//------------------------------------------------------------------------------------------------
	vector Point(int i)
	{
		return m_aPoint[i];
	}

	//------------------------------------------------------------------------------------------------
	float Paid(int i)
	{
		return m_aPaid[i];
	}

	//------------------------------------------------------------------------------------------------
	void Ignore(IEntity user)
	{
		m_Test.Exclude = user;
		m_Line.Exclude = user;
		// A player receiving the handset can be a former support.
		for (int i = 1; user && i < m_iLast; i++)
		{
			if (m_aSupport[i] == user)
				m_aSupport[i] = null;
		}
		m_fRefresh = 0;
		m_fRetry = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Ready()
	{
		return m_bValid && !m_bRejected;
	}

	//------------------------------------------------------------------------------------------------
	// A held receiver can rest between station checks. Never defer a
	// slipping bend, an actor contact or the hand on the steering wheel.
	bool Resting()
	{
		if (!m_bValid || m_bRejected || m_iBound || m_bDirty || m_bLoose || m_iSettled < m_iLast - 1 || !Sleeve)
			return false;
		float now = m_World.GetWorldTime();
		return now >= m_fContactUntil && now - m_fSample < 90 && !Sleeve.WristMoved();
	}

	//------------------------------------------------------------------------------------------------
	// Inspect only this assembly, once on acquisition. UBX denotes
	// a physical box. Never turn the bounds of a mesh into a solid.
	protected void Inspect(IEntity owner)
	{
		Physics body = owner.GetPhysics();
		if (!body || !owner.GetAnimation())
			return;
		int count = body.GetNumGeoms();
		for (int i = 0; i < count; i++)
		{
			if (!(body.GetGeomInteractionLayer(i) & EPhysicsLayerDefs.VehicleComplex) || !body.GetGeomName(i).StartsWith("UBX_"))
				continue;
			vector min, max;
			body.GetGeomDirectBounds(i, min, max);
			if ((min + max).LengthSq() > 0.000001)
				continue;
			GRAY_LeadPanel panel = new GRAY_LeadPanel();
			panel.Owner = owner;
			panel.Collider = i;
			panel.Half = (max - min) * 0.5;
			panel.Bound = panel.Half.Length();
			if (!m_aPanels)
				m_aPanels = {};
			m_aPanels.Insert(panel);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The radio case and amplifier are mesh-only rack parts. Use
	// the same local enclosure as the loose lead on both peers.
	protected void FitRack(IEntity mount, vector a, vector b)
	{
		m_bRack = true;
		vector lo, hi;
		GRAY_LeadCase.Bounds(mount, true, lo, hi);
		GRAY_LeadPanel box = new GRAY_LeadPanel();
		box.Collider = -1;
		Math3D.MatrixIdentity4(box.Frame);
		box.Frame[3] = (lo + hi) * 0.5;
		// Leave room for the chord between skin rings at an edge.
		box.Half = (hi - lo) * 0.5 + Vector(SKIN, SKIN, SKIN);
		box.Bound = box.Half.Length();
		m_aPanels = {box};
		if (!m_bValid && !m_bPickup && b[1] < a[1])
		{
			GRAY_LeadLedge ledge = GRAY_LeadLedge.Find(mount, a);
			vector bend;
			if (ledge && ledge.Rim(b - a, bend))
				Pickup(a + bend);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Refresh(IEntity mount)
	{
		if (!m_bChecked)
		{
			m_bChecked = true;
			Inspect(mount);
			for (IEntity e = mount.GetChildren(); e; e = e.GetSibling())
				Inspect(e);
		}
		m_iPanels = 0;
		if (!m_aPanels)
			return;
		int count = m_aPanels.Count();
		for (int i = 0; i < count; i++)
		{
			GRAY_LeadPanel panel = m_aPanels[i];
			if (!panel.Place(m_aFrame))
				continue;
			if (i != m_iPanels)
			{
				m_aPanels[i] = m_aPanels[m_iPanels];
				m_aPanels[m_iPanels] = panel;
			}
			m_iPanels++;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected float Panels(vector a, vector b, float radius, float fraction)
	{
		// Exact box intersections need no extra engine sweep margin.
		if (radius > 0)
			radius = PANEL_RADIUS + Math.Max(0, radius - RADIUS);
		vector normal;
		for (int i = 0; i < m_iPanels; i++)
		{
			float t = m_aPanels[i].Intersect(a, b, radius, fraction, normal);
			if (t < fraction)
			{
				m_vPanelNormal = normal;
				m_Hit = null;
				fraction = t;
			}
		}
		return fraction;
	}

	//------------------------------------------------------------------------------------------------
	protected vector HitNormal()
	{
		if (m_Hit)
			return m_Hit.TraceNorm.InvMultiply3(m_aFrame);
		return m_vPanelNormal;
	}

	//------------------------------------------------------------------------------------------------
	// Reject blocked candidates with one ray. World queries for the
	// spring's thickness are reserved for paths that could actually fit.
	protected float Sweep(vector a, vector b, float radius)
	{
		if (vector.DistanceSq(a, b) < 0.000004)
			return 1;
		m_iBudget--;
		m_Line.Start = a.Multiply4(m_aFrame);
		m_Line.End = b.Multiply4(m_aFrame);
		float f = m_World.TraceMove(m_Line, null);
		m_Hit = m_Line;
		if (f < 0)
			f = 1;
		if (m_iPanels)
			f = Panels(a, b, radius, f);
		if (Sleeve)
		{
			// Skin clearance includes the 10 mm coil and the flex of a
			// sleeve. In a tight cab use the panel margin on hard surfaces.
			// Preserve any extra width requested by a release test.
			float armRadius = radius;
			if (radius >= RADIUS)
			{
				armRadius = 0.014 + (radius - RADIUS);
				if (Sleeve.Seated)
					radius = PANEL_RADIUS + (radius - RADIUS);
			}
			vector normal;
			float t = Sleeve.Hit(a, b, armRadius, f, normal);
			if (t < f)
			{
				m_vPanelNormal = normal;
				m_Hit = null;
				return t;
			}
		}
		if (f < 1 || radius <= 0)
			return f;
		m_Test.Start = m_Line.Start;
		m_Test.End = m_Line.End;
		m_Test.Radius = radius;
		f = m_World.TraceMove(m_Test, null);
		if (f < 0)
			return 1;
		m_Hit = m_Test;
		return f;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Open(vector a, vector b, float radius)
	{
		return Sweep(a, b, radius) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	bool Clear(vector a, vector b)
	{
		return Open(a, b, RADIUS);
	}

	//------------------------------------------------------------------------------------------------
	// A guide displaced to round one bend can run into the face just
	// before it. Slide that correction along the live panel instead.
	// The segment already has world clearance. No additional casts.
	vector GuideOffset(vector point, vector offset)
	{
		vector normal;
		for (int i = 0; i < m_iPanels; i++)
		{
			float hit = m_aPanels[i].Intersect(point, point + offset, PANEL_RADIUS, 1, normal);
			if (hit >= 1)
				continue;
			float inward = vector.Dot(offset, normal);
			if (inward < 0)
				offset -= normal * (inward * (1 - hit));
		}
		return offset;
	}

	//------------------------------------------------------------------------------------------------
	// A quiet hand is not proof of a quiet contact. This only runs
	// between scheduled probes, for bends already in the route.
	protected bool Shifted(IEntity mount)
	{
		for (int i = 1; i < m_iLast; i++)
		{
			if (!(m_iBound & (1 << i)))
				continue;
			IEntity owner = m_aSupport[i];
			if (!owner || vector.DistanceSq(owner.CoordToParent(m_aLocal[i]), mount.CoordToParent(m_aPoint[i])) >= 0.000001)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// The hand can cover two tangents between samples. Project both
	// before testing their shared link, without crossing the dashboard.
	protected void ClearSleeveTurn(int index)
	{
		vector point = m_aPoint[index];
		vector free = Sleeve.ClearTurn(point);
		if (vector.DistanceSq(point, free) <= 0.00000025)
			return;
		m_Line.Start = point.Multiply4(m_aFrame);
		m_Line.End = free.Multiply4(m_aFrame);
		m_iBudget--;
		if (m_World.TraceMove(m_Line, null) < 1 || (m_iPanels && Panels(point, free, 0, 1) < 1))
			return;
		m_aPoint[index] = free;
		m_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	// Transport only previously accepted contacts. The new points are
	// guesses. Resolve still sweeps each leg and Tighten can slide them.
	protected void Carry()
	{
		for (int i = m_iLast - 1; i > 0; i--)
		{
			if (!(m_iBound & (1 << i)))
			{
				if (Sleeve && (Sleeve.Moved || m_bRejected))
					ClearSleeveTurn(i);
				continue;
			}
			IEntity owner = m_aSupport[i];
			if (owner)
			{
				vector moved = (owner.CoordToParent(m_aLocal[i]) - m_aFrame[3]).InvMultiply3(m_aFrame);
				float travel = vector.DistanceSq(moved, m_aPoint[i]);
				if (travel < 0.000001)
					continue;
				if (travel <= 2.25)
				{
					m_aPoint[i] = moved;
					m_bDirty = true;
					continue;
				}
			}

			// This support was deleted or teleported. Other turns may
			// still be holding the wire on their side of an opening.
			m_aSupport[i] = null;
			m_bDirty = true;
			vector a = m_aPoint[i - 1];
			vector b = m_aPoint[i + 1];
			vector p = m_aPoint[i];
			vector flat = Foot(a, p, b);
			if (m_iBudget > 6 && Open(a, b, RADIUS) && Allowed(a, p, b, flat, RADIUS))
				Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	// A sliding surface can push a cord, but cannot tow it away.
	// Keep a shorter old turn when the surface has slipped past it.
	protected void Slip()
	{
		for (int i = 1; i < m_iLast && m_iBudget > 6; i++)
		{
			vector p = m_aPoint[i];
			vector old = m_aSafe[i];
			if (!m_aSupport[i] || vector.DistanceSq(p, old) < 0.000001)
				continue;
			vector a = m_aPoint[i - 1];
			vector b = m_aPoint[i + 1];
			if (vector.Distance(a, old) + vector.Distance(b, old) >= vector.Distance(a, p) + vector.Distance(b, p))
				continue;
			if (!Allowed(a, p, b, old, RADIUS))
				continue;
			// On a sparse reach tick the collider can have passed the
			// entire old chord. Check that sliding can actually begin.
			if (vector.DistanceSq(p, old) > 0.0036)
			{
				vector step = p + (old - p).Normalized() * 0.025;
				if (!Open(a, step, RADIUS) || !Open(step, b, RADIUS))
					continue;
			}
			m_aPoint[i] = old;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Remember()
	{
		m_iBound = 0;
		for (int i = 1; i < m_iLast; i++)
		{
			IEntity owner = m_aSupport[i];
			if (owner)
			{
				m_iBound |= 1 << i;
				m_aLocal[i] = owner.CoordToLocal(m_aPoint[i].Multiply4(m_aFrame));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Remove(int index)
	{
		for (int i = index; i < m_iLast; i++)
		{
			m_aPoint[i] = m_aPoint[i + 1];
			m_aSupport[i] = m_aSupport[i + 1];
		}
		m_iLast--;
		m_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Insert(int index, vector point, IEntity support = null)
	{
		for (int i = m_iLast; i >= index; i--)
		{
			m_aPoint[i + 1] = m_aPoint[i];
			m_aSupport[i + 1] = m_aSupport[i];
		}
		m_aSupport[index] = support;
		m_aPoint[index] = point;
		m_iLast++;
		m_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	// Keep the previous side of a catch. When a moving tip tightens a
	// previously free segment, the previous segment is a known safe bound.
	// Walk back along it until the smallest surviving bend remains.
	protected bool CatchEdge(int index, float hit, IEntity support)
	{
		if (!m_bValid || index != m_iLast - 1 || m_iLast + 1 >= CAPACITY)
			return false;
		vector a = m_aPoint[index];
		vector b = m_aPoint[m_iLast];
		float moved = vector.DistanceSq(m_vOldEnd, b);
		if (moved < 0.000004 || moved > 2.25 || vector.DistanceSq(a, m_vOldEnd) < 0.0016)
			return false;
		if (!Open(a, m_vOldEnd, RADIUS) || !Open(m_vOldEnd, b, RADIUS))
			return false;
		float far = 1;
		float near;
		for (int i = 0; i < 7; i++)
		{
			float t = (near + far) * 0.5;
			if (i == 0)
				t = Math.Min(0.97, hit + 0.03);
			if (Open(vector.Lerp(a, m_vOldEnd, t), b, RADIUS + 0.004))
				far = t;
			else
				near = t;
		}
		vector next = vector.Lerp(a, m_vOldEnd, far);
		if (vector.DistanceSq(a, next) < 0.000004 || vector.DistanceSq(b, next) < 0.000004 || !Open(a, next, RADIUS) || !Open(next, b, RADIUS))
			return false;
		Insert(index + 1, next, support);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	vector At(float fraction)
	{
		float distance = Length * fraction;
		for (int i = 1; i <= m_iLast; i++)
		{
			if (distance <= m_aPaid[i])
			{
				float t = (distance - m_aPaid[i - 1]) / Math.Max(0.00001, m_aPaid[i] - m_aPaid[i - 1]);
				return vector.Lerp(m_aPoint[i - 1], m_aPoint[i], t);
			}
		}
		return m_aPoint[m_iLast];
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the part of the paid line between the plug and the returning
	//! cable end. Leave the source untouched so a blocked frame can retry.
	void Reel(GRAY_LeadSpan source, float distance)
	{
		m_iLast = 1;
		m_aPoint[0] = source.Point(0);
		// Leave a little room where the receiver turns into the holder.
		for (int i = 1; i <= source.Contacts() && source.Paid(i) < distance - 0.002; i++)
		{
			m_aSupport[m_iLast] = source.m_aSupport[i];
			m_aPoint[m_iLast] = source.Point(i);
			m_iLast++;
		}
		m_aSupport[m_iLast] = null;
		m_aPoint[m_iLast] = source.At(Math.Clamp(distance / source.Length, 0, 1));
		m_vOldStart = m_aPoint[0];
		m_vOldEnd = m_aPoint[m_iLast];
		m_bValid = true;
		m_bReeling = true;
		m_bRejected = false;
		m_fRefresh = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The first sweep begins where the receiver was handed out. This is
	//! history, never a pin. Discard it once the supported line exists.
	void Pickup(vector point)
	{
		m_vPickup = point;
		m_bPickup = true;
	}

	//------------------------------------------------------------------------------------------------
	// On a first crossing, both end rays can hit opposite faces of a
	// box. Bias the search toward the leading face. A velocity is a
	// direction hint only. Every proposed segment still needs clearance.
	protected vector Crossing(IEntity mount, IEntity support, vector axis)
	{
		if (!m_bValid || !support || !m_Hit)
			return vector.Zero;
		for (int i = 1; i < m_iLast; i++)
		{
			if (m_aSupport[i] == support)
				return vector.Zero;
		}
		Physics body = support.GetPhysics();
		if (!body)
			return vector.Zero;
		// An arm can be swinging backwards while the wearer walks into
		// the line. Slung items may even report a different entity.
		// Use the character's motion to choose the side on first touch.
		bool actor = ChimeraCharacter.Cast(support) != null;
		vector hint;
		if (actor)
			hint = body.GetVelocity();
		else
			hint = body.GetVelocityAt(m_Hit.ContactPoint);
		Physics root = mount.GetPhysics();
		if (root)
			hint -= root.GetVelocityAt(m_Hit.ContactPoint);
		hint = hint.InvMultiply3(m_aFrame);
		hint -= axis * vector.Dot(hint, axis);
		float travel = (m_World.GetWorldTime() - m_fSample) * 0.001;
		float chordMove = Math.Max(vector.DistanceSq(m_aPoint[0], m_vOldStart), vector.DistanceSq(m_aPoint[m_iLast], m_vOldEnd));
		if (hint.LengthSq() > 0.0025 && chordMove < Math.Max(0.0004, hint.LengthSq() * travel * travel))
			return hint.Normalized();
		if (chordMove > 0.0004 || m_iLast != 1)
			return vector.Zero;
		int shape = m_Hit.ColliderIndex;
		if (m_Hit.TraceEnt != support || shape < 0 || shape >= body.GetNumGeoms())
			return vector.Zero;
		vector lo, hi;
		body.GetGeomWorldBounds(shape, lo, hi);
		hint = (m_Hit.ContactPoint - (lo + hi) * 0.5).InvMultiply3(m_aFrame);
		hint -= axis * vector.Dot(hint, axis);
		if (hint.LengthSq() < 0.000025)
			return vector.Zero;
		return hint.Normalized();
	}

	//------------------------------------------------------------------------------------------------
	// Pulling across a second object can turn a clear leg back into
	// its first support. Let that tangent roll by a few millimetres.
	// Test both sides without committing either one until both fit.
	protected bool Shoulder(int index, int step, vector target, out vector turn)
	{
		turn = m_aPoint[index];
		vector original = turn;
		if ((step < 0 && Open(original, target, RADIUS)) || (step > 0 && Open(target, original, RADIUS)))
			return true;
		int other = index + step;
		if (other < 0 || other > m_iLast || m_iBudget < 5)
			return false;
		vector pin = m_aPoint[other];
		vector outwards = (original - pin).Normalized() + (original - target).Normalized();
		if (outwards.LengthSq() < 0.0001)
			return false;
		outwards.Normalize();
		for (float d = 0.004; d <= 0.037 && m_iBudget > 3; d *= 3)
		{
			turn = original + outwards * d;
			if ((step < 0 && Allowed(pin, original, target, turn, RADIUS)) || (step > 0 && Allowed(target, original, pin, turn, RADIUS)))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Move both shoulders around the leading face. This handles a
	// broad, flat obstruction even when its top is closer than its side.
	protected bool Push(int index, IEntity support, vector left, vector right, vector hint, float advance = 0)
	{
		if (m_iLast + 2 >= CAPACITY)
			return false;
		vector a = m_aPoint[index];
		vector b = m_aPoint[index + 1];
		for (float d = 0.026; d <= 0.44 && m_iBudget > 8; d *= 2)
		{
			vector offset = hint * (advance + d);
			if (!Open(left + offset, right + offset, RADIUS))
				continue;
			if (!Shoulder(index, -1, left + offset, a) || !Shoulder(index + 1, 1, right + offset, b))
				continue;
			m_aPoint[index] = a;
			m_aPoint[index + 1] = b;
			Insert(index + 1, right + offset, support);
			Insert(index + 1, left + offset, support);
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A thin body can cross a free section completely between samples.
	// A broad sweep only nominates a candidate. Trace the earlier chord
	// in its current frame, then require a clear path past the real shape.
	protected bool CrossingBetween(int i, int before, IEntity mount, float elapsed)
	{
		vector a = m_aPoint[i];
		vector b = m_aPoint[i + 1];
		if (vector.DistanceSq(a, b) < 0.16 || m_aSupport[i] != m_aPrevious[before] || m_aSupport[i + 1] != m_aPrevious[before + 1])
			return false;
		vector start = a.Multiply4(m_aFrame);
		vector end = b.Multiply4(m_aFrame);
		vector axis = (end - start).Normalized();
		float radius = Math.Min(0.85, elapsed * 3.5);
		// Start on the free side and outside the end cap. A sweep from
		// a contact would immediately return that same support.
		if (i > 0)
		{
			m_Test.Start = end + axis * radius;
			m_Test.End = start;
		}
		else
		{
			m_Test.Start = start - axis * radius;
			m_Test.End = end;
		}
		m_Test.Radius = radius;
		m_Test.TargetLayers = EPhysicsLayerDefs.Dynamic | EPhysicsLayerDefs.Character;
		float hit = m_World.TraceMove(m_Test, null);
		m_Test.TargetLayers = SOLIDS;
		IEntity body = m_Test.TraceEnt;
		if (hit < 0 || hit >= 1 || !body || body == mount || body == m_aSupport[i] || body == m_aSupport[i + 1])
			return false;
		Physics physics = body.GetPhysics();
		int shape = m_Test.ColliderIndex;
		if (!physics || shape < 0 || shape >= physics.GetNumGeoms())
			return false;
		vector velocity = physics.GetVelocity();
		Physics root = mount.GetPhysics();
		if (root)
			velocity -= root.GetVelocityAt(m_Test.ContactPoint);
		if (velocity.LengthSq() < 0.04)
			return false;
		vector lo, hi;
		physics.GetGeomWorldBounds(shape, lo, hi);
		vector centre = (lo + hi) * 0.5;
		vector oldA = m_aSafe[before].Multiply4(m_aFrame) + velocity * elapsed;
		vector oldB = m_aSafe[before + 1].Multiply4(m_aFrame) + velocity * elapsed;
		float u = Math.Clamp(vector.Dot(centre - start, axis) / vector.Distance(start, end), 0, 1);
		vector travel = vector.Lerp(oldA - start, oldB - end, u);
		travel -= axis * vector.Dot(travel, axis);
		if (travel.LengthSq() < 0.0004)
			return false;
		float fraction = vector.Dot(centre - start, travel) / travel.LengthSq();
		if (fraction <= 0 || fraction >= 1)
			return false;
		vector first = vector.Lerp(start, oldA, fraction);
		vector last = vector.Lerp(end, oldB, fraction);
		// The displaced test line can start inside a different support.
		// Trim the confirmation rays to the candidate's projected extent.
		vector direction = last - first;
		float size = direction.Length();
		if (size < 0.01)
			return false;
		direction /= size;
		float middle = vector.Dot(centre - first, direction);
		vector half = (hi - lo) * 0.5;
		float extent = Math.AbsFloat(half[0] * direction[0]) + Math.AbsFloat(half[1] * direction[1]) + Math.AbsFloat(half[2] * direction[2]) + RADIUS;
		if (middle + extent <= 0 || middle - extent >= size)
			return false;
		last = first + direction * Math.Min(size, middle + extent);
		first += direction * Math.Max(0, middle - extent);
		m_Line.Start = first;
		m_Line.End = last;
		float from = m_World.TraceMove(m_Line, null);
		if (from <= 0 || from >= 1 || m_Line.TraceEnt != body)
			return false;
		m_Line.Start = last;
		m_Line.End = first;
		float to = 1 - m_World.TraceMove(m_Line, null);
		if (to >= 1 || from >= to || m_Line.TraceEnt != body)
			return false;
		float length = vector.Distance(start, end);
		from = vector.Dot(vector.Lerp(first, last, from) - start, axis) / length;
		to = vector.Dot(vector.Lerp(first, last, to) - start, axis) / length;
		if (from >= 1 || to <= 0)
			return false;
		vector left = vector.Lerp(a, b, Math.Max(0.01, from - 0.045));
		vector right = vector.Lerp(a, b, Math.Min(0.99, to + 0.045));
		return Push(i, body, left, right, travel.InvMultiply3(m_aFrame).Normalized(), travel.Length() * fraction);
	}

	//------------------------------------------------------------------------------------------------
	// Recover a blocked chord from the actual silhouette. A single tangent
	// suffices at a thin edge. Around a wider object, retain the closest
	// visible point from each end until the segment joining them also clears.
	protected bool Bridge(int index, float hit, IEntity mount, IEntity support, out bool split)
	{
		split = false;
		if (m_iLast + 1 >= CAPACITY)
			return false;
		vector a = m_aPoint[index];
		vector b = m_aPoint[index + 1];
		vector axis = b - a;
		float length = axis.Length();
		if (length < 0.005)
			return false;
		axis.Normalize();
		vector normal = HitNormal();
		float clearance = RADIUS + SKIN;
		bool character = Wearer() != null;
		if (character && !m_bValid)
			clearance += 0.017;
		// Adjacent turns can already be tangent. An inflated search
		// would reject even a clear path away from those turns.
		if (m_bValid)
			clearance = RADIUS;
		vector hint = Crossing(mount, support, axis);
		float back = Sweep(b, a, RADIUS);
		float last = Math.Max(hit, 1 - back);
		// The two ends of a blocked section can be touching different
		// objects. Split the search in the gap, then solve each half.
		// Otherwise both turns would ride the first object.
		if (m_bValid && (last - hit) * length > 0.26 && support && back < 1
			&& m_Hit && m_Hit.TraceEnt != support && (!character || Wearer() != support))
		{
			split = true;
			Insert(index + 1, vector.Lerp(a, b, (hit + last) * 0.5));
			return true;
		}
		if (back < 1)
			normal += HitNormal();
		normal -= axis * vector.Dot(normal, axis);
		if (normal.LengthSq() < 0.001)
			normal = vector.Up - axis * axis[1];
		if (normal.LengthSq() < 0.001)
			normal = axis * "0 0 1";
		normal.Normalize();
		vector up = vector.Up - axis * axis[1];
		if (up.LengthSq() < 0.001)
			up = normal;
		up.Normalize();
		vector across = up * axis;
		vector middle = vector.Lerp(a, b, Math.Clamp((hit + last) * 0.5, 0.08, 0.92));
		vector left = vector.Lerp(a, b, Math.Clamp(hit - 0.045, 0.05, 0.95));
		vector right = vector.Lerp(a, b, Math.Clamp(last + 0.045, 0.05, 0.95));
		// Usually the preceding line was tangent just a few millimetres
		// ago. A more extensive search is needed only on first visibility.
		vector bestA, bestB;
		bool hasA, hasB;
		float distance = Math.Min(0.037, Math.Max(0.014, (last - hit) * length * 0.25));
		float limit = 1.35;
		if (m_bValid)
		{
			limit = 0.19;
			if (character || m_bRejected)
				limit = 0.36;
			// With both ends still, a rotating surface can bury a
			// tangent. Prefer backing off the old turn over adding a
			// large new loop around what may only be a narrow pinch.
			if (!m_bRejected && !support && Sleeve && Sleeve.Seated && m_iLast > 1
				&& vector.DistanceSq(m_vOldStart, m_aPoint[0]) < 0.0009
				&& vector.DistanceSq(m_vOldEnd, m_aPoint[m_iLast]) < 0.0009)
				limit = 0.113;
		}
		if (hint != vector.Zero && Push(index, support, left, right, hint))
			return true;
		while (distance <= limit && m_iBudget > 4)
		{
			for (int i = 0; i < 9 && m_iBudget > 3; i++)
			{
				vector direction = normal;
				if (i > 0)
				{
					float angle = (i - 1) * (Math.PI * 0.25);
					direction = up * Math.Cos(angle) + across * Math.Sin(angle);
				}
				vector offset = direction * distance;
				vector p = middle + offset;
				bool fromA = Open(a, p, clearance);
				bool blockedA = !fromA && support && support == m_aSupport[index + 1]
					&& m_Hit && m_Hit.TraceEnt && m_Hit.TraceEnt != support;
				bool fromB = Open(p, b, clearance);
				// The outgoing leg can meet a second moving collider
				// only after rolling over the first. Resolve that new
				// contact separately before accepting either change.
				bool blockedB = !fromB && support && support == m_aSupport[index]
					&& m_Hit && m_Hit.TraceEnt && m_Hit.TraceEnt != support;
				if (m_bValid && !character && ((fromB && blockedA) || (fromA && blockedB)))
				{
					Insert(index + 1, p, support);
					split = true;
					return true;
				}
				if (fromA && fromB)
				{
					Insert(index + 1, p, support);
					return true;
				}
				if (m_iLast + 2 >= CAPACITY)
					continue;
				if (fromA && hasB && Open(p, bestB, clearance))
				{
					Insert(index + 1, bestB, support);
					Insert(index + 1, p, support);
					return true;
				}
				if (fromB && hasA && Open(bestA, p, clearance))
				{
					Insert(index + 1, p, support);
					Insert(index + 1, bestA, support);
					return true;
				}
				if (fromA)
				{
					bestA = p;
					hasA = true;
				}
				if (fromB)
				{
					bestB = p;
					hasB = true;
				}
				if (last - hit < 0.06 || (i > 0 && !fromA && !fromB && distance < 0.12))
					continue;
				p = left + offset;
				vector q = right + offset;
				if (Open(a, p, clearance) && Open(q, b, clearance) && Open(p, q, clearance))
				{
					Insert(index + 1, q, support);
					Insert(index + 1, p, support);
					return true;
				}
			}
			if (!m_bValid && distance > 0.22)
				clearance = RADIUS + SKIN;
			distance = distance * 1.91 + 0.007;
		}
		if (m_bValid || length < 0.4)
			return false;
		// A stack of obstacles can hide the silhouette of the first
		// contact from the far end. Try intermediate angles from the
		// middle on first pickup. A clear path
		// must still connect to both ends and the existing bends.
		for (int ring = 1; ring <= 4 && m_iBudget > 3; ring++)
		{
			float scale = 0.16 * ring;
			for (int j = 0; j < 12 && m_iBudget > 3; j++)
			{
				float theta = (j + 0.5) * Math.PI / 6;
				vector delta = (up * Math.Cos(theta) + across * Math.Sin(theta)) * scale;
				vector apex = (a + b) * 0.5 + delta;
				if (Open(a, apex, clearance) && Open(apex, b, clearance))
				{
					Insert(index + 1, apex, support);
					return true;
				}
				if (m_iLast + 2 >= CAPACITY)
					continue;
				vector inPoint = vector.Lerp(a, b, 0.28) + delta;
				vector outPoint = vector.Lerp(a, b, 0.72) + delta;
				if (Open(a, inPoint, clearance) && Open(outPoint, b, clearance) && Open(inPoint, outPoint, clearance))
				{
					Insert(index + 1, outPoint, support);
					Insert(index + 1, inPoint, support);
					return true;
				}
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// The replacement must be reachable from the old line, not just clear
	// in its final position. A front-door lead cannot move to a rear window
	// through the pillar, even if both resulting chords have line of sight.
	protected bool Allowed(vector a, vector p, vector b, vector next, float r)
	{
		float reach;
		if (vector.DistanceSq(p, next) > 0.0004)
			reach = RADIUS;
		if (!Open(a, next, r) || !Open(next, b, r) || !Open(p, next, reach))
			return false;
		if (vector.DistanceSq(p, next) > 0.0036)
		{
			vector half = (p + next) * 0.5;
			if (!Open(a, half, RADIUS) || !Open(half, b, RADIUS))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// A turn can be left in free space when one long leg grazes a
	// shoulder far from the turn. Slide it down the already clear leg
	// toward the obstruction. Only the opposite leg changes. Limit
	// lateral travel, even when the old sections are almost parallel.
	protected bool SlideTurn(int index, vector pin, vector p, vector other, float angle)
	{
		vector axis = pin - p;
		float length = axis.Length();
		if (length < 0.024 || angle < 0.04)
			return false;
		float limit = 0.105;
		if (m_bMeasure)
			limit = 0.36;
		float step = Math.Min(length * 0.7, Math.Min(limit, m_fSlide / angle));
		vector next = p + axis * (step / length);
		// Some mesh sweeps are one-sided. Test the exact two segments
		// that Resolve will see on the next tick, in the same direction.
		if (!Open(m_aPoint[index - 1], next, RADIUS) || !Open(next, m_aPoint[index + 1], RADIUS))
			return false;
		if (step * angle > 0.023 && !Open((p + next) * 0.5, other, RADIUS))
			return false;
		m_aPoint[index] = next;
		m_bDirty = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected vector Foot(vector a, vector p, vector b)
	{
		vector chord = b - a;
		float t = Math.Clamp(vector.Dot(p - a, chord) / Math.Max(0.000001, chord.LengthSq()), 0, 1);
		return a + chord * t;
	}

	//------------------------------------------------------------------------------------------------
	protected void Tighten(int index, bool fresh, bool freeOnly = false)
	{
		vector a = m_aPoint[index - 1];
		vector p = m_aPoint[index];
		vector b = m_aPoint[index + 1];
		vector chord = b - a;
		float u = Math.Clamp(vector.Dot(p - a, chord) / Math.Max(0.000001, chord.LengthSq()), 0, 1);
		vector goal = a + chord * u;
		vector pull = goal - p;
		float distance = pull.Length();
		float r = RADIUS;
		float f = Sweep(a, b, r);
		if (f >= 1)
		{
			// Once the support drops out, tension draws the slack back
			// along each clear leg. A single rotating probe would leave
			// an entire loop hanging above a prone character for seconds.
			float travel = Math.Max(m_fTakeUp, m_fSlide);
			// Lifting off a tabletop can save only millimetres of length
			// while moving the bend several centimetres across the screen.
			// Pay that distance back over successive updates, even after rest.
			if (m_bRack)
				travel = Math.Min(travel, Math.Max(m_fSlide, 0.018));
			bool release = fresh || distance <= travel;
			if (!m_bRack && !release && distance < 0.06)
				release = vector.Distance(a, p) + vector.Distance(b, p) - chord.Length() < 0.003;
			if (distance < 0.001 || (release && Allowed(a, p, b, goal, r)))
			{
				Remove(index);
				m_bLoose = true;
				return;
			}
			if (!fresh && distance > travel)
			{
				vector next = p + pull * (travel / distance);
				if (Allowed(a, p, b, next, r))
				{
					m_aPoint[index] = next;
					m_bLoose = true;
					m_bDirty = true;
					return;
				}
			}
			if (freeOnly)
				return;
		}
		else
		{
			if (freeOnly)
				return;
			// All turns have already settled. A blocked chord still holds
			// this bend. Save the tangent search until something changes.
			if (m_iSettled >= m_iLast - 1 && !m_bDirty)
				return;

			// The two taut sections pull equally along their own axes.
			// Remove only the component into the support. The remainder
			// slides over a sleeve or along an edge, even if the straight
			// chord remains blocked throughout the entire movement.
			vector normal = HitNormal();
			vector force = (a - p).Normalized() + (b - p).Normalized();
			float angle = force.Length();
			// The chord can hit either of two obstacles first. Prefer its
			// near side, then let the other leg slide if that one is blocked.
			if (f < u)
			{
				if (SlideTurn(index, a, p, b, angle) || SlideTurn(index, b, p, a, angle))
					return;
			}
			else if (SlideTurn(index, b, p, a, angle) || SlideTurn(index, a, p, b, angle))
				return;
			vector slide = force - normal * vector.Dot(normal, force);
			float speed = slide.Length();
			if (speed > 0.008)
			{
				float length = vector.Distance(a, p) + vector.Distance(b, p);
				float stride = Math.Min(m_fSlide, speed * 0.052);
				vector direction = slide / speed;
				// A blocked small step rules out longer moves in that
				// direction. This is common on a settled, loaded edge.
				float small = stride * 0.18;
				vector along = p + direction * small;
				if (Allowed(a, p, b, along, r))
				{
					vector full = p + direction * stride;
					if (vector.Distance(a, full) + vector.Distance(b, full) < length - 0.00003 && Allowed(a, p, b, full, r))
						along = full;
					if (vector.Distance(a, along) + vector.Distance(b, along) < length - 0.00003)
					{
						m_aPoint[index] = along;
						m_bDirty = true;
						return;
					}
				}
			}
		}
		if (distance < 0.001)
			return;
		float high = 1;
		if (!fresh)
			high = Math.Min(1, m_fSlide / distance);
		float low;
		if (!fresh && high * distance >= 0.0064 && !Allowed(a, p, b, p + pull * (high * 0.125), r))
			high = 0;
		for (int step = 0; step < 4 && (high - low) * distance > 0.0008 && m_iBudget > 3; step++)
		{
			float t = high;
			if (step > 0)
				t = (high + low) * 0.5;
			vector sample = p + pull * t;
			if (Allowed(a, p, b, sample, r))
			{
				low = t;
				if (step == 0)
					break;
			}
			else
				high = t;
		}
		if (distance * low > 0.0008)
		{
			m_aPoint[index] = p + pull * low;
			m_bDirty = true;
			return;
		}

		// Two obstacles can hold opposite legs while their intersection
		// floats in air. Cut only the clear corner between the legs. Each
		// new tangent can then move independently toward its own support.
		if (m_iLast > 4 || distance < 0.025 || m_iBudget < 4)
			return;
		vector left = a - p;
		vector right = b - p;
		float limit = Math.Min(left.Length(), right.Length()) * 0.45;
		left.Normalize();
		right.Normalize();
		float turn = (left + right).Length();
		if (turn < 0.36 || limit < 0.055)
			return;
		float cut = Math.Min(limit, Math.Min(0.085, 2 * m_fSlide / turn));
		vector from = p + left * cut;
		vector to = p + right * cut;
		if (!Open(from, to, RADIUS + 0.001) || !Open(a, from, RADIUS) || !Open(to, b, RADIUS))
			return;
		m_aPoint[index] = to;
		Insert(index, from, m_aSupport[index]);
	}

	//------------------------------------------------------------------------------------------------
	// The hit can belong to a vest or a slung weapon. Follow its actual
	// attachment hierarchy so those contacts move with the same wearer.
	protected ChimeraCharacter Wearer()
	{
		if (!m_Hit)
			return null;
		IEntity item = m_Hit.TraceEnt;
		while (item)
		{
			ChimeraCharacter actor = ChimeraCharacter.Cast(item);
			if (actor)
				return actor;
			item = item.GetParent();
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// An S bend between two moving objects tightens at opposite
	// ends. Moving only one would leave the other buried. Push
	// both turns out along their own bisectors, then recheck all
	// three legs before adding a new bend.
	protected bool Separate(int i, IEntity support)
	{
		if (i == 0 || i + 1 >= m_iLast || !support || m_aSupport[i] == m_aSupport[i + 1])
			return false;
		if (support != m_aSupport[i] && support != m_aSupport[i + 1])
			return false;
		vector a = m_aPoint[i];
		vector b = m_aPoint[i + 1];
		vector prev = m_aPoint[i - 1];
		vector next = m_aPoint[i + 2];
		vector between = (a - b).Normalized();
		vector left = ((a - prev).Normalized() + between).Normalized();
		vector right = ((b - next).Normalized() - between).Normalized();
		for (float d = 0.004; d <= 0.037 && m_iBudget > 5; d *= 3)
		{
			vector p = a + left * d;
			vector q = b + right * d;
			if (!Open(p, q, RADIUS) || !Open(prev, p, RADIUS) || !Open(q, next, RADIUS))
				continue;
			if (d > RADIUS && (!Open(a, p, 0) || !Open(b, q, 0)))
				continue;
			m_aPoint[i] = p;
			m_aPoint[i + 1] = q;
			m_bDirty = true;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Two tangents rotating together may both be just inside the sweep
	// margin. Moving either one alone leaves the other buried. Push the
	// shared edge clear and test its outgoing leg on the next iteration.
	protected bool Roll(int i, IEntity support, bool together = false)
	{
		if (i == 0 || i + 1 >= m_iLast || m_aSupport[i] != support || m_aSupport[i + 1] != support)
			return false;
		// The wearer's own hand and animated parts of the host do
		// not have a distinct entity. Only roll short nearby tangents
		// together while a sleeve is moving into them.
		if (!support && (!Sleeve || !(Sleeve.Moved || m_bRejected) || vector.DistanceSq(m_aPoint[i], m_aPoint[i + 1]) > 0.04))
			return false;
		vector a = m_aPoint[i];
		vector b = m_aPoint[i + 1];
		vector prev = m_aPoint[i - 1];
		vector next = m_aPoint[i + 2];
		vector outwards = (a - prev).Normalized() + (b - next).Normalized();
		vector normal = HitNormal();
		for (int pass = 0; pass < 2; pass++)
		{
			if (pass == 0 && (normal.LengthSq() < 0.25 || vector.Dot(outwards, normal) < 0.01))
				continue;
			if (pass == 1)
				normal = outwards;
			if (normal.LengthSq() < 0.0001)
				continue;
			normal.Normalize();
			for (float d = 0.003; d <= 0.082 && m_iBudget > 3; d *= 3)
			{
				if (!support && !together && d > 0.03)
					break;
				vector shift = normal * d;
				if (!Open(prev, a + shift, RADIUS) || !Open(a + shift, b + shift, RADIUS))
					continue;
				if (together && !Open(b + shift, next, RADIUS))
					continue;
				if (together && d > 0.03 && (!Open(a, a + shift, 0) || !Open(b, b + shift, 0)))
					continue;
				m_aPoint[i] = a + shift;
				m_aPoint[i + 1] = b + shift;
				m_bDirty = true;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// An old tangent can slide into a moving sleeve. Push the bend
	// along the contact normal before looking for a longer path. Only
	// require the incoming section to be clear while advancing through
	// a moving body. Resolve will check the outgoing section next.
	protected bool FreeBend(int index, float hit, bool moving, vector normal)
	{
		vector a = m_aPoint[index];
		vector b = m_aPoint[index + 1];
		float span = vector.Distance(a, b);
		int k = index;
		if (hit > 0.5 || index == 0)
			k++;
		if (k == 0 || k >= m_iLast)
			return false;
		float reach = 0.047;
		if (moving)
		{
			reach = 0.145;
			if (m_bMeasure)
				reach = 0.225;
		}
		if (Math.AbsFloat(hit - (k - index)) * span > reach)
			return false;
		if (normal.LengthSq() < 0.5)
			return false;
		a = m_aPoint[k - 1];
		b = m_aPoint[k + 1];
		vector p = m_aPoint[k];
		for (float gap = 0.004; gap <= reach && m_iBudget > 2; gap *= 3)
		{
			vector next = p + normal * gap;
			if (!Open(a, next, RADIUS))
				continue;
			if ((!moving || k == index) && !Open(next, b, RADIUS))
				continue;
			// On a rotating surface a coarse step can kick the cord
			// well clear of the actual contact. Refine only a large
			// successful displacement, never an unobstructed segment.
			if (!moving && Sleeve && gap > 0.02 && m_iBudget > 8)
			{
				float low = gap / 3;
				float high = gap;
				for (int j = 0; j < 2; j++)
				{
					float probe = (low + high) * 0.5;
					vector close = p + normal * probe;
					if (Open(a, close, RADIUS) && Open(close, b, RADIUS))
					{
						next = close;
						high = probe;
					}
					else
						low = probe;
				}
			}
			m_aPoint[k] = next;
			m_bDirty = true;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Two close, unbound bends can straddle a rotating surface.
	// The first hit does not tell us which bend is trapped.
	protected bool CloseTurns(int index)
	{
		return index > 0 && index + 1 < m_iLast && !m_aSupport[index] && !m_aSupport[index + 1]
			&& vector.DistanceSq(m_aPoint[index], m_aPoint[index + 1]) < 0.0225;
	}

	//------------------------------------------------------------------------------------------------
	// A joint moving into the line can pinch an existing tangent against
	// another surface. Try sliding the bend along the narrow gap before
	// searching for a new way around the entire obstacle.
	protected bool Nudge(int index, float hit, vector normal, bool other = false)
	{
		int k = index;
		if ((hit > 0.5) != other)
			k++;
		if (!k || k == m_iLast || m_aSupport[k] || normal.LengthSq() < 0.25)
			return false;
		vector pivot = m_aPoint[k];
		vector before = m_aPoint[k - 1];
		vector after = m_aPoint[k + 1];
		vector slide = normal * (after - before);
		if (slide.LengthSq() < 0.000001)
			return false;
		slide.Normalize();
		vector pull = (before - pivot).Normalized() + (after - pivot).Normalized();
		if (vector.Dot(pull, slide) < 0)
			slide = -slide;
		vector across = slide * normal;
		for (float gap = 0.007; gap < 0.05 && m_iBudget > 8; gap *= 2.5)
		{
			for (int side = 0; side < 4 && m_iBudget > 4; side++)
			{
				vector along = slide;
				if (side >= 2)
					along = across;
				if (side & 1)
					along = -along;
				vector next = Sleeve.ClearTurn(pivot + (along + normal * 0.42) * gap);
				if (!Open(before, next, RADIUS) || !Open(next, after, RADIUS))
					continue;
				if (gap > 0.012 && !Open(pivot, next, 0))
					continue;
				m_aPoint[k] = next;
				m_bDirty = true;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A sleeve can bury several consecutive tangents at once. A trace
	// from inside it cannot supply a reliable normal. Move the short
	// covered section together, leaving both outside contacts in place.
	protected bool Lift(int i, float hit, ChimeraCharacter actor)
	{
		int k = i;
		if (i == 0 || (hit > 0.5 && i + 1 < m_iLast))
			k++;
		if (k <= 0 || k >= m_iLast || m_aSupport[k] != actor)
			return false;
		int left = k;
		int right = k;
		vector p = m_aPoint[k];
		// A quarter-second reach sample can miss an entire change
		// of stance. On retry, include the neighbouring turns on
		// the same moving body. Both outside legs must still clear.
		float bandSq = 0.0324;
		if (m_bMeasure && m_bRejected)
			bandSq = 0.0784;
		while (left > 1 && m_aSupport[left - 1] == actor && vector.DistanceSq(p, m_aPoint[left - 1]) < bandSq)
			left--;
		while (right + 1 < m_iLast && m_aSupport[right + 1] == actor && vector.DistanceSq(p, m_aPoint[right + 1]) < bandSq)
			right++;
		// A nearby tangent may still be on the surface. Try to keep it
		// before collapsing the whole covered section into a new turn.
		if ((left != k || right != k) && LiftRun(k, k, p, actor))
			return true;
		return LiftRun(left, right, p, actor);
	}

	//------------------------------------------------------------------------------------------------
	protected bool LiftRun(int left, int right, vector p, ChimeraCharacter actor)
	{
		vector a = m_aPoint[left - 1];
		vector b = m_aPoint[right + 1];
		vector away = (p - a).Normalized() + (p - b).Normalized();
		for (int pass = 0; pass < 2; pass++)
		{
			if (pass == 1)
			{
				away = p.Multiply4(m_aFrame) - actor.GetOrigin();
				away[1] = 0;
				away = away.InvMultiply3(m_aFrame);
			}
			if (away.LengthSq() < 0.0001)
				continue;
			away.Normalize();
			for (float step = 0.009; step <= 0.15 && m_iBudget > 3; step *= 2)
			{
				vector next = p + away * step;
				if (!Open(a, next, RADIUS) || !Open(next, b, RADIUS))
					continue;
				for (int j = right; j > left; j--)
					Remove(j);
				m_aPoint[left] = next;
				m_bDirty = true;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// One side of a turn can be pinched between two moving surfaces.
	// Slide the turn onto a nearby clear segment without another detour.
	protected bool ReleaseTurn(int index, float hit, ChimeraCharacter actor)
	{
		int k = index;
		if (hit > 0.5 || k == 0)
			k++;
		if (k <= 0 || k >= m_iLast)
			return false;
		vector a = m_aPoint[k - 1];
		vector b = m_aPoint[k + 1];
		vector p = m_aPoint[k];
		vector dest = Foot(a, p, b);
		if (vector.DistanceSq(p, dest) > 0.0225 || !Open(a, b, RADIUS))
			return false;
		if (!Open(dest, p, 0) && (!actor || Wearer() != actor))
			return false;
		Remove(k);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// An occupant may move right across two or more old bends. Tracing
	// toward a point buried inside their body can never yield a clear
	// segment. Find where the same occupant meets the old outgoing run
	// and keep the exposed portion of that run, including its side of
	// any nearby opening. Only replace the covered section.
	protected bool Uncover(int index, ChimeraCharacter actor)
	{
		if (!m_bValid || index + 1 >= m_iLast || !actor)
			return false;
		int covered = index;
		vector beyond;
		bool keep;
		float travel;
		for (int i = index + 1; i < m_iLast && travel < 0.85 && m_iBudget > 4; i++)
		{
			// A sleeve crossing the line can cover earlier turns on a
			// seat. It cannot consume a loop carried by the sleeve itself.
			if (m_aSupport[i] == actor)
				break;
			vector far = m_aPoint[i + 1];
			if (i + 1 == m_iLast)
				far = m_vOldEnd;
			vector near = m_aPoint[i];
			float length = vector.Distance(far, near);
			travel += length;
			float back = Sweep(far, near, RADIUS);
			if (back >= 1)
			{
				// A sweep starting inside a sleeve may miss the sleeve.
				// Check the same short link from its other end before
				// treating either contact as a safe place to stop.
				if (length > 0.18 || Open(near, far, RADIUS) || Wearer() != actor)
					break;
				covered = i;
				continue;
			}
			if (Wearer() != actor)
				break;
			covered = i;
			if (back * length > 0.18)
			{
				beyond = vector.Lerp(far, near, back - 0.14 / length);
				keep = true;
				break;
			}
		}
		if (covered <= index)
			return false;
		for (int j = covered; j > index; j--)
			Remove(j);
		if (keep)
			Insert(index + 1, beyond, actor);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The normal must come from the blocked link, before any of the
	// alternative sweeps overwrite its contact information.
	protected bool Deflect(int index, float hit, vector normal, IEntity support)
	{
		if (m_iLast + 1 >= CAPACITY || normal.LengthSq() < 0.5)
			return false;
		vector a = m_aPoint[index];
		vector b = m_aPoint[index + 1];
		vector centre = vector.Lerp(a, b, hit);
		for (float d = 0.008; d <= 0.074 && m_iBudget > 3; d *= 3)
		{
			vector next = centre + normal * d;
			if (Open(a, next, RADIUS) && Open(next, b, RADIUS))
			{
				Insert(index + 1, next, support);
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A rotating surface can overtake a previously clear tangent. A
	// search starting inside the surface can never find a free route.
	// Back up along the existing strand and sweep the affected span again.
	protected bool Retreat(int index, float hit, ChimeraCharacter actor)
	{
		if (!m_bValid || (!actor && (!Sleeve || !Sleeve.Seated)) || m_iBudget < 24)
			return false;
		bool pair = !actor && CloseTurns(index);
		bool other = pair && (m_iRetreat & 1);
		int k = index;
		if (!index || ((hit > 0.5) != other && index + 1 < m_iLast))
			k++;
		if (k >= m_iLast || m_aSupport[k] != actor)
			return false;
		vector pivot = m_aPoint[k];
		float reach = 0.15;
		if (actor && m_bMeasure)
			reach = 0.225;
		if (vector.DistanceSq(pivot, vector.Lerp(m_aPoint[index], m_aPoint[index + 1], hit)) > reach * reach)
			return false;
		// Start on the leg opposite the obstruction. Stop at the first
		// surviving piece of the old route. Never advance through a wall
		// to a different opening. Resolve will check both adjacent legs.
		int step = -1;
		if (k > index)
			step = 1;
		float first = 0.014;
		float limit = 0.113;
		if (actor)
			limit = 0.225;
		else
		{
			// For a pair, alternate the two outside legs. For a single
			// bend, alternate its neighbours. Try progressively more
			// of the original strand only after a failed sample.
			if (!pair && (m_iRetreat & 1))
				step = -step;
			int multiplier = 1 << (m_iRetreat / 2);
			first *= multiplier;
		}
		for (int side = 0; side < 2; side++)
		{
			vector anchor = m_aPoint[k + step];
			float length = vector.Distance(pivot, anchor);
			for (float d = first; d <= limit && length > 0.01 && m_iBudget > 10; d *= 2)
			{
				vector p = vector.Lerp(pivot, anchor, Math.Min(0.85, d / length));
				if (Open(anchor, p, RADIUS))
				{
					m_aPoint[k] = p;
					m_bDirty = true;
					return true;
				}
				if (d >= length * 0.85)
					break;
			}
			step = -step;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A moving part of the mount shares its entity with the fixed body.
	// Remember only a collider actually struck by the seated cord.
	protected int m_iShape = -1;
	protected int m_iTouch = -1;
	protected vector m_aShape[4];

	//------------------------------------------------------------------------------------------------
	// Predict where a blocked tangent moved with the surface. The prediction
	// is only a candidate. It cannot pull an already clear bend along, and
	// both legs must still clear every collider in their usual direction.
	protected bool FollowFace(IEntity mount, int index, float hit)
	{
		int k = index;
		if (!k || (hit > 0.5 && k + 1 < m_iLast))
			k++;
		if (k >= m_iLast || m_aSupport[k])
			return false;
		vector point = m_aPoint[k];
		if (vector.DistanceSq(point, vector.Lerp(m_aPoint[index], m_aPoint[index + 1], hit)) > 0.0121)
			return false;
		vector pose[4];
		if (!GRAY_LeadPanel.Relative(mount.GetPhysics(), m_iTouch, m_aFrame, pose))
			return false;
		vector next = (point - m_aShape[3]).InvMultiply3(m_aShape).Multiply4(pose);
		float travel = vector.DistanceSq(point, next);
		if (travel < 0.000001 || travel > 0.0016)
			return false;
		if (!Open(m_aPoint[k - 1], next, RADIUS) || !Open(next, m_aPoint[k + 1], RADIUS))
			return false;
		if (travel > 0.0004 && !Open(point, next, 0)
			&& (!m_Hit || m_Hit.TraceEnt != mount || m_Hit.ColliderIndex != m_iTouch))
			return false;
		m_aPoint[k] = next;
		m_bDirty = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Repairs are transactional. A moving obstacle, a full contact list
	// or a depleted search budget must not publish a blocked experiment.
	protected bool Resolve(IEntity mount)
	{
		int repaired;
		for (int i = 0; i < m_iLast; i++)
		{
			if (m_iBudget <= 0)
				return false;
			float hit = Sweep(m_aPoint[i], m_aPoint[i + 1], RADIUS);
			if (hit >= 1)
				continue;
			ChimeraCharacter actor = Wearer();
			IEntity support = actor;
			if (!support && m_Hit && m_Hit.TraceEnt != mount)
				support = m_Hit.TraceEnt;
			vector normal = HitNormal();
			int collider = -1;
			if (Sleeve && Sleeve.Seated && m_Hit && m_Hit.TraceEnt == mount)
			{
				collider = m_Hit.ColliderIndex;
				m_iTouch = collider;
			}
			if (actor)
				m_fContactUntil = m_World.GetWorldTime() + 240;
			// When the incoming or outgoing leg is caught first, its
			// neighbouring pair may have moved inside the same surface.
			// Recheck all three legs before accepting a shared offset.
			if (!support && (m_iRetreat & 1) && Sleeve && Sleeve.Seated && (i == 0 || i + 1 == m_iLast))
			{
				int pair = i - 1;
				if (hit > 0.5)
					pair = i + 1;
				if (CloseTurns(pair) && Roll(pair, null, true))
					continue;
			}
			if (Roll(i, support) || Separate(i, support) || FreeBend(i, hit, actor != null, normal))
				continue;
			if (!support && m_bValid && Sleeve)
			{
				if (collider >= 0 && m_iShape == collider && FollowFace(mount, i, hit))
					continue;
				if (Nudge(i, hit, normal))
					continue;
				// After a failed solve, try the far bend before spending
				// another search on the same buried end of a short link.
				if (m_bRejected && m_iRetreat <= 2 && Sleeve.Seated && CloseTurns(i) && Nudge(i, hit, normal, true))
					continue;
			}
			if (CatchEdge(i, hit, support))
			{
				i++;
				continue;
			}
			if ((actor || (!support && Sleeve)) && m_bValid && Deflect(i, hit, normal, support))
			{
				i++;
				continue;
			}
			if (actor && repaired < 2 && m_bValid && (Lift(i, hit, actor) || (i > 0 && i + 1 < m_iLast && Lift(i, 1 - hit, actor))))
			{
				repaired++;
				i = -1;
				continue;
			}
			if ((actor || (!support && Sleeve)) && m_bValid && ReleaseTurn(i, hit, actor))
			{
				i--;
				continue;
			}
			if (repaired == 0 && Uncover(i, actor))
			{
				repaired++;
				i--;
				continue;
			}
			// Repairs do their own sweeps. Restore the actual contact.
			hit = Sweep(m_aPoint[i], m_aPoint[i + 1], RADIUS);
			if (hit >= 1)
				continue;
			int before = m_iLast;
			bool split;
			if (!Bridge(i, hit, mount, support, split))
			{
				if (support != actor || repaired > 0 || !Retreat(i, hit, actor))
					return false;
				repaired++;
				if (i > 0)
					i--;
				split = true;
			}
			if (split)
			{
				i--;
				continue;
			}
			// Bridge has already swept every segment in this insertion.
			i += m_iLast - before;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// A late observer did not see which side of the door the hand passed.
	void SeedFrom(GRAY_LeadSpan carry)
	{
		if (Observer && carry && carry.m_bPickup)
			Pickup(carry.m_vPickup);
	}

	//------------------------------------------------------------------------------------------------
	protected void MeasureRoute()
	{
		Length = 0;
		for (int k = 1; k <= m_iLast; k++)
		{
			Length += vector.Distance(m_aPoint[k - 1], m_aPoint[k]);
			m_aPaid[k] = Length;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A clear line across a concave object does not prove that the cord
	//! can move there. Only observers can approximate a failed repair.
	bool Update(IEntity mount, vector a, vector b)
	{
		m_World = mount.GetWorld();
		float now = m_World.GetWorldTime();
		float move = Math.Max(vector.DistanceSq(m_vOldStart, a), vector.DistanceSq(m_vOldEnd, b));
		// The skin pins the last leg to the moving wrist between contact probes.
		if (Observer && m_bValid && !m_bReeling && now < m_fNextProbe && move < 0.0225)
			return false;
		if (m_bRejected && !Returning && now < m_fRetry && !(Sleeve && Sleeve.Moved) && vector.DistanceSq(b, m_vAttempt) < 0.000225)
			return false;
		if (m_bValid && !m_bRejected && move < 0.000009 && now < m_fRefresh && !(Sleeve && Sleeve.Moved) && (!m_iBound || !Shifted(mount)))
			return false;
		mount.GetWorldTransform(m_aFrame);
		if (!m_bChecked && mount.FindComponent(GRAY_HandsetRack))
			FitRack(mount, a, b);
		Refresh(mount);
		m_bDirty = Sleeve && Sleeve.Moved;
		// Allow sliding to keep pace with a moving hand at lower display
		// rates. Limit the length released in a single contact correction.
		m_fSlide = Math.Clamp(0.013 + Math.Sqrt(move) * 0.64, 0.013, 0.052);
		// The station checks reach four times a second. An animation
		// rate limit here would charge obsolete bends after a reversal.
		if (m_bMeasure)
			m_fSlide = Math.Clamp(0.08 + Math.Sqrt(move), 0.08, 0.36);
		m_iBudget = 280;
		if (Observer)
		{
			m_iBudget = 36;
			m_fNextProbe = now + 125;
		}
		int saved = m_iLast;
		for (int n = 0; n <= saved; n++)
		{
			m_aSafe[n] = m_aPoint[n];
			m_aPrevious[n] = m_aSupport[n];
		}
		m_aPoint[0] = a;
		m_aPoint[m_iLast] = b;
		if (m_bValid && !m_bReeling && saved > 1)
		{
			Carry();
			if (m_bDirty && saved == m_iLast)
				Slip();
		}
		if (m_bPickup && !m_bValid && vector.DistanceSq(a, b) > vector.DistanceSq(a, m_vPickup) && vector.DistanceSq(b, m_vPickup) > 0.0001)
			Insert(1, m_vPickup);
		int old = m_iLast;
		m_iTouch = -1;
		if (!Resolve(mount))
		{
			m_iLast = saved;
			for (int i = 0; i <= saved; i++)
			{
				m_aPoint[i] = m_aSafe[i];
				m_aSupport[i] = m_aPrevious[i];
			}
			if (Observer || (Returning && !m_bMeasure))
			{
				// A released receiver is already retracing its saved route.
				// Retain those bends and pin the final leg to the moving tail
				// if a probe at the clip fails. Never use this to grant reach.
				m_aPoint[0] = a;
				m_aPoint[m_iLast] = b;
				if (!m_bValid && m_bPickup && vector.DistanceSq(a, b) > vector.DistanceSq(a, m_vPickup))
					Insert(1, m_vPickup);
				m_bReeling = false;
				m_bPickup = false;
				m_bRejected = false;
				m_bValid = true;
				m_vOldStart = a;
				m_vOldEnd = b;
				MeasureRoute();
				return true;
			}
			m_fRetry = now + 8;
			if (m_bRejected && now > m_fContactUntil)
				m_fRetry = now + 30;
			// Even an exhausted search must advance the choice of leg.
			// Alternate repairs within the existing per-sample budget.
			if (m_bValid && Sleeve && Sleeve.Seated)
				m_iRetreat = (m_iRetreat + 1) & 7;
			m_bRejected = true;
			m_vAttempt = b;
			return false;
		}
		float elapsed = (now - m_fSample) * 0.001;
		if (m_bValid && !m_bReeling && move < 0.0004 && elapsed >= 0.04 && elapsed < 0.48 && m_iBudget > 12)
		{
			// A moving box may gain a second tangent as the line tightens.
			// Match the free legs from their pins, independent of turn count.
			if (!CrossingBetween(m_iLast - 1, saved - 1, mount, elapsed) && m_iLast > 1 && m_iBudget > 12)
				CrossingBetween(0, 0, mount, elapsed);
		}
		m_fSample = now;
		m_fTakeUp = Math.Clamp(elapsed * 2.65, 0.013, 0.14);
		m_bPickup = false;
		bool recovered = m_bRejected;
		m_bRejected = false;
		m_iRetreat = 0;

		if (move >= 0.000009 || recovered || m_bDirty)
			m_iSettled = 0;

		// Only collapse locally. An unobstructed straight chord cannot
		// replace the entire string through a wall or a different opening.
		bool loose = m_bLoose;
		m_bLoose = false;
		if (m_iLast > 1 && !m_bReeling)
		{
			if (m_iLast > old || !m_bValid)
			{
				for (int j = m_iLast - 1; j > 0 && m_iBudget > 5; j--)
					Tighten(j, !m_bValid || m_bMeasure);
			}
			else if (loose)
			{
				m_iRelax = 1 + Math.Mod(m_iRelax, m_iLast - 1);
				for (int free = m_iLast - 1; free > 0 && m_iBudget > 6; free--)
					Tighten(free, m_bMeasure, free != m_iRelax);
			}
			else
			{
				bool peel = m_bMeasure && move >= 0.0004;
				if (!m_bMeasure && m_aSupport[m_iLast - 1] && vector.DistanceSq(b, m_vOldEnd) >= 0.000009)
					peel = true;
				if (peel)
				{
					// Unwind from the hand first. Waiting for a full cycle of
					// interior turns leaves a loop behind on a quick reversal.
					for (int turn = m_iLast - 1; turn > 0 && m_iBudget > 5; turn--)
					{
						Tighten(turn, m_bMeasure);
						if (m_iLast > turn)
							break;
					}
				}
				else
				{
					m_iRelax = 1 + Math.Mod(m_iRelax, m_iLast - 1);
					Tighten(m_iRelax, m_bMeasure);
				}
				if (m_iLast > 2 && vector.DistanceSq(a, m_vOldStart) >= 0.000009 && m_iBudget > 5)
					Tighten(1, m_bMeasure);
			}
		}
		if (m_bDirty || m_bReeling)
		{
			Remember();
			m_iSettled = 0;
		}
		else if (m_iSettled < m_iLast - 1)
			m_iSettled++;
		m_bReeling = false;
		MeasureRoute();
		if (m_iLast <= 1)
			m_iShape = -1;
		else if (m_iTouch >= 0 || m_iShape >= 0)
		{
			if (m_iTouch >= 0)
				m_iShape = m_iTouch;
			if (!GRAY_LeadPanel.Relative(mount.GetPhysics(), m_iShape, m_aFrame, m_aShape))
				m_iShape = -1;
		}
		m_vOldStart = a;
		m_vOldEnd = b;
		m_bValid = true;
		m_fRefresh = now + 45;
		if (m_bDirty)
			m_fRefresh = now + 17;
		if (now < m_fContactUntil)
			m_fRefresh = now + 5;
		return m_bDirty || recovered;
	}
}

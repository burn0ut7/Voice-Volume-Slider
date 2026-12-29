//! A moving collider can extend outside its owner's broad-phase bounds.
//! In that region even a hit through the middle of a solid panel may be
//! culled before a world trace reaches it. Use the shape's live physics
//! pose, including its parent body, for the missing narrow-phase test.
class GRAY_LeadPanel
{
	IEntity Owner;
	int Collider;
	vector Half;
	vector Frame[4];

	//------------------------------------------------------------------------------------------------
	bool Place(vector mount[4])
	{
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
		vector local[4], root[4], world[4];
		body.GetDirectWorldTransform(root);
		body.GetGeomDirectTransform(Collider, local);
		Math3D.MatrixMultiply4(root, local, world);
		Math3D.MatrixInvMultiply4(mount, world, Frame);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	float Intersect(vector a, vector b, float radius, float limit, out vector normal)
	{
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
	protected static const int CAPACITY = 12;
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
	protected vector m_vPanelNormal;
	protected BaseWorld m_World;
	protected vector m_aFrame[4];
	protected vector m_aPoint[CAPACITY];
	protected float m_aPaid[CAPACITY];
	protected vector m_aSafe[CAPACITY];
	protected bool m_bRejected;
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
	protected bool m_bMeasure;
	protected bool m_bValid;
	protected bool m_bDirty;
	protected int m_iRelax;
	float Length;

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadSpan(IEntity user, bool measure = false)
	{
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
	}

	//------------------------------------------------------------------------------------------------
	bool Ready()
	{
		return m_bValid && !m_bRejected;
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
			if (!m_aPanels)
				m_aPanels = {};
			m_aPanels.Insert(panel);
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
	protected void Remove(int index)
	{
		for (int i = index; i < m_iLast; i++)
			m_aPoint[i] = m_aPoint[i + 1];
		m_iLast--;
		m_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Insert(int index, vector point)
	{
		for (int i = m_iLast; i >= index; i--)
			m_aPoint[i + 1] = m_aPoint[i];
		m_aPoint[index] = point;
		m_iLast++;
		m_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	// Keep the previous side of a catch. When a moving tip tightens a
	// previously free segment, the previous segment is a known safe bound.
	// Walk back along it until the smallest surviving bend remains.
	protected bool CatchEdge(int index, float hit)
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
		Insert(index + 1, next);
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
			m_aPoint[m_iLast] = source.Point(i);
			m_iLast++;
		}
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
	// Recover a blocked chord from the actual silhouette. A single tangent
	// suffices at a thin edge. Around a wider object, retain the closest
	// visible point from each end until the segment joining them also clears.
	protected bool Bridge(int index, float hit)
	{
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
		float back = Sweep(b, a, RADIUS);
		float last = Math.Max(hit, 1 - back);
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
		}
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
				bool fromB = Open(p, b, clearance);
				if (fromA && fromB)
				{
					Insert(index + 1, p);
					return true;
				}
				if (m_iLast + 2 >= CAPACITY)
					continue;
				if (fromA && hasB && Open(p, bestB, clearance))
				{
					Insert(index + 1, bestB);
					Insert(index + 1, p);
					return true;
				}
				if (fromB && hasA && Open(bestA, p, clearance))
				{
					Insert(index + 1, p);
					Insert(index + 1, bestA);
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
					Insert(index + 1, q);
					Insert(index + 1, p);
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
					Insert(index + 1, apex);
					return true;
				}
				if (m_iLast + 2 >= CAPACITY)
					continue;
				vector inPoint = vector.Lerp(a, b, 0.28) + delta;
				vector outPoint = vector.Lerp(a, b, 0.72) + delta;
				if (Open(a, inPoint, clearance) && Open(outPoint, b, clearance) && Open(inPoint, outPoint, clearance))
				{
					Insert(index + 1, outPoint);
					Insert(index + 1, inPoint);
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
	protected void Tighten(int index, bool fresh)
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
			if (distance < 0.001 || ((fresh || distance < m_fSlide || (distance < 0.06 && vector.Distance(a, p) + vector.Distance(b, p) - chord.Length() < 0.003)) && Allowed(a, p, b, goal, RADIUS)))
			{
				Remove(index);
				return;
			}
		}
		else
		{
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
		Insert(index, from);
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
	// An old tangent can slide into a moving sleeve. Push the bend
	// along the contact normal before looking for a longer path. Only
	// require the incoming section to be clear while advancing through
	// a moving body. Resolve will check the outgoing section next.
	protected bool FreeBend(int index, float hit, bool moving)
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
			reach = 0.145;
		if (Math.AbsFloat(hit - (k - index)) * span > reach)
			return false;
		vector normal = HitNormal();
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
			m_aPoint[k] = next;
			m_bDirty = true;
			return true;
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
		vector chord = b - a;
		float t = Math.Clamp(vector.Dot(chord, p - a) / Math.Max(0.000001, chord.LengthSq()), 0, 1);
		vector dest = vector.Lerp(a, b, t);
		if (vector.DistanceSq(p, dest) > 0.0225 || !Open(a, b, RADIUS))
			return false;
		if (!Open(dest, p, 0) && Wearer() != actor)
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
			Insert(index + 1, beyond);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The normal must come from the blocked link, before any of the
	// alternative sweeps overwrite its contact information.
	protected bool Deflect(int index, float hit, vector normal)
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
				Insert(index + 1, next);
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Repairs are transactional. A moving obstacle, a full contact list
	// or a depleted search budget must not publish a blocked experiment.
	protected bool Resolve()
	{
		bool repaired;
		for (int i = 0; i < m_iLast; i++)
		{
			if (m_iBudget <= 0)
				return false;
			float hit = Sweep(m_aPoint[i], m_aPoint[i + 1], RADIUS);
			if (hit >= 1)
				continue;
			ChimeraCharacter actor = Wearer();
			vector normal;
			if (actor)
			{
				normal = HitNormal();
				m_fContactUntil = m_World.GetWorldTime() + 240;
			}
			if (FreeBend(i, hit, actor != null))
				continue;
			if (CatchEdge(i, hit))
			{
				i++;
				continue;
			}
			if (actor && m_bValid && Deflect(i, hit, normal))
			{
				i++;
				continue;
			}
			if (actor && m_bValid && ReleaseTurn(i, hit, actor))
			{
				i--;
				continue;
			}
			if (!repaired && Uncover(i, actor))
			{
				repaired = true;
				i--;
				continue;
			}
			// Repairs do their own sweeps. Restore the actual contact.
			hit = Sweep(m_aPoint[i], m_aPoint[i + 1], RADIUS);
			if (hit >= 1)
				continue;
			int before = m_iLast;
			if (!Bridge(i, hit))
				return false;
			// Bridge has already swept every segment in this insertion.
			i += m_iLast - before;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Local endpoints. Always keep the last valid strand. A clear line
	//! across a concave object does not prove the cord can move there.
	bool Update(IEntity mount, vector a, vector b)
	{
		m_World = mount.GetWorld();
		float now = m_World.GetWorldTime();
		float move = Math.Max(vector.DistanceSq(m_vOldStart, a), vector.DistanceSq(m_vOldEnd, b));
		if (m_bRejected && now < m_fRetry && vector.DistanceSq(b, m_vAttempt) < 0.000225)
			return false;
		if (m_bValid && !m_bRejected && move < 0.000009 && now < m_fRefresh)
			return false;
		mount.GetWorldTransform(m_aFrame);
		Refresh(mount);
		m_bDirty = false;
		// Allow sliding to keep pace with a moving hand at lower display
		// rates. Limit the length released in a single contact correction.
		m_fSlide = Math.Clamp(0.013 + Math.Sqrt(move) * 0.64, 0.013, 0.052);
		// The station checks reach four times a second. An animation
		// rate limit here would charge obsolete bends after a reversal.
		if (m_bMeasure)
			m_fSlide = Math.Clamp(0.08 + Math.Sqrt(move), 0.08, 0.36);
		m_iBudget = 280;
		int saved = m_iLast;
		for (int n = 0; n <= saved; n++)
			m_aSafe[n] = m_aPoint[n];
		m_aPoint[0] = a;
		m_aPoint[m_iLast] = b;
		if (m_bPickup && !m_bValid && vector.DistanceSq(a, b) > vector.DistanceSq(a, m_vPickup) && vector.DistanceSq(b, m_vPickup) > 0.0001)
			Insert(1, m_vPickup);
		int old = m_iLast;
		if (!Resolve())
		{
			m_iLast = saved;
			for (int i = 0; i <= saved; i++)
				m_aPoint[i] = m_aSafe[i];
			m_fRetry = now + 8;
			if (m_bRejected && now > m_fContactUntil)
				m_fRetry = now + 30;
			m_bRejected = true;
			m_vAttempt = b;
			return false;
		}
		m_bPickup = false;
		bool recovered = m_bRejected;
		m_bRejected = false;

		// Only collapse locally. An unobstructed straight chord cannot
		// replace the entire string through a wall or a different opening.
		if (m_iLast > 1 && !m_bReeling)
		{
			if (m_iLast > old || !m_bValid)
			{
				for (int j = m_iLast - 1; j > 0 && m_iBudget > 5; j--)
					Tighten(j, !m_bValid || m_bMeasure);
			}
			else if (m_bMeasure && move >= 0.0004)
			{
				// A moving hand can release several turns between two reach
				// samples. Stop as soon as a support still holds the free end.
				for (int turn = m_iLast - 1; turn > 0 && m_iBudget > 5; turn--)
				{
					Tighten(turn, true);
					if (m_iLast > turn)
						break;
				}
			}
			else
			{
				m_iRelax = 1 + Math.Mod(m_iRelax, m_iLast - 1);
				Tighten(m_iRelax, m_bMeasure);
			}
		}
		m_bReeling = false;
		Length = 0;
		for (int k = 1; k <= m_iLast; k++)
		{
			Length += vector.Distance(m_aPoint[k - 1], m_aPoint[k]);
			m_aPaid[k] = Length;
		}
		m_vOldStart = a;
		m_vOldEnd = b;
		m_bValid = true;
		m_fRefresh = now + 100;
		if (m_bDirty)
			m_fRefresh = now + 17;
		if (now < m_fContactUntil)
			m_fRefresh = now + 5;
		return m_bDirty || recovered;
	}
}

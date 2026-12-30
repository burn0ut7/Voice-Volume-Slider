//! Taut route in the horizontal plane. Unroll the cylindrical portion to
//! include height changes and keep the signed winding when a bearing crosses pi.
class GRAY_LeadTurn
{
	vector Center;
	float Radius;
	float Sense;
	float Angle;
	float Entry;
	float Before;
	float Around;
	float After;
	float Length;
	float Pitch;
	float StartY;

	//------------------------------------------------------------------------------------------------
	//! Only publish a new value on a catch, release or half-turn. X and Z locate
	//! the axis. Y carries the signed half-turn bin and radius in millimetres.
	vector State(float fraction = 1)
	{
		float bin = Math.Floor(Angle * fraction / Math.PI);
		return Vector(Center[0], Sense * (bin * 1024 + Math.Round(Radius * 1000)), Center[2]);
	}

	//------------------------------------------------------------------------------------------------
	void Read(vector state, vector start, vector end)
	{
		Center = Vector(state[0], 0, state[2]);
		Sense = 1;
		if (state[1] < 0)
			Sense = -1;
		float packed = Math.AbsFloat(state[1]);
		float bin = Math.Floor(packed / 1024);
		Radius = (packed - bin * 1024) * 0.001;
		Angle = (bin + 0.5) * Math.PI;
		Solve(start, end);
	}

	//------------------------------------------------------------------------------------------------
	void Solve(vector start, vector end)
	{
		vector a = start - Center;
		vector b = end - Center;
		StartY = start[1];
		a[1] = 0;
		b[1] = 0;
		float r2 = Radius * Radius;
		Before = Math.Sqrt(Math.Max(0, a.LengthSq() - r2));
		After = Math.Sqrt(Math.Max(0, b.LengthSq() - r2));
		Entry = Math.Atan2(a[2], a[0]) + Sense * Math.Atan2(Before, Radius);
		float leave = Math.Atan2(b[2], b[0]) - Sense * Math.Atan2(After, Radius);
		float delta = (leave - Entry) * Sense - Angle;
		Angle += delta - Math.PI2 * Math.Floor((delta + Math.PI) / Math.PI2);
		Around = Radius * Math.Max(0, Angle);
		float flat = Before + Around + After;
		float rise = end[1] - StartY;
		Pitch = rise / Math.Max(0.001, flat);
		Length = Math.Sqrt(flat * flat + rise * rise);
	}

	//------------------------------------------------------------------------------------------------
	float Progress(float t)
	{
		return Math.Clamp(((Before + Around + After) * t - Before) / Math.Max(0.0001, Around), 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Sample the saved centreline by length during the short breakaway.
	vector Point(vector start, vector end, float t)
	{
		float u = t * (Before + Around + After);
		if (u <= Before)
			return vector.Lerp(start, OnPost(0), u / Math.Max(0.0001, Before));
		if (u >= Before + Around)
			return vector.Lerp(end, OnPost(1), (1 - t) * (Before + Around + After) / Math.Max(0.0001, After));
		return OnPost((u - Before) / Around);
	}

	//------------------------------------------------------------------------------------------------
	vector OnPost(float fraction)
	{
		float bearing = Entry + Sense * Angle * fraction;
		return Center + Vector(Math.Cos(bearing) * Radius, StartY + Pitch * (Before + Around * fraction), Math.Sin(bearing) * Radius);
	}
}

//! Authority measures payout independently of the client's view distance or sag.
//! Nearby clients reuse the same contact geometry with the animated endpoints. Use physical post colliders, never a world entity scan.
class GRAY_LeadTether
{
	protected ref GRAY_LeadTurn m_Turn;
	protected ref TraceSphere m_Test;
	protected ref array<IEntity> m_Ignore;
	protected IEntity m_Post;
	protected vector m_vPostOrigin;
	protected vector m_vLastStart;
	protected vector m_vLastEnd;
	protected float m_fLow;
	protected float m_fHigh;
	protected IEntity m_Source;
	protected float m_fBarrel;
	protected bool m_bSampled;
	protected bool m_bVisual;
	protected bool m_bSeeded;
	protected vector m_vReported;
	protected bool m_bFixedRack;
	protected ref GRAY_LeadLedge m_Ledge;
	protected ref GRAY_LeadSpan m_Span;
	float Length;

	//------------------------------------------------------------------------------------------------
	vector State()
	{
		if (m_Turn && m_Turn.Angle > 0)
			return m_Turn.State();
		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadTether(IEntity mount, IEntity wearer, float barrel = 0, bool visual = false)
	{
		m_Source = mount;
		m_bVisual = visual;
		m_bFixedRack = !visual && mount && mount.FindComponent(GRAY_HandsetRack) != null;
		m_fBarrel = barrel;
		if (!visual && barrel <= 0 && mount)
			m_Span = new GRAY_LeadSpan(wearer, true);
		m_Test = new TraceSphere();
		m_Test.Flags = TraceFlags.ENTS;
		m_Test.LayerMask = EPhysicsLayerDefs.Default;
		m_Ignore = {mount, wearer};
		m_Test.ExcludeArray = m_Ignore;
	}

	//------------------------------------------------------------------------------------------------
	void Pickup(vector worldPoint)
	{
		if (m_Span && m_Source)
			m_Span.Pickup(m_Source.CoordToLocal(worldPoint));
	}

	//------------------------------------------------------------------------------------------------
	//! A utility pole can share one collision shape with its insulators or even
	//! its guy wires. Measure the shaft at the height of the actual contact.
	protected bool Section(BaseWorld world, IEntity post, inout vector center, inout float radius)
	{
		vector at = post.GetOrigin();
		at[1] = m_Test.ContactPoint[1];
		if (vector.DistanceSq(at, m_Test.ContactPoint) > 0.46)
			return false;
		TraceSphere slice = new TraceSphere();
		slice.Radius = 0.012;
		slice.Flags = TraceFlags.ENTS;
		slice.LayerMask = EPhysicsLayerDefs.Default;
		slice.Include = post;
		vector samples[4];
		for (int i = 0; i < 4; i++)
		{
			vector delta = "0.69 0 0";
			if (i >= 2)
				delta = "0 0 0.69";
			if (i & 1)
				delta = -delta;
			slice.Start = at + delta;
			slice.End = at;
			float f = world.TraceMove(slice, null);
			if (f >= 1 || f <= 0 || slice.TraceEnt != post || Math.AbsFloat(slice.TraceNorm[1]) > 0.24)
				return false;
			samples[i] = slice.ContactPoint;
		}
		float dx = vector.Distance(samples[0], samples[1]);
		float dz = vector.Distance(samples[2], samples[3]);
		if (Math.Max(dx, dz) > 1.2 * Math.Min(dx, dz))
		{
			// A single side bracket should not enlarge the whole post. Require
			// the other three readings to agree on a shaft centred at the root.
			radius = Math.Min(dx, dz) * 0.5;
			int matched;
			for (int j = 0; j < 4; j++)
			{
				if (Math.AbsFloat(vector.Distance(at, samples[j]) - radius) < radius * 0.17)
					matched++;
			}
			center = at;
			return matched >= 3;
		}
		radius = Math.Max(dx, dz) * 0.5;
		center = Vector((samples[0][0] + samples[1][0]) * 0.5, at[1], (samples[2][2] + samples[3][2]) * 0.5);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Pin(IEntity post, vector center, float radius, vector start, vector end, vector from)
	{
		center[1] = 0;
		vector a = start - center;
		vector previous = from - center;
		vector b = end - center;
		a[1] = 0;
		b[1] = 0;
		if (a.Length() < radius * 0.5 || b.Length() < radius * 0.5)
			return;
		m_Turn = new GRAY_LeadTurn();
		m_Turn.Center = center;
		m_Turn.Radius = Math.Round(radius * 1000) * 0.001;
		m_Turn.Sense = 1;
		if (a[0] * previous[2] - a[2] * previous[0] < 0)
			m_Turn.Sense = -1;
		m_Post = post;
		m_bSeeded = false;
		m_vPostOrigin = post.GetOrigin();
	}

	//------------------------------------------------------------------------------------------------
	protected void CatchPost(BaseWorld world, vector start, vector end, vector from)
	{
		if (m_fBarrel > 0 && m_Source)
		{
			vector axisPoint = m_Source.GetOrigin();
			axisPoint[1] = start[1];
			if (vector.Dot(start - axisPoint, end - start) < 0)
			{
				m_fLow = m_Source.GetOrigin()[1];
				m_fHigh = m_fLow + 10;
				Pin(m_Source, axisPoint, m_fBarrel, start, end, from);
				return;
			}
		}
		m_Test.Start = start;
		m_Test.End = end;
		if (world.TraceMove(m_Test, null) >= 1)
			return;
		IEntity post = m_Test.TraceEnt;
		// A launcher slung on a moving shoulder can have the same bounds
		// as a post. It can deflect the cord but cannot store a winding.
		for (IEntity parent = post; parent; parent = parent.GetParent())
		{
			if (ChimeraCharacter.Cast(parent) || Vehicle.Cast(parent))
				return;
		}
		if (!post)
			return;
		Physics physics = post.GetPhysics();
		int index = m_Test.ColliderIndex;
		// Moving shapes keep their contacts in the span. A static turn
		// hint has no owner transform and would stay behind in midair.
		if (!physics || index < 0 || index >= physics.GetNumGeoms())
			return;
		if (m_fBarrel <= 0 && (physics.IsDynamic() || physics.IsKinematic()))
			return;

		vector lo, hi, frame[4];
		physics.GetGeomDirectBounds(index, lo, hi);
		physics.GetGeomWorldTransform(index, frame);
		vector half = (hi - lo) * 0.5;
		int axis;
		if (half[1] > half[axis])
			axis = 1;
		if (half[2] > half[axis])
			axis = 2;
		if (Math.AbsFloat(frame[axis][1]) < 0.97 || half[axis] < 0.32)
			return;
		int j = Math.Mod(axis + 1, 3);
		int k = Math.Mod(axis + 2, 3);
		float radius = Math.Max(half[j], half[k]);
		vector center = ((lo + hi) * 0.5).Multiply4(frame);
		m_fLow = center[1] - half[axis];
		m_fHigh = center[1] + half[axis];
		// A slightly raked post is approximated at the height of first contact.
		vector upright = frame[axis];
		float rise = (m_Test.ContactPoint[1] - center[1]) / upright[1];
		center = center + upright * rise;
		if (radius > 0.45 || radius > 1.15 * Math.Min(half[j], half[k]))
		{
			if (!Section(world, post, center, radius))
				return;
		}
		if (radius < 0.012 || radius > 0.52 || half[axis] < radius * 2)
			return;
		float margin = 0.007;
		if (m_bVisual)
			margin = 0.018;
		Pin(post, center, radius * 1.016 + margin, start, end, from);
	}

	//------------------------------------------------------------------------------------------------
	//! Use the actual rendered endpoints on the same frame as the hand moves.
	//! A newly streamed observer can recover full turns from the server. Never
	//! undo a locally witnessed catch merely because a network sample is older.
	GRAY_LeadTurn Nearby()
	{
		return m_Turn;
	}

	//------------------------------------------------------------------------------------------------
	vector Follow(BaseWorld world, vector start, vector end, vector reported)
	{
		if (reported != m_vReported)
		{
			m_vReported = reported;
			if (reported[1] != 0)
			{
				GRAY_LeadTurn known = new GRAY_LeadTurn();
				known.Read(reported, start, end);
				if (known.Angle > 0 && (!m_Turn || vector.DistanceSq(m_Turn.Center, known.Center) > 0.01 || Math.AbsFloat(known.Angle - m_Turn.Angle) > Math.PI * 1.5))
				{
					m_Turn = known;
					if (m_fBarrel <= 0)
						m_Turn.Radius += 0.011;
					m_bSeeded = true;
					m_Post = null;
					m_fLow = -100000;
					m_fHigh = 100000;
					m_bSampled = false;
				}
			}
			else if (m_bSeeded)
			{
				m_Turn = null;
				m_bSampled = false;
			}
		}
		Measure(world, start, end);
		return State();
	}

	//------------------------------------------------------------------------------------------------
	//! Subdivide a moving endpoint's sweep to catch a narrow post between
	//! station checks. Recheck moving obstructions on a slow cadence even
	//! when the holder is standing still. Do not repeat the post search.
	float Measure(BaseWorld world, vector start, vector end)
	{
		if (m_bFixedRack && m_Source && (!m_bSampled || (m_Ledge && m_Ledge.Changed(m_Source))))
		{
			m_Ledge = GRAY_LeadLedge.Find(m_Source, m_Source.CoordToLocal(start));
			m_bSampled = false;
		}
		if (m_Turn && !m_bSeeded && (!m_Post || vector.DistanceSq(m_Post.GetOrigin(), m_vPostOrigin) > 0.0001))
		{
			m_Turn = null;
			m_bSampled = false;
		}
		if (!m_bSampled)
		{
			m_vLastStart = start;
			m_vLastEnd = end;
		}
		float movement = Math.Max(vector.DistanceSq(start, m_vLastStart), vector.DistanceSq(end, m_vLastEnd));
		float tolerance = 0.0004;
		if (m_bVisual)
			tolerance = 0.000064;
		if (m_bSampled && movement < tolerance)
		{
			if (m_Span && m_Source)
				SupportedLength(start, end);
			return Length;
		}

		// Sweep a conservative envelope of the space between adjacent rays.
		// The hit is a candidate only. Exact tangency decides if it costs length.
		float offset = Math.Sqrt(movement);
		int samples = Math.ClampInt(Math.Ceil(offset / 0.14), 1, 6);
		m_Test.Radius = Math.Clamp(offset * 0.55 / samples + 0.018, 0.060, 0.18);
		vector previous = m_vLastEnd;
		for (int i = 1; i <= samples; i++)
		{
			float t = i * 1.0 / samples;
			vector a = vector.Lerp(m_vLastStart, start, t);
			vector b = vector.Lerp(m_vLastEnd, end, t);
			if (!m_Turn)
				CatchPost(world, a, b, previous);
			if (m_Turn)
			{
				m_Turn.Solve(a, b);
				vector inPoint = m_Turn.OnPost(0);
				vector outPoint = m_Turn.OnPost(1);
				// Retain the near side just before contact and briefly on reversal.
				if (m_Turn.Angle < -0.30 || Math.Min(inPoint[1], outPoint[1]) > m_fHigh || Math.Max(inPoint[1], outPoint[1]) < m_fLow)
					m_Turn = null;
			}
			previous = b;
		}
		m_bSampled = true;
		m_vLastStart = start;
		m_vLastEnd = end;
		SupportedLength(start, end);
		return Length;
	}

	//------------------------------------------------------------------------------------------------
	protected void SupportedLength(vector start, vector end)
	{
		vector first = end;
		if (m_Turn && m_Turn.Angle > 0)
		{
			Length = m_Turn.Length;
			first = m_Turn.OnPost(0);
			// The cylinder already accounts for the contact itself. End
			// the width check just outside its surface or a second bend
			// can survive after the last turn has unwound.
			vector outward = first - m_Turn.Center;
			outward[1] = 0;
			first += outward.Normalized() * 0.016;
		}
		else
			Length = vector.Distance(start, end);
		if (!m_Span || !m_Source)
			return;
		vector root = m_Source.CoordToLocal(start);
		vector target = m_Source.CoordToLocal(first);
		if (m_Ledge)
		{
			Length += m_Ledge.Route(target - root);
			if (m_Ledge.Prefix > 0)
			{
				if (m_Ledge.Under)
					target = root + m_Ledge.Project(target - root);
				root += m_Ledge.Lower;
			}
		}
		m_Span.Update(m_Source, root, target);
		if (m_Span.Contacts())
			Length += Math.Max(0, m_Span.Length - vector.Distance(root, target));
	}
}

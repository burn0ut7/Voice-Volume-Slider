//! A finite patch in cable space. Cache a box face only when the sweep actually
//! hit that face. A contact on a complicated mesh gets a small local patch.
class GRAY_LeadSurface
{
	IEntity Owner;
	int Collider;
	vector Center;
	vector Right;
	vector Up;
	vector Normal;
	float Width;
	float Height;
	float Depth;
	vector Origin;
	vector Facing;
	bool Terrain;

	//------------------------------------------------------------------------------------------------
	void Set(TraceSphere hit, vector frame[4])
	{
		Owner = hit.TraceEnt;
		Terrain = !Owner;
		Collider = hit.ColliderIndex;
		Normal = hit.TraceNorm.InvMultiply3(frame).Normalized();
		Center = (hit.ContactPoint - frame[3]).InvMultiply3(frame);
		Right = Normal * vector.Up;
		if (Right.LengthSq() < 0.001)
			Right = Normal * "1 0 0";
		Right.Normalize();
		Up = Right * Normal;
		Width = 0.045;
		Height = 0.045;
		Depth = 0;
		if (!Owner)
			return;

		Origin = (Owner.GetOrigin() - frame[3]).InvMultiply3(frame);
		Facing = Owner.GetTransformAxis(2).InvMultiply3(frame);
		Physics physics = Owner.GetPhysics();
		if (!physics || Collider < 0 || Collider >= physics.GetNumGeoms())
			return;

		vector lo, hi, basis[4];
		physics.GetGeomDirectBounds(Collider, lo, hi);
		// A joint's visual bind can stay at rest while its collider moves.
		vector body[4], shape[4];
		physics.GetDirectWorldTransform(body);
		physics.GetGeomDirectTransform(Collider, shape);
		Math3D.MatrixMultiply4(body, shape, basis);
		vector half = (hi - lo) * 0.5;
		vector center = ((lo + hi) * 0.5).Multiply4(basis);
		for (int i = 0; i < 3; i++)
		{
			float cosine = vector.Dot(hit.TraceNorm, basis[i]);
			if (Math.AbsFloat(cosine) < 0.999 || half[i] > 0.24)
				continue;
			vector face = center + basis[i] * (half[i] * cosine);
			if (Math.AbsFloat(vector.Dot(face - hit.ContactPoint, hit.TraceNorm)) > 0.004)
				continue;
			int j = Math.Mod(i + 1, 3);
			int k = Math.Mod(i + 2, 3);
			Center = (face - frame[3]).InvMultiply3(frame);
			Depth = 2 * half[i];
			Right = basis[j].InvMultiply3(frame);
			Up = basis[k].InvMultiply3(frame);
			// Allow for the chord between the sparse simulation points at an edge.
			Width = Math.Min(1.8, half[j]) + hit.Radius * 0.64;
			Height = Math.Min(1.8, half[k]) + hit.Radius * 0.64;
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	bool Stale(IEntity mount, vector origin)
	{
		if (Terrain || Owner == mount)
			return false;
		if (!Owner || vector.DistanceSq(Origin, mount.CoordToLocal(Owner.GetOrigin()) - origin) > 0.000025)
			return true;
		vector basis[4];
		mount.GetWorldTransform(basis);
		return vector.Dot(Facing, Owner.GetTransformAxis(2).InvMultiply3(basis)) < 0.9999;
	}

	//------------------------------------------------------------------------------------------------
	//! Decompose the sphere contact into a flat interior and a rounded rim. The
	//! rim permits a hanging loop to slip off either end of the supporting face.
	vector Project(vector point, float radius, bool seed, bool follow, vector previous)
	{
		vector v = point - Center;
		float y = vector.Dot(v, Normal);
		// The rolling seat probes share this face across the whole lead.
		// A loop on the back of a panel must stay on its side, even when
		// a neighbouring link rediscovers the front.
		vector outward = Normal;
		if (follow && vector.Dot(previous - Center, Normal) < -Depth * 0.5)
		{
			outward = -Normal;
			y = -Depth - y;
		}
		if (y >= radius || (!seed && y < -0.09))
			return point;
		float x = vector.Dot(v, Right);
		float z = vector.Dot(v, Up);
		float dx = x - Math.Clamp(x, -Width, Width);
		float dz = z - Math.Clamp(z, -Height, Height);
		float radial = dx * dx + dz * dz;
		if (radial < 0.00000001)
			return point + outward * (radius - y);
		if (radial >= radius * radius)
			return point;
		vector rim = Right * dx + Up * dz + outward * Math.Max(0, y);
		float distance = rim.Length();
		if (distance < radius)
			return point + rim * (radius / distance - 1);
		return point;
	}
}

//! A feed hatch can project beyond the shaft. The mast collision mesh often
//! omits the lid. Blend over its edge, leaving the lower turns tight.
class GRAY_LeadCover
{
	protected vector m_vOffset;
	protected vector m_vSize;

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadCover(vector socket, vector size)
	{
		m_vOffset = Vector(socket[0], 0, socket[2]);
		m_vSize = size;
	}

	//------------------------------------------------------------------------------------------------
	vector Project(vector point)
	{
		float edge = Math.AbsFloat(point[1]) - m_vSize[1];
		if (edge >= 0.05)
			return point;
		vector flat = Vector(point[0], 0, point[2]);
		edge = Math.Max(edge, flat.Length() - m_vSize[2]);
		if (edge >= 0.05)
			return point;
		vector radial = flat + m_vOffset;
		float d = radial.Length();
		if (d < 0.0001 || d >= m_vSize[0])
			return point;
		return point + radial * ((m_vSize[0] / d - 1) * (1 - Math.Max(0, edge) / 0.05));
	}
}

//! A non-physical receiver has no traceable surface. Cache its model box
//! in lead space, with enough clearance for the outside of the spring.
class GRAY_LeadCase
{
	protected vector m_aFrame[4];
	protected vector m_vHalf;
	protected bool m_bSupported;

	//------------------------------------------------------------------------------------------------
	static bool Bounds(IEntity radio, bool includeBase, out vector lo, out vector hi)
	{
		radio.GetBounds(lo, hi);
		bool supported;
		// The set, amplifier and its feet share a model origin. Cache the
		// base once. Only the standalone set includes its full mounting
		// plate. A vehicle shelf can extend past the radio into the cab.
		if (includeBase)
		{
			for (IEntity part = radio.GetChildren(); part; part = part.GetSibling())
			{
				if (GRAY_LeadView.Cast(part))
					continue;
				vector pose[4], low, high;
				part.GetLocalTransform(pose);
				if (pose[3].LengthSq() > 0.000001 || pose[1][1] < 0.999)
					continue;
				part.GetBounds(low, high);
				if (low[1] < lo[1])
				{
					lo[1] = low[1];
					supported = true;
					if (radio.FindComponent(GRAY_HandsetRack))
					{
						for (int i = 0; i < 3; i++)
						{
							lo[i] = Math.Min(lo[i], low[i]);
							hi[i] = Math.Max(hi[i], high[i]);
						}
					}
				}
			}
		}
		return supported;
	}

	//------------------------------------------------------------------------------------------------
	void Place(IEntity radio, vector local[4], float radius, bool includeBase)
	{
		vector lo, hi;
		m_bSupported = Bounds(radio, includeBase, lo, hi);
		Math3D.MatrixCopy(local, m_aFrame);
		m_aFrame[3] = ((lo + hi) * 0.5).Multiply4(local);
		m_vHalf = (hi - lo) * 0.5 + Vector(radius, radius, radius);
	}

	//------------------------------------------------------------------------------------------------
	// A top socket comes up with the spare length on the back of the set.
	// Carry both Verlet samples as the wrist rolls over. Do not pin a link.
	void Lift(vector axis, inout vector nodes[], inout vector before[])
	{
		if (vector.Dot(axis, m_aFrame[1]) < 0.7)
			return;
		for (int i = 1; i <= GRAY_LeadPath.LINKS / 2; i++)
		{
			vector local = (nodes[i] - m_aFrame[3]).InvMultiply3(m_aFrame);
			float bow = Math.Max(0, 4 - i) * 0.004;
			float back = Math.Clamp(local[2] + m_vHalf[2] + 0.006 + bow, 0, 0.035);
			vector shift = -m_aFrame[2] * back - m_aFrame[0] * Math.Clamp(local[0] * 0.78, -0.023, 0.023);
			nodes[i] = nodes[i] + shift;
			before[i] = before[i] + shift;
		}
	}

	//------------------------------------------------------------------------------------------------
	// A link can span the whole thickness of a handheld. Check where it
	// enters the back face even when both particles are outside the box.
	vector ProjectHeld(vector p, vector previous, vector neighbor)
	{
		vector local = (p - m_aFrame[3]).InvMultiply3(m_aFrame);
		float back = -m_vHalf[2] - 0.003;
		if (local[2] <= back)
			return p;
		vector past = (previous - m_aFrame[3]).InvMultiply3(m_aFrame);
		bool contact = past[2] < back + 0.006 && Math.AbsFloat(past[0]) <= m_vHalf[0] && Math.AbsFloat(past[1]) <= m_vHalf[1];
		if (!contact)
		{
			vector from = (neighbor - m_aFrame[3]).InvMultiply3(m_aFrame);
			if (from[2] <= back + 0.0001)
			{
				float t = Math.Clamp((back - from[2]) / Math.Max(0.0001, local[2] - from[2]), 0, 1);
				vector hit = vector.Lerp(from, local, t);
				contact = Math.AbsFloat(hit[0]) <= m_vHalf[0] && Math.AbsFloat(hit[1]) <= m_vHalf[1];
			}
		}
		if (!contact)
			return Project(p);

		// Lateral friction scales with pressure. Ease the last loaded link
		// past the lip so breathing can't alternately catch its neighbor.
		float grip = (local[2] - back) * 1.35;
		float slide = Math.Clamp(past[0] - local[0], -grip, grip);
		float edge = local[1] + m_vHalf[1] + 0.010;
		float down = Math.Clamp(edge, 0, 0.025) * Math.Clamp((0.033 - edge) / 0.018, 0, 1);
		return p + m_aFrame[2] * (back - local[2]) + m_aFrame[0] * slide - m_aFrame[1] * down;
	}

	//------------------------------------------------------------------------------------------------
	vector Project(vector p)
	{
		vector local = (p - m_aFrame[3]).InvMultiply3(m_aFrame);
		float depth = m_vHalf[2] - Math.AbsFloat(local[2]);
		if (depth <= 0)
			return p;
		int side = 2;
		for (int i = 0; i < 2; i++)
		{
			float overlap = m_vHalf[i] - Math.AbsFloat(local[i]);
			if (overlap <= 0)
				return p;
			if (overlap < depth && !(i == 1 && m_bSupported && local[1] < 0))
			{
				side = i;
				depth = overlap;
			}
		}
		if (local[side] < 0)
			depth = -depth;
		return p + m_aFrame[side] * depth;
	}
}

//! Sweep outside the constraint iterations. The rolling probes are independent of
//! rendering FPS. Project onto known faces at solver rate, without world queries.
class GRAY_LeadContacts
{
	protected static const int MAX_PATCHES = 3;
	protected ref GRAY_LeadSurface m_aFaces[MAX_PATCHES];
	protected ref TraceSphere m_Sweep;
	protected IEntity m_Mount;
	protected vector m_aFrame[4];
	protected vector m_aSafe[GRAY_LeadPath.COUNT];
	protected int m_iCount;
	protected int m_iNext;
	protected int m_iCursor;
	protected bool m_bResample;
	protected bool m_bFitted;
	protected int m_iSupport;
	protected ref GRAY_LeadCase m_Case;
	protected float m_fRadius;
	vector Origin;
	bool Close = true;

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadContacts(IEntity mount, IEntity wearer, vector origin, float radius, bool detailed = false)
	{
		m_Mount = mount;
		Origin = origin;
		m_fRadius = radius;
		m_Sweep = new TraceSphere();
		m_Sweep.Radius = radius;
		m_Sweep.Exclude = wearer;
		m_Sweep.LayerMask = EPhysicsLayerDefs.Default;
		if (detailed)
			m_Sweep.TargetLayers = GRAY_LeadSpan.SOLIDS;
		m_Sweep.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		for (int i = 0; i < MAX_PATCHES; i++)
			m_aFaces[i] = new GRAY_LeadSurface();
	}

	//------------------------------------------------------------------------------------------------
	IEntity Mount()
	{
		return m_Mount;
	}

	//------------------------------------------------------------------------------------------------

	bool Changed()
	{
		for (int i = 0; i < m_iCount; i++)
		{
			if (m_aFaces[i].Stale(m_Mount, Origin))
			{
				m_bResample = true;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void Ignore(IEntity wearer)
	{
		m_Sweep.Exclude = wearer;
	}

	//------------------------------------------------------------------------------------------------
	protected void Probe(vector start, vector end)
	{
		if (vector.DistanceSq(start, end) < 0.000004)
			return;
		m_Sweep.Start = start.Multiply4(m_aFrame);
		m_Sweep.End = end.Multiply4(m_aFrame);
		float f = m_Mount.GetWorld().TraceMove(m_Sweep, null);
		if (f >= 1 || f < 0 || m_Sweep.TraceNorm.LengthSq() < 0.8)
			return;

		// Exclude only skips the character itself. Its attached vest and
		// weapons move with the wearer, so caching those in vehicle space
		// would fight the live torso fit and repeatedly wake a resting lead.
		if (m_bFitted && m_Sweep.Exclude)
		{
			for (IEntity parent = m_Sweep.TraceEnt; parent && parent != m_Mount; parent = parent.GetParent())
			{
				if (parent == m_Sweep.Exclude)
					return;
			}
		}

		vector local = (m_Sweep.ContactPoint - m_aFrame[3]).InvMultiply3(m_aFrame);
		for (int i = 0; i < m_iCount; i++)
		{
			GRAY_LeadSurface face = m_aFaces[i];
			if (face.Owner != m_Sweep.TraceEnt || face.Collider != m_Sweep.ColliderIndex)
				continue;
			vector offset = local - face.Center;
			if (Math.AbsFloat(vector.Dot(offset, face.Normal)) < 0.004 && Math.AbsFloat(vector.Dot(offset, face.Right)) < face.Width && Math.AbsFloat(vector.Dot(offset, face.Up)) < face.Height)
				return;
		}
		m_aFaces[m_iNext].Set(m_Sweep, m_aFrame);
		m_iNext = Math.Mod(m_iNext + 1, MAX_PATCHES);
		if (m_iCount < MAX_PATCHES)
			m_iCount++;
	}

	//------------------------------------------------------------------------------------------------
	void Begin(GRAY_LeadPath path, bool reset)
	{
		if (!m_Mount)
			return;
		m_bFitted = path.Seated && path.Torso != null;
		m_Mount.GetWorldTransform(m_aFrame);
		m_aFrame[3] = Origin.Multiply4(m_aFrame);
		if (reset || m_bResample)
		{
			m_bResample = false;
			m_iCount = 0;
			m_iNext = 0;
			vector up = vector.Up.InvMultiply3(m_aFrame);
			for (int i = 1; i < path.LINKS; i++)
			{
				vector above = vector.Lerp(path.Nodes[0], path.Nodes[path.LINKS], i * (1.0 / path.LINKS));
				m_aSafe[i] = above;
				if (Math.Mod(i, 3) == 0)
					Probe(above + up * 0.048, path.Nodes[i] - up * 0.12);
			}
			return;
		}
		int budget = 1;
		if (Close)
			budget = 2;
		for (int j = 0; j < budget; j++)
		{
			m_iCursor = Math.Mod(m_iCursor + 5, path.LINKS - 1);
			int index = m_iCursor + 1;
			vector point = path.Nodes[index];
			// Refresh an empty cache after crossing a lip or returning from a
			// long taut run. Use one of the normal probe slots for this.
			if (!m_iCount && ++m_iSupport >= 7)
			{
				m_iSupport = 0;
				vector vertical = vector.Up.InvMultiply3(m_aFrame);
				Probe(point + vertical * 0.10, point - vertical * 0.06);
			}
			else
				Probe(m_aSafe[index], point);
			m_aSafe[index] = point;
		}
	}

	//------------------------------------------------------------------------------------------------
	void CaseAt(IEntity radio, vector local[4], bool includeBase = false)
	{
		if (!m_Case)
			m_Case = new GRAY_LeadCase();
		m_Case.Place(radio, local, m_fRadius, includeBase);
	}

	//------------------------------------------------------------------------------------------------
	bool Active()
	{
		return m_iCount > 0 || m_Case != null;
	}

	//------------------------------------------------------------------------------------------------
	vector Project(vector point, bool seed = false, bool follow = false, vector previous = vector.Zero)
	{
		for (int i = 0; i < m_iCount; i++)
			point = m_aFaces[i].Project(point, m_fRadius + 0.0015, seed, follow, previous);
		if (m_Case)
			point = m_Case.Project(point);
		return point;
	}
}

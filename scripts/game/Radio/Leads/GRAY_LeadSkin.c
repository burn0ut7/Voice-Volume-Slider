//! Geometry is client-local and carries no collision or replication components.
class GRAY_LeadSkin
{
	static const int FREE = GRAY_LeadPath.LINKS * 2;
	static const int EXTRA = 4;
	static const int LAST = FREE + EXTRA * 2;
	static const int RINGS = LAST + 1;
	protected IEntity m_Visual;
	protected vector m_aPoints[RINGS];

	//------------------------------------------------------------------------------------------------
	protected void Prepare(GRAY_LeadPath path)
	{
		for (int i = 1; i < FREE; i++)
			m_aPoints[i + EXTRA] = path.Sample(i);
		m_aPoints[0] = path.Start;
		m_aPoints[LAST] = path.End;
		Tip(false, path.PlugAxis, path.FlexLength());
		Tip(true, path.EndAxis, path.FlexLength());
	}

	//------------------------------------------------------------------------------------------------
	protected void Tip(bool reverse, vector normal, float reach)
	{
		int base;
		int sign = 1;
		if (reverse)
		{
			base = LAST;
			sign = -1;
		}
		vector pin = m_aPoints[base];
		vector first = m_aPoints[base + (EXTRA + 1) * sign];
		for (int i = 1; i <= EXTRA; i++)
		{
			float t = i * (1.0 / (EXTRA + 1));
			m_aPoints[base + i * sign] = vector.Lerp(pin, first, t * t);
		}
		GRAY_LeadFlex.End(m_aPoints, LAST, reverse, normal, reach);
	}

	//------------------------------------------------------------------------------------------------
	//! Transport the previous ring normal to avoid rolling the tube when it crosses vertical.
	protected void Frame(vector along, inout vector right, out vector up)
	{
		up = along * right;
		if (up.LengthSq() < 0.0001)
		{
			up = along * vector.Up;
			if (up.LengthSq() < 0.0001)
				up = along * "0 0 1";
		}
		up.Normalize();
		right = up * along;
	}

	//------------------------------------------------------------------------------------------------
	bool Bind(IEntity model)
	{
		m_Visual = model;
		if (!m_Visual)
			return false;
		m_Visual.ClearFlags(EntityFlags.TRACEABLE);
		m_Visual.SetFlags(EntityFlags.VISIBLE);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Native render flags use the undeformed mesh bounds. In a cab those
	//! can surround the camera even when the entire run is behind it.
	//! Check the last drawn line on the station check, never per bone.
	protected bool InSight(IEntity frame, vector points[], int last, int first = 0)
	{
		if (!m_Visual || !m_Visual.IsRendered())
			return false;
		CameraBase eye = GetGame().GetCameraManager().CurrentCamera();
		if (!eye || last <= first)
			return true;
		vector prev = frame.CoordToParent(points[first]);
		for (int i = first + 1; i <= last; i++)
		{
			vector next = frame.CoordToParent(points[i]);
			float half = vector.Distance(prev, next) * 0.5;
			if (eye.IsSphereVisible((prev + next) * 0.5, half + 0.026))
			{
				// A long, taut line can surround the eye with its
				// bounding sphere even when the line is behind us.
				if (half <= 0.065)
					return true;
				int pieces = Math.Min(8, Math.Ceil(half * 20));
				vector step = (next - prev) / pieces;
				vector centre = prev + step * 0.5;
				for (int j = 0; j < pieces; j++)
				{
					if (eye.IsSphereVisible(centre, half / pieces + 0.026))
						return true;
					centre += step;
				}
			}
			prev = next;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	bool InView(IEntity frame)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Draw(GRAY_LeadPath path)
	{
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
	}
}

//! Keep the precomputed triangle arrays off the script stack and reuse them.
class GRAY_LeadPattern
{
	protected static const int INDICES = GRAY_LeadSkin.LAST * GRAY_LeadTube.SIDES * 6;
	int Tube[INDICES];

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadPattern()
	{
		for (int i = 0; i < INDICES; i++)
			Tube[i] = Index(i, GRAY_LeadTube.SIDES);
	}

	//------------------------------------------------------------------------------------------------
	//! Each edge between adjacent rings has vertices a,b,c,d. Draw
	//! a,b,c and b,d,c, closing the last edge back to the first.
	protected int Index(int index, int sides)
	{
		int a = index / 6;
		int corner = index - a * 6;
		if (corner == 0)
			return a;
		if (corner == 2 || corner == 5)
			return a + sides;
		int b = a + 1;
		if (Math.Mod(b, sides) == 0)
			b -= sides;
		if (corner == 4)
			return b + sides;
		return b;
	}
}

//! Keep topology, material and UVs for the lifetime of each visible run.
class GRAY_LeadMesh : GRAY_LeadSkin
{
	protected static const ResourceName RUBBER = "{7E2605A1C9F7B41D}Assets/Items/Equipment/Radios/RT1523/Data/Lead_Jacket.emat";
	protected static ref GRAY_LeadPattern s_Pattern;
	protected ref Resource m_Resource;
	protected MeshObject m_Mesh;
	protected bool m_bInstalled;
	protected vector m_vLow;
	protected vector m_vHigh;

	//------------------------------------------------------------------------------------------------
	protected bool Create(IEntity model, int sides, int rings, inout float uv[])
	{
		int size = rings * sides;
		int verts[1];
		int faces[1];
		verts[0] = size;
		faces[0] = (rings - 1) * sides * 6;
		string names[1] = {RUBBER};
		m_Resource = MeshObject.Create(1, verts, faces, names, MeshObjectFlags.DYNAMIC_VERTEXES | MeshObjectFlags.UPDATE_BOUNDBOX);
		if (!m_Resource || !m_Resource.IsValid())
			return false;
		m_Mesh = m_Resource.GetResource().ToMeshObject();
		if (!m_Mesh || !super.Bind(model))
			return false;
		for (int i = 0; i < size; i++)
		{
			uv[i * 2] = Math.Mod(i, sides) * (1.0 / sides);
			int ring = i / sides;
			uv[i * 2 + 1] = ring * (1.0 / (rings - 1));
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Install()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshBounds()
	{
		if (!m_bInstalled)
		{
			Install();
			m_bInstalled = true;
		}
		else
		{
			// UpdateVerts refreshes the mesh box but the scene still culls
			// against the box from SetObject. Reuse the same object and only
			// refresh its link after a corner has moved two centimetres.
			vector lo, hi;
			m_Visual.GetBounds(lo, hi);
			if (vector.DistanceSq(lo, m_vLow) + vector.DistanceSq(hi, m_vHigh) < 0.0004)
				return;
		}
		m_Visual.SetObject(m_Mesh, "");
		m_Visual.GetBounds(m_vLow, m_vHigh);
		m_Visual.Update();
	}
}

class GRAY_LeadTube : GRAY_LeadMesh
{
	static const int SIDES = 8;
	protected static const int VERTICES = RINGS * SIDES;
	protected vector m_aVertex[VERTICES];
	protected float m_aUV[VERTICES * 2];
	float Radius = 0.0036;

	//------------------------------------------------------------------------------------------------
	override bool Bind(IEntity model)
	{
		return Create(model, SIDES, RINGS, m_aUV);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Install()
	{
		if (!s_Pattern)
			s_Pattern = new GRAY_LeadPattern();
		m_Mesh.UpdateIndices(0, s_Pattern.Tube);
	}

	//------------------------------------------------------------------------------------------------
	// Give each support a whole ring. Sampling only at regular intervals
	// would cut the corner as a moving contact passes between rings.
	override protected void Prepare(GRAY_LeadPath path)
	{
		if (!path.Supported || !path.CableSpan || !path.Contacts)
		{
			super.Prepare(path);
			return;
		}
		GRAY_LeadSpan span = path.CableSpan;
		vector origin = path.Contacts.Origin;
		m_aPoints[0] = vector.Zero;
		int start = 0;
		if (path.Ledge && path.Ledge.Prefix > 0)
		{
			m_aPoints[++start] = path.Ledge.Upper;
			if (path.Ledge.Upper != path.Ledge.Lower)
				m_aPoints[++start] = path.Ledge.Lower;
		}

		int legs = span.Contacts() + 1;
		int free = LAST - start - legs;
		int from = start;
		for (int i = 1; i <= legs; i++)
		{
			int to = start + i + Math.Round(free * span.Paid(i) / Math.Max(0.0001, span.Length));
			vector end = span.Point(i) - origin;
			if (i == legs)
			{
				to = LAST;
				end = path.Nodes[GRAY_LeadPath.LINKS];
			}
			for (int j = from + 1; j <= to; j++)
				m_aPoints[j] = vector.Lerp(m_aPoints[from], end, (j - from) * 1.0 / (to - from));
			from = to;
		}
		GRAY_LeadFlex.End(m_aPoints, LAST, false, path.SocketAxis, path.FlexLength());
		GRAY_LeadFlex.End(m_aPoints, LAST, true, path.EndAxis, path.FlexLength());
		path.DrawnSag = span.At(0.5) - origin - (path.Nodes[0] + path.Nodes[GRAY_LeadPath.LINKS]) * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	override void Draw(GRAY_LeadPath path)
	{
		Prepare(path);
		vector right = "1 0 0";
		vector up;
		int n;
		for (int i = 0; i < RINGS; i++)
		{
			vector v = m_aPoints[i];
			int next = Math.Min(i + 1, LAST);
			int prev = Math.Max(i - 1, 0);
			vector tangent = m_aPoints[next] - m_aPoints[prev];
			if (tangent.LengthSq() < 0.00000001)
				tangent = vector.Up;
			else
				tangent.Normalize();
			Frame(tangent, right, up);
			float r = Radius;
			if (i == 0 || i == LAST)
				r *= 1.75;
			vector x = right * r;
			vector y = up * r;
			vector ne = (x + y) * 0.7071068;
			vector nw = (y - x) * 0.7071068;
			m_aVertex[n++] = v + x;
			m_aVertex[n++] = v + ne;
			m_aVertex[n++] = v + y;
			m_aVertex[n++] = v + nw;
			m_aVertex[n++] = v - x;
			m_aVertex[n++] = v - ne;
			m_aVertex[n++] = v - y;
			m_aVertex[n++] = v - nw;
		}
		m_Mesh.UpdateVerts(0, m_aVertex, m_aUV);
		RefreshBounds();
	}
}

//! Closed sequences of cross sections in model space. One tessellation is
//! shared by the sight ray and the local depth-tested highlight. Only the
//! currently selected part allocates a render mesh.
class GRAY_PanelSolid
{
	protected static const int MAX_POINTS = 768;
	protected static const int MAX_INDICES = 4608;

	protected ref array<vector> m_Points = {};
	protected ref array<vector> m_Normals = {};
	protected ref array<int> m_Indices = {};
	protected ref array<vector> m_HitTriangles;
	protected ref array<vector> m_Bounds = {};
	protected ref array<float> m_RadiusSq = {};
	protected ref array<int> m_Bands = {};
	protected int m_iStart;
	protected int m_iSides;
	protected vector m_FirstAxis;
	protected vector m_LastAxis;
	protected vector m_FirstCenter;
	protected vector m_LastCenter;

	// A closed base can carry several parts, e.g. a circular skirt and a
	// narrower rotating grip. Consecutive layers share their side count.
	void Begin(int corners = 4)
	{
		m_iSides = corners * 4;
		m_iStart = m_Points.Count();
	}

	protected void Triangle(int a, int b, int c)
	{
		m_Indices.Insert(a);
		m_Indices.Insert(b);
		m_Indices.Insert(c);
	}

	// Keep a cheap rejection bound per strip. Most rays miss a whole key
	// and most segments of an articulated antenna.
	protected void Bound(int first, int end, vector center)
	{
		m_HitTriangles = null;
		float extent;
		for (int i = first; i < end; i++)
			extent = Math.Max(extent, vector.DistanceSq(m_Points[i], center));
		m_Bounds.Insert(center);
		m_RadiusSq.Insert(extent);
		m_Bands.Insert(m_Indices.Count());
	}

	// A noncircular moulding can also use the actual LOD0 skin. Positions
	// are in millimetres from a common datum. Keep input triangles unbiased,
	// and offset only the two display layers to prevent depth fighting.
	void Skin(vector datum, array<vector> mm, array<int> faces)
	{
		int first = m_Points.Count();
		vector center;
		foreach (vector p : mm)
		{
			vector local = datum + p * 0.001;
			m_Points.Insert(local);
			m_Normals.Insert(vector.Zero);
			center += local;
		}
		for (int i; i < faces.Count(); i += 3)
		{
			int a = first + faces[i];
			int b = first + faces[i + 1];
			int c = first + faces[i + 2];
			Triangle(a, b, c);
			vector ab = mm[faces[i+1]] - mm[faces[i]];
			vector ac = mm[faces[i+2]] - mm[faces[i]];
			vector normal = (ab * ac).Normalized();
			m_Normals[a] = m_Normals[a] + normal;
			m_Normals[b] = m_Normals[b] + normal;
			m_Normals[c] = m_Normals[c] + normal;
		}
		for (int n = first; n < m_Points.Count(); n++)
			m_Normals[n] = m_Normals[n].Normalized();
		Bound(first, m_Points.Count(), center / mm.Count());
	}

	// u and v are half-axes. u cross v points along the spindle.
	// r is the corner radius in metres. Zero denotes an elliptical section.
	void Ring(vector center, vector u, vector v, float r = 0)
	{
		int first = m_Points.Count();
		vector axis = (u * v).Normalized();
		if (first == m_iStart)
		{
			m_FirstAxis = axis;
			m_FirstCenter = center;
		}
		vector x = u.Normalized();
		vector y = v.Normalized();
		float w = u.Length();
		float h = v.Length();
		r = Math.Min(r, Math.Min(w, h));
		int quarter = m_iSides / 4;
		for (int i; i < m_iSides; i++)
		{
			float angle = Math.PI2 * i / m_iSides;
			vector pivot;
			if (r > 0)
			{
				int corner = i / quarter;
				float signX = 1;
				float signY = 1;
				if (corner == 1 || corner == 2)
					signX = -1;
				if (corner >= 2)
					signY = -1;
				pivot = x * ((w - r) * signX) + y * ((h - r) * signY);
				angle = Math.PI2 * (i - corner) / (m_iSides - 4);
			}
			float cs = Math.Cos(angle);
			float sn = Math.Sin(angle);
			vector normal = x * cs + y * sn;
			vector edge = u * cs + v * sn;
			if (r > 0)
				edge = pivot + normal * r;
			else
				normal = (x * (h * cs) + y * (w * sn)).Normalized();
			m_Points.Insert(center + edge);
			m_Normals.Insert(normal);
			if (first == m_iStart)
				continue;
			int a = first + i;
			int b = first + Math.Mod(i + 1, m_iSides);
			Triangle(a - m_iSides, b - m_iSides, a);
			Triangle(a, b - m_iSides, b);
		}
		if (first > m_iStart)
			Bound(first - m_iSides, first + m_iSides, (m_LastCenter + center) * 0.5);
		m_LastAxis = axis;
		m_LastCenter = center;
	}

	protected void EndFace(int first, vector center, vector axis, bool reverse)
	{
		int middle = m_Points.Count();
		m_Points.Insert(center);
		m_Normals.Insert(axis);
		for (int i; i < m_iSides; i++)
		{
			int a = first + i;
			int b = first + Math.Mod(i + 1, m_iSides);
			m_Normals[a] = m_Normals[a] + axis;
			if (reverse)
				Triangle(b, a, middle);
			else
				Triangle(a, b, middle);
		}
		Bound(first, first + m_iSides, center);
	}

	void End()
	{
		int last = m_Points.Count() - m_iSides;
		EndFace(m_iStart, m_FirstCenter, -m_FirstAxis, true);
		EndFace(last, m_LastCenter, m_LastAxis, false);
	}

	//------------------------------------------------------------------------------------------------
	// Keep the exact original vertex and two edges for each triangle. The
	// moving ray is already in rest space. Most controls never get aimed at,
	// so expand a shell only once a ray actually reaches one of its strips.
	protected void PrepareHits()
	{
		int count = m_Indices.Count();
		m_HitTriangles = {};
		m_HitTriangles.Resize(count);
		for (int i; i < count; i += 3)
		{
			vector a = m_Points[m_Indices[i]];
			m_HitTriangles[i] = a;
			m_HitTriangles[i + 1] = m_Points[m_Indices[i + 1]] - a;
			m_HitTriangles[i + 2] = m_Points[m_Indices[i + 2]] - a;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Use an unnormalised camera ray. Depth can be compared with every other
	// control, including parts bound to other bones or attachment entities.
	float Depth(vector eye, vector ray)
	{
		float best = float.MAX;
		float lengthSq = ray.LengthSq();
		int start;
		foreach (int strip, int end : m_Bands)
		{
			vector offset = eye - m_Bounds[strip];
			if ((offset * ray).LengthSq() <= lengthSq * m_RadiusSq[strip])
			{
				if (!m_HitTriangles)
					PrepareHits();
				for (int i = start; i < end; i += 3)
				{
					vector a = m_HitTriangles[i];
					vector ab = m_HitTriangles[i + 1];
					vector ac = m_HitTriangles[i + 2];
					vector p = ray * ac;
					float det = vector.Dot(ab, p);
					if (det < 0.0000000001)
						continue;
					vector rel = eye - a;
					float u = vector.Dot(rel, p) / det;
					if (u < -0.0005 || u > 1.0005)
						continue;
					vector q = rel * ab;
					float v = vector.Dot(ray, q) / det;
					if (v < -0.0005 || u + v > 1.0005)
						continue;
					float hit = vector.Dot(ac, q) / det;
					if (hit > 0.025 && hit < best)
						best = hit;
				}
			}
			start = end;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	Resource Surface(Material fill, Material silhouette)
	{
		int count = m_Points.Count();
		int used = m_Indices.Count();
		if (!count || !used || count > MAX_POINTS || used > MAX_INDICES)
			return null;
		string name, edge;
		fill.GetName(name);
		silhouette.GetName(edge);
		int vertexCounts[2] = {count, count};
		int indexCounts[2] = {used, used};
		string materials[2] = {name, edge};
		Resource resource = MeshObject.Create(2, vertexCounts, indexCounts, materials, 0);
		if (!resource || !resource.GetResource())
			return null;
		MeshObject mesh = resource.GetResource().ToMeshObject();
		if (!mesh)
			return null;
		vector vertices[MAX_POINTS];
		float uv[MAX_POINTS * 2];
		int triangles[MAX_INDICES];
		for (int i; i < count; i++)
			vertices[i] = m_Points[i] + m_Normals[i] * 0.000065;
		for (int j; j < used; j++)
			triangles[j] = m_Indices[j];
		mesh.UpdateVerts(0, vertices, uv);
		mesh.UpdateIndices(0, triangles);
		// Reverse the outer shell. The actual radio occludes its interior.
		for (int k; k < count; k++)
			vertices[k] = m_Points[k] + m_Normals[k] * 0.00031;
		for (int n; n < used; n += 3)
		{
			triangles[n] = m_Indices[n + 1];
			triangles[n + 1] = m_Indices[n];
		}
		mesh.UpdateVerts(1, vertices, uv);
		mesh.UpdateIndices(1, triangles);
		return resource;
	}

	//------------------------------------------------------------------------------------------------
	void Pad(vector at, vector u, vector v, float rounding, float depth, float bevel, float inset, int corners, float taper)
	{
		Begin(corners);
		vector axis = (u * v).Normalized();
		float r = Math.Min(u.Length(), v.Length()) * rounding;
		if (rounding == 1 && Math.AbsFloat(u.Length() - v.Length()) < 0.00001)
			r = 0;
		vector x = u.Normalized() * 0.001;
		vector y = v.Normalized() * 0.001;
		Ring(at - axis * (depth * 0.001), u, v, r);
		if (bevel > 0)
			Ring(at - axis * (bevel * 0.001), u - x * taper, v - y * taper, Math.Max(0, r - taper * 0.001));
		Ring(at, u - x * inset, v - y * inset, Math.Max(0, r - inset * 0.001));
		End();
	}
}

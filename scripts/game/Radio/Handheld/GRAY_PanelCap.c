//! A curved key in model space. The visual rim and the picking triangles share
//! their outer edge. All source samples are millimetres in the bind pose.
class GRAY_PanelCap
{
	protected ref array<vector> m_aSurface;
	protected ref array<vector> m_aContact = {};
	protected ref array<int> m_aIndices;
	protected ref array<vector> m_aTriangles;
	protected vector m_vCenter;
	protected float m_fRadiusSq;
	protected int m_iSides;
	protected int m_iFaceCount;

	//------------------------------------------------------------------------------------------------
	void GRAY_PanelCap(array<vector> surface, array<vector> edge, array<int> indices = null)
	{
		m_iSides = edge.Count();
		m_aSurface = surface;
		m_aIndices = indices;
		m_vCenter = surface[m_iSides] * 0.001;
		foreach (int i, vector sample : surface)
		{
			m_aSurface[i] = sample * 0.001;
			if (i < m_iSides)
				sample = edge[i];
			vector point = sample * 0.001;
			m_aContact.Insert(point);
			m_fRadiusSq = Math.Max(m_fRadiusSq, vector.DistanceSq(point, m_vCenter));
		}

		if (indices)
			return;
		// Most key caps need just one sample at the crown.
		m_aIndices = {};
		for (int i; i < m_iSides; i++)
		{
			m_aIndices.Insert(i);
			m_aIndices.Insert(Math.Mod(i + 1, m_iSides));
			m_aIndices.Insert(m_iSides);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Continue the measured edge down to the key well. Keep the printed
	// outline where it was, at the rounded lip of the moving cap.
	void Sidewall(vector inward)
	{
		if (m_iFaceCount)
			return;
		m_aTriangles = null;
		m_iFaceCount = m_aIndices.Count();
		int start = m_aSurface.Count();
		for (int i; i < m_iSides; i++)
		{
			int j = Math.Mod(i + 1, m_iSides);
			vector p = m_aContact[i] + inward;
			m_aContact.Insert(p);
			m_aSurface.Insert(p);
			m_fRadiusSq = Math.Max(m_fRadiusSq, vector.DistanceSq(p, m_vCenter));
			m_aIndices.Insert(i);
			m_aIndices.Insert(start + i);
			m_aIndices.Insert(j);
			m_aIndices.Insert(j);
			m_aIndices.Insert(start + i);
			m_aIndices.Insert(start + j);
		}
	}

	// Contact points are fixed in the bind pose. Transform each ray as usual,
	// but build the triangle origins and edges only on the first close pass.
	protected void PrepareTriangles()
	{
		int count = m_aIndices.Count();
		m_aTriangles = {};
		m_aTriangles.Resize(count);
		for (int i; i < count; i += 3)
		{
			vector a = m_aContact[m_aIndices[i]];
			m_aTriangles[i] = a;
			m_aTriangles[i + 1] = m_aContact[m_aIndices[i + 1]] - a;
			m_aTriangles[i + 2] = m_aContact[m_aIndices[i + 2]] - a;
		}
	}

	float HitDepth(vector eye, vector ray)
	{
		// Include the rolled edge of the button. The two percent allowance
		// at the rim is less than the width of the painted line.
		vector offset = (eye - m_vCenter) * 0.98;
		if ((offset * ray).LengthSq() > m_fRadiusSq * ray.LengthSq())
			return float.MAX;
		eye = m_vCenter + offset;

		// The panel's ray is not normalized. Its parameter is camera depth.
		if (!m_aTriangles)
			PrepareTriangles();
		array<vector> triangles = m_aTriangles;
		int count = triangles.Count();
		float best = float.MAX;
		for (int i; i < count; i += 3)
		{
			vector a = triangles[i];
			vector ab = triangles[i + 1];
			vector ac = triangles[i + 2];
			vector p = ray * ac;
			float det = vector.Dot(ab, p);
			if (Math.AbsFloat(det) <= 0.00000000001)
				continue;
			vector fromA = eye - a;
			float u = vector.Dot(fromA, p) / det;
			// Adjacent triangles must accept the same edge after camera projection.
			if (u < -0.0003 || u > 1.0003)
				continue;
			vector q = fromA * ab;
			float v = vector.Dot(ray, q) / det;
			if (v < -0.0003 || u + v > 1.0003)
				continue;
			float depth = vector.Dot(ac, q) / (det * 0.98);
			if (depth > 0.025 && depth < best)
				best = depth;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	// One focused cap, or both sides of the rocker in the all-controls view.
	Resource Surface(Material fill, Material outline, GRAY_PanelCap second = null)
	{
		vector vertices[240];
		float uv[480];
		int face[1140], rim[480];
		int verts, faces, edges;
		GRAY_PanelCap cap = this;
		for (int part; part < 2 && cap; part++)
		{
			int first = verts;
			int sides = cap.m_iSides;
			int outer = first + cap.m_aSurface.Count();
			if (outer + sides > 240 || faces + cap.m_aIndices.Count() > 1140 || edges + sides * 6 > 480)
				return null;
			foreach (vector point : cap.m_aSurface)
				vertices[verts++] = point;
			foreach (int offset, int index : cap.m_aIndices)
			{
				if (cap.m_iFaceCount && offset >= cap.m_iFaceCount && index < sides)
					face[faces++] = outer + index;
				else
					face[faces++] = first + index;
			}
			for (int i; i < sides; i++)
			{
				vertices[verts++] = cap.m_aContact[i];
				int j = Math.Mod(i + 1, sides);
				rim[edges++] = first + i;
				rim[edges++] = outer + i;
				rim[edges++] = first + j;
				rim[edges++] = first + j;
				rim[edges++] = outer + i;
				rim[edges++] = outer + j;
			}
			cap = second;
		}

		string fillName, rimName;
		fill.GetName(fillName);
		outline.GetName(rimName);
		string materials[2] = {fillName, rimName};
		int counts[2] = {verts, verts};
		int indices[2] = {faces, edges};
		Resource resource = MeshObject.Create(2, counts, indices, materials, 0);
		if (!resource || !resource.GetResource())
			return null;
		MeshObject mesh = resource.GetResource().ToMeshObject();
		if (!mesh)
			return null;
		mesh.UpdateVerts(0, vertices, uv);
		mesh.UpdateIndices(0, face);
		mesh.UpdateVerts(1, vertices, uv);
		mesh.UpdateIndices(1, rim);
		return resource;
	}
}

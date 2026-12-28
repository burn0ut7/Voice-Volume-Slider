//! A curved key in model space. The visual rim and the picking triangles share
//! their outer edge. All source samples are millimetres in the bind pose.
class GRAY_PanelCap
{
	protected ref array<vector> m_aSurface;
	protected ref array<vector> m_aContact = {};
	protected ref array<int> m_aIndices;
	protected vector m_vCenter;
	protected float m_fRadiusSq;
	protected int m_iSides;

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
	float HitDepth(vector eye, vector ray)
	{
		// Include the rolled edge of the button. The two percent allowance
		// at the rim is less than the width of the painted line.
		vector offset = (eye - m_vCenter) * 0.98;
		if ((offset * ray).LengthSq() > m_fRadiusSq * ray.LengthSq())
			return float.MAX;
		eye = m_vCenter + offset;

		// The panel's ray is not normalized. Its parameter is camera depth.
		float best = float.MAX;
		for (int i; i < m_aIndices.Count(); i += 3)
		{
			vector a = m_aContact[m_aIndices[i]];
			vector ab = m_aContact[m_aIndices[i + 1]] - a;
			vector ac = m_aContact[m_aIndices[i + 2]] - a;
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
		vector vertices[160];
		float uv[320];
		int face[660], rim[480];
		int verts, faces, edges;
		array<GRAY_PanelCap> caps = {this};
		if (second)
			caps.Insert(second);
		foreach (GRAY_PanelCap cap : caps)
		{
			int first = verts;
			int sides = cap.m_iSides;
			int outer = first + cap.m_aSurface.Count();
			if (outer + sides > 160 || faces + cap.m_aIndices.Count() > 660 || edges + sides * 6 > 480)
				return null;
			foreach (vector point : cap.m_aSurface)
				vertices[verts++] = point;
			foreach (int index : cap.m_aIndices)
				face[faces++] = first + index;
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

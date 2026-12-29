//! One filled elevation band in tile space. Adjacent cells share the exact
//! height crossing on their common edge. Only the projection changes as we pan.
class GRAY_MWContour
{
	protected ref array<vector> m_aVertices = {};
	protected ref array<int> m_aIndices = {};

	//------------------------------------------------------------------------------------------------
	void Strip(int left, int right, int y)
	{
		int i = m_aVertices.Count();
		m_aVertices.Insert(Vector(left, y, 0));
		m_aVertices.Insert(Vector(right, y, 0));
		m_aVertices.Insert(Vector(right, y + 1, 0));
		m_aVertices.Insert(Vector(left, y + 1, 0));
		m_aIndices.InsertAll({i, i + 1, i + 2, i, i + 2, i + 3});
	}

	//------------------------------------------------------------------------------------------------
	protected void Edge(vector a, vector b, float height)
	{
		bool inside = a[2] > height;
		if (inside)
			m_aVertices.Insert(a);
		if (inside != (b[2] > height))
			m_aVertices.Insert(vector.Lerp(a, b, (height - a[2]) / (b[2] - a[2])));
	}

	//------------------------------------------------------------------------------------------------
	void Clip(vector a, vector b, vector c, float height)
	{
		int i = m_aVertices.Count();
		Edge(a, b, height);
		Edge(b, c, height);
		Edge(c, a, height);
		if (m_aVertices.Count() > i + 2)
			m_aIndices.InsertAll({i, i + 1, i + 2});
		if (m_aVertices.Count() > i + 3)
			m_aIndices.InsertAll({i, i + 2, i + 3});
	}

	//------------------------------------------------------------------------------------------------
	void Paint(GRAY_MWCanvas canvas, vector start, vector right, vector down, int tint)
	{
		if (m_aIndices.IsEmpty())
			return;
		TriMeshDrawCommand mesh = new TriMeshDrawCommand();
		mesh.m_iColor = GRAY_MWCanvas.DisplayColor(tint);
		mesh.m_Vertices = {};
		mesh.m_Vertices.Reserve(m_aVertices.Count() * 2);
		mesh.m_Indices = m_aIndices;
		foreach (vector p : m_aVertices)
		{
			mesh.m_Vertices.Insert(start[0] + right[0] * p[0] + down[0] * p[1]);
			mesh.m_Vertices.Insert(start[1] + right[1] * p[0] + down[1] * p[1]);
		}
		canvas.Draw(mesh);
	}
}

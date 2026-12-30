//! Each drawing belongs to the local game map. A fence only samples the
//! handset owner's reported fix and keeps its results inside this pane.
class GRAY_MWDrawing
{
	ref array<vector> Nodes = {};
	string Name;
	int Kind;
	bool Visible = true;
	bool Label = true;
	int Watch;
	bool HasFix;
	bool Inside;
	int Events;
	string Last;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWDrawing(int kind, int number, array<vector> vertices)
	{
		array<string> names = {"Circle", "Rectangle", "Shape", "Freehand"};
		Kind = kind;
		Name = names[kind] + " " + number;
		Nodes.Copy(vertices);
	}

	//------------------------------------------------------------------------------------------------
	vector Center()
	{
		if (Kind == 0)
			return Nodes[0];
		vector mid;
		foreach (vector node : Nodes)
			mid += node;
		return mid / Nodes.Count();
	}

	//------------------------------------------------------------------------------------------------
	float Length()
	{
		if (Kind == 1)
			return 2 * (Math.AbsFloat(Nodes[0][0] - Nodes[1][0]) + Math.AbsFloat(Nodes[0][2] - Nodes[1][2]));
		float length = GRAY_MWMap.Length(Nodes);
		if (Kind == 2)
			length += vector.DistanceXZ(Nodes[0], Nodes[Nodes.Count() - 1]);
		return length;
	}

	//------------------------------------------------------------------------------------------------
	float Area()
	{
		if (Kind == 0)
			return 3.14159265 * vector.DistanceSqXZ(Nodes[0], Nodes[1]);
		if (Kind == 1)
			return Math.AbsFloat((Nodes[0][0] - Nodes[1][0]) * (Nodes[0][2] - Nodes[1][2]));
		if (Kind != 2)
			return 0;
		// Subtract the first coordinate to preserve precision on large terrains.
		float sum;
		for (int i = 2; i < Nodes.Count(); i++)
		{
			vector a = Nodes[i - 1] - Nodes[0];
			vector b = Nodes[i] - Nodes[0];
			sum += a[0] * b[2] - a[2] * b[0];
		}
		return Math.AbsFloat(sum) * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	bool Contains(vector pos)
	{
		if (!Kind)
			return vector.DistanceSqXZ(Nodes[0], pos) <= vector.DistanceSqXZ(Nodes[0], Nodes[1]);
		if (Kind == 1)
		{
			vector a = pos - Nodes[0];
			vector b = pos - Nodes[1];
			return a[0] * b[0] <= 0 && a[2] * b[2] <= 0;
		}
		return Kind == 2 && Math2D.IsPointInPolygonXZ(Nodes, pos);
	}

	//------------------------------------------------------------------------------------------------
	bool Hit(vector pos, float tolerance)
	{
		if (Kind == 0)
		{
			float d = vector.DistanceXZ(Nodes[0], pos);
			return d < tolerance || Math.AbsFloat(d - Length()) <= tolerance;
		}
		vector first = Nodes[0];
		first[1] = 0;
		pos[1] = 0;
		if (Kind == 1)
		{
			vector center = Center();
			float dx = Math.AbsFloat(center[0] - pos[0]);
			float dz = Math.AbsFloat(center[2] - pos[2]);
			float x = Math.AbsFloat(first[0] - center[0]);
			float z = Math.AbsFloat(first[2] - center[2]);
			return dx <= x + tolerance && dz <= z + tolerance && (dx >= x - tolerance || dz >= z - tolerance);
		}
		vector prev = first;
		for (int i = 1; i < Nodes.Count(); i++)
		{
			vector node = Nodes[i];
			node[1] = 0;
			if (Math3D.PointLineSegmentDistanceSqr(pos, prev, node) <= tolerance * tolerance)
				return true;
			prev = node;
		}
		return Kind == 2 && Math3D.PointLineSegmentDistanceSqr(pos, prev, first) <= tolerance * tolerance;
	}

	//------------------------------------------------------------------------------------------------
	void Sample(vector pos, bool located)
	{
		if (!Watch || !located)
		{
			HasFix = false;
			return;
		}
		bool inside = Contains(pos);
		if (HasFix && inside != Inside && (Watch == 3 || (Watch == 1 && inside) || (Watch == 2 && !inside)))
		{
			Events++;
			Last = "Exit";
			if (inside)
				Last = "Entry";
		}
		HasFix = true;
		Inside = inside;
	}
}

//! Lasso candidates are references to local overlay objects. No player,
//! location report or network record can be selected for deletion.
class GRAY_MWSelection
{
	GRAY_MWPoint Point;
	GRAY_MWDrawing Drawing;
	int Layer;
	vector Position;
	string Name;
	bool Checked = true;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWSelection(int layer, string name, vector position)
	{
		Layer = layer;
		Name = name;
		Position = position;
	}
}

//! A bounded collection avoids replacing an earlier drawing each time a
//! new one is finished. Hit-testing runs on taps, never on every frame.
class GRAY_MWGraphics
{
	static const int LIMIT = 16;
	ref array<ref GRAY_MWDrawing> Items = {};
	ref array<ref GRAY_MWSelection> Selection = {};
	bool Visible = true;
	GRAY_MWDrawing Current;
	protected int m_iSerial;

	//------------------------------------------------------------------------------------------------
	bool Add(int kind, array<vector> nodes)
	{
		if (Items.Count() >= LIMIT || nodes.Count() < 2 || (kind == 2 && nodes.Count() < 3))
			return false;
		GRAY_MWDrawing drawing = new GRAY_MWDrawing(kind, m_iSerial + 1, nodes);
		if (drawing.Length() <= 0.01 || (kind != 3 && drawing.Area() <= 0.01))
			return false;
		Items.Insert(drawing);
		Current = drawing;
		m_iSerial++;
		Visible = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Pick(vector pos, float tolerance)
	{
		if (!Visible)
			return false;
		for (int i = Items.Count() - 1; i >= 0; i--)
		{
			if (Items[i].Visible && Items[i].Hit(pos, tolerance))
			{
				Current = Items[i];
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	bool Move(vector target, GRAY_MWMap chart)
	{
		if (!Current)
			return false;
		vector offset = target - Current.Center();
		foreach (vector node : Current.Nodes)
		{
			if (!chart.InBounds(node + offset))
				return false;
		}
		for (int i; i < Current.Nodes.Count(); i++)
		{
			vector point = Current.Nodes[i] + offset;
			point[1] = GetGame().GetWorld().GetSurfaceY(point[0], point[2]);
			Current.Nodes[i] = point;
		}
		Current.HasFix = false;
		Current.Visible = true;
		Visible = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Touches(array<vector> fence, array<vector> nodes)
	{
		foreach (vector point : nodes)
		{
			if (Math2D.IsPointInPolygonXZ(fence, point))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void Enclose(GRAY_MWMap chart)
	{
		Selection.Clear();
		array<vector> fence = chart.m_aDraft;
		if (fence.Count() < 3)
			return;
		if (chart.Visible(GRAY_MWMap.L_POINTS))
		{
			foreach (GRAY_MWPoint point : chart.m_aPoints)
			{
				if (!chart.KindVisible(point.m_iKind) || !Math2D.IsPointInPolygonXZ(fence, point.m_vPosition))
					continue;
				GRAY_MWSelection mark = new GRAY_MWSelection(GRAY_MWMap.L_POINTS, point.m_sName, point.m_vPosition);
				mark.Point = point;
				Selection.Insert(mark);
			}
		}
		if (chart.Visible(GRAY_MWMap.L_ROUTE) && Touches(fence, chart.m_aRoute))
			Selection.Insert(new GRAY_MWSelection(GRAY_MWMap.L_ROUTE, chart.m_Route.Name, chart.m_aRoute[0]));
		if (chart.Visible(GRAY_MWMap.L_RANGE) && Touches(fence, chart.m_aMeasure))
			Selection.Insert(new GRAY_MWSelection(GRAY_MWMap.L_RANGE, "Range & Bearing", chart.m_aMeasure[0]));
		if (!Visible)
			return;
		foreach (GRAY_MWDrawing shape : Items)
		{
			if (!shape.Visible || (!Math2D.IsPointInPolygonXZ(fence, shape.Center()) && !Touches(fence, shape.Nodes)))
				continue;
			GRAY_MWSelection item = new GRAY_MWSelection(-1, shape.Name, shape.Center());
			item.Drawing = shape;
			Selection.Insert(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	int CheckedCount()
	{
		int count;
		foreach (GRAY_MWSelection item : Selection)
		{
			if (item.Checked)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	void DeleteChecked(GRAY_MWMap chart)
	{
		foreach (GRAY_MWSelection item : Selection)
		{
			if (!item.Checked)
				continue;
			if (item.Point)
				chart.RemovePoint(item.Point);
			else if (item.Drawing)
				Items.RemoveItemOrdered(item.Drawing);
			else if (item.Layer == GRAY_MWMap.L_ROUTE)
				chart.ResetRoute();
			else if (item.Layer == GRAY_MWMap.L_RANGE)
				chart.m_aMeasure.Clear();
		}
		Selection.Clear();
	}
}

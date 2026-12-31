//! Shared ATAK tool row, map overlays and self marker.
class GRAY_MWChart : GRAY_MWCanvas
{
	protected ref GRAY_MWAtlas m_Atlas;
	protected ref array<vector> m_aCardinals = {};

	//------------------------------------------------------------------------------------------------
	protected static const int SAND = 0xFFE6DFC9;
	protected static const int ACTIVE = 0xFFFFE064;
	protected static const int HEADER = 0xFF171717;
	protected static const int DARK = 0xFF050505;
	protected static const int RULE = 0xFF676767;

	//------------------------------------------------------------------------------------------------
	protected void ToolIcon(int index, float x, float y, int tint = WHITE)
	{
		switch (index)
		{
			case 0:
				for (int k = -1; k <= 1; k++)
					Box(x - 23, y + 15 * k - 3, 46, 6, tint, 3);
				break;
			case 1:
				Dot(x, y, 26, tint, 4);
				Bar(x, y, x + 17, y - 17, 4, tint);
				Bar(x - 23, y, x, y, 4, tint);
				Bar(x, y, x, y + 22, 4, tint);
				Dot(x, y, 6, tint);
				break;
			case 2:
				Stroke({x - 29, y - 17, x - 17, y - 29, x, y - 12, x + 17, y - 29, x + 29, y - 17, x + 12, y, x + 29, y + 17, x + 17, y + 29, x, y + 12, x - 17, y + 29, x - 29, y + 17, x - 12, y}, 4, tint, true);
				break;
			case 3:
				Dot(x - 6, y - 10, 19, tint, 4);
				Dot(x - 6, y - 10, 6, tint, 4);
				Stroke({x - 23, y - 2, x - 6, y + 27, x + 1, y + 16}, 4, tint);
				Bar(x + 17, y + 4, x + 17, y + 29, 4, tint);
				Bar(x + 5, y + 16, x + 29, y + 16, 4, tint);
				break;
			case 4:
				TrackIcon(x, y, tint);
				break;
			case 5:
				Stroke({x - 28, y - 14, x, y - 30, x + 28, y - 14, x, y + 2}, 4, tint, true);
				Stroke({x - 28, y - 1, x, y + 15, x + 28, y - 1}, 4, tint);
				Stroke({x - 28, y + 12, x, y + 28, x + 28, y + 12}, 4, tint);
				break;
			case 6:
				for (int row = -1; row <= 1; row++)
				{
					Dot(x - 22, y + 16 * row, 4, tint);
					Bar(x - 8, y + 16 * row, x + 26, y + 16 * row, 5, tint);
				}
				break;
			case 7:
				Stroke({x - 29, y - 20, x - 10, y - 28, x + 10, y - 20, x + 29, y - 28, x + 29, y + 20, x + 10, y + 28, x - 10, y + 20, x - 29, y + 28}, 4, tint, true);
				Bar(x - 10, y - 28, x - 10, y + 20, 4, tint);
				Bar(x + 10, y - 20, x + 10, y + 28, 4, tint);
				break;
			case 8:
				Dot(x, y, 29, tint, 4);
				Stroke({x - 23, y - 5, x - 10, y - 5, x - 5, y - 15, x + 9, y - 15, x + 19, y - 4, x + 23, y + 6, x + 14, y + 4}, 3.5, tint);
				Stroke({x - 23, y - 5, x - 18, y + 6, x - 6, y + 8, x - 3, y + 14}, 4, tint);
				Stroke({x + 7, y - 6, x + 3, y + 17, x + 14, y + 19, x + 11, y - 6}, 3, tint, true);
				Dot(x - 3, y - 8, 2.5, tint);
				break;
			case 9: PeopleIcon(x, y, tint); break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void LockGlyph(float x, float y, int tint)
	{
		Dot(x, y - 8, 7, tint, 3);
		Box(x - 11, y - 3, 22, 19, tint, 3);
		Box(x - 7, y + 1, 14, 11, DARK);
	}

	//------------------------------------------------------------------------------------------------
	protected void Toolbar(GRAY_MWMap chart)
	{
		Place();
		float y = m_View.Top() + 42;
		float right = m_View.Right();
		array<int> icons = {9, 5, 7, 3, 2, 8, 0};
		array<int> actions = {GRAY_EMWAction.TAK, GRAY_EMWAction.OBJECTS, GRAY_EMWAction.LAYERS, GRAY_EMWAction.PIN, GRAY_EMWAction.QUICK, GRAY_EMWAction.HOUND, GRAY_EMWAction.TOOLS};
		foreach (int i, int icon : icons)
		{
			if (!chart.m_bToolbar && i < 6)
				continue;
			float x = right - 42 - (6 - i) * 91;
			int tint = WHITE;
			if (i == 6)
				tint = SAND;
			if ((i == 4 && (chart.m_bRedActive || chart.m_eTool == GRAY_EMWTool.RED_X)) || (i == 5 && (chart.m_Destination || chart.m_iLeg >= 0)))
				tint = ACTIVE;
			ToolIcon(icon, x + 1, y + 3, 0xDF000000);
			ToolIcon(icon, x, y, tint);
			if (i == 4 && chart.m_bRedLock)
			{
				Dot(x + 19, y + 19, 18, DARK);
				LockGlyph(x + 19, y + 19, ACTIVE);
			}
			if (i == 0 && m_OS.m_Tak.Unread)
				Badge(x + 22, y + 16, m_OS.m_Tak.Unread);
			Zone(actions[i], x - 42, y - 42, 84, 84);
		}
		if (!chart.m_bToolbar)
			return;
		// Only the middle of the left edge is occluded by the lens. Fit the
		// whole rail above it, including the zoom buttons' capture zones.
		float left = 43;
		if (m_View.Landscape())
		{
			Place(0, m_View.Top(), 0.86);
			left = 45;
			y = 42;
		}
		Dot(left, y + 3, 33, 0x9C000000);
		Dot(left, y, 28, WHITE, 3);
		Arrow(left, y, -chart.Rotation(), 23, 0xFFF22232);
		Zone(GRAY_EMWAction.COMPASS, left - 42, y - 42, 84, 84);
		y += 84;
		int fixColor = WHITE;
		if (chart.m_bFollow)
			fixColor = ACTIVE;
		Crosshair(left + 1, y + 3, 33, DARK);
		Crosshair(left, y, 33, fixColor);
		if (chart.m_bFollow)
			LockGlyph(left, y, ACTIVE);
		Zone(GRAY_EMWAction.CENTER, left - 42, y - 42, 84, 84);
		y += 122;
		if (!m_OS.m_Home.Layout.HideZoom)
		{
			Box(left - 30, y - 67, 60, 143, 0xA5000000, 30);
			Box(left - 26, y - 67, 52, 134, WHITE, 26);
			Box(left - 22, y - 63, 44, 126, 0xFF232323, 22);
			Bar(left - 12, y - 34, left + 12, y - 34, 5, WHITE);
			Bar(left, y - 46, left, y - 22, 5, WHITE);
			Bar(left - 12, y + 34, left + 12, y + 34, 5, WHITE);
			Zone(GRAY_EMWAction.ZOOM, left - 42, y - 77, 84, 77, 1);
			Zone(GRAY_EMWAction.ZOOM, left - 42, y, 84, 77, -1);
		}
		Place();
		if (m_OS.m_Tak.Alerts())
		{
			float alertY = m_View.Top() + 390;
			Dot(44, alertY, 38, DARK);
			AlertIcon(44, alertY, RED);
			Zone(GRAY_EMWAction.TAK, 2, alertY - 42, 84, 84, GRAY_EMWTakCommand.ALERTS);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Mast(float x, float y, int tint)
	{
		Dot(x, y - 11, 6, tint);
		Stroke({x - 16, y + 29, x, y - 8, x + 16, y + 29}, 5, tint);
		Bar(x - 11, y + 17, x + 11, y + 17, 4, tint);
		for (int i = -1; i <= 1; i += 2)
		{
			Stroke({x + i * 12, y - 23, x + i * 17, y - 17, x + i * 18, y - 11, x + i * 17, y - 5, x + i * 12, y + 1}, 4, tint);
			Stroke({x + i * 20, y - 32, x + i * 27, y - 23, x + i * 30, y - 11, x + i * 27, y + 1, x + i * 20, y + 10}, 4, tint);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void FriendIcon(float x, float y, int tint)
	{
		Box(x - 33, y - 24, 66, 48, tint, 3);
		Box(x - 28, y - 19, 56, 38, INK);
		Bar(x - 28, y - 19, x + 28, y + 19, 4, tint);
		Bar(x - 28, y + 19, x + 28, y - 19, 4, tint);
	}

	//------------------------------------------------------------------------------------------------
	protected void AlertIcon(float x, float y, int tint)
	{
		Stroke({x - 31, y + 23, x, y - 31, x + 31, y + 23}, 6, tint, true);
		Bar(x, y - 10, x, y + 4, 5, tint);
		Dot(x, y + 13, 3.7, tint);
	}

	//------------------------------------------------------------------------------------------------
	protected void TrackIcon(float x, float y, int tint)
	{
		Stroke({x - 24, y + 21, x - 7, y - 17, x + 11, y + 11, x + 26, y - 22}, 5, tint);
		Dot(x - 24, y + 21, 9, tint);
		Dot(x + 26, y - 22, 9, tint);
	}

	//------------------------------------------------------------------------------------------------
	protected void PointIcon(float x, float y, int kind, float r)
	{
		switch (kind)
		{
			case 0:
				Box(x - r, y - r * 0.73, r * 2, r * 1.46, INK);
				Box(x - r + 4, y - r * 0.73 + 4, r * 2 - 8, r * 1.46 - 8, 0xFF79D5F8);
				break;
			case 1:
				Box(x - r, y - r, r * 2, r * 2, INK);
				Box(x - r + 4, y - r + 4, r * 2 - 8, r * 2 - 8, 0xFF99E78D);
				break;
			case 2:
				Fill({x, y - r, x + r, y, x, y + r, x - r, y}, 0xFFFF766F);
				Stroke({x, y - r, x + r, y, x, y + r, x - r, y}, 4, INK, true);
				break;
			case 3:
				for (int arm; arm < 4; arm++)
				{
					float angle = arm * 90 * Math.DEG2RAD;
					Dot(x + Math.Sin(angle) * r * 0.48, y + Math.Cos(angle) * r * 0.48, r * 0.56, 0xFFFFFF80);
				}
				break;
			default:
				Bar(x - r, y - r, x + r, y + r, 13, INK);
				Bar(x - r, y + r, x + r, y - r, 13, INK);
				Bar(x - r, y - r, x + r, y + r, 7, GOLD);
				Bar(x - r, y + r, x + r, y - r, 7, GOLD);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Path(GRAY_MWMap chart, array<vector> path, int color, float weight = 7)
	{
		if (path.IsEmpty())
			return;

		array<float> vertices = {};
		foreach (vector pos : path)
		{
			vector pixel = chart.Project(pos);
			vertices.Insert(pixel[0]);
			vertices.Insert(pixel[1]);
		}
		if (vertices.Count() >= 4)
		{
			Stroke(vertices, weight + 5, 0xD10C1925);
			Stroke(vertices, weight, color);
		}
		for (int i; i < vertices.Count(); i += 2)
		{
			Dot(vertices[i], vertices[i + 1], 13, INK);
			Dot(vertices[i], vertices[i + 1], 9, color);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void MapContact(float x, float y, float halfWidth, float up, int index, float down = 44)
	{
		float left = Math.Max(0, x - halfWidth);
		float top = Math.Max(m_View.Top(), y - up);
		float right = Math.Min(m_View.Right(), x + halfWidth);
		float end = Math.Min(m_View.Bottom(), y + down);
		if (right - left > 16 && end - top > 16)
			Zone(GRAY_EMWAction.MAP, left, top, right - left, end - top, index);
	}

	//------------------------------------------------------------------------------------------------
	protected void Drawing(GRAY_MWMap chart, array<vector> vertices, int kind, bool labels)
	{
		if (vertices.IsEmpty())
			return;
		vector p = chart.Project(vertices[0]);
		int tint = 0xFFFFDF61;
		if (vertices.Count() == 1)
		{
			Dot(p[0], p[1], 10, tint);
			return;
		}
		vector end = vertices[vertices.Count() - 1];
		vector q = chart.Project(end);
		float length = GRAY_MWMap.Length(vertices);
		if (kind == 0)
		{
			float radius = length / chart.m_fMetres;
			if (radius < 2)
				return;
			// Skip rings outside the visible radius after a large zoom.
			if (radius < vector.Distance(p, chart.Origin()) + 1750)
			{
				Dot(p[0], p[1], radius, 0x2741C8FF);
				Dot(p[0], p[1], radius, 0xFF368AFF, 5);
				Dot(p[0], p[1], 6, WHITE);
			}
		}
		else if (kind == 1)
		{
			vector u = chart.Project(Vector(vertices[0][0], 0, end[2]));
			vector v = chart.Project(Vector(end[0], 0, vertices[0][2]));
			array<float> corners = {p[0], p[1], u[0], u[1], q[0], q[1], v[0], v[1]};
			Fill(corners, 0x32FFDC61);
			Stroke(corners, 4, tint, true, 1);
			length = (Math.AbsFloat(end[0] - vertices[0][0]) + Math.AbsFloat(end[2] - vertices[0][2])) * 2;
		}
		else
		{
			array<float> outline = {};
			foreach (vector node : vertices)
			{
				vector point = chart.Project(node);
				outline.Insert(point[0]);
				outline.Insert(point[1]);
			}
			Stroke(outline, 5, tint, kind == 2, 1);
			if (kind == 2)
				length += vector.DistanceXZ(end, vertices[0]);
		}
		if (labels)
		{
			Box(q[0] - 79, q[1] - 41, 158, 36, 0xD0000000, 5);
			Center(GRAY_MWMap.Distance(length), q[0], q[1] - 23, 26, WHITE, false, 144);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RouteLabels(GRAY_MWMap chart, array<vector> points, array<int> checks)
	{
		vector last = "-1000 -1000 0";
		foreach (int i, vector position : points)
		{
			if (i && i != points.Count() - 1 && !checks.Contains(i))
				continue;
			vector at = chart.Project(position);
			if (at[0] < -50 || at[0] > chart.m_iWidth + 50 || at[1] < 25 || at[1] > chart.m_iHeight + 25)
				continue;
			if (i && checks.Contains(i))
			{
				Dot(at[0], at[1], 18, INK, 5);
				Dot(at[0], at[1], 13, GOLD);
			}
			if (Math.AbsFloat(last[0] - at[0]) < 119 && Math.AbsFloat(last[1] - at[1]) < 38)
				continue;
			string label = chart.m_Route.Label(i, points.Count());
			if (i && i != points.Count() - 1)
				label = "CP " + (i + 1).ToString(2);
			if (!i && chart.m_eTool == GRAY_EMWTool.ROUTE && !chart.m_bEditingRoute)
				label = "Route 1 SP";
			float w = Math.Min(216, Width(label) * 26 + 14);
			// Give a colocated point priority above the route vertex. Keep
			// both names readable if the point is also the current selection.
			float ty = at[1] - 38;
			if (chart.Visible(GRAY_MWMap.L_POINTS))
			{
				foreach (GRAY_MWPoint marker : chart.m_aPoints)
				{
					if (!chart.KindVisible(marker.m_iKind))
						continue;
					vector pixel = chart.Project(marker.m_vPosition);
					if (Math.AbsFloat(pixel[0] - at[0]) > w * 0.5 + 80 || Math.AbsFloat(pixel[1] - at[1]) > 82)
						continue;
					ty = at[1] + 42;
					break;
				}
			}
			if (chart.Ring() && vector.Distance(at, chart.Origin()) < 230)
				continue;
			Box(at[0] - w / 2, ty - 17, w, 34, 0xD9050505, 4);
			Center(label, at[0], ty, 25, WHITE, false, w - 8);
			last = at;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RangeObjects(GRAY_MWMap chart)
	{
		vector a = chart.m_aMeasure[0];
		vector b = chart.m_aMeasure[1];
		float length = vector.DistanceXZ(a, b);
		int tint = 0xFFFF5047;
		if (chart.m_iMeasureMode == GRAY_MWMap.R_BULL)
		{
			vector origin = chart.Project(a);
			float radius = length / chart.m_fMetres;
			for (int ring = 1; ring <= 3; ring++)
			{
				float r = radius * ring / 3;
				if (r < vector.Distance(origin, chart.Origin()) + 1750)
					Dot(origin[0], origin[1], r, 0xDF204BA0, 4);
			}
			for (int i; i < 8; i++)
			{
				float angle = (45 * i - chart.Rotation()) * Math.DEG2RAD;
				float x = origin[0] + Math.Sin(angle) * radius;
				float y = origin[1] - Math.Cos(angle) * radius;
				Bar(origin[0], origin[1], x, y, 3, 0xCA204BA0);
				if (radius > 116 && x > 42 && x < chart.m_fRight - 42 && y > 93 && y < chart.m_fBottom - 22)
				{
					Box(x - 43, y - 16, 86, 32, 0xDE112753, 4);
					Center(m_OS.m_Home.Layout.Direction(i * 45), x, y, 21, WHITE, false, 81);
				}
			}
		}
		Path(chart, chart.m_aMeasure, tint, 5);
		if (chart.m_iMeasureMode == GRAY_MWMap.R_DYNAMIC)
		{
			foreach (int index, vector location : chart.m_aMeasure)
			{
				vector handle = chart.Project(location);
				Dot(handle[0], handle[1], 17, WHITE, 5);
				Dot(handle[0], handle[1], 13, tint, 4);
				if (chart.m_eTool == GRAY_EMWTool.PAN && handle[0] >= 0 && handle[0] <= chart.m_fRight && handle[1] > m_View.Top() && handle[1] < chart.m_fBottom)
					Zone(GRAY_EMWAction.RANGE_END, handle[0] - 36, handle[1] - 36, 72, 72, index);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RedCross(float x, float y)
	{
		Bar(x - 19, y - 19, x + 19, y + 19, 11, 0x99090000);
		Bar(x - 19, y + 19, x + 19, y - 19, 11, 0x99090000);
		Bar(x - 19, y - 19, x + 19, y + 19, 7, 0xFFFF3632);
		Bar(x - 19, y + 19, x + 19, y - 19, 7, 0xFFFF3632);
	}

	//------------------------------------------------------------------------------------------------
	protected bool ShowAnchor(GRAY_MWMap chart, GRAY_MWPoint point)
	{
		if (point == chart.m_RedX)
			return chart.m_bRedActive;
		return chart.Visible(GRAY_MWMap.L_POINTS) && chart.KindVisible(point.m_iKind);
	}

	//------------------------------------------------------------------------------------------------
	// A compass overlay follows its selected map object, including in track-up.
	protected void CompassOverlay(GRAY_MWMap chart)
	{
		vector p = chart.Project(chart.m_CompassPoint.m_vPosition);
		float x = p[0];
		float y = p[1];
		if (x < -215 || x > chart.m_fRight + 215 || y < -215 || y > chart.m_fBottom + 215)
			return;
		Dot(x, y, 163, 0x39162125);
		Dot(x, y, 164, 0xD10A1016, 8);
		Dot(x, y, 164, WHITE, 3);
		array<string> cardinal = {"N", "E", "S", "W"};
		for (int i; i < 36; i++)
		{
			float a = (10 * i - chart.Rotation()) * Math.DEG2RAD;
			float u = Math.Sin(a);
			float v = -Math.Cos(a);
			float inner = 153;
			if (i % 3 == 0)
				inner = 140;
			Bar(x + u * inner, y + v * inner, x + u * 162, y + v * 162, 4, INK);
			Bar(x + u * inner, y + v * inner, x + u * 162, y + v * 162, 2.5, WHITE);
			if (i % 9 != 0)
				continue;
			int tint = WHITE;
			if (i == 0)
				tint = 0xFFFF5952;
			vector letter = Vector(x + u * 186, y + v * 186, 0);
			m_aCardinals.Insert(letter);
			Dot(letter[0], letter[1], 22, 0xEF090E14);
			Center(cardinal[i / 9], letter[0], letter[1], 29, tint, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool TagFits(GRAY_MWMap chart, vector tag, vector other)
	{
		float x = tag[0];
		float y = tag[1];
		float half = tag[2];
		if (x - half < 4 || x + half > chart.m_fRight - 4 || y < m_View.Top() + 116 || y > chart.m_fBottom - 36)
			return false;
		float previousHalf = other[2];
		if (previousHalf > 0 && Math.AbsFloat(other[0] - x) < half + previousHalf + 6 && Math.AbsFloat(other[1] - y) < 56)
			return false;
		if (chart.m_bToolbar && x + half > chart.m_fRight - 298 && (y > chart.m_fBottom - 172 || (chart.m_bRedActive && y < m_View.Top() + 251)))
			return false;
		if (x - half < 93 && y < m_View.Top() + 351)
			return false;
		foreach (vector letter : m_aCardinals)
		{
			if (Math.AbsFloat(letter[0] - x) < half + 25 && Math.AbsFloat(letter[1] - y) < 48)
				return false;
		}
		vector p;
		if (chart.m_bLocated)
		{
			p = chart.Project(chart.m_vFix);
			if (Math.AbsFloat(p[0] - x) < half + 42 && Math.AbsFloat(p[1] - y) < 68)
				return false;
		}
		if (chart.m_bRedActive && chart.m_RedX)
		{
			p = chart.Project(chart.m_RedX.m_vPosition);
			if (Math.AbsFloat(p[0] - x) < half + 27 && Math.AbsFloat(p[1] - y) < 54)
				return false;
		}
		if (chart.Visible(GRAY_MWMap.L_POINTS))
		{
			foreach (GRAY_MWPoint marker : chart.m_aPoints)
			{
				if (!chart.KindVisible(marker.m_iKind))
					continue;
				p = chart.Project(marker.m_vPosition);
				if (Math.AbsFloat(p[0] - x) < half + 64 && y > p[1] - 88 && y < p[1] + 54)
					return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A static measurement and a live pairing can share an endpoint.
	//! Draw labels after both lines and reserve the first label's bounds.
	protected vector RangeTag(GRAY_MWMap chart, vector start, vector end, vector other, bool live)
	{
		string distance = GRAY_MWMap.Distance(vector.DistanceXZ(start, end));
		string bearing = m_OS.m_Home.Layout.Direction(GRAY_MWMap.Bearing(start, end));
		string text = distance + "  " + bearing;
		if (live)
			text = bearing + "  " + distance;
		float half = Math.Min(155, Width(text, true) * 15 + 13);
		vector mid = chart.Project((start + end) * 0.5);
		if (mid[0] < -half || mid[0] > chart.m_fRight + half)
			return vector.Zero;
		mid[0] = Math.Clamp(mid[0], half + 6, chart.m_fRight - half - 6);
		for (int attempt; attempt < 10; attempt++)
		{
			float offset = 72 + Math.Floor(attempt * 0.5) * 62;
			float x = mid[0];
			if (attempt >= 6)
			{
				// A compass rose can occupy every slot above and below
				// a short segment. Try either side of its midpoint too.
				float shift = half + 67;
				if (attempt < 8)
					shift = -shift;
				x = Math.Clamp(x + shift, half + 6, chart.m_fRight - half - 6);
				offset = 96;
			}
			if ((attempt % 2 == 0) != live)
				offset = -offset;
			vector tag = Vector(x, mid[1] + offset, half);
			if (!TagFits(chart, tag, other))
				continue;
			Box(tag[0] - half, tag[1] - 24, half * 2, 48, 0xEB071317, 8);
			Center(text, tag[0], tag[1], 30, WHITE, true, half * 2 - 14);
			return tag;
		}
		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	protected void Measurements(GRAY_MWMap chart)
	{
		bool paired = chart.m_Paired && chart.m_bLocated && ShowAnchor(chart, chart.m_Paired);
		if (paired)
		{
			vector a = chart.Project(chart.m_vFix);
			vector b = chart.Project(chart.m_Paired.m_vPosition);
			Bar(a[0], a[1], b[0], b[1], 8, 0xB4070B11);
			Bar(a[0], a[1], b[0], b[1], 4, 0xFFFF5047);
		}
		bool measured = chart.m_aMeasure.Count() == 2;
		if (measured)
			RangeObjects(chart);
		if (chart.Ring())
			return;
		vector other;
		if (measured)
			other = RangeTag(chart, chart.m_aMeasure[0], chart.m_aMeasure[1], vector.Zero, false);
		if (paired)
			RangeTag(chart, chart.m_vFix, chart.m_Paired.m_vPosition, other, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Objects(GRAY_MWMap chart)
	{
		foreach (GRAY_MWTrail trace : m_OS.m_Tak.Logbook.Trails)
		{
			if (!trace.Visible || (trace.Owner && !chart.Visible(GRAY_MWMap.L_TRACKS)))
				continue;
			array<float> vertices = {};
			foreach (int n, vector fix : trace.Points)
			{
				vector pixel = chart.Project(fix);
				vertices.Insert(pixel[0]);
				vertices.Insert(pixel[1]);
				if ((n % 4 == 0 || n == trace.Points.Count() - 1) && pixel[0] > -10 && pixel[0] < chart.m_iWidth + 10 && pixel[1] > -10 && pixel[1] < chart.m_iHeight + 10)
					Dot(pixel[0], pixel[1], 7, trace.Tint);
			}
			if (vertices.Count() >= 4)
				Stroke(vertices, 6, trace.Tint, false, 1);
		}
		if (chart.Visible(GRAY_MWMap.L_ROUTE) && !chart.m_bEditingRoute && !chart.m_aRoute.IsEmpty())
		{
			Path(chart, chart.m_aRoute, chart.m_Route.Tint(), 5 + 3 * chart.m_Route.Weight);
			RouteLabels(chart, chart.m_aRoute, chart.m_Route.Checks);
		}
		m_aCardinals.Clear();
		if (chart.m_CompassPoint && !chart.Ring() && ShowAnchor(chart, chart.m_CompassPoint))
			CompassOverlay(chart);
		if (chart.Visible(GRAY_MWMap.L_RANGE) && (chart.m_Paired || chart.m_aMeasure.Count() == 2))
			Measurements(chart);
		if (chart.m_Graphics.Visible)
		{
			foreach (GRAY_MWDrawing drawing : chart.m_Graphics.Items)
			{
				if (drawing.Visible)
					Drawing(chart, drawing.Nodes, drawing.Kind, drawing.Label);
			}
		}
		if (chart.m_eTool == GRAY_EMWTool.DRAW)
			Drawing(chart, chart.m_aDraft, chart.m_iDrawing, true);
		else if (chart.m_eTool == GRAY_EMWTool.LASSO)
			Drawing(chart, chart.m_aDraft, 2, false);
		else
			Path(chart, chart.m_aDraft, WHITE);
		if (chart.m_eTool == GRAY_EMWTool.ROUTE)
			RouteLabels(chart, chart.m_aDraft, chart.m_aDraftChecks);
		if (chart.m_bPointer)
		{
			vector dp = chart.Origin();
			if (chart.m_bPinned)
				dp = chart.Project(chart.m_vPointer);
			Crosshair(dp[0], dp[1], 43, 0xFFEEFF47);
			Dot(dp[0], dp[1], 6, RED);
		}
		if (chart.Visible(GRAY_MWMap.L_POINTS))
		{
			array<vector> pointLabels = {};
			bool hasX = chart.m_bRedActive && chart.m_RedX;
			vector cross;
			if (hasX)
				cross = chart.Project(chart.m_RedX.m_vPosition);
			foreach (int index, GRAY_MWPoint point : chart.m_aPoints)
			{
				if (!chart.KindVisible(point.m_iKind) || (chart.m_eSheet == GRAY_EMWSheet.RADIAL && point == chart.m_Selected))
					continue;
				vector p = chart.Project(point.m_vPosition);
				if (p[0] < -45 || p[0] > chart.m_iWidth + 45 || p[1] < 0 || p[1] > chart.m_iHeight)
					continue;
				if (chart.Ring() && vector.Distance(p, chart.Origin()) < 108)
					continue;
				float w = Math.Min(220, Width(point.m_sName) * 26 + 14);
				float labelY = p[1] - 43;
				if (hasX && Math.AbsFloat(cross[0] - p[0]) < w * 0.5 + 25 && Math.AbsFloat(cross[1] - labelY) < 41)
					labelY = p[1] + 43;
				bool showName = true;
				foreach (vector prev : pointLabels)
				{
					if (Math.AbsFloat(labelY - prev[1]) < 36 && Math.AbsFloat(p[0] - prev[0]) < (w + prev[2]) * 0.5)
					{
						showName = false;
						break;
					}
				}
				if (showName)
				{
					pointLabels.Insert(Vector(p[0], labelY, w));
					Box(p[0] - w / 2, labelY - 16, w, 32, 0xCB030303, 5);
					Center(point.m_sName, p[0], labelY, 25, WHITE, false, w - 8);
				}
				PointIcon(p[0], p[1], point.m_iKind, 20);
				if (point.m_bMedical)
				{
					Bar(p[0] - 9, p[1], p[0] + 9, p[1], 6, INK);
					Bar(p[0], p[1] - 9, p[0], p[1] + 9, 6, INK);
				}
				if (chart.m_eTool == GRAY_EMWTool.PAN || chart.m_eTool == GRAY_EMWTool.PIN || chart.CanLinkRange(point))
				{
					if (showName && labelY > p[1])
						MapContact(p[0], p[1], Math.Max(40, w * 0.5), 40, index + 1, 62);
					else if (showName)
						MapContact(p[0], p[1], Math.Max(40, w * 0.5), 62, index + 1);
					else
						MapContact(p[0], p[1], 40, 40, index + 1);
				}
			}
		}
		if (chart.Visible(GRAY_MWMap.L_TRACKS))
			FriendlyPositions(chart);
		bool showSelf = !chart.RingPoint() || vector.Distance(chart.Project(chart.m_vFix), chart.Origin()) > 109;
		if (chart.m_bLocated && showSelf)
		{
			vector own = chart.Project(chart.m_vFix);
			float yaw = chart.m_fHeading - chart.Rotation();
			if (m_OS.m_Tak.LocalAlert())
				Dot(own[0], own[1], 47, RED, 8);
			Arrow(own[0], own[1], yaw, 40, INK);
			Arrow(own[0], own[1], yaw, 36, WHITE);
			Arrow(own[0], own[1], yaw, 27, 0xFF13B8FC);
			if (chart.m_eTool == GRAY_EMWTool.PAN)
				MapContact(own[0], own[1], 41, 39, -1);
		}
		if (chart.m_bRedActive && chart.m_RedX && chart.m_eSheet != GRAY_EMWSheet.RED_RING)
		{
			vector mark = chart.Project(chart.m_RedX.m_vPosition);
			if (!chart.Ring() || vector.Distance(mark, chart.Origin()) > 104)
				RedCross(mark[0], mark[1]);
			if (chart.m_eTool == GRAY_EMWTool.PAN || chart.m_eTool == GRAY_EMWTool.RED_X || chart.m_eTool == GRAY_EMWTool.PIN || chart.CanLinkRange(chart.m_RedX))
				MapContact(mark[0], mark[1], 44, 44, GRAY_MWMap.RED_CONTACT);
		}
		if (m_OS.m_Home.Layout.CenterReticle && chart.m_eSheet == GRAY_EMWSheet.NONE && chart.m_eTool == GRAY_EMWTool.PAN)
		{
			vector aim = chart.Origin();
			Crosshair(aim[0], aim[1], 22, 0xDBFFFFFF);
			float cx = aim[0];
			float cy = chart.m_fBottom - 173;
			Box(cx - 112, cy - 21, 224, 42, 0xBF000000, 8);
			Center(GRAY_MWMap.Grid(chart.m_vCenter), cx, cy, 28, WHITE);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Data(GRAY_MWMap chart)
	{
		float bottom = chart.m_fBottom - 8;
		float left = m_View.Left() + 16;
		float span = 260;
		if (m_View.Landscape())
			span = Math.Min(360, chart.m_fRight - left - 320);
		float y = bottom - 17;
		if (!m_OS.m_Home.Layout.HideScale)
		{
			Stroke({left, y - 16, left, y, left + span, y, left + span, y + 15}, 7, 0xD4000000);
			Stroke({left, y - 16, left, y, left + span, y, left + span, y + 15}, 3, WHITE);
			Box(left + span * 0.5 - 56, y - 18, 112, 36, 0xE0000000, 17);
			Center(GRAY_MWMap.Distance(span * chart.m_fMetres), left + span * 0.5, y, 24, WHITE, false, 101);
		}

		float x = chart.m_fRight - 293;
		int color = 0xFF13FFFF;
		Box(x, bottom - 136, 286, 136, 0xBD000000, 14);
		Label("Callsign: " + m_OS.m_sName, x + 10, bottom - 116, 27, color, false, 0, 269);
		if (chart.m_bLocated)
		{
			Label(GRAY_MWMap.Grid(chart.m_vFix), x + 10, bottom - 84, 29, color);
			GRAY_MWLayout layout = m_OS.m_Home.Layout;
			string altitude = layout.Altitude(chart.m_vFix[1]);
			string speed = layout.Speed(chart.m_fSpeed);
			Label(altitude, x + 10, bottom - 52, 26, color, false, 0, 153);
			Label(layout.Direction(chart.m_fHeading, true), x + 275, bottom - 52, 26, color, false, 1, 115);
			Label(speed, x + 10, bottom - 20, 26, color);
			string mode = "GPS";
			if (!chart.m_bFollow)
				mode = "PAN";
			Label(mode, x + 275, bottom - 20, 26, color, false, 1);
		}
		else
			Label("Location off", x + 10, bottom - 70, 28, DIM);
		Zone(GRAY_EMWAction.SELF, x, bottom - 136, 286, 136);

		if (chart.m_bRedActive && chart.m_RedX && !chart.m_fPaneWidth && (chart.m_eTool == GRAY_EMWTool.RED_X || chart.m_eTool == GRAY_EMWTool.PAN) && !chart.m_bPointer && chart.m_eSheet == GRAY_EMWSheet.NONE)
		{
			vector pos = chart.m_RedX.m_vPosition;
			float top = m_View.Top() + 89;
			Box(x, top, 286, 132, 0xCA000000, 9);
			Label("Red X", x + 10, top + 18, 27, WHITE, true);
			Label(GRAY_MWMap.Grid(pos), x + 10, top + 50, 27, WHITE);
			Label(m_OS.m_Home.Layout.Altitude(pos[1]), x + 10, top + 81, 26, WHITE);
			if (chart.m_bLocated)
				Label(m_OS.m_Home.Layout.Direction(GRAY_MWMap.Bearing(chart.m_vFix, pos)) + "    " + GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_vFix, pos)), x + 10, top + 112, 26, WHITE, false, 0, 266);
			Zone(GRAY_EMWAction.RED_OPEN, x, top, 286, 132);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Guidance(GRAY_MWMap chart)
	{
		if (!chart.m_bLocated || (!chart.m_Destination && chart.m_iLeg < 0))
			return;
		vector end;
		string label;
		if (chart.m_Destination)
		{
			end = chart.m_Destination.m_vPosition;
			label = chart.m_Destination.m_sName;
		}
		else
		{
			end = chart.m_aRoute[chart.m_iLeg];
			label = string.Format("Route  %1 / %2", chart.m_iLeg + 1, chart.m_aRoute.Count());
		}
		float course = GRAY_MWMap.Bearing(chart.m_vFix, end);
		vector a = chart.Project(chart.m_vFix);
		vector b = chart.Project(end);
		int green = 0xFF68FF67;
		Stroke({a[0], a[1], b[0], b[1]}, 5, green, false, 1);
		if (chart.m_Destination && chart.m_Destination == chart.m_Quick)
		{
			Dot(b[0], b[1], 21, INK);
			Dot(b[0], b[1], 17, green);
			Dot(b[0], b[1], 8, INK);
		}
		float y = chart.m_fBottom - 93;
		float x = m_View.Left() + 12;
		Box(x, y - 45, 344, 89, 0xC9000000, 11);
		Label(label, x + 12, y - 20, 28, WHITE, true, 0, 270);
		Label(GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_vFix, end)) + "   " + m_OS.m_Home.Layout.Direction(course), x + 12, y + 20, 26, green, false, 0, 270);
		Bar(x + 290, y - 13, x + 316, y + 13, 4, WHITE);
		Bar(x + 316, y - 13, x + 290, y + 13, 4, WHITE);
		Zone(GRAY_EMWAction.STOP, x + 268, y - 45, 76, 89);
	}

	//------------------------------------------------------------------------------------------------
	protected void DraftKey(int action, string label, float x, float y, float w, bool active = false)
	{
		int bg = 0xF11B1B1B;
		if (active)
			bg = 0xFF798336;
		Box(x + 3, y + 2, w - 6, 75, bg, 6);
		Center(label, x + w * 0.5, y + 40, 28, WHITE, true, w - 16);
		Zone(action, x, y, w, 80);
	}

	//------------------------------------------------------------------------------------------------
	protected void RangePalette(GRAY_MWMap chart, float right, float y)
	{
		float left = right - 454;
		Box(left, y, 448, 88, 0xED101010, 6);
		Box(right - 9, y, 4, 88, SAND);
		ToolIcon(2, left + 43, y + 44, SAND);
		Zone(GRAY_EMWAction.CANCEL, left, y, 88, 88);
		for (int i; i < 4; i++)
		{
			float x = left + 132 + i * 89;
			float cy = y + 44;
			int tint = WHITE;
			if (chart.m_iRangeMode == i)
			{
				tint = ACTIVE;
				Box(x - 40, y + 82, 80, 4, tint);
			}
			if (i == GRAY_MWMap.R_CIRCLE)
			{
				Dot(x, cy, 26, tint, 3);
				Dot(x, cy, 13, tint, 3);
				Dot(x, cy, 3, tint);
			}
			else if (i == GRAY_MWMap.R_BULL)
			{
				for (int j; j < 4; j++)
				{
					float theta = j * 45 * Math.DEG2RAD;
					float u = Math.Cos(theta) * 28;
					float v = Math.Sin(theta) * 28;
					Bar(x - u, cy - v, x + u, cy + v, 5, tint);
				}
			}
			else
			{
				Dot(x - 21, cy - 21, 7, tint, 3);
				Dot(x + 21, cy + 21, 7, tint, 3);
				if (i == GRAY_MWMap.R_LINE)
					Bar(x - 16, cy - 16, x + 16, cy + 16, 4, tint);
				else
				{
					for (int k = -15; k < 16; k += 9)
						Bar(x + k, cy + k, x + k + 4, cy + k + 4, 4, tint);
				}
			}
			Zone(GRAY_EMWAction.RANGE_MODE, x - 44, y, 88, 88, i);
		}
		if (!chart.m_aDraft.IsEmpty())
			DraftKey(GRAY_EMWAction.UNDO, "Undo", left - 116, y + 4, 114);
	}

	//------------------------------------------------------------------------------------------------
	protected void Draft(GRAY_MWMap chart)
	{
		float right = m_View.Right();
		float y = m_View.Top() + 92;
		if (chart.m_eTool == GRAY_EMWTool.POINTER || (chart.m_bPointer && chart.m_bPinned && chart.m_eTool == GRAY_EMWTool.PAN))
		{
			DraftKey(GRAY_EMWAction.POINTER, "DP", right - 108, y, 100, chart.m_bPinned);
			return;
		}
		if (chart.m_eTool == GRAY_EMWTool.PAN || chart.m_eTool == GRAY_EMWTool.PIN || chart.m_eTool == GRAY_EMWTool.RED_X)
			return;
		if (chart.m_eTool == GRAY_EMWTool.RANGE)
		{
			RangePalette(chart, right, y);
			return;
		}
		DraftKey(GRAY_EMWAction.CANCEL, "Cancel", right - 126, y, 122);
		if (chart.m_eTool == GRAY_EMWTool.QUICK_NAV || chart.m_eTool == GRAY_EMWTool.CASEVAC)
		{
			string mode = "Quick Nav";
			if (chart.m_eTool == GRAY_EMWTool.CASEVAC)
				mode = "CASEVAC";
			DraftKey(GRAY_EMWAction.GRID_ENTRY, "Grid", right - 246, y, 118);
			Box(right - 465, y + 2, 216, 75, 0xD0000000, 5);
			Center(mode, right - 357, y + 40, 29, WHITE);
			return;
		}
		if (chart.m_eTool == GRAY_EMWTool.LASSO)
		{
			if (chart.m_aDraft.Count() >= 3)
				DraftKey(GRAY_EMWAction.LASSO_DONE, "End", right - 247, y, 116);
			Box(right - 460, y + 2, 210, 75, 0xD0000000, 5);
			Center("Lasso Select", right - 355, y + 40, 28, WHITE);
			return;
		}
		if (chart.m_eTool == GRAY_EMWTool.MOVE || chart.m_eTool == GRAY_EMWTool.MOVE_DRAWING || chart.m_eTool == GRAY_EMWTool.MOVE_RED)
		{
			string action = "Move point";
			vector at;
			if (chart.m_eTool == GRAY_EMWTool.MOVE_DRAWING && chart.m_Graphics.Current)
			{
				action = "Move drawing";
				at = chart.m_Graphics.Current.Center();
			}
			else if (chart.m_eTool == GRAY_EMWTool.MOVE_RED && chart.m_RedX)
			{
				action = "Move Red X";
				at = chart.m_RedX.m_vPosition;
			}
			else if (chart.m_Selected)
				at = chart.m_Selected.m_vPosition;
			else
				return;
			vector pixel = chart.Project(at);
			Crosshair(pixel[0], pixel[1], 52, RED);
			Box(right - 356, y + 2, 229, 75, 0xD0000000, 5);
			Center(action, right - 241, y + 40, 29, WHITE);
			return;
		}
		if (chart.m_eTool == GRAY_EMWTool.ELEVATION)
		{
			vector origin = chart.Origin();
			vector terrain = chart.Ground(origin);
			Crosshair(origin[0], origin[1], 40, ACTIVE);
			Box(right - 505, y + 2, 375, 75, 0xD0000000, 5);
			Center(GRAY_MWMap.Grid(terrain) + "  " + m_OS.m_Home.Layout.Altitude(terrain[1]), right - 317, y + 40, 27, WHITE, false, 361);
			return;
		}
		if (!chart.m_aDraft.IsEmpty())
			DraftKey(GRAY_EMWAction.UNDO, "Undo", right - 242, y, 114);
		if (chart.m_eTool == GRAY_EMWTool.ROUTE)
			DraftKey(GRAY_EMWAction.ROUTE_DRAW, "Draw", right - 358, y, 114, chart.m_bRouteDraw);
		if (chart.m_aDraft.Count() >= 2 && (chart.m_eTool == GRAY_EMWTool.ROUTE || chart.m_iDrawing != 2 || chart.m_aDraft.Count() >= 3))
			DraftKey(GRAY_EMWAction.FINISH, "End", right - 470, y, 110);
	}

	//------------------------------------------------------------------------------------------------
	protected void Chart()
	{
		GRAY_MWMap chart = m_OS.m_Map;
		if (!m_Atlas)
			m_Atlas = new GRAY_MWAtlas();
		chart.Layout(m_View, m_OS.m_Tak.View);
		m_Atlas.Paint(this, chart);
		Zone(GRAY_EMWAction.MAP, 0, m_View.Top(), chart.m_fRight, chart.m_fBottom - m_View.Top());
		Objects(chart);
		if (!chart.m_fPaneWidth && !chart.Ring())
			Draft(chart);
		if (chart.m_bToolbar)
		{
			Guidance(chart);
			Data(chart);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Badge(float x, float y, int count)
	{
		if (count < 1)
			return;
		string number = Math.Min(count, 99).ToString();
		Dot(x, y, 29, 0xFF080D13);
		Dot(x, y, 25, 0xFFDE303D);
		Center(number, x, y, 29, WHITE, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void PeopleIcon(float x, float y, int color)
	{
		for (int i = -1; i <= 1; i++)
		{
			if (i == 0)
				continue;
			float side = x + i * 22;
			Dot(side, y - 9, 9, color, 4);
			Stroke({side - i * 5, y + 2, side + i * 8, y + 2, side + i * 15, y + 11, side + i * 15, y + 18, side + i * 3, y + 18}, 4, color);
		}
		Dot(x, y - 14, 12, color, 4);
		Stroke({x - 18, y + 23, x - 18, y + 13, x - 10, y + 4, x + 10, y + 4, x + 18, y + 13, x + 18, y + 23}, 5, color, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void ChatIcon(float x, float y, int color)
	{
		Stroke({x - 17, y + 18, x - 27, y + 9, x - 27, y - 9, x - 18, y - 19, x + 18, y - 19, x + 27, y - 9, x + 27, y + 8, x + 18, y + 17, x - 4, y + 17, x - 20, y + 27}, 5, color, true);
		for (int i = -1; i <= 1; i++)
			Dot(x + i * 12, y, 3.5, color);
	}

	//------------------------------------------------------------------------------------------------
	protected void FriendlyPositions(GRAY_MWMap chart)
	{
		int now = GRAY_MWTak.Now();
		array<vector> labels = {};
		foreach (int key, GRAY_MWContact contact : m_OS.m_Tak.Peers)
		{
			if (contact.Hidden || !contact.Located(now))
				continue;
			vector p = chart.Project(contact.Position);
			if (p[0] < -30 || p[0] > chart.m_iWidth + 30 || p[1] < 16 || p[1] > chart.m_iHeight - 25)
				continue;
			int color = contact.Tint(now);
			float w = Math.Min(248, Width(contact.Name, true) * 33 + 20);
			bool room = true;
			foreach (vector other : labels)
			{
				if (Math.AbsFloat(other[0] - p[0]) < (w + other[2]) * 0.5 && Math.AbsFloat(other[1] - p[1]) < 47)
				{
					room = false;
					break;
				}
			}
			if (room)
			{
				labels.Insert(Vector(p[0], p[1], w));
				Box(p[0] - w / 2, p[1] - 89, w, 46, 0xF5091019, 9);
				Center(contact.Name, p[0], p[1] - 66, 33, color, true, w - 12);
			}
			if (contact.Alert(now))
				Dot(p[0], p[1], 38, RED, 8);
			Dot(p[0], p[1], 32, INK);
			Dot(p[0], p[1], 26, color);
			Arrow(p[0], p[1], contact.Heading - chart.Rotation(), 23, INK);
			if (chart.m_eTool == GRAY_EMWTool.PAN)
			{
				if (room)
					MapContact(p[0], p[1], Math.Max(44, w / 2), 91, -key - 1);
				else
					MapContact(p[0], p[1], 34, 36, -key - 1);
			}
		}
	}
}

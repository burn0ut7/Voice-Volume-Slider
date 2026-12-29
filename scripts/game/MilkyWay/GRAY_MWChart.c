//! Shared ATAK tool row, map overlays and self marker.
class GRAY_MWChart : GRAY_MWCanvas
{
	protected ref GRAY_MWAtlas m_Atlas;

	//------------------------------------------------------------------------------------------------
	protected void ToolIcon(int index, float x, float y)
	{
		switch (index)
		{
			case 0:
				for (int k = -1; k <= 1; k++)
					Box(x - 24, y + 16 * k - 3, 48, 6, WHITE, 3);
				break;
			case 1:
				Dot(x, y, 26, WHITE, 4);
				Bar(x, y, x + 17, y - 17, 5, WHITE);
				Bar(x - 23, y, x, y, 4, WHITE);
				Bar(x, y, x, y + 22, 4, WHITE);
				Dot(x, y, 6, WHITE);
				break;
			case 2:
				Bar(x - 21, y - 21, x + 21, y + 21, 14, WHITE);
				Bar(x + 21, y - 21, x - 21, y + 21, 14, WHITE);
				Bar(x - 21, y - 21, x + 21, y + 21, 6, BAR);
				Bar(x + 21, y - 21, x - 21, y + 21, 6, BAR);
				break;
			case 3:
				Dot(x - 6, y - 10, 19, WHITE, 5);
				Dot(x - 6, y - 10, 6, WHITE);
				Stroke({x - 23, y - 2, x - 6, y + 27, x + 11, y - 2}, 5, WHITE);
				Bar(x + 19, y + 4, x + 19, y + 29, 5, WHITE);
				Bar(x + 7, y + 16, x + 31, y + 16, 5, WHITE);
				break;
			case 4:
				Stroke({x - 26, y + 16, x - 8, y - 18, x + 10, y + 7, x + 27, y - 19}, 5, WHITE);
				Dot(x - 26, y + 16, 8, WHITE);
				Dot(x - 8, y - 18, 8, WHITE);
				Dot(x + 10, y + 7, 8, WHITE);
				Dot(x + 27, y - 19, 8, WHITE);
				break;
			case 5:
				Stroke({x - 28, y - 14, x, y - 30, x + 28, y - 14, x, y + 2}, 4, WHITE, true);
				Stroke({x - 28, y - 1, x, y + 15, x + 28, y - 1}, 4, WHITE);
				Stroke({x - 28, y + 12, x, y + 28, x + 28, y + 12}, 4, WHITE);
				break;
			case 6:
				for (int row = -1; row <= 1; row++)
				{
					Dot(x - 22, y + 18 * row, 5, WHITE);
					Bar(x - 8, y + 18 * row, x + 26, y + 18 * row, 5, WHITE);
				}
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Toolbar(GRAY_MWMap chart)
	{
		if (!chart.m_bToolbar)
			return;
		bool full = m_View.Landscape() && chart.m_eSheet == GRAY_EMWSheet.NONE;
		float width = 720;
		if (full)
			width = m_View.Right();
		else if (m_View.Landscape())
			width = 748;
		Box(0, 64, width, 103, 0xE5091118);
		array<int> icons = {GRAY_EMWAction.TOOLS, GRAY_EMWAction.RANGE, GRAY_EMWAction.QUICK, GRAY_EMWAction.PIN, GRAY_EMWAction.ROUTE, GRAY_EMWAction.LAYERS, GRAY_EMWAction.OBJECTS};
		foreach (int i, int action : icons)
		{
			float x = 52 + 102.6 * i;
			float hit = 102;
			if (m_View.Landscape())
			{
				hit = 98;
				x = 108 + hit * i;
			}
			if ((i == 0 && chart.m_eSheet == GRAY_EMWSheet.TOOLS) || (i == 3 && chart.m_eSheet == GRAY_EMWSheet.PINS)
				|| (i == 5 && chart.m_eSheet == GRAY_EMWSheet.LAYERS) || (i == 6 && chart.m_eSheet == GRAY_EMWSheet.OBJECTS))
				Box(x - 34, 156, 68, 6, CYAN, 3);
			ToolIcon(i, x, 115);
			Zone(action, x - hit * 0.5, 68, hit, 99);
		}

		if (chart.m_eSheet != GRAY_EMWSheet.NONE)
			return;
		if (full)
			Place(60, 0);
		Box(14, 188, 104, 113, 0xBD071216, 36);
		Center("N", 66, 210, 24, WHITE, true);
		Dot(66, 254, 33, DIM, 3);
		Arrow(66, 254, -chart.Rotation(), 28, 0xFFFF4F4D);
		Zone(GRAY_EMWAction.COMPASS, 0, 173, 130, 134);
		int tint = WHITE;
		if (chart.m_bFollow && chart.m_bLocated)
			tint = CYAN;
		Box(14, 315, 104, 101, 0xBD071216, 36);
		Crosshair(66, 365, 37, tint);
		Zone(GRAY_EMWAction.CENTER, 0, 308, 130, 116);
		if (full)
			Place(1296, -189);
		Box(16, 447, 100, 213, 0xBD071216, 48);
		Bar(42, 501, 90, 501, 6, WHITE);
		Bar(66, 477, 66, 525, 6, WHITE);
		Bar(30, 553, 101, 553, 2, DIM);
		Bar(42, 606, 90, 606, 6, WHITE);
		Zone(GRAY_EMWAction.ZOOM, 0, 432, 130, 121, 1);
		Zone(GRAY_EMWAction.ZOOM, 0, 553, 130, 121, -1);

		if (!full)
		{
			Box(602, 315, 104, 233, 0xD0091118, 35);
			Bar(622, 430, 685, 430, 2, LINE);
		}
		else
		{
			Place();
			Bar(847, 83, 847, 147, 3, LINE);
			Place(902 - 654, 115 - 371);
		}
		PeopleIcon(654, 371, WHITE);

		int tintNet = GOLD;
		if (m_OS.m_Tak.Self)
			tintNet = 0xFF6FE09A;
		else if (!m_OS.m_Tak.Enabled)
			tintNet = DIM;
		Dot(687, 404, 11, tintNet);
		Badge(683, 329, m_OS.m_Tak.Unread);
		MapKey(371, 310, 120, GRAY_EMWTakCommand.CONTACTS);
		if (full)
			Place(1016 - 654, 115 - 490);
		ChatIcon(654, 490, WHITE);
		MapKey(490, 430, 124, GRAY_EMWTakCommand.CHATS);
		if (full)
			Place(1130 - 66, 115 - 739);
		else
			Box(14, 686, 104, 105, 0xD0091118, 35);
		int radioTint = WHITE;
		if (m_OS.m_Tak.Wave.Network)
		{
			radioTint = GOLD;
			if (m_OS.m_Tak.Wave.Live() && m_OS.m_Tak.Self)
				radioTint = 0xFF6FE09A;
		}
		Mast(66, 739, radioTint);
		if (full)
		{
			Zone(GRAY_EMWAction.TAK, 12, 692, 108, 99, GRAY_EMWTakCommand.RADIO);
			Place(1244 - 654, 115 - 242);
		}
		else
		{
			Zone(GRAY_EMWAction.TAK, 0, 681, 130, 119, GRAY_EMWTakCommand.RADIO);
			Box(602, 188, 104, 109, 0xD0091118, 35);
		}
		FriendIcon(654, 242, BLUE);
		MapKey(242, 178, 126, GRAY_EMWTakCommand.BFT);
		int alerts = m_OS.m_Tak.Alerts();
		if (alerts)
		{
			if (full)
				Place(1358 - 654, 115 - 625);
			else
				Box(602, 570, 104, 107, 0xE01D0B0C, 32);
			AlertIcon(654, 625, RED);
			Badge(686, 581, alerts);
			MapKey(625, 561, 126, GRAY_EMWTakCommand.ALERTS);
		}
		Place();
	}

	//------------------------------------------------------------------------------------------------
	protected void MapKey(float centerY, float top, float height, int command)
	{
		if (m_View.Landscape())
			Zone(GRAY_EMWAction.TAK, 600, centerY - 47, 108, 99, command);
		else
			Zone(GRAY_EMWAction.TAK, 590, top, 130, height, command);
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
				Dot(x, y, r, GOLD);
				Dot(x, y, r, INK, 4);
				Center("?", x, y, 32, INK, true);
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
	protected void Path(GRAY_MWMap chart, array<vector> path, int color)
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
			Stroke(vertices, 12, 0xD10C1925);
			Stroke(vertices, 7, color);
		}
		for (int i; i < vertices.Count(); i += 2)
		{
			Dot(vertices[i], vertices[i + 1], 13, INK);
			Dot(vertices[i], vertices[i + 1], 9, color);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void MapContact(float x, float y, float halfWidth, float up, int index)
	{
		float left = Math.Max(0, x - halfWidth);
		float top = Math.Max(68, y - up);
		float right = Math.Min(m_View.Right(), x + halfWidth);
		float end = Math.Min(m_View.Bottom(), y + 44);
		if (right - left > 16 && end - top > 16)
			Zone(GRAY_EMWAction.MAP, left, top, right - left, end - top, index);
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
		if (chart.Visible(GRAY_MWMap.L_ROUTE))
			Path(chart, chart.m_aRoute, 0xFFFF9539);
		if (chart.Visible(GRAY_MWMap.L_RANGE) && chart.m_aMeasure.Count() == 2)
		{
			Path(chart, chart.m_aMeasure, GOLD);
			vector a = chart.m_aMeasure[0];
			vector b = chart.m_aMeasure[1];
			vector mid = chart.Project((a + b) * 0.5);
			float labelY = mid[1] - 59;
			vector self = chart.Project(chart.m_vFix);
			if (chart.m_bLocated && Math.AbsFloat(self[0] - mid[0]) < 190 && Math.AbsFloat(self[1] - labelY) < 83)
				labelY = mid[1] + 74;
			if (chart.m_eSheet != GRAY_EMWSheet.RADIAL)
			{
				Box(mid[0] - 149, labelY - 27, 298, 55, 0xEB071317, 11);
				Center(GRAY_MWMap.Distance(vector.DistanceXZ(a, b)) + "  " + GRAY_MWMap.Degrees(GRAY_MWMap.Bearing(a, b)), mid[0], labelY, 32, GOLD, true, 280);
			}
		}
		Path(chart, chart.m_aDraft, WHITE);
		if (chart.Visible(GRAY_MWMap.L_POINTS))
		{
			foreach (int index, GRAY_MWPoint point : chart.m_aPoints)
			{
				if (chart.m_eSheet == GRAY_EMWSheet.RADIAL && point == chart.m_Selected)
					continue;
				vector p = chart.Project(point.m_vPosition);
				if (p[0] < -45 || p[0] > chart.m_iWidth + 45 || p[1] < 0 || p[1] > chart.m_iHeight)
					continue;
				float w = Math.Min(246, Width(point.m_sName) * 34 + 24);
				Box(p[0] - w / 2, p[1] - 82, w, 46, 0xE408111B, 9);
				Center(point.m_sName, p[0], p[1] - 59, 32, WHITE, true, w - 14);
				PointIcon(p[0], p[1], point.m_iKind, 24);
				if (chart.m_eTool == GRAY_EMWTool.PAN)
					MapContact(p[0], p[1], Math.Max(44, w * 0.5), 86, index + 1);
			}
		}
		if (chart.Visible(GRAY_MWMap.L_TRACKS))
			FriendlyPositions(chart);
		if (chart.m_bLocated)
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
		if (!chart.m_bFollow && chart.m_eSheet == GRAY_EMWSheet.NONE)
		{
			vector aim = chart.Origin();
			Crosshair(aim[0], aim[1], 22, 0xDBFFFFFF);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Data(GRAY_MWMap chart)
	{
		float meters = chart.m_fMetres * 140;
		float unit = Math.Pow(10, Math.Floor(Math.Log10(meters)));
		float step = unit;
		if (meters >= unit * 5)
			step = unit * 5;
		else if (meters >= unit * 2)
			step = unit * 2;
		float base = 43 + step / chart.m_fMetres;
		if (m_View.Landscape())
			Place(48, -744);
		Box(22, 1342, 218, 98, 0xC5091418, 12);
		Stroke({43, 1362, 43, 1380, base, 1380, base, 1362}, 4, WHITE);
		Label(GRAY_MWMap.Distance(step), 43, 1408, 31, WHITE, true);
		if (m_View.Landscape())
			Place(704, -752);
		Box(318, 1284, 402, 174, 0xF4091219, 10);
		Label(m_OS.m_sName, 341, 1316, 37, CYAN, true, 0, 345);
		if (chart.m_bLocated)
		{
			Label(GRAY_MWMap.Grid(chart.m_vFix), 341, 1371, 37, CYAN, true);
			Label(Math.Round(chart.m_vFix[1]).ToString() + " m", 335, 1420, 30, CYAN, false, 0, 110);
			Label(Math.Round(chart.m_fSpeed).ToString() + " km/h", 450, 1420, 30, CYAN, false, 0, 120);
			Label(GRAY_MWMap.Degrees(chart.m_fHeading), 697, 1420, 28, CYAN, true, 1, 116);
		}
		else
			Label("Location off", 341, 1387, 38, DIM);
		Zone(GRAY_EMWAction.SELF, 318, 1284, 402, 174);
		Place();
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
		Stroke({a[0], a[1], b[0], b[1]}, 7, CYAN, false, 1);
		if (m_View.Landscape())
			Place(305, 0);
		Box(150, 184, 552, 125, 0xEA0B161E, 16);
		Arrow(204, 246, course - chart.Rotation(), 34, CYAN);
		Label(label, 255, 217, 36, WHITE, true, 0, 317);
		Label(GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_vFix, end)) + "   " + GRAY_MWMap.Degrees(course), 255, 271, 34, CYAN, true, 0, 340);
		Bar(619, 226, 659, 266, 5, WHITE);
		Bar(659, 226, 619, 266, 5, WHITE);
		Zone(GRAY_EMWAction.STOP, 581, 184, 127, 125);
		Place();
	}

	//------------------------------------------------------------------------------------------------
	protected void Draft(GRAY_MWMap chart)
	{
		Box(0, 65, m_View.Right(), 125, 0xF709141D);
		if (m_View.Landscape())
			Place(28, 0);
		string title = "Move point";
		if (chart.m_eTool == GRAY_EMWTool.PIN)
			title = "Drop point";
		if (chart.m_eTool == GRAY_EMWTool.RANGE)
		{
			title = "Start point";
			if (!chart.m_aDraft.IsEmpty())
				title = "End point";
		}
		if (chart.m_eTool == GRAY_EMWTool.ROUTE)
			title = string.Format("Route   %1", chart.m_aDraft.Count());
		Label(title, 35, 127, 40, WHITE, true, 0, 352);
		if (m_View.Landscape())
			Place(707, 0);
		if (!chart.m_aDraft.IsEmpty())
			Button(GRAY_EMWAction.UNDO, "Undo", 374, 83, 141);
		Button(GRAY_EMWAction.CANCEL, "Cancel", 530, 83, 172);
		if (chart.m_eTool == GRAY_EMWTool.ROUTE && chart.m_aDraft.Count() >= 2)
		{
			if (m_View.Landscape())
				Place(360, -738);
			Box(0, 1320, 720, 138, PANEL);
			Label(GRAY_MWMap.Distance(GRAY_MWMap.Length(chart.m_aDraft)), 50, 1389, 39, GOLD);
			Button(GRAY_EMWAction.FINISH, "Save route", 365, 1345, 319, 0, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Chart()
	{
		GRAY_MWMap chart = m_OS.m_Map;
		if (!m_Atlas)
			m_Atlas = new GRAY_MWAtlas();
		m_Atlas.Paint(this, chart);
		Zone(GRAY_EMWAction.MAP, 0, 68, m_View.Right(), m_View.Bottom() - 68);
		Objects(chart);
		if (chart.m_eTool == GRAY_EMWTool.PAN && chart.m_eSheet == GRAY_EMWSheet.NONE)
			Guidance(chart);
		if (chart.m_eSheet != GRAY_EMWSheet.NONE)
			return;
		if (chart.m_eTool != GRAY_EMWTool.PAN)
			Draft(chart);
		else
		{
			Toolbar(chart);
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

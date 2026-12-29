class GRAY_MWFieldScreen : GRAY_MWCommsScreen
{
	//------------------------------------------------------------------------------------------------
	protected void SheetBase(float y)
	{
		if (m_View.Landscape())
		{
			Box(0, 0, 1440, 720, 0x7C030910);
			m_aAreas.Clear();
			Zone(GRAY_EMWAction.BACK, 0, 0, 1560, 720);
			Box(748, 64, 692, 656, INK);
			Zone(GRAY_EMWAction.NONE, 748, 64, 692, 656);
			Toolbar(m_OS.m_Map);
			Column(0, y, y + 159, 182, 330);
			return;
		}
		Box(0, 0, 720, 1560, 0x5A030910);
		m_aAreas.Clear();
		Zone(GRAY_EMWAction.BACK, 0, 0, 720, 1560);
		Toolbar(m_OS.m_Map);
		Box(0, y, 720, 1560 - y, 0xFF121B24, 33);
		Zone(GRAY_EMWAction.NONE, 0, y, 720, 1560 - y);
	}

	//------------------------------------------------------------------------------------------------
	protected void SheetHeading(string title, float y)
	{
		Box(0, y, 720, 159, 0xFF121B24, 33);
		Box(273, y + 18, 174, 7, LINE, 4);
		Label(title, 43, y + 91, 47, WHITE, true, 0, 505);
		Bar(614, y + 72, 650, y + 108, 5, DIM);
		Bar(650, y + 72, 614, y + 108, 5, DIM);
		Zone(GRAY_EMWAction.BACK, 566, y + 32, 139, 116);
		Box(44, y + 157, 632, 2, LINE);
	}

	//------------------------------------------------------------------------------------------------
	protected void Sheet(string title, float y)
	{
		SheetBase(y);
		SheetHeading(title, y);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tools()
	{
		SheetBase(230);
		array<string> names = {"Point dropper", "Quick mark", "Range & bearing", "Routes", "Map layers", "Overlay manager", "Self marker", "Center on self", "Compass", "Notes", "Contacts", "Messages", "My profile", "Track history", "Alert", "Blue Force Tracker", "Radio Controls"};
		float shift = BeginList(GRAY_EMWList.TOOLS, 389, 427 + 140 * names.Count());
		array<int> action = {GRAY_EMWAction.PIN, GRAY_EMWAction.QUICK, GRAY_EMWAction.RANGE, GRAY_EMWAction.ROUTE, GRAY_EMWAction.LAYERS, GRAY_EMWAction.OBJECTS, GRAY_EMWAction.SELF, GRAY_EMWAction.CENTER, GRAY_EMWAction.LAUNCH, GRAY_EMWAction.LAUNCH, GRAY_EMWAction.TAK, GRAY_EMWAction.TAK, GRAY_EMWAction.TAK, GRAY_EMWAction.TAK, GRAY_EMWAction.TAK, GRAY_EMWAction.TAK, GRAY_EMWAction.TAK};
		array<int> indices = {3, 2, 1, 4, 5, 6};
		foreach (int i, string title : names)
		{
			float y = 477 + 140 * i - shift;
			if (!InList(y))
				continue;
			int value;
			if (i < 6)
				ToolIcon(indices[i], 81, y);
			else if (i == 6)
				Arrow(81, y, 0, 30, CYAN);
			else if (i == 7)
				Crosshair(81, y, 35, WHITE);
			else if (i == 8)
			{
				value = GRAY_EMWApp.COMPASS;
				Dot(81, y, 28, WHITE, 4);
				Arrow(81, y, 23, 19, RED);
			}
			else if (i == 10)
			{
				PeopleIcon(82, y, WHITE);
				value = GRAY_EMWTakCommand.CONTACTS;
			}
			else if (i == 11)
			{
				ChatIcon(82, y, WHITE);
				value = GRAY_EMWTakCommand.CHATS;
			}
			else if (i == 12)
			{
				Dot(82, y, 28, GRAY_MWTak.TeamTint(m_OS.m_Tak.Team));
				value = GRAY_EMWTakCommand.PROFILE;
			}
			else if (i == 13)
			{
				TrackIcon(82, y, WHITE);
				value = GRAY_EMWTakCommand.TRAILS;
			}
			else if (i == 15)
			{
				FriendIcon(82, y, BLUE);
				value = GRAY_EMWTakCommand.BFT;
			}
			else if (i == 16)
			{
				Mast(82, y, WHITE);
				value = GRAY_EMWTakCommand.RADIO;
			}
			else if (i == 14)
			{
				AlertIcon(82, y, RED);
				value = GRAY_EMWTakCommand.ALERTS;
			}
			else
			{
				value = GRAY_EMWApp.NOTES;
				Box(59, y - 28, 44, 56, WHITE, 5);
				for (int l; l < 3; l++)
					Box(67, y - 16 + 12 * l, 28, 4, INK);
			}
			Label(title, 158, y, 40);
			Stroke({625, y - 14, 641, y, 625, y + 14}, 4, DIM);
			Box(153, y + 67, 511, 2, LINE);
			Zone(action[i], 0, y - 70, 720, 140, value);
		}
		EndList();
		SheetHeading("Tools", 230);
	}

	//------------------------------------------------------------------------------------------------
	protected void Types()
	{
		Sheet("Point dropper", 592);
		Column(1, 764, 1416);
		array<string> names = {"Friendly", "Neutral", "Hostile", "Unknown"};
		foreach (int i, string title : names)
		{
			float y = 842 + i * 157;
			PointIcon(110, y, i, 34);
			Label(title, 200, y, 43);
			Box(194, y + 76, 462, 2, LINE);
			Zone(GRAY_EMWAction.KIND, 20, y - 74, 680, 148, i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Layers(GRAY_MWMap chart)
	{
		SheetBase(403);
		float shift = BeginList(GRAY_EMWList.LAYERS, 562, 1730);
		array<string> names = {"Satellite imagery", "Grid", "Place names", "Roads", "Points", "Route", "Range & bearing", "Blue Force Tracking"};
		foreach (int i, string title : names)
		{
			float y = 641 + 143 * i - shift;
			if (!InList(y))
				continue;
			if (i == GRAY_MWMap.L_RASTER && !chart.m_bRaster)
			{
				Label("Terrain relief", 46, y, 40);
				Label("Local", 656, y, 34, DIM, false, 1);
			}
			else
				Row(GRAY_EMWAction.LAYER, title, y, i, "", chart.Visible(i));
		}
		EndList();
		SheetHeading("Map layers", 403);
	}

	//------------------------------------------------------------------------------------------------
	protected void List(GRAY_MWMap chart)
	{
		SheetBase(171);
		float shift = BeginList(GRAY_EMWList.POINTS, 330, 745 + chart.m_aPoints.Count() * 126) - 55;
		if (InList(352 - shift))
		{
			if (chart.m_aRoute.IsEmpty())
				Row(GRAY_EMWAction.ROUTE, "New route", 352 - shift);
			else
			{
				Button(GRAY_EMWAction.TARGET, "Navigate", 35, 308 - shift, 218);
				TakButton(GRAY_EMWTakCommand.SHARE_ROUTE, "Send", 269, 308 - shift, 183);
				Button(GRAY_EMWAction.CLEAR, "Clear", 474, 308 - shift, 192, GRAY_MWMap.L_ROUTE, false, RED);
			}
		}
		if (InList(479 - shift))
		{
			if (chart.m_aMeasure.IsEmpty())
				Row(GRAY_EMWAction.RANGE, "Range & bearing", 479 - shift);
			else
			{
				Label("Range   " + GRAY_MWMap.Distance(GRAY_MWMap.Length(chart.m_aMeasure)), 46, 479 - shift, 34);
				Button(GRAY_EMWAction.CLEAR, "Clear", 474, 435 - shift, 192, GRAY_MWMap.L_RANGE, false, RED);
			}
		}
		if (InList(604 - shift))
			Label("POINTS    " + chart.m_aPoints.Count(), 46, 604 - shift, 32, DIM, true);
		if (chart.m_aPoints.IsEmpty())
			Button(GRAY_EMWAction.PIN, "Drop point", 187, 794, 346, 0, true);

		foreach (int i, GRAY_MWPoint point : chart.m_aPoints)
		{
			float y = 720 + 126 * i - shift;
			if (!InList(y))
				continue;
			PointIcon(80, y, point.m_iKind, 24);
			Label(point.m_sName, 142, y - 20, 38, WHITE, true, 0, 450);
			Label(GRAY_MWMap.Grid(point.m_vPosition), 142, y + 26, 32, DIM);
			Stroke({632, y - 13, 645, y, 632, y + 13}, 4, DIM);
			Box(142, y + 61, 521, 2, LINE);
			Zone(GRAY_EMWAction.SELECT, 0, y - 63, 720, 126, i);
		}
		EndList();
		SheetHeading("Overlay manager", 171);
	}

	//------------------------------------------------------------------------------------------------
	protected void Radial(GRAY_MWMap chart)
	{
		m_aAreas.Clear();
		Zone(GRAY_EMWAction.BACK, 0, 0, m_View.Width(), m_View.Height());
		if (m_View.Landscape())
		{
			vector pos = chart.Origin();
			Place(pos[0] - 306, pos[1] - 667.25, 0.85);
		}
		else
			Toolbar(m_OS.m_Map);
		Dot(360, 785, 260, 0xFC071019);
		Dot(360, 785, 252, 0xBCF8FAFB, 3);
		Dot(360, 785, 105, 0xFF111B23);
		Dot(360, 785, 106, DIM, 3);
		for (int i; i < 4; i++)
		{
			float a = (45 + i * 90) * Math.DEG2RAD;
			float u = Math.Cos(a);
			float v = Math.Sin(a);
			Bar(360 + u * 107, 785 + v * 107, 360 + u * 252, 785 + v * 252, 3, DIM);
		}
		PointIcon(360, 783, chart.m_Selected.m_iKind, 29);
		Center("Details", 360, 609, 36, WHITE, true);
		Center("Move", 182, 785, 35, WHITE, true);
		Center("Go to", 537, 785, 35, CYAN, true);
		Center("Delete", 360, 953, 35, RED, true);
		int start = m_aAreas.Count();
		Zone(GRAY_EMWAction.DETAILS, 266, 561, 188, 96);
		Zone(GRAY_EMWAction.MOVE, 112, 732, 140, 106);
		Zone(GRAY_EMWAction.NAVIGATE, 467, 732, 140, 106);
		Zone(GRAY_EMWAction.REMOVE, 266, 905, 188, 96);
		for (int index = start; index < m_aAreas.Count(); index++)
			m_aAreas[index].m_bSector = true;
		Box(134, 417, 452, 86, 0xF10D171F, 23);
		Center(chart.m_Selected.m_sName, 360, 460, 40, WHITE, true, 423);
		Zone(GRAY_EMWAction.DETAILS, 134, 417, 452, 86);
		Zone(GRAY_EMWAction.DETAILS, 257, 682, 206, 206, -1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Detail(GRAY_MWMap chart)
	{
		GRAY_MWPoint point = chart.m_Selected;
		Sheet(point.m_sName, 554);
		Column(0, 718, 1025, 334, 642);
		if (m_View.Landscape())
			Box(0, 718, 720, 307, PANEL, 22);
		PointIcon(92, 823, point.m_iKind, 29);
		Label(GRAY_MWMap.Grid(point.m_vPosition), 162, 797, 42, CYAN, true);
		Label(Math.Round(point.m_vPosition[1]).ToString() + " m  MSL", 162, 852, 35, DIM);
		if (chart.m_bLocated)
		{
			string range = GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_vFix, point.m_vPosition));
			Label(range + "   " + GRAY_MWMap.Degrees(GRAY_MWMap.Bearing(chart.m_vFix, point.m_vPosition)), 162, 918, 38, WHITE);
		}

		Column(1, 865, 1519);
		Row(GRAY_EMWAction.RENAME, "Rename", 1040);
		Row(GRAY_EMWAction.MOVE, "Move", 1164);
		Button(GRAY_EMWAction.REMOVE, "Delete", 33, 1307, 201, 0, false, RED);
		TakButton(GRAY_EMWTakCommand.SHARE_POINT, "Send", 251, 1307, 190);
		Button(GRAY_EMWAction.NAVIGATE, "Go to", 459, 1307, 221, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void SelfPanel(GRAY_MWMap chart)
	{
		Sheet("Self marker", 471);
		Column(1, 646, 1051, 106, 487);
		Row(GRAY_EMWAction.TAK, "My profile", 715, GRAY_EMWTakCommand.PROFILE, m_OS.m_Tak.Status);
		Row(GRAY_EMWAction.CALLSIGN, "Callsign", 849, 0, m_OS.m_sName);
		Row(GRAY_EMWAction.GPS, "Location", 978, 0, "", m_OS.m_bGPS);
		if (!chart.m_bLocated)
			return;
		Column(0, 1058, 1296, 366, 590);
		if (m_View.Landscape())
			Box(0, 1058, 720, 238, PANEL, 22);
		Center(GRAY_MWMap.Grid(chart.m_vFix), 360, 1131, 52, CYAN, true);
		Center(Math.Round(chart.m_vFix[1]).ToString() + " m  MSL     " + GRAY_MWMap.Degrees(chart.m_fHeading), 360, 1210, 39, DIM);
		Column(1, 1294, 1412, 534, 664);
		Button(GRAY_EMWAction.CENTER, "Center on self", 148, 1307, 424, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Field()
	{
		if (m_OS.m_Tak.View != GRAY_EMWTakView.MAP)
		{
			Communications();
			return;
		}
		Chart();
		GRAY_MWMap chart = m_OS.m_Map;
		switch (chart.m_eSheet)
		{
			case GRAY_EMWSheet.TOOLS: Tools(); break;
			case GRAY_EMWSheet.PINS: Types(); break;
			case GRAY_EMWSheet.LAYERS: Layers(chart); break;
			case GRAY_EMWSheet.OBJECTS: List(chart); break;
			case GRAY_EMWSheet.RADIAL: Radial(chart); break;
			case GRAY_EMWSheet.DETAIL: Detail(chart); break;
			case GRAY_EMWSheet.SELF: SelfPanel(chart); break;
			case GRAY_EMWSheet.REMOVE:
				Sheet("Delete point?", 917);
				Column(1, 930, 1511);
				Center(chart.m_Selected.m_sName, 360, 1160, 46, WHITE, true, 620);
				Button(GRAY_EMWAction.BACK, "Cancel", 39, 1290, 291);
				Button(GRAY_EMWAction.CONFIRM, "Delete", 380, 1290, 291, 0, false, RED);
				break;
		}
	}
}

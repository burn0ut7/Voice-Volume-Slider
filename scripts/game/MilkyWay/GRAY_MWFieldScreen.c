class GRAY_MWFieldScreen : GRAY_MWMarkerMenu
{
	protected void Radial(GRAY_MWMap chart)
	{
		bool own = chart.m_eSheet == GRAY_EMWSheet.SELF_RING;
		bool red = chart.m_eSheet == GRAY_EMWSheet.RED_RING;
		if (m_View.Mounted() || (!own && !chart.RingPoint()))
			return;
		m_aAreas.Clear();
		Zone(GRAY_EMWAction.BACK, 0, 0, m_View.Width(), m_View.Height());
		vector center = chart.Origin();
		float scale = 0.95;
		if (m_View.Landscape())
			scale = 0.78;
		Place(center[0], center[1], scale);
		MenuArc(0, 360, 105, 224, 0xEB100E0C);
		array<int> actions = {GRAY_EMWAction.RENAME, GRAY_EMWAction.SYMBOL, GRAY_EMWAction.NAVIGATE, GRAY_EMWAction.DETAILS, GRAY_EMWAction.REMOVE, GRAY_EMWAction.TAK, GRAY_EMWAction.MOVE, GRAY_EMWAction.MEASURE_POINT};
		if (red)
			actions = {GRAY_EMWAction.MARK_FINE, GRAY_EMWAction.MARK_LINE, GRAY_EMWAction.RED_NAV, GRAY_EMWAction.RED_PLACE, GRAY_EMWAction.RED_CLEAR, GRAY_EMWAction.MARK_POLAR, GRAY_EMWAction.MARK_PAIR, GRAY_EMWAction.MARK_COMPASS};
		else if (own)
		{
			actions[0] = GRAY_EMWAction.CALLSIGN;
			actions[1] = GRAY_EMWAction.TAK;
			actions[2] = GRAY_EMWAction.FIX_MODE;
			actions[3] = GRAY_EMWAction.SELF;
			actions[4] = GRAY_EMWAction.TAK;
			actions[6] = GRAY_EMWAction.QUICK_NAV;
			actions[7] = GRAY_EMWAction.RANGE;
		}
		foreach (int i, int action : actions)
		{
			float angle = i * 45 * Math.DEG2RAD;
			float x = Math.Sin(angle) * 163;
			float y = -Math.Cos(angle) * 163;
			int value = 0;
			if (red)
			{
				if (action == GRAY_EMWAction.RED_PLACE)
					value = -1;
				MarkIcon(chart, action, value, x, y);
			}
			else switch (i)
			{
				case 0: Pencil(x, y); break;
				case 1:
					GearIcon(x, y);
					if (own)
						value = GRAY_EMWTakCommand.PROFILE;
					break;
				case 2:
					if (own && !chart.m_bTrackUp)
						value = 1;
					Dot(x, y, 30, SAND, 3);
					Arrow(x, y, 30, 24, SAND);
					break;
				case 3:
					ToolIcon(6, x, y, SAND);
					break;
				case 4:
					if (own)
					{
						TrackIcon(x, y, SAND);
						value = GRAY_EMWTakCommand.TRAILS;
					}
					else
						Bin(x, y);
					break;
				case 5:
					Stroke({x - 29, y - 3, x + 26, y - 23, x + 8, y + 27, x - 2, y + 4}, 4, SAND, true);
					Bar(x - 2, y + 4, x + 26, y - 23, 4, SAND);
					value = GRAY_EMWTakCommand.SHARE_POINT;
					if (own)
						value = GRAY_EMWTakCommand.MY_POSITION;
					break;
				case 6:
					if (own)
					{
						Crosshair(x, y, 29, SAND);
						break;
					}
					MarkIcon(chart, action, value, x, y);
					break;
				case 7:
					if (own)
						value = 1;
					Bar(x - 21, y + 21, x + 21, y - 21, 4, SAND);
					Dot(x - 21, y + 21, 7, SAND);
					Dot(x + 21, y - 21, 7, SAND);
					break;
			}
			Zone(action, x - 46, y - 46, 92, 92, value);
			m_aAreas[m_aAreas.Count() - 1].m_iSector = i;
		}
		string title = m_OS.m_sName;
		vector pos = chart.m_vFix;
		if (own)
			Zone(GRAY_EMWAction.SELF, -103, -103, 206, 206, -1);
		else if (red)
		{
			BranchControl(chart, 0, GRAY_EMWBranch.ADJUST);
			BranchControl(chart, 3, GRAY_EMWBranch.PLACE);
			BranchControl(chart, 6, GRAY_EMWBranch.PAIR);
			title = "Red X";
			pos = chart.m_RedX.m_vPosition;
			RedCross(0, 0);
			Box(-51, 32, 102, 36, 0xDC000000, 5);
			Center(title, 0, 50, 27, EXPAND_INK, true);
			Zone(GRAY_EMWAction.BACK, -103, -103, 206, 206, -1);
		}
		else
		{
			BranchControl(chart, 3, GRAY_EMWBranch.INFO);
			BranchControl(chart, 6, GRAY_EMWBranch.ADJUST);
			BranchControl(chart, 7, GRAY_EMWBranch.PAIR);
			title = chart.m_Selected.m_sName;
			pos = chart.m_Selected.m_vPosition;
			PointIcon(0, 0, chart.m_Selected.m_iKind, 26);
			Box(-96, -76, 192, 35, 0xDC000000, 4);
			Center(title, 0, -59, 28, WHITE, false, 178);
			Zone(GRAY_EMWAction.DETAILS, -103, -103, 206, 206, -1);
		}
		m_aAreas[m_aAreas.Count() - 1].m_bHub = true;
		Place();
		float left = chart.m_fRight - 287;
		Box(left, 163, 282, 110, 0xCA000000, 9);
		Label(title, left + 10, 183, 27, WHITE, true, 0, 264);
		Label(GRAY_MWMap.Grid(pos), left + 10, 219, 26);
		Label(m_OS.m_Home.Layout.Altitude(pos[1]), left + 10, 252, 26);
	}

	//------------------------------------------------------------------------------------------------
	protected void PointDistance(GRAY_MWMap chart, vector pos, float y)
	{
		Label("From You", 12, y + 18, 25, ACTIVE);
		Box(0, y + 39, 720, 144, HEADER);
		if (chart.m_bLocated)
		{
			float range = vector.DistanceXZ(chart.m_vFix, pos);
			float bearing = GRAY_MWMap.Bearing(chart.m_vFix, pos);
			Label("R", 23, y + 74, 25, ACTIVE);
			Center(GRAY_MWMap.Distance(range), 170, y + 74, 30, WHITE, false, 198);
			Center(Math.Round(range * 3.28084).ToString() + " ft", 369, y + 74, 30, WHITE, false, 191);
			Center((range / 1852).ToString(0, 2) + " NM", 573, y + 74, 30, WHITE, false, 193);
			Box(0, y + 108, 720, 2, RULE);
			Label("B", 23, y + 144, 25, ACTIVE);
			Center(m_OS.m_Home.Layout.Direction(bearing), 219, y + 144, 32);
			Center(Math.Round(bearing * 6400 / 360).ToString() + " mils", 501, y + 144, 32);
		}
		else
			Center("Location off", 360, y + 108, 32, DIM);
	}

	//------------------------------------------------------------------------------------------------
	protected void PointRemarks(GRAY_MWPoint point, float y)
	{
		Label("Remarks", 12, y + 443, 26, ACTIVE);
		Box(8, y + 465, 658, 173, HEADER, 5);
		Pencil(620, y + 550);
		int start;
		string text = point.m_sRemarks;
		if (text.IsEmpty())
			Label("Add remarks", 22, y + 499, 30, DIM);
		for (int row; row < 5 && start < text.Length(); row++)
		{
			int end = LineEnd(text, start, 550.0 / 28, 12);
			Label(text.Substring(start, end - start), 22, y + 486 + row * 32, 28, WHITE, false, 0, 550);
			start = end;
		}
		Zone(GRAY_EMWAction.POINT_REMARKS, 8, y + 461, 658, 181);
	}

	//------------------------------------------------------------------------------------------------
	protected void Detail(GRAY_MWMap chart)
	{
		GRAY_MWPoint point = chart.m_Selected;
		if (!point)
			return;
		vector pos = point.m_vPosition;
		float y = Rows(GRAY_EMWList.DETAIL, 211, 730, 97);
		if (InList(y + 92, 92))
			PointDistance(chart, pos, y);
		if (InList(y + 300, 109))
		{
			Label("Type", 12, y + 210, 26, ACTIVE);
			string kind = "Ground";
			if (point.m_bMedical)
				kind = "CASEVAC";
			Cell(GRAY_EMWAction.SYMBOL, Affiliation(point.m_iKind) + "  /  " + kind, 6, y + 231, 660);
			Cell(GRAY_EMWAction.MOVE, "Move", 6, y + 326, 322);
			Cell(GRAY_EMWAction.REMOVE, "Delete", 341, y + 326, 324);
		}
		if (InList(y + 536, 106))
			PointRemarks(point, y);
		if (InList(y + 690, 40))
		{
			string source = "Local";
			if (point.m_bReceived)
				source = "Received";
			Label("Source", 12, y + 667, 26, ACTIVE);
			Label(source, 17, y + 704, 32);
		}
		EndRows();
		Box(0, 0, 720, 211, DARK);
		PointIcon(48, 46, point.m_iKind, 33);
		Label(point.m_sName, 106, 47, 38, WHITE, false, 0, 479);
		Zone(GRAY_EMWAction.RENAME, 0, 0, 598, 88);
		Bar(648, 27, 686, 65, 4, SAND);
		Bar(648, 65, 686, 27, 4, SAND);
		Zone(GRAY_EMWAction.CANCEL, 610, 0, 110, 88);
		Label("Coordinate", 12, 103, 25, ACTIVE);
		Label("Elevation", 354, 103, 25, ACTIVE);
		Box(8, 124, 331, 80, HEADER, 4);
		Box(347, 124, 253, 80, HEADER, 4);
		Center(GRAY_MWMap.Grid(pos), 173, 164, 32, WHITE, true, 317);
		Center(m_OS.m_Home.Layout.Altitude(pos[1]), 473, 164, 30, WHITE, true, 241);
		Zone(GRAY_EMWAction.MARK_GRID, 4, 121, 339, 87);
		Zone(GRAY_EMWAction.POINT_HEIGHT, 343, 121, 260, 87);
		Crosshair(659, 164, 33, WHITE);
		Zone(GRAY_EMWAction.CENTER_POINT, 603, 121, 113, 87);
		Cell(GRAY_EMWAction.TAK, "Send", 0, m_fPaneEnd - 91, 240, GRAY_EMWTakCommand.SHARE_POINT);
		Cell(GRAY_EMWAction.RENAME, "Rename", 240, m_fPaneEnd - 91, 240);
		Cell(GRAY_EMWAction.NAVIGATE, "Go To", 480, m_fPaneEnd - 91, 240);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearContent(GRAY_MWMap chart)
	{
		array<string> labels = {"Markers", "Routes", "Range & Bearing", "Drawing Objects", "Saved views"};
		float y = m_fHead;
		if (chart.m_eSheet == GRAY_EMWSheet.ERASE_MAP)
		{
			Heading("Delete Items", 601, true);
			foreach (int i, string name : labels)
			{
				int flag = 1 << i;
				Cell(GRAY_EMWAction.CLEAR_GROUP, name, 13, y + 2, 694, flag, (chart.m_iClearGroups & flag) != 0, 70);
				y += 71;
			}
			if (chart.m_iClearGroups)
				Cell(GRAY_EMWAction.CLEAR_CONTENT, "Review selection", 13, m_fPaneEnd - 90, 694);
			return;
		}
		Heading("Clear Content");
		Label("Erase local map items", 24, y + 43, 36, RED, true);
		string selected;
		foreach (int k, string item : labels)
		{
			if (!(chart.m_iClearGroups & (1 << k)))
				continue;
			if (!selected.IsEmpty())
				selected += " / ";
			selected += item;
		}
		Label(selected, 24, y + 96, 27, WHITE, false, 0, 669);
		Box(16, y + 136, 684, 2, RULE);
		Label("Lock both switches to enable Clear", 24, y + 173, 31, SAND);
		for (int j; j < 2; j++)
		{
			int toggle = 1 << j;
			float top = y + 213 + j * 73;
			Box(22, top, 268, 62, HEADER);
			float left = 22;
			string status = "OFF";
			int bg = 0xFF414141;
			if (chart.m_iClearLocks & toggle)
			{
				bg = 0xFF8B352E;
				left += 134;
				status = "ON";
			}
			Box(left, top, 134, 62, bg);
			Center(status, left + 67, top + 31, 29);
			Zone(GRAY_EMWAction.CLEAR_LOCK, 9, top - 4, 305, 70, toggle);
		}
		Cell(GRAY_EMWAction.CANCEL, "Cancel", 5, m_fPaneEnd - 90, 228);
		Cell(GRAY_EMWAction.CLEAR_PICK, "Select Items", 234, m_fPaneEnd - 90, 278);
		if (chart.m_iClearLocks == 3 && chart.m_iClearGroups)
			Cell(GRAY_EMWAction.ERASE_MAP, "Clear", 512, m_fPaneEnd - 90, 205);
		else
			Center("Clear", 611, m_fPaneEnd - 49, 32, RULE);
	}

	//------------------------------------------------------------------------------------------------
	protected void Options(GRAY_MWMap chart)
	{
		float y = m_fHead + 23;
		switch (chart.m_eSheet)
		{
			case GRAY_EMWSheet.ROUTE_TYPE:
				Heading("Select Route Type", 603, true);
				Center("New route", 360, y + 75, 40);
				if (!chart.m_aRoute.IsEmpty())
					Center("End replaces the saved route", 360, y + 156, 30, ACTIVE);
				Cell(GRAY_EMWAction.ROUTE, "Manual Entry", 35, y + 216, 650);
				Cell(GRAY_EMWAction.BACK, "Cancel", 35, y + 316, 650);
				break;
			case GRAY_EMWSheet.REMOVE_VIEW:
				Heading("Delete favorite?");
				if (chart.m_aViews.IsIndexValid(chart.m_iViewEdit))
					Center(chart.m_aViews[chart.m_iViewEdit].Name, 360, y + 82, 41, WHITE, true, 618);
				Cell(GRAY_EMWAction.BACK, "Cancel", 20, y + 198, 323);
				Cell(GRAY_EMWAction.DELETE_VIEW, "Delete", 369, y + 198, 323);
				break;
			case GRAY_EMWSheet.ROUTE_REMOVE:
				Heading("Delete route?");
				Center(chart.m_Route.Name, 360, y + 82, 41, WHITE, true, 618);
				Cell(GRAY_EMWAction.BACK, "Cancel", 20, y + 198, 323);
				Cell(GRAY_EMWAction.ROUTE_REMOVE, "Delete", 369, y + 198, 323);
				break;
			case GRAY_EMWSheet.SELF:
				Heading(m_OS.m_sName);
				Cell(GRAY_EMWAction.TAK, "My profile", 15, y, 335, GRAY_EMWTakCommand.PROFILE);
				Cell(GRAY_EMWAction.CALLSIGN, "Callsign", 365, y, 335);
				Cell(GRAY_EMWAction.GPS, "Location", 15, y + 92, 335, 0, m_OS.m_bGPS);
				Cell(GRAY_EMWAction.CENTER, "Center on self", 365, y + 92, 335);
				if (chart.m_bLocated)
				{
					Center(GRAY_MWMap.Grid(chart.m_vFix), 360, y + 265, 46, CYAN);
					Center(m_OS.m_Home.Layout.Altitude(chart.m_vFix[1]) + "     " + m_OS.m_Home.Layout.Direction(chart.m_fHeading, true), 360, y + 328, 34);
				}
				break;
			case GRAY_EMWSheet.REMOVE:
				Heading("Delete point?");
				Center(chart.m_Selected.m_sName, 360, y + 82, 42, WHITE, true, 626);
				Cell(GRAY_EMWAction.BACK, "Cancel", 20, y + 198, 323);
				Cell(GRAY_EMWAction.CONFIRM, "Delete", 369, y + 198, 323);
				break;
			case GRAY_EMWSheet.EXIT:
				Heading("Quit ATAK?");
				Cell(GRAY_EMWAction.CANCEL, "No", 15, y + 115, 340);
				Cell(GRAY_EMWAction.DISMISS, "Yes", 365, y + 115, 340, GRAY_EMWApp.TAK);
				break;
			case GRAY_EMWSheet.ORIENTATION:
				Heading("Map orientation");
				Cell(GRAY_EMWAction.FIX_MODE, "North Up", 20, y, 680, 0, !chart.m_bTrackUp);
				if (chart.m_bLocated)
					Cell(GRAY_EMWAction.FIX_MODE, "Track Up", 20, y + 96, 680, 1, chart.m_bTrackUp);
				break;
			case GRAY_EMWSheet.TOOLBARS:
				Heading("Toolbars");
				Cell(GRAY_EMWAction.TOOLBARS, "Restore tool order", 20, y, 680, 1);
				Cell(GRAY_EMWAction.TOOLS, "Tools", 20, y + 97, 680);
				break;
			case GRAY_EMWSheet.BRIGHTNESS:
				Heading("Brightness");
				float level = m_OS.m_iBrightness * 0.1;
				Center((m_OS.m_iBrightness * 10).ToString() + "%", 360, y + 58, 45);
				Box(65, y + 143, 590, 12, RULE);
				Box(65, y + 143, 590 * level, 12, CYAN);
				Dot(65 + 590 * level, y + 149, 24, WHITE);
				Zone(GRAY_EMWAction.LIGHT, 41, y + 91, 638, 116);
				Cell(GRAY_EMWAction.NIGHT, "Night mode", 137, y + 245, 446, 0, m_OS.m_bNight);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Field()
	{
		m_Talk = m_OS.m_Tak;
		if (!m_Talk.UsesMap())
		{
			Communications();
			return;
		}
		GRAY_MWMap chart = m_OS.m_Map;
		if (chart.m_eSheet == GRAY_EMWSheet.PREFERENCES)
		{
			Preferences(chart);
			return;
		}
		Chart();
		if (chart.Ring())
			Radial(chart);
		if (chart.m_fPaneWidth)
		{
			Pane(chart);
			switch (m_Talk.View)
			{
				case GRAY_EMWTakView.CONTACTS: Contacts(); break;
				case GRAY_EMWTakView.MULTI: MultiSelect(); break;
				case GRAY_EMWTakView.CHATS: ChatHistory(); break;
				case GRAY_EMWTakView.GROUPS: Groups(); break;
				case GRAY_EMWTakView.CHAT: Conversation(); break;
				case GRAY_EMWTakView.NEARBY: Items(chart, true); break;
				default:
					switch (chart.m_eSheet)
					{
						case GRAY_EMWSheet.TOOLS: Tools(chart); break;
						case GRAY_EMWSheet.PINS:
						case GRAY_EMWSheet.SYMBOL: Types(chart); break;
						case GRAY_EMWSheet.LAYERS: Maps(chart); break;
						case GRAY_EMWSheet.OBJECTS:
						case GRAY_EMWSheet.FOLDERS: Overlays(chart); break;
						case GRAY_EMWSheet.MARKERS:
						case GRAY_EMWSheet.HISTORY: Items(chart, false); break;
						case GRAY_EMWSheet.DETAIL: Detail(chart); break;
						case GRAY_EMWSheet.POLAR: PolarEntry(chart); break;
						case GRAY_EMWSheet.HOUND: Hound(chart); break;
						case GRAY_EMWSheet.FENCES:
					case GRAY_EMWSheet.DRAWINGS: DrawingTools(chart); break;
					case GRAY_EMWSheet.SHAPE_REMOVE:
					case GRAY_EMWSheet.SHAPE_CARD: DrawingCard(chart); break;
					case GRAY_EMWSheet.DELETE_SELECTION:
					case GRAY_EMWSheet.SELECTION: LassoItems(chart); break;
					case GRAY_EMWSheet.ROUTE_CARD: RouteCard(chart); break;
					case GRAY_EMWSheet.ROUTES: RouteList(chart); break;
					case GRAY_EMWSheet.PACKAGES:
					case GRAY_EMWSheet.PACK_ITEMS: Packages(chart); break;
					case GRAY_EMWSheet.CLEAR_CONTENT:
					case GRAY_EMWSheet.ERASE_MAP: ClearContent(chart); break;
						default: Options(chart);
					}
			}
			Place();
		}
		Toolbar(chart);
	}
}

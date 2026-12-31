class GRAY_MWMapPanes : GRAY_MWDrawScreen
{
	protected string Affiliation(int kind)
	{
		array<string> names = {"Friendly", "Neutral", "Hostile", "Unknown", "Reference"};
		return names[kind];
	}

	//------------------------------------------------------------------------------------------------
	protected void Types(GRAY_MWMap chart)
	{
		bool change = chart.m_eSheet == GRAY_EMWSheet.SYMBOL;
		float y = m_fHead;
		if (change)
			Heading("Change affiliation", 602, true);
		else
		{
			Heading("Markers", 475);
			ClockIcon(543, y * 0.5);
			Zone(GRAY_EMWAction.HISTORY, 473, 0, 140, y);
			string prefix = chart.m_sPrefix;
			if (prefix.IsEmpty())
				prefix = "Cust Prefix";
			Label(prefix, 27, y + 39, 33, DIM, false, 0, 337);
			Box(19, y + 73, 347, 2, RULE);
			Zone(GRAY_EMWAction.PREFIX, 0, y, 368, 85);
			Label("Index   " + (chart.m_iNumber + 1).ToString(2), 398, y + 39, 33, DIM);
			y += 91;
		}
		array<int> kinds = {3, 1, 2, 0};
		foreach (int i, int kind : kinds)
		{
			int bg = 0xFF252525;
			if ((change && chart.m_Selected && chart.m_Selected.m_iKind == kind) || (!change && chart.m_eTool == GRAY_EMWTool.PIN && chart.m_iKind == kind))
				bg = 0xFF96AC44;
			float x = 180 * i;
			Box(x + 8, y, 164, 108, bg, 3);
			PointIcon(x + 90, y + 54, kind, 37);
			if (change)
				Zone(GRAY_EMWAction.CHANGE_KIND, x, y, 180, 112, kind);
			else
				Zone(GRAY_EMWAction.KIND, x, y, 180, 112, kind);
		}
		if (change)
			return;
		Cell(GRAY_EMWAction.KIND, "Ground", 8, y + 121, 704, chart.m_iKind);
		if (chart.m_eTool == GRAY_EMWTool.PIN)
			Cell(GRAY_EMWAction.GRID_ENTRY, "Enter coordinates", 8, y + 211, 704);
		if (!chart.m_Selected || !chart.m_aPoints.Contains(chart.m_Selected))
			return;
		y = m_fPaneEnd - 59;
		Box(0, y - 58, 720, 117, 0xFF202428);
		PointIcon(54, y, chart.m_Selected.m_iKind, 35);
		Label("Last Point:", 111, y - 22, 26, WHITE);
		Label(chart.m_Selected.m_sName, 111, y + 18, 30, WHITE, false, 0, 283);
		Zone(GRAY_EMWAction.CENTER_POINT, 0, y - 55, 401, 110);
		Cell(GRAY_EMWAction.TAK, "Send", 401, y - 47, 116, GRAY_EMWTakCommand.SHARE_POINT, false, 94);
		Pencil(565, y);
		Zone(GRAY_EMWAction.RENAME, 517, y - 55, 99, 110);
		Bin(668, y);
		Zone(GRAY_EMWAction.REMOVE, 616, y - 55, 104, 110);
	}

	//------------------------------------------------------------------------------------------------
	protected void Maps(GRAY_MWMap chart)
	{
		array<string> tabs = {"Imagery", "Mobile", "Favs"};
		foreach (int i, string tab : tabs)
			Cell(GRAY_EMWAction.MAP_TAB, tab, 240 * i, m_fHead, 240, i, chart.m_iMapTab == i);
		float top = m_fHead + 87;
		if (chart.m_iMapTab == 2)
		{
			float start = Rows(GRAY_EMWList.FAVORITES, top + 87, 98 * chart.m_aViews.Count());
			foreach (int index, GRAY_MWBookmark item : chart.m_aViews)
			{
				float y = start + 49 + index * 98;
				if (!InList(y, 49))
					continue;
				Label(item.Name, 32, y - 18, 33, WHITE, true, 0, 438);
				Label(GRAY_MWMap.Grid(item.Center) + "    Zoom " + item.Zoom, 32, y + 22, 27, DIM, false, 0, 436);
				Box(16, y + 48, 650, 2, RULE);
				Zone(GRAY_EMWAction.BOOKMARK, 0, y - 49, 477, 98, index);
				Pencil(526, y);
				Zone(GRAY_EMWAction.EDIT_VIEW, 477, y - 49, 98, 98, index);
				Bin(624, y);
				Zone(GRAY_EMWAction.REMOVE_VIEW, 575, y - 49, 98, 98, index);
			}
			EndRows();
			Box(0, top, 720, 87, DARK);
			if (chart.m_aViews.Count() < 24)
				Cell(GRAY_EMWAction.SAVE_VIEW, "Add Current View", 10, top, 700);
			else
				Center("Favorites full", 360, top + 43, 33, DIM);
		}
		else if (chart.m_iMapTab == 0)
		{
			if (chart.m_bRaster)
			{
				Cell(GRAY_EMWAction.BASEMAP, "Satellite imagery", 15, top + 24, 690, GRAY_MWMap.L_RASTER, chart.Visible(GRAY_MWMap.L_RASTER));
				Cell(GRAY_EMWAction.BASEMAP, "Terrain relief", 15, top + 116, 690, 1, !chart.Visible(GRAY_MWMap.L_RASTER));
			}
			else
				Center("Terrain relief", 360, top + 81, 36, WHITE);
		}
		else
		{
			array<string> names = {"Grid", "Place names", "Roads"};
			foreach (int n, string title : names)
			{
				float row = top + 58 + n * 105;
				Eye(GRAY_EMWAction.LAYER, n + 1, row, chart.Visible(n + 1));
				Label(title, 134, row, 36);
				Zone(GRAY_EMWAction.LAYER, 114, row - 52, 606, 104, n + 1);
				Box(18, row + 51, 684, 2, 0xFF282828);
			}
		}
		Heading("Maps");
	}

	//------------------------------------------------------------------------------------------------
	protected void Overlays(GRAY_MWMap chart)
	{
		bool folders = chart.m_eSheet == GRAY_EMWSheet.FOLDERS;
		array<string> labels = {"Markers", "Routes", "Range & Bearing", "Blue Force Tracker", "Drawing Objects"};
		if (folders)
		{
			labels.Clear();
			for (int k; k < 5; k++)
				labels.Insert(Affiliation(k) + " Markers");
		}
		array<int> counts = {0, 0, 0, 0, 0};
		foreach (GRAY_MWPoint point : chart.m_aPoints)
			counts[point.m_iKind] = counts[point.m_iKind] + 1;
		float y = m_fHead + 51;
		foreach (int i, string label : labels)
		{
			if (folders && !counts[i])
				continue;
			if (!folders && i == 4 && chart.m_Graphics.Items.IsEmpty())
				continue;
			if (folders)
			{
				Eye(GRAY_EMWAction.TOGGLE_KIND, i, y, chart.KindVisible(i) && chart.Visible(GRAY_MWMap.L_POINTS));
				PointIcon(156, y, i, 24);
				Label(label, 204, y, 32, WHITE, false, 0, 386);
				Label(counts[i].ToString(), 668, y, 32, DIM, false, 1);
				Zone(GRAY_EMWAction.OPEN_KIND, 115, y - 46, 605, 92, i);
			}
			else
			{
				if (i == 4)
					Eye(GRAY_EMWAction.DRAW_HIDE_ALL, 0, y, chart.m_Graphics.Visible);
				else
					Eye(GRAY_EMWAction.LAYER, GRAY_MWMap.L_POINTS + i, y, chart.Visible(GRAY_MWMap.L_POINTS + i));
				float width = 376;
				if (i == 2 && !chart.m_aMeasure.IsEmpty())
					width = 240;
				Label(label, 139, y, 34, WHITE, false, 0, width);
				if (!i)
				{
					Label(chart.m_aPoints.Count().ToString(), 585, y, 32, DIM, false, 1);
					Zone(GRAY_EMWAction.OPEN_KIND, 115, y - 48, 605, 96, -1);
				}
				else if (i == 1 || i == 2)
				{
					int start = GRAY_EMWAction.ROUTES;
					if (i == 2)
						start = GRAY_EMWAction.RANGE;
					if ((i == 1 && chart.m_aRoute.IsEmpty()) || (i == 2 && chart.m_aMeasure.IsEmpty()))
						Zone(start, 115, y - 47, 605, 94);
					else
					{
						if (i == 1)
						{
							Zone(GRAY_EMWAction.ROUTE_POINT, 115, y - 47, 290, 94);
							Cell(GRAY_EMWAction.TAK, "Send", 405, y - 38, 115, GRAY_EMWTakCommand.SHARE_ROUTE);
						}
						else
						{
							Zone(start, 115, y - 47, 395, 94);
							Label(GRAY_MWMap.Distance(GRAY_MWMap.Length(chart.m_aMeasure)), 524, y, 27, DIM, false, 1, 130);
						}
						if (i == 1)
							Cell(GRAY_EMWAction.ROUTE_REMOVE, "Delete", 540, y - 39, 168);
						else
							Cell(GRAY_EMWAction.CLEAR, "Clear", 540, y - 39, 168, GRAY_MWMap.L_RANGE);
					}
				}
				else if (i == 3)
					TakZone(GRAY_EMWTakCommand.BFT, 115, y - 47, 605, 94);
				else
					Zone(GRAY_EMWAction.DRAWINGS, 115, y - 47, 605, 94);
			}
			Box(18, y + 45, 684, 2, 0xFF353535);
			y += 92;
		}
		if (folders)
		{
			if (chart.m_aPoints.IsEmpty())
				Cell(GRAY_EMWAction.PIN, "Point Dropper", 50, y, 620);
			Heading("Markers", 605, true);
		}
		else
			Heading("Overlay Manager");
	}

	//------------------------------------------------------------------------------------------------
	protected void RowPosition(GRAY_MWMap chart, vector pos, float y)
	{
		Label(GRAY_MWMap.Grid(pos), 105, y + 23, 25, DIM);
		if (chart.m_bLocated)
		{
			Label(m_OS.m_Home.Layout.Direction(GRAY_MWMap.Bearing(chart.m_vFix, pos)), 550, y - 26, 23, DIM, false, 1);
			Label(GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_vFix, pos)), 550, y + 1, 23, DIM, false, 1);
		}
		Label(m_OS.m_Home.Layout.Altitude(pos[1]), 550, y + 28, 23, DIM, false, 1);
		Box(8, y + 51, 668, 2, 0xFF353535);
	}

	//------------------------------------------------------------------------------------------------
	protected void RecentPoint(GRAY_MWMap chart, int index, float y)
	{
		GRAY_MWPoint point = chart.m_aPoints[index];
		bool expanded = chart.m_bRecentActions && chart.m_Selected == point;
		int tint = 0xFF343638;
		if (index % 2 == 1)
			tint = 0xFF27292B;
		Box(0, y - 52, 675, 104, tint);
		PointIcon(49, y, point.m_iKind, 25);
		float direction = -1;
		if (expanded)
		{
			direction = 1;
			Label(point.m_sName, 93, y, 29, WHITE, true, 0, 128);
			Cell(GRAY_EMWAction.TAK, "Send", 228, y - 46, 108, GRAY_EMWTakCommand.SHARE_POINT, false, 92);
			Cell(GRAY_EMWAction.RENAME, "Rename", 336, y - 46, 143, 0, false, 92);
			Cell(GRAY_EMWAction.REMOVE, "Del", 479, y - 46, 93, 0, false, 92);
			Zone(GRAY_EMWAction.SELECT, 0, y - 52, 227, 104, index);
		}
		else
		{
			Label(point.m_sName, 105, y - 16, 32, WHITE, true, 0, 299);
			RowPosition(chart, point.m_vPosition, y);
			Zone(GRAY_EMWAction.SELECT, 0, y - 52, 570, 104, index);
		}
		Bar(572, y - 51, 572, y + 51, 3, RULE);
		for (int i = -1; i <= 1; i++)
		{
			float x = 624 + i * 16;
			Stroke({x - 9 * direction, y - 34, x + 9 * direction, y, x - 9 * direction, y + 34}, 4, WHITE);
		}
		Zone(GRAY_EMWAction.POINT_ACTIONS, 572, y - 52, 102, 104, index);
	}

	//------------------------------------------------------------------------------------------------
	protected void Items(GRAY_MWMap chart, bool overlap)
	{
		bool history = !overlap && chart.m_eSheet == GRAY_EMWSheet.HISTORY;
		array<int> ids = {};
		int page = GRAY_EMWList.MARKERS;
		string title = Affiliation(Math.Max(0, chart.m_iFolder)) + " Markers";
		if (overlap)
		{
			title = "Select Item";
			page = GRAY_EMWList.NEARBY;
			ids.Copy(m_Talk.Nearby);
		}
		else
		{
			if (history)
			{
				title = "Recently Added Points";
				page = GRAY_EMWList.HISTORY;
			}
			for (int i = chart.m_aPoints.Count() - 1; i >= 0; i--)
			{
				if (history || chart.m_aPoints[i].m_iKind == chart.m_iFolder)
					ids.Insert(i + 1);
			}
		}
		float start = Rows(page, m_fHead, ids.Count() * 106);
		foreach (int n, int id : ids)
		{
			float y = start + 53 + n * 106;
			if (!InList(y, 53))
				continue;
			if (history)
			{
				RecentPoint(chart, id - 1, y);
				continue;
			}
			string name = m_OS.m_sName;
			vector pos = chart.m_vFix;
			if (id == GRAY_MWMap.RED_CONTACT)
			{
				if (!chart.m_bRedActive || !chart.m_RedX)
					continue;
				name = chart.m_RedX.m_sName;
				pos = chart.m_RedX.m_vPosition;
				RedCross(49, y);
			}
			else if (id > 0)
			{
				if (!chart.m_aPoints.IsIndexValid(id - 1))
					continue;
				GRAY_MWPoint point = chart.m_aPoints[id - 1];
				name = point.m_sName;
				pos = point.m_vPosition;
				PointIcon(49, y, point.m_iKind, 25);
			}
			else if (id == -1)
				Arrow(49, y, 0, 31, BLUE);
			else
			{
				GRAY_MWContact peer = m_Talk.Peers.Get(-id - 1);
				if (!peer || !peer.Located(GRAY_MWTak.Now()))
					continue;
				name = peer.Name;
				pos = peer.Position;
				Dot(49, y, 25, peer.Tint(GRAY_MWTak.Now()));
			}
			Label(name, 105, y - 16, 32, WHITE, true, 0, 299);
			RowPosition(chart, pos, y);
			Crosshair(622, y, 33, WHITE);
			Zone(GRAY_EMWAction.FOCUS, 572, y - 52, 106, 104, id);
			if (overlap)
				Zone(GRAY_EMWAction.NEARBY, 0, y - 52, 570, 104, id);
			else
				Zone(GRAY_EMWAction.SELECT, 0, y - 52, 570, 104, id - 1);
		}
		EndRows();
		Heading(title, 614, !overlap);
	}

	//------------------------------------------------------------------------------------------------
	protected void Hound(GRAY_MWMap chart)
	{
		int extra;
		if (chart.m_bRedActive)
			extra = 1;
		float y = Rows(GRAY_EMWList.HOUND, m_fHead + 95, (chart.m_aPoints.Count() + extra) * 85, 92);
		for (int i = -extra; i < chart.m_aPoints.Count(); i++)
		{
			if (InList(y + 42, 43))
			{
				GRAY_MWPoint target = chart.m_RedX;
				if (i >= 0)
					target = chart.m_aPoints[i];
				if (chart.m_Target == target)
					Box(0, y, 670, 84, 0xFF374922);
				PointIcon(50, y + 42, target.m_iKind, 24);
				Label(target.m_sName, 106, y + 42, 33, WHITE, false, 0, 299);
				if (chart.m_bLocated)
					Label(GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_vFix, target.m_vPosition)), 641, y + 42, 29, DIM, false, 1);
				Zone(GRAY_EMWAction.DESTINATION, 0, y, 675, 84, i);
			}
			y += 85;
		}
		EndRows();
		Heading("Setup Bloodhound");
		Box(0, m_fHead, 720, 95, DARK);
		Label("From", 24, m_fHead + 48, 29, SAND);
		Label(m_OS.m_sName, 122, m_fHead + 48, 32, WHITE, true, 0, 223);
		Label("To", 367, m_fHead + 48, 29, SAND);
		if (chart.m_Target)
			Label(chart.m_Target.m_sName, 418, m_fHead + 48, 32, ACTIVE, true, 0, 275);
		if (chart.m_aPoints.IsEmpty() && !extra)
			Cell(GRAY_EMWAction.PIN, "Point Dropper", 80, m_fHead + 129, 560);
		Cell(GRAY_EMWAction.CANCEL, "Cancel", 0, m_fPaneEnd - 87, 359);
		if (chart.m_Target && chart.m_bLocated)
			Cell(GRAY_EMWAction.TRACK, "OK", 360, m_fPaneEnd - 87, 359, 0, true);
		else
			Center("OK", 540, m_fPaneEnd - 45, 33, RULE);
	}

	//------------------------------------------------------------------------------------------------
	protected void RouteList(GRAY_MWMap chart)
	{
		Heading("Routes", 463);
		float mid = m_fHead * 0.5;
		Bar(516, mid, 566, mid, 5, SAND);
		Bar(541, mid - 25, 541, mid + 25, 5, SAND);
		Zone(GRAY_EMWAction.ROUTE_TYPE, 472, 0, 139, m_fHead);
		if (chart.m_aRoute.IsEmpty())
		{
			Center("No routes", 360, m_fHead + 162, 36, DIM);
			Cell(GRAY_EMWAction.ROUTE_TYPE, "Create Route", 129, m_fHead + 228, 462);
			return;
		}
		float y = m_fHead + 67;
		Eye(GRAY_EMWAction.LAYER, GRAY_MWMap.L_ROUTE, y, chart.Visible(GRAY_MWMap.L_ROUTE));
		TrackIcon(151, y, chart.m_Route.Tint());
		Label(chart.m_Route.Name, 211, y - 21, 36, WHITE, true, 0, 316);
		Label(GRAY_MWMap.Distance(GRAY_MWMap.Length(chart.m_aRoute)), 211, y + 23, 31, DIM);
		Zone(GRAY_EMWAction.ROUTE_POINT, 109, y - 62, 417, 125);
		Cell(GRAY_EMWAction.TARGET, "GO", 529, y - 48, 184, 0, true, 96);
		Box(13, y + 64, 687, 2, RULE);
	}

	//------------------------------------------------------------------------------------------------
	protected void RouteCard(GRAY_MWMap chart)
	{
		GRAY_MWRoute plan = chart.m_Route;
		int count = chart.m_aRoute.Count();
		float top = 249;
		float y = Rows(GRAY_EMWList.ROUTE_CARD, top, count * 89 + 99, 95);
		foreach (int i, vector point : chart.m_aRoute)
		{
			float cy = y + 44;
			if (InList(cy, 45))
			{
				Cell(GRAY_EMWAction.ROUTE_POINT, plan.Label(i, count), 9, y + 4, 288, i, false, 79);
				string leg = "--";
				if (i)
					leg = GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_aRoute[i - 1], point));
				Center(leg, 405, cy, 31, WHITE, false, 192);
				Center(m_OS.m_Home.Layout.Altitude(point[1], false), 581, cy, 29, DIM, false, 146);
				Box(5, y + 86, 665, 2, 0xFF383838);
			}
			y += 89;
		}
		if (InList(y + 49, 49))
		{
			Label("Remarks", 18, y + 20, 26, ACTIVE);
			Label(plan.Remarks, 19, y + 64, 32, WHITE, false, 0, 538);
			Pencil(618, y + 52);
			Zone(GRAY_EMWAction.ROUTE_REMARKS, 0, y, 670, 98);
		}
		EndRows();
		Box(0, 0, 720, top, DARK);
		Stroke({53, 19, 34, 40, 53, 61}, 5, SAND);
		Zone(GRAY_EMWAction.BACK, 0, 0, 82, 83);
		Label(plan.Name, 90, 42, 39, WHITE, false, 0, 456);
		Zone(GRAY_EMWAction.ROUTE_NAME, 83, 0, 466, 83);
		Cell(GRAY_EMWAction.TARGET, "GO", 555, 0, 160, 0, true);
		Box(11, 90, 92, 75, HEADER, 6);
		Box(31, 101, 52, 52, plan.Tint(), 7);
		Zone(GRAY_EMWAction.ROUTE_COLOR, 0, 86, 110, 84);
		Box(113, 90, 96, 75, HEADER, 6);
		for (int j; j < 3; j++)
			Bar(132, 108 + j * 18, 189, 108 + j * 18, 5 + j * 3, WHITE);
		Zone(GRAY_EMWAction.ROUTE_WIDTH, 111, 86, 104, 84);
		Cell(GRAY_EMWAction.ROUTE_REVERSE, "Reverse", 216, 86, 251);
		Cell(GRAY_EMWAction.ROUTE_EDIT, "Edit", 468, 86, 249);
		Box(0, 173, 720, 76, HEADER);
		Label("Total", 24, 211, 31);
		Center(GRAY_MWMap.Distance(GRAY_MWMap.Length(chart.m_aRoute)), 409, 211, 32);
		Center("MSL", 580, 211, 28, DIM);
		Cell(GRAY_EMWAction.TAK, "Send", 0, m_fPaneEnd - 91, 235, GRAY_EMWTakCommand.SHARE_ROUTE);
		Cell(GRAY_EMWAction.ROUTE_REMOVE, "Delete", 236, m_fPaneEnd - 91, 242);
		Cell(GRAY_EMWAction.CANCEL, "Close", 479, m_fPaneEnd - 91, 241);
	}

	//------------------------------------------------------------------------------------------------
	protected void Packages(GRAY_MWMap chart)
	{
		bool choose = chart.m_eSheet == GRAY_EMWSheet.PACK_ITEMS;
		if (choose)
		{
			int shift;
			if (!chart.m_aRoute.IsEmpty())
				shift = 1;
			float y = Rows(GRAY_EMWList.PACK_ITEMS, m_fHead, (chart.m_aPoints.Count() + shift) * 112);
			if (shift)
			{
				if (InList(y + 56, 56))
				{
					TrackIcon(59, y + 56, WHITE);
					Label(chart.m_Route.Name, 121, y + 56, 37, WHITE, true, 0, 528);
					Zone(GRAY_EMWAction.ATTACH_POINT, 0, y, 670, 112, -2);
				}
				y += 112;
			}
			foreach (int i, GRAY_MWPoint mark : chart.m_aPoints)
			{
				if (InList(y + 56, 56))
				{
					PointIcon(59, y + 56, mark.m_iKind, 26);
					Label(mark.m_sName, 121, y + 35, 34, WHITE, true, 0, 516);
					Label(GRAY_MWMap.Grid(mark.m_vPosition), 121, y + 78, 29, DIM);
					Box(18, y + 110, 650, 2, HEADER);
					Zone(GRAY_EMWAction.ATTACH_POINT, 0, y, 670, 112, i);
				}
				y += 112;
			}
			EndRows();
			Heading("Select map item", 608, true);
			if (!shift && chart.m_aPoints.IsEmpty())
			{
				Cell(GRAY_EMWAction.PIN, "Point Dropper", 50, m_fHead + 43, 620);
				Cell(GRAY_EMWAction.ROUTES, "Routes", 50, m_fHead + 142, 620);
			}
			return;
		}

		array<GRAY_MWMessage> packets = {};
		foreach (GRAY_MWMessage message : m_Talk.History)
		{
			if (!message.Data.IsEmpty())
				packets.Insert(message);
		}
		float start = Rows(GRAY_EMWList.PACKAGES, m_fHead, packets.Count() * 112);
		for (int row = packets.Count() - 1; row >= 0; row--)
		{
			if (InList(start + 56, 56))
			{
				GRAY_MWMessage msg = packets[row];
				if (msg.Data[0] == 5)
					TrackIcon(56, start + 56, WHITE);
				else
					PointIcon(56, start + 56, msg.Data[0], 25);
				Label(msg.Title, 121, start + 35, 34, WHITE, true, 0, 527);
				Label(msg.Name + "     " + msg.Time, 121, start + 78, 28, DIM, false, 0, 527);
				Box(18, start + 110, 650, 2, HEADER);
				Zone(GRAY_EMWAction.ITEM, 0, start, 670, 112, msg.Seq);
			}
			start += 112;
		}
		EndRows();
		Heading("Data Packages", 476);
		float mid = m_fHead * 0.5;
		Bar(512, mid, 562, mid, 5, SAND);
		Bar(537, mid - 25, 537, mid + 25, 5, SAND);
		Zone(GRAY_EMWAction.PACK_ITEMS, 470, 0, 137, m_fHead);
		if (packets.IsEmpty())
		{
			Center("No shared map items", 360, m_fHead + 123, 35, DIM);
			Cell(GRAY_EMWAction.PACK_ITEMS, "New package", 107, m_fHead + 201, 506);
		}
	}
}

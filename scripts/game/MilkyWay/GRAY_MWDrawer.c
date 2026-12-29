//! One entry keeps the glyph, label and command together when the user reorders tools.
class GRAY_MWToolTile
{
	int Icon;
	string Name;
	string FirstLine;
	string SecondLine;
	GRAY_EMWAction Action;
	int Value;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWToolTile(int icon, string name, GRAY_EMWAction action, int value = 0)
	{
		Icon = icon;
		Name = name;
		if (name.Length() > 14)
		{
			for (int i = name.Length() - 1; i > 0; i--)
			{
				if (name[i] != " ")
					continue;
				FirstLine = name.Substring(0, i);
				SecondLine = name.Substring(i + 1, name.Length() - i - 1);
				break;
			}
		}
		Action = action;
		Value = value;
	}
}

//! ATAK panes use one 720-unit column scaled to the chosen fraction of the
//! display. Keep the map, tool strip and pane on the same glass hit stack.
class GRAY_MWDrawer : GRAY_MWChart
{
	protected float m_fPaneEnd;
	protected float m_fHead;
	protected ref array<ref GRAY_MWToolTile> m_aTiles = {};
	protected ref map<int, GRAY_MWToolTile> m_mToolByIcon = new map<int, GRAY_MWToolTile>();

	//------------------------------------------------------------------------------------------------
	protected void Pane(GRAY_MWMap chart)
	{
		float scale = chart.m_fPaneWidth / 720;
		float left = m_View.Right() - chart.m_fPaneWidth;
		m_fPaneEnd = chart.m_fPaneHeight / scale;
		m_fHead = 84 / scale;
		if (m_View.Landscape())
			Box(left, m_View.Top(), chart.m_fPaneWidth, 84, 0xFF222222);
		if (!m_View.Landscape())
		{
			// The bottom sheet does not shade the map's toolbar.
			float cx = left + chart.m_fPaneWidth * 0.5;
			Box(cx - 72, chart.m_fPaneTop - 40, 144, 46, 0xCA101010, 10);
			Box(cx - 21, chart.m_fPaneTop - 25, 42, 4, SAND);
			Box(cx - 21, chart.m_fPaneTop - 16, 42, 4, SAND);
			Zone(GRAY_EMWAction.BACK, cx - 89, chart.m_fPaneTop - 57, 178, 57);
		}
		else
		{
			float cy = (m_View.Bottom() + m_View.Top()) * 0.5;
			Box(left - 42, cy - 72, 49, 144, 0xCA101010, 10);
			Box(left - 28, cy - 16, 5, 32, SAND);
			Box(left - 17, cy - 16, 5, 32, SAND);
			Zone(GRAY_EMWAction.BACK, left - 63, cy - 80, 63, 160);
		}
		Place(left, chart.m_fPaneTop, scale);
		Box(0, 0, 720, m_fPaneEnd + 36, 0xFF000000);
		Zone(GRAY_EMWAction.NONE, 0, 0, 720, m_fPaneEnd);
	}

	//------------------------------------------------------------------------------------------------
	protected void Heading(string title, float width = 584, bool back = false)
	{
		Box(0, 0, 720, m_fHead, HEADER);
		Box(0, 0, 720, 3, 0xFF404040);
		float y = m_fHead * 0.5;
		float x = 28;
		if (back)
		{
			Stroke({52, y - 18, 34, y, 52, y + 18}, 5, SAND);
			Zone(GRAY_EMWAction.BACK, 0, 0, 89, m_fHead);
			x = 96;
		}
		Label(title, x, y, 36, WHITE, false, 0, width - x);
		Bar(648, y - 19, 686, y + 19, 4, SAND);
		Bar(648, y + 19, 686, y - 19, 4, SAND);
		if (m_OS.m_Tak.View == GRAY_EMWTakView.MAP)
			Zone(GRAY_EMWAction.CANCEL, 616, 0, 104, m_fHead);
		else
			Zone(GRAY_EMWAction.TAK, 616, 0, 104, m_fHead, GRAY_EMWTakCommand.EXIT);
	}

	//------------------------------------------------------------------------------------------------
	protected float Rows(int page, float top, float length, float reserve = 0)
	{
		m_fListWidth = 720;
		m_bList = true;
		GRAY_MWScroll list = m_OS.m_Scroll;
		list.Begin(page, top, m_fPaneEnd - reserve, top + length, 0);
		Zone(GRAY_EMWAction.NONE, 0, top, 720, list.m_fBottom - top);
		return top - list.m_fOffset;
	}

	//------------------------------------------------------------------------------------------------
	protected void EndRows()
	{
		m_bList = false;
		GRAY_MWScroll list = m_OS.m_Scroll;
		if (!list.m_fLimit)
			return;
		// Mask the portion below the viewport before the OS paints its nav rail.
		Box(0, m_fPaneEnd, 720, 225, 0xFF000000);
		if (list.m_fBottom < m_fPaneEnd)
			Box(0, list.m_fBottom, 720, m_fPaneEnd - list.m_fBottom, DARK);
		Box(705, list.m_fTop, 10, list.m_fBottom - list.m_fTop, 0xFF272727);
		Box(705, list.ThumbTop(), 10, list.m_fThumb, 0xFF999999, 5);
		Zone(GRAY_EMWAction.SCROLL, 674, list.m_fTop, 46, list.m_fBottom - list.m_fTop);
	}

	//------------------------------------------------------------------------------------------------
	protected void Cell(int action, string caption, float x, float y, float w, int value = 0, bool active = false, float height = 82)
	{
		int tint = 0xFF242424;
		if (active)
			tint = 0xFF778A37;
		Box(x + 2, y + 2, w - 4, height - 4, tint, 4);
		Center(caption, x + w * 0.5, y + height * 0.5, 32, WHITE, true, w - 20);
		Zone(action, x, y, w, height, value);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClockIcon(float x, float y)
	{
		Dot(x, y, 26, WHITE, 4);
		Stroke({x, y - 16, x, y, x + 13, y + 8}, 4, WHITE);
	}

	//------------------------------------------------------------------------------------------------
	protected void GearIcon(float x, float y)
	{
		Dot(x, y, 17, SAND, 11);
		for (int i; i < 8; i++)
		{
			float a = i * 45 * Math.DEG2RAD;
			float u = Math.Cos(a);
			float v = Math.Sin(a);
			Bar(x + u * 18, y + v * 18, x + u * 27, y + v * 27, 10, SAND);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Pencil(float x, float y)
	{
		Bar(x - 15, y + 15, x + 18, y - 18, 15, SAND);
		Fill({x - 25, y + 25, x - 19, y + 9, x - 9, y + 19}, SAND);
	}

	//------------------------------------------------------------------------------------------------
	protected void Bin(float x, float y)
	{
		Stroke({x - 18, y - 12, x - 15, y + 23, x + 15, y + 23, x + 18, y - 12}, 4, SAND);
		Bar(x - 24, y - 17, x + 24, y - 17, 4, SAND);
		Bar(x - 10, y - 24, x + 10, y - 24, 4, SAND);
		Bar(x - 5, y - 7, x - 5, y + 15, 3, SAND);
		Bar(x + 5, y - 7, x + 5, y + 15, 3, SAND);
	}

	//------------------------------------------------------------------------------------------------
	protected void TileIcon(int id, float x, float y)
	{
		switch (id)
		{
			case 0: AlertIcon(x, y, WHITE); break;
			case 1:
				Dot(x, y, 17, WHITE, 4);
				for (int j; j < 8; j++)
				{
					float a = j * 45 * Math.DEG2RAD;
					float ux = Math.Sin(a);
					float uy = Math.Cos(a);
					Bar(x + 24 * ux, y + 24 * uy, x + 34 * ux, y + 34 * uy, 4, WHITE);
				}
				break;
			case 2: ChatIcon(x, y, WHITE); break;
			case 3: Crosshair(x, y, 33, WHITE); break;
			case 4:
				Stroke({x - 12, y - 5, x - 12, y - 29, x + 27, y - 29, x + 27, y + 11, x + 9, y + 11}, 4, WHITE);
				Dot(x - 9, y + 9, 20, WHITE, 4);
				Bar(x - 15, y + 12, x - 4, y + 1, 4, WHITE);
				Bar(x - 11, y + 18, x, y + 7, 4, WHITE);
				break;
			case 5:
				Stroke({x - 35, y + 22, x - 13, y - 9, x - 5, y, x + 10, y - 24, x + 35, y + 22}, 4, WHITE, true);
				Stroke({x + 1, y - 7, x + 9, y - 2, x + 14, y - 10, x + 23, y - 2}, 3, WHITE);
				break;
			case 6:
				Dot(x, y, 27, WHITE, 4);
				Arrow(x, y, 40, 21, WHITE);
				break;
			case 7:
				Stroke({x - 19, y - 29, x + 16, y - 29, x + 16, y + 29, x - 19, y + 29}, 4, WHITE, true);
				Stroke({x - 33, y - 6, x - 33, y + 14, x - 26, y + 7}, 4, WHITE);
				Stroke({x + 30, y + 6, x + 30, y - 14, x + 23, y - 7}, 4, WHITE);
				break;
			case 8: Mast(x, y, WHITE); break;
			case 9: ToolIcon(1, x, y); break;
			case 10: ToolIcon(4, x, y); break;
			case 11: ClockIcon(x, y); break;
			case 12: FriendIcon(x, y, WHITE); break;
			case 13: PeopleIcon(x, y, WHITE); break;
			case 14: ToolIcon(3, x, y); break;
			case 15: ToolIcon(7, x, y); break;
			case 16: ToolIcon(5, x, y); break;
			case 17: GearIcon(x, y); break;
			case 23:
				for (int k = -1; k <= 1; k++)
					Stroke({x + 26 * k - 7, y + 28, x + 26 * k - 7, y - 21, x + 26 * k, y - 29, x + 26 * k + 7, y - 21, x + 26 * k + 7, y + 28}, 4, WHITE, true);
				Bar(x - 19, y - 8, x - 7, y - 8, 5, WHITE);
				Bar(x + 7, y - 8, x + 19, y - 8, 5, WHITE);
				Bar(x - 19, y + 12, x - 7, y + 12, 5, WHITE);
				Bar(x + 7, y + 12, x + 19, y + 12, 5, WHITE);
				break;
			case 24:
				Stroke({x - 17, y + 15, x - 30, y + 4, x - 28, y - 13, x - 16, y - 22, x + 8, y - 25, x + 28, y - 14, x + 31, y + 4, x + 14, y + 16, x - 5, y + 18}, 4, WHITE);
				Dot(x - 13, y + 17, 8, WHITE, 4);
				Stroke({x - 10, y + 22, x + 2, y + 32, x + 17, y + 30}, 4, WHITE);
				break;
			case 19:
				Stroke({x, y - 20, x + 9, y - 28, x + 22, y - 27, x + 31, y - 18, x + 31, y - 5, x + 25, y + 6, x, y + 31, x - 25, y + 6, x - 31, y - 5, x - 31, y - 18, x - 22, y - 27, x - 9, y - 28}, 4, WHITE, true);
				Bar(x - 11, y - 2, x + 11, y - 2, 7, WHITE);
				Bar(x, y - 13, x, y + 9, 7, WHITE);
				break;
			case 20: Bin(x, y); break;
			case 21:
				Stroke({x - 29, y - 30, x + 29, y - 30, x + 29, y + 30, x - 29, y + 30}, 4, WHITE, true);
				Stroke({x - 9, y - 30, x - 9, y - 4, x, y - 10, x + 9, y - 4, x + 9, y - 30}, 4, WHITE);
				Box(x - 21, y + 13, 18, 9, WHITE);
				Bar(x + 1, y + 14, x + 15, y + 14, 3, WHITE);
				Bar(x + 1, y + 21, x + 9, y + 21, 3, WHITE);
				break;
			case 22:
				Dot(x, y, 28, WHITE, 4);
				Arrow(x, y, 43, 21, WHITE);
				break;
			case 18:
				Dot(x, y, 26, WHITE, 4);
				Bar(x, y - 33, x, y - 7, 13, DARK);
				Bar(x, y - 33, x, y - 7, 5, WHITE);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ToolLibrary()
	{
		m_aTiles.Insert(new GRAY_MWToolTile(0, "Alert", GRAY_EMWAction.TAK, GRAY_EMWTakCommand.ALERTS));
		m_aTiles.Insert(new GRAY_MWToolTile(1, "Brightness", GRAY_EMWAction.BRIGHTNESS));
		m_aTiles.Insert(new GRAY_MWToolTile(19, "CASEVAC", GRAY_EMWAction.CASEVAC));
		m_aTiles.Insert(new GRAY_MWToolTile(2, "Chat", GRAY_EMWAction.TAK, GRAY_EMWTakCommand.CHATS));
		m_aTiles.Insert(new GRAY_MWToolTile(20, "Clear Content", GRAY_EMWAction.CLEAR_CONTENT));
		m_aTiles.Insert(new GRAY_MWToolTile(21, "Data Packages", GRAY_EMWAction.PACKAGES));
		m_aTiles.Insert(new GRAY_MWToolTile(3, "Digital Pointer", GRAY_EMWAction.POINTER));
		m_aTiles.Insert(new GRAY_MWToolTile(4, "Drawing Tools", GRAY_EMWAction.DRAWINGS));
		m_aTiles.Insert(new GRAY_MWToolTile(5, "Elevation", GRAY_EMWAction.ELEVATION));
		m_aTiles.Insert(new GRAY_MWToolTile(23, "Geofence", GRAY_EMWAction.GEOFENCE));
		m_aTiles.Insert(new GRAY_MWToolTile(6, "GoTo", GRAY_EMWAction.GRID_ENTRY));
		m_aTiles.Insert(new GRAY_MWToolTile(24, "Lasso Select", GRAY_EMWAction.LASSO));
		m_aTiles.Insert(new GRAY_MWToolTile(7, "Orientation", GRAY_EMWAction.ROTATE));
		m_aTiles.Insert(new GRAY_MWToolTile(22, "Quick Nav", GRAY_EMWAction.QUICK_NAV));
		m_aTiles.Insert(new GRAY_MWToolTile(8, "Radio Controls", GRAY_EMWAction.TAK, GRAY_EMWTakCommand.RADIO));
		m_aTiles.Insert(new GRAY_MWToolTile(9, "Range Tools", GRAY_EMWAction.RANGE));
		m_aTiles.Insert(new GRAY_MWToolTile(10, "Routes", GRAY_EMWAction.ROUTES));
		m_aTiles.Insert(new GRAY_MWToolTile(11, "Track History", GRAY_EMWAction.TAK, GRAY_EMWTakCommand.TRAILS));
		m_aTiles.Insert(new GRAY_MWToolTile(12, "Blue Force Tracker", GRAY_EMWAction.TAK, GRAY_EMWTakCommand.BFT));
		m_aTiles.Insert(new GRAY_MWToolTile(13, "My Profile", GRAY_EMWAction.TAK, GRAY_EMWTakCommand.PROFILE));
		m_aTiles.Insert(new GRAY_MWToolTile(14, "Point Dropper", GRAY_EMWAction.PIN));
		m_aTiles.Insert(new GRAY_MWToolTile(15, "Maps", GRAY_EMWAction.LAYERS));
		m_aTiles.Insert(new GRAY_MWToolTile(16, "Overlay Manager", GRAY_EMWAction.OBJECTS));
		m_aTiles.Insert(new GRAY_MWToolTile(17, "Settings", GRAY_EMWAction.PREFERENCES));
		m_aTiles.Insert(new GRAY_MWToolTile(18, "Quit", GRAY_EMWAction.EXIT_TAK));
		foreach (GRAY_MWToolTile tile : m_aTiles)
			m_mToolByIcon.Set(tile.Icon, tile);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tools(GRAY_MWMap chart)
	{
		if (m_aTiles.IsEmpty())
			ToolLibrary();
		if (chart.m_aToolOrder.Count() != m_aTiles.Count())
		{
			chart.m_aToolOrder.Clear();
			// Persist stable tool IDs. Ignore stale or duplicate IDs, then append new tools.
			foreach (int key : m_OS.m_Home.Layout.ToolOrder)
			{
				if (m_mToolByIcon.Contains(key) && !chart.m_aToolOrder.Contains(key))
					chart.m_aToolOrder.Insert(key);
			}
			foreach (GRAY_MWToolTile available : m_aTiles)
			{
				if (!chart.m_aToolOrder.Contains(available.Icon))
					chart.m_aToolOrder.Insert(available.Icon);
			}
		}
		int columns = 3;
		int height = 196;
		int page = GRAY_EMWList.GRID_TOOLS;
		if (chart.m_bToolList)
		{
			columns = 1;
			height = 142;
			page = GRAY_EMWList.TOOLS;
		}
		float w = 720 / columns;
		float start = Rows(page, m_fHead, Math.Ceil(m_aTiles.Count() * 1.0 / columns) * height);
		foreach (int i, int id : chart.m_aToolOrder)
		{
			GRAY_MWToolTile tile = m_mToolByIcon.Get(id);
			int row = i / columns;
			int column = i % columns;
			float x = column * w;
			float y = start + row * height;
			if (!InList(y + height * 0.5, height * 0.5))
				continue;
			if (chart.m_iFirstSlot == i)
				Box(x, Math.Max(m_fHead, y), w, Math.Min(y + height, m_fPaneEnd) - Math.Max(m_fHead, y), 0xFF4D522A);
			if (columns == 1)
			{
				TileIcon(tile.Icon, 80, y + 71);
				Label(tile.Name, 154, y + 71, 38, WHITE, false, 0, 500);
			}
			else
			{
				float cy = y + 67;
				if (cy > m_fHead - 39 && cy < m_fPaneEnd + 39)
				{
					vector offset = m_vOffset;
					float scale = m_fScale;
					Place(offset[0] + (x + 120) * scale, offset[1] + cy * scale, scale * 1.35);
					TileIcon(tile.Icon, 0, 0);
					Place(offset[0], offset[1], scale);
				}
				if (tile.SecondLine.IsEmpty() || Width(tile.Name) * 31 <= 224)
					Center(tile.Name, x + 120, y + 151, 31, WHITE, false, 224);
				else
				{
					Center(tile.FirstLine, x + 120, y + 134, 30, WHITE, false, 224);
					Center(tile.SecondLine, x + 120, y + 167, 30, WHITE, false, 224);
				}
				Box(x, Math.Max(m_fHead, y), 2, Math.Min(m_fPaneEnd, y + height) - Math.Max(m_fHead, y), RULE);
			}
			Box(x, y + height - 2, w, 2, RULE);
			if (chart.m_bEditTools)
				Zone(GRAY_EMWAction.TOOL_SLOT, x, y, w, height, i);
			else
				Zone(tile.Action, x, y, w, height, tile.Value);
		}
		EndRows();
		string title = "Tools";
		if (chart.m_bEditTools)
			title = "Swap tools";
		Heading(title, 310);
		float mid = m_fHead * 0.5;
		if (chart.m_bEditTools)
			Stroke({332, mid, 346, mid + 17, 373, mid - 19}, 6, ACTIVE);
		else
			Pencil(352, mid);
		Zone(GRAY_EMWAction.EDIT_TOOLS, 302, 0, 102, m_fHead);
		if (chart.m_bToolList)
		{
			for (int k; k < 9; k++)
			{
				int line = k / 3;
				int col = k % 3;
				Box(437 + col * 17, mid - 23 + line * 17, 12, 12, SAND);
			}
		}
		else
			ToolIcon(6, 460, mid, SAND);
		Zone(GRAY_EMWAction.GRID_LIST, 405, 0, 105, m_fHead);
		GearIcon(562, mid);
		Zone(GRAY_EMWAction.TOOLBARS, 510, 0, 105, m_fHead);
	}
}

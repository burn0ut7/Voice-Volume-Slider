//! Home grid, pinned dock and task switcher. All three use the same app identity.
class GRAY_MWLauncherScreen : GRAY_MWFieldScreen
{
	protected void Mark(float x, float y, float scale)
	{
		Dot(x, y, 26 * scale, GOLD, 5 * scale);
		Dot(x, y, 21 * scale, INK);
		Box(x - 34 * scale, y - scale * 7, scale * 68, scale * 14, INK);
		Fill({x - 53 * scale, y, x, y - 3.4 * scale, x + 53 * scale, y, x, y + 3.4 * scale}, 0xFFFFDF9E);
	}

	//------------------------------------------------------------------------------------------------
	protected void Wallpaper()
	{
		if (m_View.Landscape())
			Picture(m_Wallpaper, 0, -1240, 1560, 3380);
		else
			Picture(m_Wallpaper, 0, 0, 720, 1560);
	}

	//------------------------------------------------------------------------------------------------
	protected void LargeTime(float y, float size)
	{
		string clock = m_OS.m_sTime;
		float fit = 604 / Math.Max(1, Width(clock));
		Center(clock, 360, y, Math.Min(size, fit));
	}

	//------------------------------------------------------------------------------------------------
	protected void Header(string title)
	{
		Box(0, 0, 720, 210, PANEL);
		Stroke({78, 110, 55, 135, 78, 160}, 6, WHITE);
		Zone(GRAY_EMWAction.BACK, 0, 70, 124, 132);
		Label(title, 132, 136, 53, WHITE, true, 0, 554);
	}

	//------------------------------------------------------------------------------------------------
	protected void AppIcon(int app, float x, float y)
	{
		if (app >= GRAY_EMWApp.ADDON)
		{
			GRAY_MWAppInfo info = m_OS.m_Catalog.Info(app);
			if (!info)
				return;
			if (!info.Icon.IsEmpty() && !m_Icons.Contains(app))
				m_Icons.Set(app, CanvasWidget.LoadTexture(info.Icon));
			SharedItemRef art = m_Icons.Get(app);
			if (art)
				Picture(art, x - 61, y - 61, 122, 122);
			else
			{
				int red = (info.Tint >> 16) & 255;
				int green = (info.Tint >> 8) & 255;
				int blue = info.Tint & 255;
				int ink = INK;
				if (red * 3 + green * 6 + blue < 1370)
					ink = WHITE;
				Dot(x, y, 61, info.Tint);
				Center(info.Badge, x, y, 55, ink, true, 111);
			}
			return;
		}
		switch (app)
		{
			case GRAY_EMWApp.TAK:
				Dot(x, y, 61, 0xFFEDF3EB);
				Dot(x, y, 53, 0xFF182226);
				Crosshair(x, y, 44, 0xFFBCBCA4);
				Arrow(x, y - 1, 30, 35, 0xFFF2CC74);
				break;
			case GRAY_EMWApp.COMPASS:
				Dot(x, y, 61, 0xFFDFEAF0);
				Dot(x, y, 52, 0xFF233845);
				Fill({x - 13, y - 6, x + 21, y - 43, x + 13, y + 6}, 0xFFFF7762);
				Fill({x - 13, y - 6, x + 13, y + 6, x - 21, y + 43}, WHITE);
				Dot(x, y, 7, INK);
				break;
			case GRAY_EMWApp.NOTES:
				Dot(x, y, 61, 0xFFFFCF73);
				Box(x - 30, y - 38, 60, 78, 0xFFFFFAEB, 9);
				Box(x - 18, y - 19, 36, 6, 0xFF76532D);
				Box(x - 18, y - 3, 36, 6, 0xFF76532D);
				Box(x - 18, y + 13, 22, 6, 0xFF76532D);
				break;
			case GRAY_EMWApp.SETTINGS:
				Dot(x, y, 61, 0xFF6887AA);
				for (int i; i < 4; i++)
				{
					float a = i * Math.PI * 0.25;
					float u = Math.Cos(a) * 42;
					float v = Math.Sin(a) * 42;
					Bar(x - u, y - v, x + u, y + v, 17, WHITE);
				}
				Dot(x, y, 33, WHITE);
				Dot(x, y, 17, 0xFF6887AA);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string AppName(int app)
	{
		GRAY_MWAppInfo info = m_OS.m_Catalog.Info(app);
		if (info)
			return info.Title;
		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected void Shortcut(int app, float x, float y)
	{
		AppIcon(app, x, y);
		if (app == GRAY_EMWApp.TAK)
			Badge(x + 47, y - 43, m_OS.m_Tak.Unread);
		string name = AppName(app);
		float size = Math.Clamp(151 / Math.Max(1, Width(name, true)), 28, 34);
		Center(name, x + 1, y + 99, size, 0xE0000000, true, 157);
		Center(name, x, y + 96, size, WHITE, true, 157);
	}

	//------------------------------------------------------------------------------------------------
	protected void Slot(int slot, float shift = 0)
	{
		GRAY_MWHome home = m_OS.m_Home;
		int app = home.Layout.At(slot);
		vector pos = GRAY_MWHome.CenterOf(slot, home.Wide);
		float x = pos[0] + shift;
		float y = pos[1];
		if (home.Wide)
		{
			if (slot >= GRAY_MWLayout.DOCK && (x < 466 || x >= 1186))
				return;
			float scale = 0.85;
			if (slot < GRAY_MWLayout.DOCK)
				scale = 0.73;
			Place(x, y, scale);
			PaintSlot(home, app, slot, 0, 0);
			Place();
			return;
		}
		if (x >= -85 && x <= 805)
			PaintSlot(home, app, slot, x, y);
	}

	//------------------------------------------------------------------------------------------------
	protected void PaintSlot(GRAY_MWHome home, int app, int slot, float x, float y)
	{
		if (home.Moving)
		{
			if (slot == home.Target)
			{
				Box(x - 78, y - 78, 156, 207, 0x8E559AC9, 25);
			}
			if (!app || slot == home.From)
			{
				Dot(x, y, 58, 0x939FD5F6, 4);
				return;
			}
		}
		if (!app)
			return;
		Shortcut(app, x, y);
		if (!home.Moving)
			Zone(GRAY_EMWAction.LAUNCH, x - 83, y - 85, 166, 214, app);
	}

	//------------------------------------------------------------------------------------------------
	protected void Grid(int page, float shift)
	{
		int start = GRAY_MWLayout.DOCK + page * GRAY_MWLayout.PAGE;
		for (int i; i < GRAY_MWLayout.PAGE; i++)
			Slot(start + i, shift);
	}

	//------------------------------------------------------------------------------------------------
	protected void PageBar(GRAY_MWHome home)
	{
		int pages = home.Layout.Pages();
		if (home.Moving)
			pages++;
		if (pages <= 1)
			return;
		int count = Math.Min(9, pages);
		int first = Math.ClampInt(home.Page - 4, 0, pages - count);
		for (int i; i < count; i++)
		{
			float x = 360 + 61 * (i - (count - 1) * 0.5);
			int page = first + i;
			if (page == home.Page)
				Box(x - 17, 1092, 34, 16, WHITE, 8);
			else if (page == home.Layout.Pages())
			{
				Bar(x - 12, 1100, x + 12, 1100, 4, BLUE);
				Bar(x, 1088, x, 1112, 4, BLUE);
			}
			else
				Dot(x, 1100, 8, DIM);
			if (!home.Moving)
				Zone(GRAY_EMWAction.DESK_PAGE, x - 30, 1066, 60, 70, page);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Home()
	{
		GRAY_MWHome home = m_OS.m_Home;
		Wallpaper();
		Zone(GRAY_EMWAction.DESKTOP, 0, m_View.Top(), m_View.Right(), m_View.Bottom() - m_View.Top());
		bool empty = home.Layout.Pages() == 1;
		for (int i; i < GRAY_MWLayout.PAGE && empty; i++)
			empty = !home.Layout.At(GRAY_MWLayout.DOCK + i);

		if (home.Wide)
			WideHome(home, empty);
		else
			TallHome(home, empty);

		Grid(home.Page, home.Offset);
		if (home.Offset > 0 && home.Page > 0)
			Grid(home.Page - 1, home.Offset - 720);
		if (home.Offset < 0 && home.Page < home.Layout.Pages() - 1)
			Grid(home.Page + 1, home.Offset + 720);
		if (home.Wide)
			Place(466, -446);
		PageBar(home);
		Place();
		for (int j; j < GRAY_MWLayout.DOCK; j++)
			Slot(j);

		if (home.Moving)
		{
			float x = Math.Clamp(home.Finger[0], 83, 637);
			float y = Math.Clamp(home.Finger[1] - 20, 146, 1310);
			if (home.Wide)
			{
				x = Math.Clamp(home.Finger[0], 90, 1470);
				y = Math.Clamp(home.Finger[1] - 20, 139, 583);
			}
			Dot(x, y, 68, WHITE);
			Shortcut(home.Moving, x, y);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TallHome(GRAY_MWHome home, bool empty)
	{
		// Shade the sunlit ridge only on populated grids. Keep the idle wallpaper clear.
		if (!empty || home.Moving)
			Box(0, 0, 720, 1560, 0xA0060C13);
		if (home.Moving)
		{
			Box(0, m_View.Top(), 720, m_View.Bottom() - m_View.Top(), 0x62060C13);
			Center("Move app", 360, 162, 50, WHITE, true);
			if (home.Page > 0)
				Stroke({34, 581, 12, 602, 34, 623}, 6, BLUE);
			if (home.Page < home.Layout.Pages())
				Stroke({686, 581, 708, 602, 686, 623}, 6, BLUE);
		}
		else
		{
			if (empty)
			{
				LargeTime(290, 151);
				Center(m_OS.m_sDate, 360, 401, 37, WHITE, true);
				Mark(360, 829, 1.2);
			}
			else
			{
				LargeTime(155, 97);
				Center(m_OS.m_sDate, 360, 247, 33, WHITE, true);
			}
			DrawerKey();
		}

	}

	//------------------------------------------------------------------------------------------------
	protected void WideHome(GRAY_MWHome home, bool empty)
	{
		Box(0, 0, 1560, 720, 0x8D030B10);
		Box(1301, 57, 194, 610, 0xA408101A, 50);
		if (home.Moving)
		{
			Box(0, m_View.Top(), m_View.Width(), m_View.Bottom() - m_View.Top(), 0x45060C13);
			Center("Move app", 261, 333, 50, WHITE, true);
			if (home.Page > 0)
				Stroke({69, 339, 48, 360, 69, 381}, 6, BLUE);
			if (home.Page < home.Layout.Pages())
				Stroke({1491, 339, 1512, 360, 1491, 381}, 6, BLUE);
			return;
		}

		float clock = 258;
		float size = 110;
		if (empty)
		{
			clock = 391;
			size = 148;
			Mark(924, 427, 1.3);
		}
		else
			size = Math.Min(size, 385 / Math.Max(1, Width(m_OS.m_sTime)));
		Place(clock - 360, 0);
		LargeTime(259, size);
		Center(m_OS.m_sDate, 360, 371, 36, WHITE, true);
		Place(clock - 360, -461);
		DrawerKey();
		Place();
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawerKey()
	{
		Box(219, 959, 282, 88, 0xDF222F3C, 44);
		Stroke({254, 1012, 272, 994, 290, 1012}, 5, WHITE);
		Center("All apps", 388, 1004, 36, WHITE, true);
		Zone(GRAY_EMWAction.DRAWER, 195, 934, 330, 130);
	}

	//------------------------------------------------------------------------------------------------
	protected void Drawer()
	{
		int count = m_OS.m_Catalog.Count();
		float shift = BeginList(GRAY_EMWList.DRAWER, 210, 235 + count * 166);
		for (int i; i < count; i++)
		{
			float y = 313 + i * 166 - shift;
			if (!InList(y, 83))
				continue;
			int app = m_OS.m_Catalog.At(i);
			AppIcon(app, 102, y);
			Label(AppName(app), 200, y, 42, WHITE, false, 0, 405);
			Stroke({622, y - 14, 637, y, 622, y + 14}, 5, DIM);
			Box(185, y + 81, 460, 2, LINE);
			Zone(GRAY_EMWAction.LAUNCH, 17, y - 81, 646, 162, app);
		}
		EndList();
		Column();
		Header("All apps");
		if (m_View.Landscape())
			LauncherInfo();
	}

	//------------------------------------------------------------------------------------------------
	protected void Recent()
	{
		Wallpaper();
		Box(0, 0, m_View.Width(), m_View.Height(), 0xBA060F18);
		float shift = BeginList(GRAY_EMWList.RECENT, 210, 240 + m_OS.m_aRecent.Count() * 247);
		if (m_OS.m_aRecent.IsEmpty())
			Center("No recent apps", 360, 525, 42, DIM);
		foreach (int i, int app : m_OS.m_aRecent)
		{
			float y = 367 + i * 247 - shift;
			if (!InList(y, 105))
				continue;
			Box(42, y - 101, 622, 202, 0xF4202A34, 38);
			AppIcon(app, 144, y);
			Label(AppName(app), 242, y, 42, WHITE, true, 0, 300);
			Zone(GRAY_EMWAction.LAUNCH, 42, y - 101, 506, 202, app);
			Bar(590, y - 15, 620, y + 15, 5, DIM);
			Bar(620, y - 15, 590, y + 15, 5, DIM);
			Zone(GRAY_EMWAction.DISMISS, 548, y - 78, 125, 156, app);
		}
		EndList();
		Column();
		Header("Recent apps");
		if (m_View.Landscape())
			LauncherInfo();
	}

	//------------------------------------------------------------------------------------------------
	protected void LauncherInfo()
	{
		Mark(360, 330, 1.15);
		LargeTime(466, 114);
		Center(m_OS.m_sDate, 360, 564, 36, DIM);
	}

	//------------------------------------------------------------------------------------------------
	protected void Application()
	{
		if (m_OS.m_Apps.Current)
		{
			GRAY_MWApp app = m_OS.m_Apps.Current;
			m_bLegacy = m_View.Landscape() && !app.SupportsLandscape();
			if (m_bLegacy)
				FitPanel(68, 1458, m_View.Left(), m_View.Right(), m_View.Top(), m_View.Bottom());
			app.DrawApp(this);
			EndAppList();
			m_bLegacy = false;
			Place();
			return;
		}
		if (!m_OS.m_bShade)
			Header(AppName(m_OS.m_eApp));
	}
}

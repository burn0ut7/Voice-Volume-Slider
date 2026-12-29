class GRAY_MilkyWayScreen : GRAY_MWLauncherScreen
{
	//------------------------------------------------------------------------------------------------
	void Show(GRAY_MWSession os)
	{
		if (!m_Pixels || !m_Glass)
			return;
		os.SyncApp();
		if (!Bind(os.m_Orientation.View) && !os.m_bRedraw && !FeedChanged())
		{
			Pump(m_bVideo || m_bNative);
			return;
		}
		m_OS = os;
		m_OS.m_bRedraw = false;
		m_aAreas.Clear();
		m_OS.m_Scroll.m_eList = GRAY_EMWList.NONE;
		Place();
		BeginContent(os.m_Apps.Current);
		BeginFrame(DisplayColor(INK), m_View.Width(), m_View.Height());
		if (!m_OS.m_bScreen)
		{
			Zone(GRAY_EMWAction.WAKE, 0, 0, m_View.Width(), m_View.Height());
			EndFrame();
			return;
		}

		if (m_OS.m_bLocked)
			Lock();
		else
		{
			if (m_OS.m_Home.Moving)
				Home();
			else if (m_OS.m_eEdit)
				Editor();
			else if (m_OS.m_eApp >= GRAY_EMWApp.ADDON)
				Application();
			else
			{
				switch (m_OS.m_eApp)
				{
					case GRAY_EMWApp.TAK: Field(); break;
					case GRAY_EMWApp.COMPASS: Compass(); break;
					case GRAY_EMWApp.NOTES: Notes(); break;
					case GRAY_EMWApp.SETTINGS: Settings(); break;
					case GRAY_EMWApp.ABOUT: About(); break;
					case GRAY_EMWApp.RECENT: Recent(); break;
					case GRAY_EMWApp.DRAWER: Drawer(); break;
					default: Home();
				}
			}
			Place();
			Navigation();
			if (m_OS.m_bShade)
				Shade();
		}

		Place();
		Status();
		if (m_OS.m_fVolume > 0 && !m_OS.m_bShade)
		{
			if (m_View.Landscape())
				Place(720, -211);
			Volume();
			Place();
		}
		if (!m_OS.m_Home.Moving && (m_OS.m_bGuide || m_OS.m_bShowControls))
		{
			foreach (GRAY_MWTarget area : m_aAreas)
				Outline(area, false);
		}
		GRAY_MWTarget pressed = m_OS.Pressed();
		if (m_View.Landscape())
			Place(390, 0);
		bool showAlerts = m_OS.m_eApp == GRAY_EMWApp.TAK && m_OS.m_Tak.View == GRAY_EMWTakView.ALERTS;
		if (m_OS.m_fToast > 0 && !m_OS.m_bLocked && !showAlerts)
		{
			Box(72, 222, 576, 96, WHITE, 48);
			Center(m_OS.m_sToast, 360, 269, 37, INK, true, 534);
		}
		if (m_OS.m_Tak.Notice && m_OS.m_Tak.Banner > 0 && !m_OS.m_bLocked && !m_OS.m_bShade && !m_OS.m_eEdit && m_OS.m_Tak.Unread && (!pressed || (pressed.m_eAction == GRAY_EMWAction.TAK && pressed.m_iValue == GRAY_EMWTakCommand.NOTIFICATION)))
		{
			Box(22, 77, 676, 137, 0xFC1B2835, 26);
			ChatIcon(81, 148, CYAN);
			Label(m_OS.m_Tak.Notice.Name, 138, 117, 36, WHITE, true, 0, 462);
			Label(m_OS.m_Tak.Notice.Preview(), 138, 174, 32, DIM, false, 0, 521);
			Badge(644, 122, m_OS.m_Tak.Unread);
			TakZone(GRAY_EMWTakCommand.NOTIFICATION, 22, 77, 676, 137);
		}
		Place();
		if (pressed)
			Outline(pressed, true);
		FinishDisplay();
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishDisplay()
	{
		Place();
		if (m_OS.m_bNight)
			Box(0, 0, m_View.Width(), m_View.Height(), 0x68360403);
		if (m_OS.m_iBrightness < 10)
		{
			int alpha = (10 - m_OS.m_iBrightness) * 20;
			Box(0, 0, m_View.Width(), m_View.Height(), alpha << 24);
		}
		EndFrame();
	}

	//------------------------------------------------------------------------------------------------
	protected void Outline(GRAY_MWTarget area, bool down)
	{
		vector low, high;
		if (!area.Pixels(low, high))
			return;
		float x = low[0] + 3;
		float y = low[1] + 3;
		float w = (high[0] - low[0]) - 6;
		float h = (high[1] - low[1]) - 6;
		array<float> edge = {};
		m_Pixels.TessellateRoundedRectangle(Vector(x, y, 0), Vector(w, h, 0), Math.Min(17, Math.Min(w, h) / 2), 6, RectangleCorner.All, edge);
		if (down)
		{
			Fill(edge, 0x409DDFFF);
			Stroke(edge, 5, WHITE, true, 1.5);
		}
		else
			Stroke(edge, 4, 0xC8F9F6EB, true, 1.5);
	}

	//------------------------------------------------------------------------------------------------
	protected void Status()
	{
		float width = m_View.Right();
		if (m_OS.m_bLocked || m_OS.m_bShade)
			width = m_View.Width();
		Box(0, 0, width, 65, 0xAA080E14);
		Label(m_OS.m_sTime, 57, 36, 32, WHITE, true);
		if (m_View.Landscape())
			Place(width - 720, 0);
		if (m_OS.m_Tak.Unread && !m_OS.m_bLocked)
			Dot(424, 35, 11, 0xFFEE4252);
		if (m_OS.m_bGPS)
			Crosshair(543, 35, 17, WHITE);
		if (m_OS.m_bNight)
		{
			Dot(484, 34, 14, GOLD);
			Dot(490, 29, 12, INK);
		}
		Speaker(596, 35, 0.5, WHITE);
		for (int i; i < 5; i++)
		{
			int tint = LINE;
			if (i * 2 < m_OS.m_iVolume)
				tint = WHITE;
			float h = 7 + i * 5;
			Box(622 + i * 9, 48 - h, 6, h, tint);
		}
		Place();
		if (!m_OS.m_bLocked)
			Zone(GRAY_EMWAction.SHADE, 0, 0, m_View.Right(), 68);
	}

	//------------------------------------------------------------------------------------------------
	protected void Lock()
	{
		Wallpaper();
		float shift = m_OS.m_fSwipe;
		if (m_View.Landscape())
		{
			Box(0, 0, 1560, 720, 0xC503070C);
			Place(40, 38);
		}
		Mark(360, 161 - shift, 1.2);
		Center("M I L K Y   W A Y", 360, 234 - shift, 30, WHITE, true);
		LargeTime(392 - shift, 166);
		Center(m_OS.m_sDate, 360, 516 - shift, 37, WHITE, true);
		if (m_View.Landscape())
			Place(750, -958);
		float y = 1350 - shift;
		if (m_View.Landscape())
			Box(287, y - 73, 146, 214, 0xF014202C, 73);
		Stroke({339, y, 339, y - 18, 346, y - 34, 360, y - 38, 374, y - 34, 381, y - 18, 381, y}, 7, WHITE);
		Box(328, y - 5, 64, 51, WHITE, 12);
		Dot(360, y + 18, 7, INK);
		Bar(360, y + 20, 360, y + 31, 6, INK);
		Stroke({340, y + 108, 360, y + 89, 380, y + 108}, 5, WHITE);
		if (m_View.Quarter() == 2)
			Box(220, 1488, 280, 9, WHITE, 4);
		else
			Box(220, 1517, 280, 9, WHITE, 4);
		Place();
		Zone(GRAY_EMWAction.UNLOCK, 0, 0, m_View.Width(), m_View.Height());
		if (m_View.Landscape())
			Zone(GRAY_EMWAction.UNLOCK, 996, 280, 228, 268, 1);
		else
			Zone(GRAY_EMWAction.UNLOCK, 250, 1248, 220, 244, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void NavKey(GRAY_EMWAction action, float x, float y, float w, float h)
	{
		Zone(action, x - w * 0.5, y - h * 0.5, w, h);
		if (action == GRAY_EMWAction.BACK)
			Stroke({x + 14, y - 21, x - 14, y, x + 14, y + 21}, 6, WHITE);
		else if (action == GRAY_EMWAction.HOME)
			Dot(x, y, 21, WHITE, 5);
		else if (action == GRAY_EMWAction.RECENTS)
		{
			for (int i; i < 3; i++)
				Box(x - 19 + i * 16, y - 20, 6, 40, WHITE, 3);
		}
		else
		{
			Stroke({x - 21, y - 12, x + 4, y - 22, x + 20, y + 12, x - 5, y + 22}, 4, BLUE, true);
			Stroke({x - 31, y + 1, x - 26, y + 15, x - 17, y + 23, x - 18, y + 14}, 4, BLUE);
			Stroke({x + 31, y - 1, x + 26, y - 15, x + 17, y - 23, x + 18, y - 14}, 4, BLUE);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Navigation()
	{
		if (m_View.Landscape())
		{
			Box(1440, 0, 120, 720, 0xFF080F16);
			NavKey(GRAY_EMWAction.ROTATE, 1497, 90, 114, 180);
			NavKey(GRAY_EMWAction.RECENTS, 1497, 270, 114, 180);
			NavKey(GRAY_EMWAction.HOME, 1497, 450, 114, 180);
			NavKey(GRAY_EMWAction.BACK, 1497, 630, 114, 180);
			return;
		}
		Box(0, 1458, 720, 102, 0xFF080F16);
		if (m_View.Quarter() == 2)
		{
			NavKey(GRAY_EMWAction.BACK, 90, 1509, 180, 102);
			NavKey(GRAY_EMWAction.HOME, 270, 1509, 180, 102);
			NavKey(GRAY_EMWAction.RECENTS, 450, 1509, 180, 102);
			NavKey(GRAY_EMWAction.ROTATE, 630, 1509, 180, 102);
			return;
		}
		NavKey(GRAY_EMWAction.BACK, 135, 1509, 228, 102);
		NavKey(GRAY_EMWAction.HOME, 360, 1509, 210, 102);
		NavKey(GRAY_EMWAction.RECENTS, 535, 1509, 140, 102);
		NavKey(GRAY_EMWAction.ROTATE, 657, 1509, 104, 102);
	}

	//------------------------------------------------------------------------------------------------
	protected void Speaker(float x, float y, float s, int tint)
	{
		Box(x - 27 * s, y - 10 * s, 15 * s, 20 * s, tint);
		Fill({x - 15 * s, y - 10 * s, x + s, y - 24 * s, x + s, y + 24 * s, x - 15 * s, y + 10 * s}, tint);
		if (m_OS.m_iVolume)
		{
			Stroke({x + 10 * s, y - 13 * s, x + 16 * s, y, x + 10 * s, y + 13 * s}, 5 * s, tint);
			Stroke({x + 20 * s, y - 22 * s, x + 28 * s, y, x + 20 * s, y + 22 * s}, 5 * s, tint);
		}
		else
		{
			Bar(x + 10 * s, y - 10 * s, x + 30 * s, y + 10 * s, 5 * s, tint);
			Bar(x + 30 * s, y - 10 * s, x + 10 * s, y + 10 * s, 5 * s, tint);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Volume()
	{
		Box(570, 326, 131, 542, 0xFF283544, 62);
		Speaker(635, 399, 1, WHITE);
		Zone(GRAY_EMWAction.SOUND, 568, 326, 138, 123);
		Box(618, 473, 34, 332, INK, 17);
		float n = 332 * m_OS.m_iVolume / 10.0;
		Box(618, 805 - n, 34, n, BLUE, 17);
		Dot(635, 805 - n, 28, WHITE);
		Zone(GRAY_EMWAction.LEVEL, 568, 449, 138, 380, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Slider(GRAY_EMWAction action, string name, int value, float y)
	{
		Label(name, 50, y - 68, 37, WHITE);
		Label((value * 10).ToString() + "%", 667, y - 68, 35, BLUE, true, 1);
		Box(74, y - 10, 572, 20, 0xFF404F5C, 10);
		float amount = 57.2 * value;
		Box(74, y - 10, amount, 20, BLUE, 10);
		Dot(74 + amount, y, 25, WHITE);
		Zone(action, 50, y - 53, 620, 106);
	}

	//------------------------------------------------------------------------------------------------
	protected void Shade()
	{
		Box(0, 0, m_View.Width(), m_View.Height(), 0x9F060C13);
		m_aAreas.Clear();
		Zone(GRAY_EMWAction.SHADE, 0, 0, m_View.Width(), m_View.Height());
		if (m_View.Landscape())
		{
			Box(0, 0, 1560, 595, 0xFF151E28);
			Zone(GRAY_EMWAction.NONE, 0, 68, 1560, 506);
			Column(0, 68, 527, 69, 508);
		}
		else
			Box(0, -63, 720, 956, 0xFF151E28, 48);
		if (!m_View.Landscape())
			Zone(GRAY_EMWAction.NONE, 0, 68, 720, 760);
		Label(m_OS.m_sDate, 48, 147, 40, WHITE, true);
		Dot(619, 148, 22, WHITE, 6);
		Box(610, 117, 18, 23, PANEL);
		Bar(619, 116, 619, 146, 7, WHITE);
		Zone(GRAY_EMWAction.POWER, 553, 72, 140, 138);
		Button(GRAY_EMWAction.GPS, "Location", 42, 248, 305, 0, m_OS.m_bGPS);
		Button(GRAY_EMWAction.NIGHT, "Night light", 373, 248, 305, 0, m_OS.m_bNight);
		Button(GRAY_EMWAction.SOUND, "Sound", 42, 362, 305, 0, m_OS.m_iVolume > 0);
		Button(GRAY_EMWAction.LAUNCH, "Settings", 373, 362, 305, GRAY_EMWApp.SETTINGS);
		Column(1, 435, 878, 85, 507);
		Slider(GRAY_EMWAction.LIGHT, "Brightness", m_OS.m_iBrightness, 581);
		Slider(GRAY_EMWAction.LEVEL, "Touch sounds", m_OS.m_iVolume, 750);
		if (m_OS.m_Tak.Notice && m_OS.m_Tak.Unread)
		{
			if (m_View.Landscape())
				Place(456, -340, 0.91);
			Box(28, 926, 664, 176, PANEL, 29);
			ChatIcon(91, 1016, CYAN);
			Label(m_OS.m_Tak.Notice.Name, 152, 979, 39, WHITE, true, 0, 391);
			Label(m_OS.m_Tak.Notice.Preview(), 152, 1047, 35, DIM, false, 0, 486);
			Badge(633, 970, m_OS.m_Tak.Unread);
			TakZone(GRAY_EMWTakCommand.NOTIFICATION, 28, 926, 664, 176);
		}
		if (m_View.Landscape())
			Place(420, -298);
		Box(262, 840, 196, 9, DIM, 4);
		Zone(GRAY_EMWAction.SHADE, 211, 809, 298, 82);
	}

	//------------------------------------------------------------------------------------------------
	protected void Settings()
	{
		float shift;
		if (m_View.Landscape())
			Column();
		else
			shift = BeginList(GRAY_EMWList.SETTINGS, 210, 1962);
		Slider(GRAY_EMWAction.LIGHT, "Brightness", m_OS.m_iBrightness, 373 - shift);
		Slider(GRAY_EMWAction.LEVEL, "Touch sounds", m_OS.m_iVolume, 549 - shift);
		Row(GRAY_EMWAction.NIGHT, "Night light", 687 - shift, 0, "", m_OS.m_bNight);
		if (m_View.Landscape())
			shift = BeginList(GRAY_EMWList.SETTINGS, 741, 1962);
		Row(GRAY_EMWAction.GPS, "Location", 807 - shift, 0, "", m_OS.m_bGPS);
		string timeout = "Never";
		if (m_OS.m_iTimeout)
			timeout = m_OS.m_iTimeout.ToString() + " s";
		Row(GRAY_EMWAction.TIMEOUT, "Screen timeout", 927 - shift, 0, timeout);
		Row(GRAY_EMWAction.CALLSIGN, "Callsign", 1047 - shift, 0, m_OS.m_sName);
		Row(GRAY_EMWAction.CLOCK, "24-hour clock", 1167 - shift, 0, "", !m_OS.m_bClock12);
		Row(GRAY_EMWAction.SECONDS, "Show seconds", 1287 - shift, 0, "", m_OS.m_bSeconds);
		Row(GRAY_EMWAction.AWAKE, "Keep ATAK awake", 1407 - shift, 0, "", m_OS.m_bKeepAwake);
		Row(GRAY_EMWAction.HEADING, "Track up", 1527 - shift, 0, "", m_OS.m_Map.m_bTrackUp);
		Row(GRAY_EMWAction.GUIDES, "Show controls", 1647 - shift, 0, "", m_OS.m_bShowControls);
		Row(GRAY_EMWAction.MOUNT, "Chest mount", 1767 - shift, 0, m_OS.m_Home.Layout.MountName());
		Row(GRAY_EMWAction.DEVICE, "About phone", 1887 - shift);
		EndList();
		Header("Settings");
	}

	//------------------------------------------------------------------------------------------------
	protected void About()
	{
		Column(0, 68, 809);
		Header("About phone");
		Mark(360, 430, 2.8);
		Center("Milky Way", 360, 616, 69, WHITE, true);
		Center("1080 x 2340", 360, 724, 43, DIM);
		Column(1, 758, 1310);
		Box(60, 880, 600, 2, LINE);
		Label("Map source", 60, 968, 40);
		Label("Game world", 660, 968, 38, BLUE, false, 1);
		Label("Storage", 60, 1091, 40);
		Label("This session", 660, 1091, 38, BLUE, false, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Notes()
	{
		Column();
		float shift = BeginList(GRAY_EMWList.NOTES, 210, 270 + m_OS.m_aNotes.Count() * 120, 1250);
		if (m_OS.m_aNotes.IsEmpty())
			Center("No notes", 360, m_OS.m_Scroll.m_fTop + 295, 45, DIM);
		foreach (int i, string text : m_OS.m_aNotes)
		{
			float y = 304 + i * 120 - shift;
			if (InList(y))
				Row(GRAY_EMWAction.EDIT_NOTE, text, y, i);
		}
		EndList();
		Header("Notes");
		if (m_View.Landscape())
		{
			AppIcon(GRAY_EMWApp.NOTES, 360, 385);
			Column(0, 1250, 1458, 486, 687);
		}
		Box(0, 1250, 720, 208, INK);
		if (m_OS.m_aNotes.Count() < GRAY_MWSession.NOTE_LIMIT)
			Button(GRAY_EMWAction.EDIT_NOTE, "+   New note", 181, 1300, 358, -1, true);
		else
			Center("24 notes saved", 360, 1344, 36, DIM);
	}

	//------------------------------------------------------------------------------------------------
	protected void Editor()
	{
		string header = "Callsign";
		if (m_OS.m_eEdit == GRAY_EMWEdit.NOTE)
			header = "Note";
		if (m_OS.m_eEdit == GRAY_EMWEdit.POINT)
			header = "Point name";
		if (m_OS.m_eEdit == GRAY_EMWEdit.APP)
			header = m_OS.m_Apps.TextTitle;
		if (m_OS.m_eEdit == GRAY_EMWEdit.TAK)
			header = m_OS.m_Tak.Prompt;
		Column(0, 68, 859);
		Header(header);
		Box(34, 254, 652, 389, PANEL, 24);
		string text = m_OS.m_sDraft + "|";
		int start;
		int size = 39;
		int rows = 6;
		int step = 56;
		if (text.Length() > 72)
		{
			size = 32;
			rows = 9;
			step = 40;
		}
		for (int row; row < rows && start < text.Length(); row++)
		{
			int n = 1;
			while (n < text.Length() - start && Width(text.Substring(start, n + 1)) * size < 589)
				n++;
			Label(text.Substring(start, n), 63, 295 + row * step, size);
			start += n;
		}
		Label(string.Format("%1 / %2", m_OS.m_sDraft.Length(), m_OS.TextLimit()), 671, 695, 31, DIM, false, 1);
		if (m_OS.m_eEdit == GRAY_EMWEdit.NOTE && m_OS.m_iNote >= 0)
			Button(GRAY_EMWAction.ERASE_NOTE, "Delete", 36, 741, 194, 0, false, RED);
		Button(GRAY_EMWAction.ABORT, "Cancel", 252, 741, 196);
		string save = "Save";
		if (m_OS.m_eEdit == GRAY_EMWEdit.TAK)
			save = "Done";
		Button(GRAY_EMWAction.SAVE, save, 474, 741, 207, 0, true);
		Column(1, 862, 1458);
		Box(0, 862, 720, 596, PANEL);
		int key;
		for (int r; r < 4; r++)
		{
			int count = 10;
			if (r == 2)
				count = 9;
			for (int col; col < count; col++)
			{
				float x = 360 - count * 35 + col * 70;
				float y = 885 + r * 110;
				Box(x + 3, y, 64, 96, 0xFF34434F, 14);
				Center(GRAY_MWSession.KEYS[key], x + 35, y + 48, 42);
				Zone(GRAY_EMWAction.TYPE, x, y - 7, 70, 110, key);
				key++;
			}
		}
		Button(GRAY_EMWAction.SPACE, "Space", 19, 1330, 480);
		Box(517, 1330, 183, 88, BAR, 24);
		Stroke({565, 1374, 590, 1351, 649, 1351, 649, 1397, 590, 1397}, 4, WHITE, true);
		Bar(602, 1363, 624, 1385, 4, WHITE);
		Bar(624, 1363, 602, 1385, 4, WHITE);
		Zone(GRAY_EMWAction.BACKSPACE, 510, 1318, 200, 112);
	}

	//------------------------------------------------------------------------------------------------
	protected void Compass()
	{
		Column();
		if (m_View.Mounted())
			Center("Compass", 360, 184, 48, DIM, true);
		else
			Header("Compass");
		GRAY_MWMap chart = m_OS.m_Map;
		Center(GRAY_MWMap.Degrees(chart.m_fHeading), 360, 354, 100, WHITE);
		Column(1, 426, 1080);
		Dot(360, 761, 297, PANEL);
		array<string> cardinal = {"N", "E", "S", "W"};
		for (int i; i < 72; i++)
		{
			float a = (i * 5 - chart.m_fHeading) * Math.DEG2RAD;
			float u = Math.Sin(a);
			float v = -Math.Cos(a);
			int tint = DIM;
			if (!i)
				tint = RED;
			float length = 271;
			if (i % 6 == 0)
				length = 249;
			Bar(360 + 285 * u, 761 + 285 * v, 360 + length * u, 761 + length * v, 4, tint);
			if (i % 18 == 0)
				Center(cardinal[i / 18], 360 + 208 * u, 761 + 208 * v, 54, tint, true);
		}
		Fill({344, 439, 376, 439, 360, 466}, GOLD);
		float north = -chart.m_fHeading * Math.DEG2RAD;
		float dx = Math.Sin(north);
		float dy = -Math.Cos(north);
		float ax = 360 + dy * 33;
		float ay = 761 - dx * 33;
		float bx = 360 - dy * 33;
		float by = 761 + dx * 33;
		Fill({ax, ay, 360 + dx * 157, 761 + dy * 157, bx, by}, RED);
		Fill({bx, by, 360 - dx * 145, 761 - dy * 145, ax, ay}, DIM);
		Dot(360, 761, 22, WHITE);
		Dot(360, 761, 12, INK);
		Column(0, 1090, 1450, 366, 699);
		if (chart.m_bLocated)
		{
			Center(GRAY_MWMap.Grid(chart.m_vFix), 360, 1178, 55, CYAN, true);
			Center(Math.Round(chart.m_vFix[1]).ToString() + " m  MSL", 360, 1264, 42, DIM);
		}
		else
		{
			Center("Location off", 360, 1134, 38, DIM);
			if (!m_View.Mounted())
				Button(GRAY_EMWAction.GPS, "Enable location", 150, 1191, 420, 0, true);
		}
		if (!m_View.Mounted())
			Button(GRAY_EMWAction.LAUNCH, "Open ATAK", 210, 1336, 300, GRAY_EMWApp.TAK);
	}
}

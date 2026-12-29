//! ATAK has its own settings activity. Use the same live session and profile
//! as the phone settings so GPS, brightness and device controls never diverge.
class GRAY_MWPreferences : GRAY_MWMapPanes
{
	protected float m_fPrefY;
	protected float m_fPrefHeight;
	protected float m_fPrefRight;
	protected float m_fPrefLeft;
	protected ref array<string> m_ChoiceLabels;
	protected string m_sChoiceTitle;
	protected int m_iChosen;

	//------------------------------------------------------------------------------------------------
	protected void Choice(int icon, string title, GRAY_EMWChoice choice, int selected, array<string> options)
	{
		Preference(icon, title, options[selected], GRAY_EMWAction.MAP_CHOICE, choice);
		if (m_OS.m_Map.m_eChoice != choice)
			return;
		m_ChoiceLabels = options;
		m_sChoiceTitle = title;
		m_iChosen = selected;
	}

	//------------------------------------------------------------------------------------------------
	protected void RadioDialog(float bottom)
	{
		float size = Math.Min(780, m_fPrefRight - m_fPrefLeft - 56);
		float left = (m_fPrefRight + m_fPrefLeft - size) * 0.5;
		float height = 182 + 98 * m_ChoiceLabels.Count();
		float top = (bottom + m_View.Top() - height) * 0.5;
		int accent = 0xFF37C1EB;
		// Ignore the wheel and all underlying rows until the dialog closes.
		m_aAreas.Clear();
		m_OS.m_Scroll.m_eList = GRAY_EMWList.NONE;
		Box(0, m_View.Top(), m_fPrefRight, bottom - m_View.Top(), 0x99000000);
		Zone(GRAY_EMWAction.BACK, 0, m_View.Top(), m_fPrefRight, bottom - m_View.Top());
		Box(left, top, size, height, 0xFF272727, 5);
		Zone(GRAY_EMWAction.NONE, left, top, size, height);
		Label(m_sChoiceTitle, left + 29, top + 45, 37, accent, false, 0, size - 55);
		Box(left, top + 87, size, 4, accent);
		foreach (int i, string label : m_ChoiceLabels)
		{
			float y = top + 140 + i * 98;
			Label(label, left + 29, y, 34, WHITE, false, 0, size - 134);
			Dot(left + size - 57, y, 23, 0xFFBBBBBB, 3);
			if (i == m_iChosen)
				Dot(left + size - 57, y, 13, accent);
			Box(left, y + 48, size, 2, 0xFF464646);
			Zone(GRAY_EMWAction.SET_CHOICE, left, y - 49, size, 98, i);
		}
		Center("Cancel", left + size * 0.5, top + height - 45, 34);
		Zone(GRAY_EMWAction.BACK, left, top + height - 90, size, 90);
	}

	//------------------------------------------------------------------------------------------------
	protected void Preference(int icon, string title, string summary, int action, int value = 0, int enabled = -1)
	{
		float y = m_fPrefY + m_fPrefHeight * 0.5;
		m_fPrefY += m_fPrefHeight;
		if (!InList(y, m_fPrefHeight * 0.5))
			return;
		float x = m_fPrefLeft;
		float right = m_fPrefRight - 64;
		TileIcon(icon, x + 50, y);
		Label(title, x + 111, y - 20, 33, WHITE, false, 0, right - x - 164);
		Label(summary, x + 111, y + 23, 27, 0xFFBBBBBB, false, 0, right - x - 164);
		if (enabled == -1)
			Fill({right - 22, y - 12, right - 10, y, right - 22, y + 12}, WHITE);
		else
		{
			int tint = RULE;
			float knob = right - 38;
			if (enabled)
			{
				tint = 0xFF009AB5;
				knob = right - 7;
			}
			Box(right - 54, y - 15, 62, 30, tint, 15);
			Dot(knob, y, 16, WHITE);
		}
		Box(x, y + m_fPrefHeight * 0.5 - 1, m_fPrefRight - x, 2, 0xFF282828);
		Zone(action, x, y - m_fPrefHeight * 0.5, m_fPrefRight - x, m_fPrefHeight, value);
	}

	//------------------------------------------------------------------------------------------------
	protected void Preferences(GRAY_MWMap chart)
	{
		Place();
		m_fPrefLeft = m_View.Left();
		m_fPrefRight = m_View.Right();
		m_fPrefHeight = 116;
		if (!m_View.Landscape())
			m_fPrefHeight = 139;
		Box(0, 0, m_fPrefRight, m_View.Height(), 0xFF000000);
		float top = m_View.Top() + 88;
		float bottom = m_View.Bottom();
		array<string> titles = {"My Preferences", "Callsign and Device Preferences", "Network Preferences", "Tool Preferences", "Display Preferences", "Control Preferences", "Unit Display Format Preferences"};
		array<string> captions = {"", "Callsign, team and role", "Network participation and location", "Toolbars, markers and radio controls", "Brightness, units, map scale and zoom", "Map controls, long press and orientation"};
		array<int> icons = {17, 13, 8, 16, 1, 17};
		int page = chart.m_iPreferencePage;
		array<int> ids = {};
		if (!page)
		{
			for (int i = 1; i < captions.Count(); i++)
			{
				string match = titles[i] + " " + captions[i];
				match.ToUpper();
				if (chart.m_sPreferenceFilter.IsEmpty() || match.Contains(chart.m_sPreferenceFilter))
					ids.Insert(i);
			}
		}
		int count = 4;
		if (page == 0)
			count = ids.Count();
		if (page == 1 || page == 2)
			count = 3;
		if (page == 4)
			count = 7;
		GRAY_MWScroll list = m_OS.m_Scroll;
		list.Begin(GRAY_EMWList.PREFERENCES, top, bottom, top + count * m_fPrefHeight, 0);
		m_fPrefY = top - list.m_fOffset;
		m_ChoiceLabels = null;
		m_fListWidth = m_fPrefRight;
		m_bList = true;
		Zone(GRAY_EMWAction.NONE, 0, top, m_fPrefRight, bottom - top);
		GRAY_MWLayout layout = m_OS.m_Home.Layout;
		switch (page)
		{
			case 0:
				foreach (int id : ids)
					Preference(icons[id], titles[id], captions[id], GRAY_EMWAction.PREFERENCES, id);
				if (ids.IsEmpty())
					Center("No matching preferences", m_fPrefRight * 0.5, top + 138, 33, DIM);
				break;
			case 1:
				Preference(13, "Callsign", m_OS.m_sName, GRAY_EMWAction.CALLSIGN);
				Preference(12, "Team", GRAY_MWTak.TeamName(m_Talk.Team), GRAY_EMWAction.TAK, GRAY_EMWTakCommand.TEAM);
				Preference(17, "Role", GRAY_MWTak.RoleName(m_Talk.Role), GRAY_EMWAction.TAK, GRAY_EMWTakCommand.ROLE);
				break;
			case 2:
				Preference(8, "TAK network", m_Talk.Status, GRAY_EMWAction.TAK, GRAY_EMWTakCommand.CONNECT, m_Talk.Enabled);
				Preference(3, "Location", "Report my position", GRAY_EMWAction.GPS, 0, m_OS.m_bGPS);
				Preference(12, "Blue Force Tracker", "Show team positions", GRAY_EMWAction.LAYER, GRAY_MWMap.L_TRACKS, chart.Visible(GRAY_MWMap.L_TRACKS));
				break;
			case 3:
				Preference(17, "Toolbars", "Arrange map tools", GRAY_EMWAction.TOOLBARS);
				Preference(16, "List view", "Use rows in the tool drawer", GRAY_EMWAction.GRID_LIST, 0, chart.m_bToolList);
				Preference(14, "Marker prefix", "Custom point names", GRAY_EMWAction.PREFIX);
				Preference(8, "Radio Controls", "Wave Relay", GRAY_EMWAction.TAK, GRAY_EMWTakCommand.RADIO);
				break;
			case 4:
				Preference(1, "Brightness", (m_OS.m_iBrightness * 10).ToString() + "%", GRAY_EMWAction.BRIGHTNESS);
				Preference(7, "Night mode", "Warm screen tint", GRAY_EMWAction.NIGHT, 0, m_OS.m_bNight);
				Preference(5, "Unit Display Format Preferences", "Altitude, speed and bearing", GRAY_EMWAction.PREFERENCES, 6);
				Preference(3, "Enable Zoom Controls", "Show plus and minus", GRAY_EMWAction.ZOOM_KEYS, 0, !layout.HideZoom);
				Preference(9, "Scale bar", "Show map distance scale", GRAY_EMWAction.MAP_SCALE, 0, !layout.HideScale);
				Preference(14, "Designate the Map Center", "Show reticle and center grid", GRAY_EMWAction.MAP_RETICLE, 0, layout.CenterReticle);
				Preference(15, "Place names", "Show terrain labels", GRAY_EMWAction.LAYER, GRAY_MWMap.L_NAMES, chart.Visible(GRAY_MWMap.L_NAMES));
				break;
			case 5:
				Preference(6, "Track Up", "Use handset heading", GRAY_EMWAction.HEADING, 0, chart.m_bTrackUp);
				Choice(14, "Action for Long pressing the Map", GRAY_EMWChoice.HOLD, layout.HoldAction, {"Toggle the Toolbar", "Drop a Point", "Place RedX", "Do Nothing"});
				Preference(11, "Keep screen awake", "While inspecting ATAK", GRAY_EMWAction.AWAKE, 0, m_OS.m_bKeepAwake);
				Preference(7, "Orientation", "Rotate the handset", GRAY_EMWAction.ROTATE);
				break;
			case 6:
				Choice(5, "Altitude Units", GRAY_EMWChoice.ALTITUDE, layout.MetricAltitude, {"Feet (ft)", "Meters (m)"});
				Choice(6, "Speed Units", GRAY_EMWChoice.SPEED, layout.SpeedUnits, {"Miles per Hour (mph)", "KM per Hour (kmph)", "Knots (kts)", "Meters Per Second (mps)"});
				Choice(14, "Compass Heading Display", GRAY_EMWChoice.HEADING, layout.Cardinal, {"Numeric", "Cardinal"});
				Choice(9, "Bearing Units", GRAY_EMWChoice.BEARING, layout.Mils, {"Degrees", "Mils"});
				break;
		}
		m_bList = false;
		if (list.m_fLimit > 0)
		{
			Box(m_fPrefRight - 13, list.ThumbTop(), 9, list.m_fThumb, RULE);
			Zone(GRAY_EMWAction.SCROLL, m_fPrefRight - 46, top, 46, bottom - top);
		}
		float x = m_fPrefLeft;
		Box(0, 0, m_fPrefRight, top, DARK);
		Box(0, top - 3, m_fPrefRight, 3, 0xFF14BAE5);
		Stroke({x + 44, top - 62, x + 26, top - 44, x + 44, top - 26}, 5, WHITE);
		GearIcon(x + 94, top - 44);
		Zone(GRAY_EMWAction.BACK, x, top - 88, 142, 88);
		Label("ATAK", x + 150, top - 62, 35, WHITE, true);
		string subtitle = "Settings / " + titles[page];
		if (!page && !chart.m_sPreferenceFilter.IsEmpty())
			subtitle = "Search / " + chart.m_sPreferenceFilter;
		Label(subtitle, x + 150, top - 22, 26, DIM, false, 0, m_fPrefRight - x - 256);
		Dot(m_fPrefRight - 61, top - 53, 16, WHITE, 4);
		Bar(m_fPrefRight - 49, top - 40, m_fPrefRight - 31, top - 22, 5, WHITE);
		Zone(GRAY_EMWAction.PREF_SEARCH, m_fPrefRight - 108, top - 88, 108, 88);
		if (m_ChoiceLabels)
			RadioDialog(bottom);
	}
}

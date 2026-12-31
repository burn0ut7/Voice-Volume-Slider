//! Read-only chest view. The map uses an independent projection and the
//! same live marks, trails, fix and layers as the handheld. No touch capture.
class GRAY_MWGlance : GRAY_MilkyWayScreen
{
	protected ref GRAY_MWMap m_Plot = new GRAY_MWMap();
	protected float m_fRefresh;
	protected float m_fWidth;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWGlance()
	{
		// This case has native landscape UVs. Leave the hand angle alone.
		m_View = new GRAY_MWViewport(1, true);
	}

	//------------------------------------------------------------------------------------------------
	override protected void MapContact(float x, float y, float halfWidth, float up, int index, float down = 44)
	{
		// The hinged display is read-only. Never claim a gameplay action.
	}

	//------------------------------------------------------------------------------------------------
	void Paint(GRAY_MWSession session, IEntity tray, float dt)
	{
		if (!m_Glass || !m_Pixels)
			return;
		m_OS = session;
		GRAY_MWMap chart = session.m_Map;
		m_fRefresh -= dt;
		bool changed = chart.Orient(tray, dt);
		if (!changed && m_fRefresh > 0 && !session.m_bRedraw && !FeedChanged())
			return;
		if (m_fRefresh <= 0)
		{
			m_fRefresh = 0.125;
			chart.Locate(session.m_Apps.Body, session.m_bGPS);
			session.SyncClock();
		}
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float width = workspace.DPIUnscale(1560);
		if (m_fWidth != width)
		{
			m_fWidth = width;
			FrameSlot.SetSize(m_Glass, width, workspace.DPIUnscale(720));
		}
		session.m_bRedraw = false;
		m_aAreas.Clear();
		GRAY_MWApp app = session.m_Apps.Glance();
		Place();
		BeginContent(app);
		BeginFrame(DisplayColor(INK), m_View.Width(), m_View.Height());
		if (app)
			app.OnGlance(this);
		else if (session.m_eApp == GRAY_EMWApp.COMPASS)
			Compass();
		else if (session.m_Tak.Started)
			MapGlance(chart);
		FinishDisplay();
	}

	//------------------------------------------------------------------------------------------------
	protected void MapGlance(GRAY_MWMap chart)
	{
		m_Plot.Mirror(chart);
		if (!m_Atlas)
			m_Atlas = new GRAY_MWAtlas();
		m_Atlas.Paint(this, m_Plot);
		Objects(m_Plot);
		Box(30, 29, 106, 122, 0xDF081118, 34);
		Center("N", 83, 52, 27, WHITE, true);
		Dot(83, 104, 35, DIM, 3);
		Arrow(83, 104, -m_Plot.Rotation(), 30, RED);
		ScaleBar();
		Route();
		Summary();
	}

	//------------------------------------------------------------------------------------------------
	protected void ScaleBar()
	{
		float meters = m_Plot.m_fMetres * 160;
		float step = Math.Pow(10, Math.Floor(Math.Log10(meters)));
		if (meters >= 5 * step)
			step *= 5;
		else if (meters >= 2 * step)
			step *= 2;
		float stop = 53 + step / m_Plot.m_fMetres;
		Box(29, 580, 214, 111, 0xD8071018, 15);
		Stroke({53, 602, 53, 625, stop, 625, stop, 602}, 5, WHITE);
		Label(GRAY_MWMap.Distance(step), 53, 661, 36, WHITE, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Route()
	{
		if (!m_Plot.m_bLocated)
			return;
		vector end;
		string title;
		if (m_Plot.m_Destination)
		{
			end = m_Plot.m_Destination.m_vPosition;
			title = m_Plot.m_Destination.m_sName;
		}
		else if (m_Plot.m_aRoute.IsIndexValid(m_Plot.m_iLeg))
		{
			end = m_Plot.m_aRoute[m_Plot.m_iLeg];
			title = string.Format("Leg %1 of %2", m_Plot.m_iLeg + 1, m_Plot.m_aRoute.Count());
		}
		else
			return;
		float course = GRAY_MWMap.Bearing(m_Plot.m_vFix, end);
		vector pos = m_Plot.Project(end);
		Stroke({520, 360, pos[0], pos[1]}, 7, CYAN, false, 1);
		Box(453, 27, 558, 142, 0xEC08141D, 22);
		Arrow(513, 99, course - m_Plot.Rotation(), 37, CYAN);
		Label(title, 572, 67, 40, WHITE, true, 0, 421);
		Label(GRAY_MWMap.Distance(vector.DistanceXZ(m_Plot.m_vFix, end)) + "   " + GRAY_MWMap.Degrees(course), 572, 127, 39, CYAN, true, 0, 413);
	}

	//------------------------------------------------------------------------------------------------
	protected void Summary()
	{
		GRAY_MWComms tak = m_OS.m_Tak;
		Box(1040, 0, 520, 720, INK);
		Box(1040, 0, 520, 113, PANEL);
		Label(m_OS.m_sName, 1077, 60, 44, WHITE, true, 0, 296);
		Label(m_OS.m_sTime, 1530, 60, 36, DIM, false, 1, 157);
		Arrow(1134, 213, m_Plot.m_fHeading, 51, CYAN);
		Dot(1134, 213, 64, LINE, 5);
		Label(GRAY_MWMap.Degrees(m_Plot.m_fHeading), 1241, 211, 62, CYAN, true, 0, 292);
		if (m_Plot.m_bLocated)
		{
			Label(GRAY_MWMap.Grid(m_Plot.m_vFix), 1079, 326, 57, WHITE, true, 0, 451);
			Label(Math.Round(m_Plot.m_vFix[1]).ToString() + " m MSL", 1080, 406, 38, DIM);
			Label(Math.Round(m_Plot.m_fSpeed).ToString() + " km/h", 1524, 406, 38, DIM, false, 1);
		}
		else
			Center("Location off", 1300, 363, 46, GOLD, true);
		Bar(1076, 466, 1523, 466, 2, LINE);
		int signal = GOLD;
		string source = tak.Status;
		if (tak.Self)
		{
			signal = 0xFF76E7A8;
			source = tak.Wave.Transport();
			if (tak.Wave.Live())
				source = tak.Wave.Radio.NodeName();
		}
		else if (tak.Wave.Network)
			source = tak.Wave.State();
		Mast(1111, 536, signal);
		Label(source, 1177, 537, 43, signal, true, 0, 343);
		FriendIcon(1111, 645, BLUE);
		Label(tak.Fixes().ToString(), 1166, 643, 45, WHITE, true);
		ChatIcon(1290, 645, WHITE);
		Label(tak.Unread.ToString(), 1335, 643, 45, WHITE, true, 0, 93);
		int alerts = tak.Alerts();
		if (alerts)
		{
			AlertIcon(1465, 641, RED);
			Badge(1501, 615, alerts);
		}
	}
}

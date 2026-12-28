#ifdef ENABLE_DIAG
// Uses the existing radio canvas and its non-interactive layout. The ground
// page reads the actual field when receiving. Pinned views use the bench.
class GRAY_RayPlot : GRAY_RadioPlot
{
	static const int RAYS = 13;
	static const int SCATTER = 14;
	static const int TRACE = 4;
	protected ref GRAY_RayScan m_Scan;
	protected float m_fNextRay;
	protected int m_iLastRay;
	protected GRAY_FieldLink m_LastLink;
	protected GRAY_RadioField m_LastField;
	protected float m_fReceipt;
	protected string m_sReceipt;
	protected float m_fBottom;
	protected float m_fScale;

	//------------------------------------------------------------------------------------------------
	override void Close()
	{
		super.Close();
		m_iLastRay = 0;
		m_fNextRay = 0;
		m_LastLink = null;
		m_LastField = null;
		m_fReceipt = 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool RayPanel(int panel)
	{
		return panel == RAYS || panel == SCATTER;
	}

	//------------------------------------------------------------------------------------------------
	protected static int Tint(GRAY_GroundRay ray)
	{
		if (!ray || ray.Reason != GRAY_GroundRay.CLEAR)
			return MUTED;
		if (Math.AbsFloat(ray.Value) < 0.05)
			return MUTED;
		if (ray.Value < 0)
			return CLOSED;
		return OPEN;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Signed(float number, int digits)
	{
		string value = number.ToString(-1, digits);
		if (number > 0)
			return "+" + value;
		return value;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Fraction(float value)
	{
		if (value != 0 && Math.AbsFloat(value) < 0.0005)
		{
			if (value < 0)
				return "> -0.05%";
			return "< 0.05%";
		}
		return (value * 100).ToString(-1, 1) + "%";
	}

	//------------------------------------------------------------------------------------------------
	protected static string Axes(GRAY_FieldLink link)
	{
		if (link.TxFit < 0 && link.RxFit < 0)
			return "HH";
		if (link.TxFit < 0)
			return "HV";
		if (link.RxFit < 0)
			return "VH";
		return "VV";
	}

	//------------------------------------------------------------------------------------------------
	protected float ProfileY(float height)
	{
		return Math.Clamp(169 - (height - m_fBottom) * m_fScale, 84, 169);
	}

	//------------------------------------------------------------------------------------------------
	protected void Vertex(LineDrawCommand line, float x, float y)
	{
		line.m_Vertices.Insert(x);
		line.m_Vertices.Insert(y);
	}

	//------------------------------------------------------------------------------------------------
	protected void Profile(GRAY_FieldLink link, GRAY_GroundRay ray)
	{
		GRAY_RadioPath path = link.Path;
		vector a = path.Source;
		vector b = path.Listener;
		if (ray && ray.Fitted)
		{
			a = ray.Source;
			b = ray.Listener;
		}
		m_fBottom = Math.Min(a[1], b[1]);
		float top = Math.Max(a[1], b[1]);
		int n = path.Segments;
		for (int i = 0; i <= n; i++)
		{
			m_fBottom = Math.Min(m_fBottom, path.Level(i));
			top = Math.Max(top, path.Level(i));
		}
		m_fScale = 85 / Math.Max(1, top - m_fBottom);
		Box(18, 67, 484, 113, 0xFF13232C);
		LineDrawCommand terrain = Stroke(MUTED, 1);
		for (int i = 0; i <= n; i++)
			Vertex(terrain, 28 + 464.0 * i / n, ProfileY(path.Level(i)));

		float start = ProfileY(a[1]);
		float end = ProfileY(b[1]);
		LineDrawCommand direct = Stroke(BLUE, 2);
		Vertex(direct, 28, start);
		Vertex(direct, 492, end);
		if (ray && ray.Fitted && !ray.LeftPatch())
		{
			float x = 28 + Math.Clamp(vector.DistanceXZ(a, ray.Hit) / Math.Max(1, vector.DistanceXZ(a, b)), 0, 1) * 464;
			float y = ProfileY(ray.Hit[1]);
			int color = Tint(ray);
			LineDrawCommand legs = Stroke(color, 2);
			Vertex(legs, 28, start);
			Vertex(legs, x, y);
			Vertex(legs, 492, end);
			Box(x - 3, y - 3, 6, 6, color);
		}
		Box(25, start - 3, 6, 6, BLUE);
		Box(489, end - 3, 6, 6, BLUE);
		Text(22, 66, "TX", MUTED, 14, 1);
		Text(480, 66, "RX", MUTED, 14, 1);
	}

	//------------------------------------------------------------------------------------------------
	// +/- one wavelength around today's RX height. Plot only connected
	// samples. Opposition is a phase crossing, not necessarily silence.
	protected void HeightSweep(GRAY_FieldLink link)
	{
		if (!m_Scan)
			m_Scan = new GRAY_RayScan();
		m_Scan.Sweep(link);
		float wave = link.Path.Wavelength;
		Text(18, 317, "RX HEIGHT", GOLD, 15, 1);
		Text(112, 317, "+/- " + wave.ToString(-1, 2) + " m   /   same plane", MUTED, 15);
		Text(335, 317, "Red   180 deg phase", CLOSED, 15, 1);
		Box(18, 341, 484, 73, 0xFF13232C);
		float low = -1;
		float high = 1;
		for (int i = 0; i < GRAY_RayScan.COUNT; i++)
		{
			if (m_Scan.Valid[i])
			{
				low = Math.Min(low, m_Scan.Level[i]);
				high = Math.Max(high, m_Scan.Level[i]);
			}
		}
		// Interpolated opposition points can be deeper than both samples.
		foreach (vector point : m_Scan.Dips)
		{
			low = Math.Min(low, point[1]);
			high = Math.Max(high, point[1]);
		}
		float scale = 59 / (high - low);
		float center = 348 + high * scale;
		float step = 472.0 / (2 * GRAY_RayScan.SIDE);
		int first = -1;
		for (int i = 0; i <= GRAY_RayScan.COUNT; i++)
		{
			if (i < GRAY_RayScan.COUNT && m_Scan.Valid[i])
			{
				if (first < 0)
					first = i;
			}
			else if (first >= 0)
			{
				Box(24 + first * step, center, Math.Max(1, (i - first - 1) * step), 1, RULE);
				first = -1;
			}
		}
		Box(260, 344, 1, 67, GOLD);
		LineDrawCommand line;
		for (int i = 1; i < GRAY_RayScan.COUNT; i++)
		{
			if (!m_Scan.Valid[i] || !m_Scan.Valid[i - 1])
			{
				line = null;
				continue;
			}
			if (!line)
			{
				line = Stroke(BLUE, 2);
				Vertex(line, 24 + (i - 1) * step, center - m_Scan.Level[i - 1] * scale);
			}
			Vertex(line, 24 + i * step, center - m_Scan.Level[i] * scale);
		}
		foreach (vector dip : m_Scan.Dips)
			Box(21 + dip[2] * step, Math.Clamp(center - dip[1] * scale - 3, 342, 407), 7, 7, CLOSED);
		string nearest = "No phase opposition in range";
		if (m_Scan.Nearest >= 0)
		{
			vector point = m_Scan.Dips[m_Scan.Nearest];
			nearest = "RX offset   " + Signed(point[0], 2) + " m    " + DB(point[1]);
		}
		Text(18, 417, nearest, WHITE, 15);
		Text(325, 417, string.Format("Scale   %1 to %2 dB", low.ToString(-1, 1), high.ToString(-1, 1)), MUTED, 14);
	}

	//------------------------------------------------------------------------------------------------
	protected void GroundPage(GRAY_FieldLink link, GRAY_RadioField field, float now)
	{
		GRAY_GroundRay ray = link.Real.Ground;
		string status = "No clear ground bounce";
		if (!GRAY_RadioRealism.GroundReflection())
			status = "Reflection off";
		else if (ray)
			status = ray.Status();
		int tint = Tint(ray);
		Text(325, 12, status, tint, 16, 1);
		Profile(link, ray);
		float direct = link.Path.Distance;
		if (ray && ray.Fitted && !ray.LeftPatch())
			direct = ray.Direct;
		float base = link.ReceivedDbm;
		if (GRAY_RadioSky.Weather)
			base += link.Real.Air;
		Text(18, 186, "DIRECT", BLUE, 16, 1);
		Text(120, 186, direct.ToString(-1, 2) + " m", WHITE);
		Text(300, 186, "0 deg", WHITE);
		Text(398, 186, base.ToString(-1, 1) + " dBm", BLUE);
		Text(18, 209, "GROUND", tint, 16, 1);
		if (ray && ray.Reason == GRAY_GroundRay.CLEAR)
		{
			float power = ray.ReturnedX * ray.ReturnedX + ray.ReturnedY * ray.ReturnedY;
			float cross = 2 * ray.Incident * ray.ReturnedX;
			float reflection = Math.RAD2DEG * Math.Atan2(ray.CoefficientY, ray.CoefficientX);
			float magnitude = Math.Sqrt(ray.CoefficientX * ray.CoefficientX + ray.CoefficientY * ray.CoefficientY);
			Text(120, 209, ray.LegA.ToString(-1, 1) + " + " + ray.LegB.ToString(-1, 1) + " m");
			Text(300, 209, Signed(ray.Phase(), 1) + " deg", tint);
			string dbm = "Below floor";
			if (power > 0)
				dbm = (base + 10 * Math.Log10(power)).ToString(-1, 1) + " dBm";
			Text(398, 209, dbm, tint);
			Text(18, 237, ray.Surface() + "    " + Axes(link), MUTED, 15);
			Text(153, 237, "Excess  " + ray.Excess.ToString(-1, 3) + " m", WHITE, 15);
			Text(312, 237, "Fresnel  " + magnitude.ToString(-1, 2) + "   " + Signed(reflection, 1) + " deg", MUTED, 15);
			Text(18, 262, "Return  " + Fraction(power), WHITE);
			Text(156, 262, "Cross term  " + Fraction(cross), tint);
			Text(312, 262, "Weight  " + Math.Round(100 * ray.Weight) + "%", MUTED);
			Text(18, 287, "Predicted   " + DB(ray.Value), tint, 16, 1);
			Text(206, 287, "Applied   " + DB(link.Real.Lobe), WHITE, 16, 1);
			Text(384, 287, "Fit  " + Math.Round(Math.Max(0, now - link.Real.FittedAt)) + " ms", MUTED, 15);
			HeightSweep(link);
		}
		else
		{
			Text(120, 209, "No coherent return", MUTED);
			Text(18, 247, "Applied   0.0 dB", WHITE);
			Text(205, 247, "Antenna pair   " + Axes(link), BLUE);
			string reason = "A clear direct path is required for a ground return.";
			if (!GRAY_RadioRealism.GroundReflection())
				reason = "See Ground reflection in the Realism menu.";
			else if (ray)
				reason = ray.Explanation();
			Text(18, 288, reason, WHITE, 16);
			Text(18, 316, "The direct link and terrain loss remain active.", MUTED, 15);
			if (field)
			{
				Text(18, 359, "TX   " + link.TxAGL.ToString(-1, 2) + " m AGL", BLUE);
				Text(205, 359, "RX   " + link.RxAGL.ToString(-1, 2) + " m AGL", BLUE);
			}
		}
		Box(18, 446, 484, 1, RULE);
		float margin = link.ReceivedDbm + link.Real.Total - link.Squelch();
		Text(18, 454, "Open margin   " + DB(margin), WHITE, 16, 1);
		Text(205, 454, "Net signal   " + link.Reception.Signal.ToString(-1, 1) + " dBm", BLUE);
		if (field)
		{
			Text(18, 485, string.Format("Checks  %1     Deferred  %2     Reused  %3", field.RayChecks, field.RayDeferred, field.RayReused), MUTED, 15);
			if (link.Reception.Lead < GRAY_LinkReport.ALONE)
				Text(387, 454, "Lead  " + DB(link.Reception.Lead), GOLD, 15);
		}
		else
			Text(18, 485, string.Format("PRC-68 pair    /    TX %1 m AGL    /    RX %2 m AGL    /    test path", link.TxAGL.ToString(-1, 1), link.RxAGL.ToString(-1, 1)), MUTED, 15);
	}

	//------------------------------------------------------------------------------------------------
	protected void ScatterPage(GRAY_FieldLink link)
	{
		GRAY_RadioRealism real = link.Real;
		GRAY_RadioBounce echo = real.Echo;
		Text(18, 75, "HILLSIDE RETURNS", GOLD, 16, 1);
		string status = "Mountain bounces off";
		if (GRAY_RadioRealism.Bounces)
		{
			status = "Searching";
			if (echo && echo.Current)
				status = string.Format("%1 slopes    %2", echo.Slopes, DB(real.Bounce));
		}
		Text(235, 75, status, BLUE);
		if (GRAY_RadioRealism.Bounces && echo && echo.Current && echo.Loss < GRAY_RadioBounce.NONE)
		{
			Text(18, 106, "Rank", MUTED, 15);
			Text(92, 106, "Extra path", MUTED, 15);
			Text(225, 106, "Travel lag", MUTED, 15);
			Text(360, 106, "Slope power", MUTED, 15);
			for (int i = 0; i < GRAY_RadioBounce.DETAILS; i++)
			{
				if (echo.Peaks[i] <= 0)
					break;
				float y = 131 + i * 23;
				float extra = echo.ExcessAt(i);
				float turns = extra / link.Path.Wavelength;
				Text(18, y, "R" + (i + 1), RayColor(i), 16, 1);
				Text(92, y, extra.ToString(-1, 2) + " m");
				Text(225, y, ((turns - Math.Floor(turns)) * 360).ToString(-1, 1) + " deg");
				Text(360, y, (100 * echo.Peaks[i]).ToString(-1, 2) + "%");
			}
			Text(18, 207, "Power share of all slopes. Travel lag excludes surface phase.", MUTED, 15);
		}
		else if (!GRAY_RadioRealism.Bounces)
		{
			Text(18, 115, "Enable Mountain bounces under Realism to inspect slopes.", WHITE);
			Text(18, 142, "The search runs in small batches on a steady path.", MUTED);
		}
		else
		{
			if (echo && echo.Current)
				Text(18, 125, "No contributing slopes in view of both ends.", MUTED);
			else
				Text(18, 125, "Hold the path steady to complete the hillside scan.", MUTED);
		}
		Box(18, 235, 484, 1, RULE);
		Text(18, 249, "DIFFUSE WAVES", GOLD, 16, 1);
		Text(192, 249, "Raw   " + DB(real.RawFade), MUTED, 16);
		Text(340, 249, "Applied   " + DB(real.Fade), BLUE, 16);
		if (!GRAY_RadioRealism.Fading)
		{
			Text(18, 282, "Signal flutter off", MUTED);
			return;
		}
		float single = -real.Steady - 10 * Math.Log10(2 * GRAY_RadioRealism.PAIRS);
		Text(18, 277, "Each wave   " + DB(single) + " relative to steady", MUTED, 15);
		for (int i = 0; i < 2 * GRAY_RadioRealism.PAIRS; i++)
		{
			int col = i % 2;
			int row = i / 2;
			float x = 18 + 244 * col;
			float y = 305 + 25 * row;
			float angle = real.ScatterAngle(i);
			float axis = Math.Cos(angle * Math.DEG2RAD);
			int color = OPEN;
			if (axis < 0)
				color = CLOSED;
			Text(x, y, "W" + (i + 1), WHITE, 15, 1);
			Text(x + 48, y, Signed(angle, 1) + " deg", color, 15);
			Box(x + 122, y + 9, 100, 2, RULE);
			Box(x + 171, y + 4, 2, 12, MUTED);
			Box(x + 172 + Math.Min(0, axis) * 50, y + 7, Math.Max(1, Math.AbsFloat(axis) * 50), 6, color);
		}
		Text(18, 468, "Red   opposing      Green   reinforcing      Bars   in-phase field", WHITE, 15);
		Text(18, 490, "Statistical waves have no terrain hit points.", MUTED, 15);
	}

	//------------------------------------------------------------------------------------------------
	protected static int RayColor(int rank)
	{
		if (rank == 0)
			return GOLD;
		if (rank == 1)
			return OPEN;
		return 0xFFCFABFF;
	}

	//------------------------------------------------------------------------------------------------
	string SaveRays(float now)
	{
		m_sReceipt = "No carrier";
		if (m_LastLink && m_LastLink.Ready && (!m_LastField || m_LastField.Heard() == m_LastLink))
		{
			m_sReceipt = "CSV failed";
			if (GRAY_RayLog.Save(now, m_LastLink, m_LastField))
				m_sReceipt = "CSV saved";
		}
		m_fReceipt = now + 3000;
		return m_sReceipt;
	}

	//------------------------------------------------------------------------------------------------
	void Rays(GRAY_FieldLink link, int panel, float now, GRAY_RadioField field = null)
	{
		m_LastField = field;
		if (!link || !link.Ready)
		{
			if (m_LastLink || m_iLastRay != panel || now >= m_fNextRay)
			{
				string receipt;
				if (now < m_fReceipt)
					receipt = m_sReceipt;
				Status("Waiting for a measured carrier", panel, receipt);
				m_LastLink = null;
				m_iLastRay = panel;
				m_fNextRay = now + 200;
			}
			return;
		}
		if (now >= m_fNextRay || m_iLastRay != panel || m_LastLink != link)
		{
			m_fNextRay = now + 100;
			m_iLastRay = panel;
			m_LastLink = link;
			if (!Begin(panel, 520))
				return;
			string title = "REFLECTIONS";
			if (panel == SCATTER)
				title = "SCATTER";
			Text(18, 12, "RADIO   /   " + title, GOLD, 17, 1);
			if (now < m_fReceipt)
				Text(222, 12, m_sReceipt, BLUE, 15);
			string source = "PROBE";
			if (field)
				source = "LIVE   #" + link.Sender;
			Text(18, 40, source, BLUE, 16, 1);
			Text(135, 40, (link.KHz * 0.001).ToString(-1, 3) + " MHz");
			Text(280, 40, "Wavelength   " + link.Path.Wavelength.ToString(-1, 2) + " m", MUTED);
			if (panel == RAYS)
				GroundPage(link, field, now);
			else
				ScatterPage(link);
			m_Canvas.SetDrawCommands(m_aCommands);
		}
		if (DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DRAW) == TRACE)
			DrawRays(link, panel);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawRays(GRAY_FieldLink link, int panel)
	{
		GRAY_RadioPath path = link.Path;
		GRAY_GroundRay ray = link.Real.Ground;
		vector points[3];
		points[0] = path.Source;
		points[1] = path.Listener;
		if (ray && ray.Fitted)
		{
			points[0] = ray.Source;
			points[1] = ray.Listener;
		}
		int flags = ShapeFlags.ONCE | ShapeFlags.NOZBUFFER;
		Shape.CreateLines(BLUE, flags, points, 2);
		if (panel == SCATTER)
		{
			GRAY_RadioBounce echo = link.Real.Echo;
			if (!GRAY_RadioRealism.Bounces || !echo || !echo.Current || echo.Loss >= GRAY_RadioBounce.NONE)
				return;
			points[2] = points[1];
			for (int i = 0; i < GRAY_RadioBounce.DETAILS; i++)
			{
				if (echo.Peaks[i] <= 0)
					break;
				points[1] = echo.Sites[i];
				Shape.CreateLines(RayColor(i), flags, points, 3);
				Shape.CreateSphere(RayColor(i), flags | ShapeFlags.WIREFRAME, points[1], 2);
			}
			return;
		}
		if (!ray || !ray.Fitted || ray.LeftPatch())
			return;
		points[2] = points[1];
		points[1] = ray.Hit;
		int tint = Tint(ray);
		Shape.CreateLines(tint, flags, points, 3);
		Shape.CreateSphere(tint, flags | ShapeFlags.WIREFRAME, ray.Hit, 0.35);
		points[0] = ray.Hit;
		points[1] = ray.Hit + ray.Normal * 5;
		Shape.CreateLines(GOLD, flags, points, 2);
		vector tangent = ray.Axis;
		tangent[1] = -vector.Dot(tangent, ray.Normal) / ray.Normal[1];
		points[0] = ray.Origin + tangent * ray.First;
		points[1] = ray.Origin + tangent * ray.Last;
		Shape.CreateLines(MUTED, flags, points, 2);
		if (ray.Reason == GRAY_GroundRay.CLEAR && m_Scan)
		{
			foreach (vector node : m_Scan.Dips)
				Shape.CreateSphere(CLOSED, flags | ShapeFlags.WIREFRAME, ray.Listener + Vector(0, node[0], 0), 0.14);
		}
	}
}
#endif

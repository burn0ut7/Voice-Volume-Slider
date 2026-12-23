#ifdef ENABLE_DIAG
// Canvas owns a pointer to the retained command list. Rebuild only on a changed reading.
class GRAY_RadioPlot
{
	static const int OPEN = 0xFF61E5B0;
	static const int CLOSED = 0xFFFF8274;
	static const int GOLD = 0xFFFFCC5C;
	static const int BLUE = 0xFF81C9FF;
	protected static const int WHITE = 0xFFF3F5F4;
	protected static const int MUTED = 0xFFB5C2CA;
	protected static const int BG = 0xFD090D11;
	protected static const int RULE = 0xFF36434C;
	protected Widget m_Root;
	protected CanvasWidget m_Canvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_Root)
			m_Root.RemoveFromHierarchy();
		m_Root = null;
		m_Canvas = null;
		m_aCommands.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Begin(int panel, float height)
	{
		if (panel == 2)
		{
			Close();
			return false;
		}
		if (!m_Canvas)
		{
			m_Root = GetGame().GetWorkspace().CreateWidgets("{BA216D83093A1140}UI/layouts/RadioProfile.layout");
			if (!m_Root)
				return false;
			m_Canvas = CanvasWidget.Cast(m_Root.FindAnyWidget("Profile"));
			if (!m_Canvas)
			{
				Close();
				return false;
			}
		}
		m_aCommands.Clear();
		Box(0, 0, 520, height, BG);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Box(float x, float y, float width, float height, int color)
	{
		PolygonDrawCommand box = new PolygonDrawCommand();
		box.m_iColor = color;
		box.m_Vertices = {x, y, x + width, y, x + width, y + height, x, y + height};
		m_aCommands.Insert(box);
	}

	//------------------------------------------------------------------------------------------------
	protected void Text(float x, float y, string label, int color = WHITE, float size = 16, int font = 0)
	{
		TextDrawCommand item = new TextDrawCommand();
		item.m_Position = Vector(x, y, 0);
		item.m_sText = label;
		item.m_iFontPropertiesId = font;
		item.m_fSize = size;
		item.m_iColor = color;
		m_aCommands.Insert(item);
	}

	//------------------------------------------------------------------------------------------------
	protected LineDrawCommand Stroke(int color, float width = 1)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_iColor = color;
		line.m_fWidth = width;
		line.m_Vertices = {};
		m_aCommands.Insert(line);
		return line;
	}

	//------------------------------------------------------------------------------------------------
	void Status(string message, int panel)
	{
		if (!Begin(panel, 48))
			return;
		Text(16, 13, "RADIO", GOLD, 16, 1);
		Text(90, 13, message);
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	void Show(GRAY_RadioPath path, string source, float mhz, int budget, int model, bool opened, bool held, int panel, int ms, int reads)
	{
		float height = 520;
		if (panel == 1)
			height = 94;
		if (!Begin(panel, height))
			return;

		float margin = budget - path.Loss(model);
		string state = "CLOSED";
		int color = CLOSED;
		if (opened)
		{
			color = OPEN;
			state = "OPEN   Q " + Math.Clamp(margin / 18.0, 0, 1).ToString(-1, 2);
		}
		Box(0, 0, 4, 94, color);
		Text(18, 10, source, MUTED, 15, 1);
		if (held)
			Text(447, 10, "HOLD", GOLD, 15, 1);
		Text(18, 29, mhz.ToString(-1, 1) + " MHz", WHITE, 24, 1);
		Text(160, 29, Math.Round(path.Distance).ToString() + " m", WHITE, 24, 1);
		Text(334, 29, state, color, 24, 1);
		string names[3] = {"Hybrid", "Single edge", "Free space"};
		Text(18, 64, names[model] + "    /    " + path.Mechanism);
		Text(274, 64, "Budget " + budget.ToString() + " dB", MUTED);
		Text(384, 64, "Margin " + margin.ToString(-1, 1) + " dB");
		if (panel == 0)
		{
			Profile(path, color);
			Compare(path, budget, model);
			Details(path, ms, reads);
		}
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	protected void Profile(GRAY_RadioPath path, int color)
	{
		float tx = path.Source[1];
		float rx = path.Listener[1];
		float radius = Math.Sqrt(path.Wavelength * path.Step * path.Segments) * 0.5;
		float top = Math.Max(tx, rx) + radius;
		float bottom = Math.Min(tx, rx) - radius;
		foreach (float elevation : path.Ground)
		{
			top = Math.Max(top, elevation);
			bottom = Math.Min(bottom, elevation);
		}

		float scale = 112.0 / Math.Max(1.0, top - bottom);
		Box(16, 94, 488, 142, 0xFF0B1117);
		for (int i = 1; i < 4; i++)
			Box(26 + 117 * i, 100, 1, 130, 0xFF24303A);

		// A triangle strip between the ground and the chart baseline works on concave profiles.
		TriMeshDrawCommand fill = new TriMeshDrawCommand();
		fill.m_iColor = 0xFF394C46;
		fill.m_Vertices = {};
		fill.m_Indices = {};
		m_aCommands.Insert(fill);
		LineDrawCommand ground = Stroke(0xFF9BB0A3, 1.5);
		LineDrawCommand upper = Stroke(BLUE);
		LineDrawCommand lower = Stroke(BLUE);
		int count = path.Segments;
		for (int i = 0; i <= count; i++)
		{
			float t = i * 1.0 / count;
			float x = 26 + 468 * t;
			float surface = 106 + (top - path.Ground[i]) * scale;
			float ray = 106 + (top - Math.Lerp(tx, rx, t)) * scale;
			float r = radius * 2.0 * Math.Sqrt(t * (1 - t)) * scale;
			ground.m_Vertices.Insert(x);
			ground.m_Vertices.Insert(surface);
			upper.m_Vertices.Insert(x);
			upper.m_Vertices.Insert(ray - r);
			lower.m_Vertices.Insert(x);
			lower.m_Vertices.Insert(ray + r);
			fill.m_Vertices.Insert(x);
			fill.m_Vertices.Insert(surface);
			fill.m_Vertices.Insert(x);
			fill.m_Vertices.Insert(230);
			if (i > 0)
			{
				int j = 2 * i;
				fill.m_Indices.Insert(j - 2);
				fill.m_Indices.Insert(j);
				fill.m_Indices.Insert(j - 1);
				fill.m_Indices.Insert(j - 1);
				fill.m_Indices.Insert(j);
				fill.m_Indices.Insert(j + 1);
			}
		}

		LineDrawCommand direct = Stroke(color, 2);
		direct.m_Vertices = {26, 106 + (top - tx) * scale, 494, 106 + (top - rx) * scale};
		if (path.Single > 0)
			Flag(ground, path.Primary, GOLD);
		if (path.Secondary)
			Flag(ground, path.Secondary, BLUE);
		Text(26, 237, "TX", WHITE, 14, 1);
		Text(66, 237, "Fresnel zone", BLUE, 14);
		if (path.Single > 0)
			Text(168, 237, "Edge 1", GOLD, 14);
		if (path.Secondary)
			Text(226, 237, "Edge 2", BLUE, 14);
		Text(310, 237, "Vertical span " + Math.Round(top - bottom).ToString() + " m", MUTED, 14);
		Text(474, 237, "RX", WHITE, 14, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Flag(LineDrawCommand ground, int index, int color)
	{
		float x = ground.m_Vertices[index * 2];
		float y = ground.m_Vertices[index * 2 + 1];
		Box(x - 1, y, 2, 230 - y, color);
		Box(x - 4, y - 4, 8, 8, color);
	}

	//------------------------------------------------------------------------------------------------
	protected void Compare(GRAY_RadioPath path, int budget, int model)
	{
		Text(18, 265, "MODEL", MUTED, 14, 1);
		Text(165, 265, "TERRAIN", MUTED, 14, 1);
		Text(285, 265, "LOSS", MUTED, 14, 1);
		Text(406, 265, "MARGIN", MUTED, 14, 1);
		string labels[3] = {"Hybrid", "Single edge", "Free space"};
		for (int i = 0; i < 3; i++)
		{
			int y = 286 + 25 * i;
			float loss = path.Loss(i);
			int tint = WHITE;
			if (model == i)
			{
				Box(12, y - 1, 496, 24, 0xFF383325);
				Box(12, y - 1, 3, 24, GOLD);
				tint = GOLD;
			}
			Text(22, y, labels[i], tint, 17, 1);
			Text(165, y, (loss - path.Free).ToString(-1, 1) + " dB");
			Text(285, y, loss.ToString(-1, 1) + " dB");
			Text(406, y, (budget - loss).ToString(-1, 1) + " dB");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Details(GRAY_RadioPath path, int ms, int reads)
	{
		Box(16, 366, 488, 1, RULE);
		Text(18, 374, "Ray clearance", MUTED);
		Text(164, 374, path.Clearance.ToString(-1, 1) + " m");
		Text(271, 374, "Fresnel clearance", MUTED);
		Text(410, 374, Math.Round(100 * path.FresnelRatio).ToString() + "%");
		Text(18, 398, "TX / RX horizon", MUTED);
		Text(164, 398, string.Format("%1 / %2 m", Math.Round(path.TxHorizon * path.Step), Math.Round((path.Segments - path.RxHorizon) * path.Step)));
		Text(18, 422, "TX / RX effective", MUTED);
		Text(164, 422, path.TxEffective.ToString(-1, 1) + " / " + path.RxEffective.ToString(-1, 1) + " m");
		Text(18, 446, "Terrain spread", MUTED);
		Text(164, 446, path.Roughness.ToString(-1, 1) + " m");
		Text(312, 398, "TX AGL", MUTED);
		Text(410, 398, (path.Source[1] - path.Ground[0]).ToString(-1, 1) + " m");
		Text(312, 422, "RX AGL", MUTED);
		Text(410, 422, (path.Listener[1] - path.Ground[path.Segments]).ToString(-1, 1) + " m");
		if (path.Secondary)
		{
			Text(312, 446, "Edge 2", MUTED);
			Text(410, 446, path.Extra.ToString(-1, 1) + " dB");
		}
		Box(16, 477, 488, 1, RULE);
		string cost = "<1 ms";
		if (ms > 0)
			cost = ms.ToString() + " ms";
		Text(18, 486, string.Format("%1 points   /   %2 m step", path.Segments + 1, path.Step.ToString(-1, 1)), MUTED);
		Text(245, 486, string.Format("Scans %1   /   Last %2", reads, cost), MUTED);
	}
}
#endif

//! Painter shared by the handset and ATAK. Each frame has one visual and touch order.
class GRAY_MWCanvas : GRAY_MWGlass
{
	static const int WHITE = 0xFFF3F6F7;
	static const int DIM = 0xFFB3C3CE;
	static const int BLUE = 0xFF9DDFFF;
	static const int PANEL = 0xFF141B22;
	static const int BAR = 0xFF222E38;
	static const int LINE = 0xFF344551;
	static const int GOLD = 0xFFF6C874;
	static const int RED = 0xFFFF8982;
	static const int INK = 0xFF080E15;
	static const int CYAN = 0xFF70F1EC;

	protected GRAY_MWSession m_OS;
	protected vector m_vOffset;
	protected float m_fScale = 1;
	protected bool m_bLegacy;
	protected bool m_bList;
	protected ref array<ref GRAY_MWTarget> m_aAreas = {};
	protected ref SharedItemRef m_Wallpaper;
	protected RenderTargetWidget m_Feed;
	protected FrameWidget m_Container;
	protected Widget m_Custom;
	protected ResourceName m_Layout;
	protected GRAY_MWApp m_Painter;
	protected GRAY_MWApp m_SurfaceOwner;
	protected bool m_bVideo;
	protected bool m_bLinkedCamera;
	protected CameraBase m_Source;
	protected BaseWorld m_FeedWorld;
	protected int m_iFeedIndex;
	protected bool m_bNative;
	protected bool m_bAppList;
	protected vector m_vBeforeList;
	protected float m_fBeforeList;
	protected float m_fListWidth;
	protected bool m_bColumnList;
	protected ref map<int, ref SharedItemRef> m_Icons = new map<int, ref SharedItemRef>();
	protected ref array<ref GRAY_MWLine> m_aLines = {};
	protected int m_iLines;
	protected bool m_bWriting;

	//------------------------------------------------------------------------------------------------
	void BindKeyboard(GRAY_MWKeyboard keyboard)
	{
		keyboard.Attach(m_Glass);
	}

	// The glass is an emissive render target. Compensate for its steep response in
	// the shadows before compositing vectors. Texture samples are already linear.
	protected static const int RESPONSE[17] = {0, 1, 2, 3, 5, 6, 8, 10, 13, 16, 20, 25, 32, 41, 58, 91, 148};

	//------------------------------------------------------------------------------------------------
	protected static int Channel(int value)
	{
		int i = value >> 4;
		return RESPONSE[i] + ((RESPONSE[i + 1] - RESPONSE[i]) * (value & 15) + 8) / 16;
	}

	//------------------------------------------------------------------------------------------------
	static int DisplayColor(int argb)
	{
		int red = Channel((argb >> 16) & 255);
		int green = Channel((argb >> 8) & 255);
		int blue = Channel(argb & 255);
		return (argb & 0xFF000000) | (red << 16) | (green << 8) | blue;
	}

	//------------------------------------------------------------------------------------------------
	override bool Open(IEntity owner, ResourceName layout = "")
	{
		if (!super.Open(owner, "{2579964FAAA43F0D}UI/layouts/Radio/MilkyWayLCD.layout"))
			return false;

		m_Feed = RenderTargetWidget.Cast(m_Root.FindAnyWidget("AppCamera"));
		m_Container = FrameWidget.Cast(m_Root.FindAnyWidget("AppLayout"));
		if (m_Feed)
			m_Feed.SetVisible(false);
		if (m_Container)
			m_Container.SetVisible(false);
		m_Glass.SetMaxFPS(60);
		m_Wallpaper = CanvasWidget.LoadTexture("{414DACD484FE1FEB}Assets/Items/Equipment/Phones/MilkyWay/Data/MW_Ridge_CO.edds");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Close(IEntity owner)
	{
		DetachSurface();
		m_Feed = null;
		m_Container = null;
		m_Icons.Clear();
		m_aLines.Clear();
		m_iLines = 0;
		super.Close(owner);
		m_Wallpaper = null;
		m_aAreas.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Safe app area, display size and mounting state for this draw.
	GRAY_MWViewport View()
	{
		return m_View;
	}

	// Internal panels use their own units. Drawing, native surfaces, focus,
	// scrolling and callback coordinates all share this exact transform.
	protected void Place(float x = 0, float y = 0, float scale = 1)
	{
		m_vOffset = Vector(x, y, 0);
		m_fScale = scale;
	}

	//------------------------------------------------------------------------------------------------
	protected void FitPanel(float top, float bottom, float left, float right, float start, float end)
	{
		float scale = Math.Min((right - left) / 720, (end - start) / (bottom - top));
		Place((right + left - 720 * scale) * 0.5, (end + start - (top + bottom) * scale) * 0.5, scale);
	}

	//------------------------------------------------------------------------------------------------
	protected array<float> Transform(array<float> points)
	{
		if (m_fScale == 1 && m_vOffset == vector.Zero)
			return points;
		array<float> moved = {};
		moved.Resize(points.Count());
		for (int i; i + 1 < points.Count(); i += 2)
		{
			moved[i] = m_vOffset[0] + points[i] * m_fScale;
			moved[i + 1] = m_vOffset[1] + points[i + 1] * m_fScale;
		}
		return moved;
	}

	//------------------------------------------------------------------------------------------------
	void Zone(GRAY_EMWAction action, float x, float y, float w, float h, int value = 0)
	{
		if (m_View.Mounted())
			return;
		if (m_bList)
		{
			float end = Math.Min(m_OS.m_Scroll.m_fBottom, y + h);
			y = Math.Max(m_OS.m_Scroll.m_fTop, y);
			h = end - y;
			if (m_OS.m_Scroll.m_fLimit)
				w = Math.Min(m_fListWidth - 46 - x, w);
			if (h < 8 || w <= 0)
				return;
		}
		GRAY_MWTarget target = new GRAY_MWTarget(action, x * m_fScale + m_vOffset[0], y * m_fScale + m_vOffset[1], w * m_fScale, h * m_fScale, value);
		target.m_View = m_View;
		target.m_vOffset = m_vOffset;
		target.m_fScale = m_fScale;
		target.m_bRow = m_bList && m_OS.m_Scroll.m_fLimit > 0;
		m_aAreas.Insert(target);
	}

	//------------------------------------------------------------------------------------------------
	// Use the actual painted hit areas, including a marker's label and the
	// holder's arrow. Several people can be at the same point on a small map.
	void MapHits(vector pos, array<int> hits)
	{
		hits.Clear();
		for (int i = m_aAreas.Count() - 1; i >= 0; i--)
		{
			GRAY_MWTarget target = m_aAreas[i];
			if (target.m_eAction == GRAY_EMWAction.MAP && target.m_iValue && target.Contains(pos))
				hits.Insert(target.m_iValue);
		}
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWTarget Hit(vector pos)
	{
		if (pos[0] < 0 || pos[0] >= m_View.Width() || pos[1] < 0 || pos[1] >= m_View.Height())
			return null;

		for (int i = m_aAreas.Count() - 1; i >= 0; i--)
		{
			if (m_aAreas[i].Contains(pos))
				return m_aAreas[i];
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	bool MoveFocus(vector uv, vector direction, out vector next)
	{
		vector current = m_View.Screen(uv);
		GRAY_MWTarget focus = Hit(current);
		float best = float.MAX;
		foreach (GRAY_MWTarget area : m_aAreas)
		{
			vector low, high;
			if (area == focus || area.m_eAction == GRAY_EMWAction.SCROLL || !area.Bounds(low, high))
				continue;
			vector mid = (low + high) * 0.5;
			vector pos = m_View.Screen(mid);
			vector d = pos - current;
			float forward = vector.Dot(direction, d);
			if (forward < 9 || Hit(pos) != area)
				continue;
			float side = (d - direction * forward).Length();
			if (area.m_fWidth > 470 && direction[1] != 0)
				side = 0;
			float score = forward + side * 2.6;
			if (score >= best)
				continue;
			best = score;
			next = mid;
		}
		return best < float.MAX;
	}

	//------------------------------------------------------------------------------------------------
	// On a wide display the primary controls stay put while a list scrolls
	// alongside. In portrait they remain above and below the same rows.
	protected void Column(int side = 0, float top = 68, float bottom = 744, float start = 44, float end = 680)
	{
		if (!m_View.Landscape())
			return;
		float x = m_View.Left() + 758 * side;
		FitPanel(top, bottom, x, x + 720, start, Math.Min(end, m_View.Bottom()));
	}

	//------------------------------------------------------------------------------------------------
	protected float BeginList(GRAY_EMWList page, float top, float end, float bottom = 1458, float left = 0, float width = 720)
	{
		m_vBeforeList = m_vOffset;
		m_fBeforeList = m_fScale;
		m_bColumnList = m_View.Landscape() && !m_bAppList;
		if (m_bColumnList)
		{
			Column(1, top, top + 674);
			bottom = top + 674;
			Box(0, top, 720, 674, INK);
		}
		else if (m_bAppList)
			m_vOffset[0] = m_vOffset[0] + left * m_fScale;

		m_fListWidth = width;
		GRAY_MWScroll list = m_OS.m_Scroll;
		list.Begin(page, top, bottom, end);
		m_bList = true;
		Zone(GRAY_EMWAction.NONE, 0, top, width, list.m_fBottom - top);
		return list.m_fOffset;
	}

	//------------------------------------------------------------------------------------------------
	protected bool InList(float y, float extent = 74)
	{
		return y + extent > m_OS.m_Scroll.m_fTop && y - extent < m_OS.m_Scroll.m_fBottom;
	}

	//------------------------------------------------------------------------------------------------
	protected void EndList()
	{
		m_bList = false;
		GRAY_MWScroll list = m_OS.m_Scroll;
		if (m_bColumnList)
		{
			Box(0, list.m_fTop - 96, 720, 96, INK);
			Box(0, list.m_fBottom, 720, 160, INK);
		}
		if (list.m_fLimit)
			ListRail(list);

		m_vOffset = m_vBeforeList;
		m_fScale = m_fBeforeList;
		m_bColumnList = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ListRail(GRAY_MWScroll list)
	{
		float end = list.m_fBottom;
		float rail = list.m_fTop;
		float w = m_fListWidth;
		Box(w - 30, rail, 11, end - rail, LINE, 6);
		Box(w - 32, list.ThumbTop(), 15, list.m_fThumb, BLUE, 8);
		Zone(GRAY_EMWAction.SCROLL, w - 46, rail, 46, end - rail);
		Box(0, end, w, 92, PANEL);
		Box(35, end, w - 70, 2, LINE);
		bool up = list.m_fOffset > 0;
		bool down = list.m_fOffset < list.m_fLimit;
		string label = "Scroll for more";
		if (!down)
			label = "Back to top";
		if (w >= 480)
			Center(label, w * 0.5, end + 47, 34, BLUE, true, w - 200);
		if (up)
		{
			Stroke({62, end + 54, 84, end + 32, 106, end + 54}, 5, BLUE);
			Zone(GRAY_EMWAction.PAGE, 12, end + 4, 142, 83, -1);
		}
		if (down)
		{
			Stroke({w - 106, end + 34, w - 84, end + 56, w - 62, end + 34}, 5, BLUE);
			Zone(GRAY_EMWAction.PAGE, 156, end + 4, w - 169, 83, 1);
		}
		else
			Zone(GRAY_EMWAction.PAGE, 156, end + 4, w - 169, 83, 0);
	}

	//------------------------------------------------------------------------------------------------
	void Fill(array<float> points, int color)
	{
		PolygonDrawCommand cmd = new PolygonDrawCommand();
		cmd.m_iColor = DisplayColor(color);
		cmd.m_Vertices = Transform(points);
		Draw(cmd);
	}

	//------------------------------------------------------------------------------------------------
	void Stroke(array<float> points, float weight, int color, bool closed = false, float edge = 0)
	{
		LineDrawCommand cmd = new LineDrawCommand();
		cmd.m_iColor = DisplayColor(color);
		cmd.m_Vertices = Transform(points);
		cmd.m_fWidth = weight * m_fScale;
		cmd.m_bShouldEnclose = closed;
		cmd.m_fOutlineWidth = edge * m_fScale;
		cmd.m_iOutlineColor = 0xAA081119;
		Draw(cmd);
	}

	//------------------------------------------------------------------------------------------------
	void Bar(float x1, float y1, float x2, float y2, float weight, int color)
	{
		Stroke({x1, y1, x2, y2}, weight, color);
	}

	//------------------------------------------------------------------------------------------------
	void Box(float x, float y, float w, float h, int color, float r = 0)
	{
		if (w <= 0 || h <= 0)
			return;
		if (r <= 0)
		{
			Fill({x, y, x + w, y, x + w, y + h, x, y + h}, color);
			return;
		}

		array<float> points = {};
		m_Pixels.TessellateRoundedRectangle(Vector(x, y, 0), Vector(w, h, 0), Math.Min(r, Math.Min(w, h) * 0.5), 7, RectangleCorner.All, points);
		Fill(points, color);
	}

	//------------------------------------------------------------------------------------------------
	void Dot(float x, float y, float r, int color, float outline = 0)
	{
		array<float> points = {};
		m_Pixels.TessellateCircle(Vector(x, y, 0), r, Math.ClampInt(r, 16, 72), points);
		if (outline)
			Stroke(points, outline, color, true);
		else
			Fill(points, color);
	}

	//------------------------------------------------------------------------------------------------
	void Picture(SharedItemRef tex, float x, float y, float w, float h, int color = 0xFFFFFFFF)
	{
		if (!tex)
			return;
		ImageDrawCommand image = new ImageDrawCommand();
		image.m_pTexture = tex;
		image.m_iColor = color;
		image.m_Position = m_vOffset + Vector(x, y, 0) * m_fScale;
		image.m_Size = Vector(w, h, 0) * m_fScale;
		Draw(image);
	}

	//------------------------------------------------------------------------------------------------
	// Canvas text uses a top-left origin. Estimate the run in em units for centered
	// captions and ellipsis, without instantiating a text widget for each map label.
	protected float AdvanceWidth(string value, int i)
	{
		int code = value.ToAscii(i) & 0xFF;
		if (code >= 0xE0)
			return 1;
		if (code >= 0xC0)
			return 0.635;
		if (code >= 0x80)
			return 0;
		string c = value[i];
		if ("ijlI.,:!| '".Contains(c))
			return 0.259;
		if ("()tf-r/[]".Contains(c))
			return 0.352;
		if ("mwMW@%".Contains(c))
			return 0.86;
		if ("ABCDEFGHKNOPQRSTUVXYZ".Contains(c))
			return 0.656;
		return 0.547;
	}

	//------------------------------------------------------------------------------------------------
	float Width(string value, bool bold = false)
	{
		float w;
		for (int i; i < value.Length(); i++)
			w += AdvanceWidth(value, i);
		if (bold)
			w *= 1.035;
		return w;
	}

	//------------------------------------------------------------------------------------------------
	// Prefer a word boundary when enough of the line has been used.
	// Count the leading byte once so the line never splits a character.
	protected int LineEnd(string text, int start, float width, int minBreak)
	{
		int space = start;
		float used;
		for (int i = start; i < text.Length(); i++)
		{
			used += AdvanceWidth(text, i);
			if (used > width && i > start)
			{
				if (space - start >= minBreak)
					return space;
				return i;
			}
			if (text[i] == " ")
				space = i + 1;
		}
		return text.Length();
	}

	//------------------------------------------------------------------------------------------------
	string Fit(string value, float size, float maxWidth, bool bold = false)
	{
		if (maxWidth <= 0 || size <= 0)
			return value;
		if (bold)
			size *= 1.035;
		float w;
		int cut;
		for (int i; i < value.Length(); i++)
		{
			w += AdvanceWidth(value, i);
			if (w * size > maxWidth)
				return value.Substring(0, cut) + "...";
			if ((w + 0.85) * size <= maxWidth)
				cut = i + 1;
		}
		return value;
	}

	//------------------------------------------------------------------------------------------------
	override void Draw(CanvasWidgetCommand command)
	{
		if (m_iLines)
			m_aLines[m_iLines - 1].Commands.Insert(command);
		else
			super.Draw(command);
	}

	//------------------------------------------------------------------------------------------------
	protected bool NativeLine(TextDrawCommand cmd)
	{
		WorkspaceWidget work = GetGame().GetWorkspace();
		if (m_iLines == m_aLines.Count())
		{
			GRAY_MWLine line = new GRAY_MWLine();
			if (!line.Open(work, m_Glass, m_Pixels.GetZOrder() + (m_iLines + 1) * 2))
				return false;
			m_aLines.Insert(line);
		}
		m_aLines[m_iLines].Show(work, cmd, m_View);
		m_iLines++;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Reserve a layer above the native field for the rest of the UI.
	protected bool DrawEditor(GRAY_MWKeyboard keyboard, int size)
	{
		if (!keyboard.Active() || !NativeLine(null))
			return false;
		int order = m_aLines[m_iLines - 1].Root.GetZOrder() - 1;
		m_bWriting = true;
		return keyboard.Layout(order, m_vOffset + Vector(63, 272, 0) * m_fScale, m_fScale, size);
	}

	//------------------------------------------------------------------------------------------------
	void Label(string value, float x, float y, float size, int color = WHITE, bool bold = false, float align = 0, float maxWidth = 0)
	{
		if (value.IsEmpty())
			return;
		value = Fit(value, size, maxWidth, bold);
		if (align != 0)
			x -= Width(value, bold) * size * align;
		TextDrawCommand cmd = new TextDrawCommand();
		cmd.m_iColor = DisplayColor(color);
		cmd.m_iFontPropertiesId = 0;
		if (bold)
			cmd.m_iFontPropertiesId = 1;
		cmd.m_fSize = size * m_fScale;
		cmd.m_Position = Vector(Math.Round(m_vOffset[0] + x * m_fScale), Math.Round(m_vOffset[1] + (y - size * 0.59) * m_fScale), 0);
		cmd.m_sText = value;
		if (GRAY_MWText.Multibyte(value) && NativeLine(cmd))
			return;
		Draw(cmd);
	}

	//------------------------------------------------------------------------------------------------
	void Center(string value, float x, float y, float size, int color = WHITE, bool bold = false, float maxWidth = 0)
	{
		Label(value, x, y, size, color, bold, 0.5, maxWidth);
	}

	//------------------------------------------------------------------------------------------------
	void Button(GRAY_EMWAction action, string title, float x, float y, float w, int value = 0, bool selected = false, int tint = WHITE)
	{
		int bg = BAR;
		if (selected)
		{
			bg = BLUE;
			tint = INK;
		}
		Box(x, y, w, 88, bg, 24);
		Center(title, x + w / 2, y + 44, 36, tint, true, w - 20);
		Zone(action, x - 3, y - 6, w + 6, 100, value);
	}

	//------------------------------------------------------------------------------------------------
	void Arrow(float x, float y, float heading, float length, int color)
	{
		float a = heading * Math.DEG2RAD;
		float u = Math.Sin(a) * length;
		float v = -Math.Cos(a) * length;
		float xa = x + u;
		float ya = y + v;
		float xb = x - u * 0.7;
		float yb = y - v * 0.7;
		float xc = x - 0.33 * u;
		float yc = y - 0.33 * v;
		Fill({xa, ya, xb - v * 0.69, yb + u * 0.69, xc, yc}, color);
		Fill({xa, ya, xc, yc, xb + v * 0.69, yb - u * 0.69}, color);
	}

	//------------------------------------------------------------------------------------------------
	void Crosshair(float x, float y, float r, int color)
	{
		Dot(x, y, r * 0.67, color, 4);
		Bar(x - r, y, x - r * 0.44, y, 4, color);
		Bar(x + r, y, x + r * 0.44, y, 4, color);
		Bar(x, y - r, x, y - r * 0.44, 4, color);
		Bar(x, y + r, x, y + r * 0.44, 4, color);
	}

	//------------------------------------------------------------------------------------------------
	void Toggle(float x, float y, bool active)
	{
		if (active)
		{
			Box(x - 46, y - 25, 92, 50, BLUE, 25);
			Dot(x + 20, y, 19, INK);
		}
		else
		{
			Box(x - 46, y - 25, 92, 50, LINE, 25);
			Dot(x - 20, y, 19, WHITE);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Row(GRAY_EMWAction action, string title, float y, int value = 0, string status = "", int checked = -1, float width = 720)
	{
		float end = width - 144;
		if (!status.IsEmpty())
			end = Math.Max(94, width - 374);
		Label(title, 46, y, 40, WHITE, false, 0, end);
		if (checked > -1)
			Toggle(width - 100, y, checked == 1);
		else if (status.IsEmpty())
			Stroke({width - 82, y - 13, width - 69, y, width - 82, y + 13}, 4, DIM);
		else
			Label(status, width - 52, y, 34, BLUE, false, 1, Math.Min(252, width - end - 122));
		if (!m_bAppList || y + 59 <= m_OS.m_Scroll.m_fBottom)
			Box(46, y + 57, width - 92, 2, LINE);
		Zone(action, 10, y - 57, width - 20, 114, value);
	}

	//------------------------------------------------------------------------------------------------
	// Controls for compatibility apps use the same hit order, focus and fixed-dot
	// motion as the OS. Action IDs are local to the running instance.
	void AppButton(int id, string caption, float x, float y, float width, bool selected = false)
	{
		if (m_Painter && !m_View.Mounted())
			Button(GRAY_EMWAction.APP_BUTTON, caption, x, y, width, id, selected);
	}

	//------------------------------------------------------------------------------------------------
	void AppKey(int id, string caption, GRAY_MWRect area, bool selected = false)
	{
		if (area)
			AppButton(id, caption, area.X, area.Y + (area.H - 88) * 0.5, area.W, selected);
	}

	//------------------------------------------------------------------------------------------------
	void AppZone(int id, float x, float y, float w, float h, bool gestures = false)
	{
		if (w <= 0 || h <= 0)
			return;
		float right = Math.Min(AppRight(), x + w);
		float bottom = Math.Min(AppBottom(), y + h);
		x = Math.Max(AppLeft(), x);
		y = Math.Max(AppTop(), y);
		if (right - x < 8 || bottom - y < 8)
			return;
		if (gestures)
			Zone(GRAY_EMWAction.APP_TOUCH, x, y, right - x, bottom - y, id);
		else
			Zone(GRAY_EMWAction.APP_BUTTON, x, y, right - x, bottom - y, id);
	}

	//------------------------------------------------------------------------------------------------
	float AppList(float top, float end, float bottom = 1458)
	{
		if (bottom == 1458)
			bottom = AppBottom();
		return AppListIn(new GRAY_MWRect(AppLeft(), top, AppRight() - AppLeft(), bottom - top), end);
	}

	//------------------------------------------------------------------------------------------------
	float AppListIn(GRAY_MWRect rect, float end)
	{
		if (!m_Painter || m_bList || m_View.Mounted() || !rect || rect.X < AppLeft() || rect.X + rect.W > AppRight() || rect.Y < AppTop() || rect.Y + rect.H > AppBottom() || rect.H < 240 || rect.W < 340)
			return 0;
		m_bAppList = true;
		return BeginList(GRAY_EMWList.APP, rect.Y, end, rect.Y + rect.H, rect.X, rect.W);
	}

	//------------------------------------------------------------------------------------------------
	void AppRow(int id, string title, float centerY, string status = "", int checked = -1)
	{
		// A provider might have drawn a header, a feed, or another pane
		// directly against this list. Never paint over it to hide an overhang.
		if (!m_bAppList || centerY < m_OS.m_Scroll.m_fTop + 28 || centerY > m_OS.m_Scroll.m_fBottom - 28)
			return;
		Row(GRAY_EMWAction.APP_BUTTON, title, centerY, id, status, checked, m_fListWidth);
	}

	//------------------------------------------------------------------------------------------------
	void EndAppList()
	{
		if (m_bAppList)
			EndList();
		m_bAppList = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Mask(float x, float y, float w, float h)
	{
		if (w <= 0 || h <= 0)
			return;
		PolygonDrawCommand panel = new PolygonDrawCommand();
		panel.m_iColor = DisplayColor(INK);
		panel.m_Vertices = {x, y, x + w, y, x + w, y + h, x, y + h};
		m_aCommands.InsertAt(panel, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected int AppTop()
	{
		if (m_bLegacy)
			return 68;
		return m_View.Top();
	}

	//------------------------------------------------------------------------------------------------
	protected int AppRight()
	{
		if (m_bLegacy)
			return 720;
		return m_View.Right();
	}

	//------------------------------------------------------------------------------------------------
	protected int AppBottom()
	{
		if (m_bLegacy)
			return 1458;
		return m_View.Bottom();
	}

	//------------------------------------------------------------------------------------------------
	protected int AppLeft()
	{
		if (m_bLegacy)
			return 0;
		return m_View.Left();
	}

	//------------------------------------------------------------------------------------------------
	protected bool SurfaceFits(float x, float y, float w, float h)
	{
		return m_Painter && !m_bNative && !m_bVideo && x >= AppLeft() && y >= AppTop() && w >= 8 && h >= 8 && x + w <= AppRight() + 0.01 && y + h <= AppBottom() + 0.01;
	}

	//------------------------------------------------------------------------------------------------
	protected void Aperture(Widget surface, float x, float y, float w, float h)
	{
		// Replace only the full-screen background. Canvas controls, shade, lock
		// and Android navigation keep their normal order over the native widget.
		m_aCommands.RemoveOrdered(0);
		x = x * m_fScale + m_vOffset[0];
		y = y * m_fScale + m_vOffset[1];
		w *= m_fScale;
		h *= m_fScale;
		Mask(0, 0, m_View.Width(), y);
		Mask(0, y, x, h);
		Mask(x + w, y, m_View.Width() - x - w, h);
		Mask(0, y + h, m_View.Width(), m_View.Height() - y - h);
		WorkspaceWidget work = GetGame().GetWorkspace();
		FrameSlot.SetPos(surface, work.DPIUnscale(x), work.DPIUnscale(y));
		FrameSlot.SetSize(surface, work.DPIUnscale(w), work.DPIUnscale(h));
		surface.SetVisible(true);
		m_SurfaceOwner = m_Painter;
	}

	//------------------------------------------------------------------------------------------------
	//! Borrow an existing camera. Its owner retains all authorization and lifetime.
	bool CameraView(CameraBase camera, float x, float y, float w, float h, int fps = 24)
	{
		if (!camera || camera.IsDeleted())
			return false;
		if (!CameraIndex(camera.GetWorld(), camera.GetCameraIndex(), x, y, w, h, fps))
			return false;
		m_bLinkedCamera = true;
		m_Source = camera;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool CameraIndex(BaseWorld world, int index, float x, float y, float w, float h, int fps = 24)
	{
		if (!world || !m_Feed || index < 0 || index > 31 || !SurfaceFits(x, y, w, h))
			return false;
		if (world == GetGame().GetWorld() && world.GetCurrentCameraId() == index)
			return false;
		m_FeedWorld = world;
		m_iFeedIndex = index;
		m_bLinkedCamera = false;
		m_Source = null;
		m_Feed.SetWorld(world, index);
		m_Feed.SetMaxFPS(Math.ClampInt(fps, 1, 30));
		Aperture(m_Feed, x, y, w, h);
		m_bVideo = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Optional UI layout below the canvas. Declare touches with AppZone. The host
	//! tears down this subtree on cover, pause, navigation, stow or layout change.
	Widget AppLayout(ResourceName layout, float x = 0, float y = 68, float w = 720, float h = 1390)
	{
		if (!m_bLegacy && m_View.Landscape() && x == 0 && y == 68 && w == 720 && h == 1390)
		{
			x = m_View.Left();
			y = m_View.Top();
			w = m_View.Right() - x;
			h = m_View.Bottom() - y;
		}
		if (!m_Container || layout.IsEmpty() || !SurfaceFits(x, y, w, h))
			return null;
		if (m_Custom && m_Layout != layout)
			DropLayout();
		if (!m_Custom)
		{
			m_Custom = GetGame().GetWorkspace().CreateWidgets(layout, m_Container);
			if (!m_Custom)
				return null;
			m_Layout = layout;
			m_Custom.SetFlags(WidgetFlags.IGNORE_CURSOR);
		}
		Aperture(m_Container, x, y, w, h);
		m_bNative = true;
		return m_Custom;
	}

	//------------------------------------------------------------------------------------------------
	protected void DropLayout()
	{
		if (m_Custom)
			m_Custom.RemoveFromHierarchy();
		m_Custom = null;
		m_Layout = "";
		if (m_Container)
			m_Container.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	protected bool FeedChanged()
	{
		if (!m_bVideo)
			return false;
		if (!m_FeedWorld || (m_FeedWorld == GetGame().GetWorld() && m_FeedWorld.GetCurrentCameraId() == m_iFeedIndex))
			return true;
		return m_bLinkedCamera && (!m_Source || m_Source.IsDeleted() || m_Source.GetCameraIndex() != m_iFeedIndex);
	}

	//------------------------------------------------------------------------------------------------
	void DetachSurface()
	{
		if (m_Feed)
			m_Feed.SetVisible(false);
		DropLayout();
		m_FeedWorld = null;
		m_Source = null;
		m_bLinkedCamera = false;
		m_bVideo = false;
		m_bNative = false;
		m_SurfaceOwner = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginContent(GRAY_MWApp app)
	{
		if (m_SurfaceOwner != app)
			DetachSurface();
		m_bVideo = false;
		m_bNative = false;
		m_bWriting = false;
		m_Painter = app;
	}

	//------------------------------------------------------------------------------------------------
	override void EndFrame()
	{
		EndAppList();
		if (!m_bVideo && m_Feed && m_Feed.IsVisible())
			m_Feed.SetVisible(false);
		if (!m_bNative && m_Custom)
			DropLayout();
		m_Painter = null;
		foreach (int i, GRAY_MWLine line : m_aLines)
		{
			if (i < m_iLines)
				line.Above.SetDrawCommands(line.Commands);
			else if (line.Root.IsVisible())
			{
				line.Root.SetVisible(false);
				line.Commands.Clear();
			}
		}
		m_iLines = 0;
		super.EndFrame();
		if ((m_bVideo || m_bNative || m_bWriting) && m_Glass)
			m_Glass.SetEnabled(true);
	}
}

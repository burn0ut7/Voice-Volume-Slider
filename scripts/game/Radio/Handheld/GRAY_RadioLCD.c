//! Render a character display directly on the radio glass. The canvas is rebuilt only on a display change.
class GRAY_RadioSurface
{
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected Widget m_Root;
	protected RTTextureWidget m_Glass;
	protected ParametricMaterialInstanceComponent m_Backlight;
	protected CanvasWidget m_Pixels;

	//------------------------------------------------------------------------------------------------
	bool Open(IEntity owner, ResourceName layout = "{AC148100FDFE0030}UI/layouts/Radio/HandheldLCD.layout")
	{
		m_Root = GetGame().GetWorkspace().CreateWidgets(layout);
		if (!m_Root)
			return false;

		m_Glass = RTTextureWidget.Cast(m_Root.FindAnyWidget("Glass"));
		m_Pixels = CanvasWidget.Cast(m_Root.FindAnyWidget("Pixels"));
		if (!m_Glass || !m_Pixels)
		{
			Close(owner);
			return false;
		}

		m_Backlight = ParametricMaterialInstanceComponent.Cast(owner.FindComponent(ParametricMaterialInstanceComponent));
		m_Glass.SetRenderTarget(owner);
		m_Glass.SetMaxFPS(30);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Close(IEntity owner)
	{
		if (m_Backlight && owner && !owner.IsDeleted())
			m_Backlight.SetEmissiveMultiplier(0);
		m_Backlight = null;
		if (m_Glass && owner && !owner.IsDeleted())
			m_Glass.RemoveRenderTarget(owner);
		if (m_Root)
			m_Root.RemoveFromHierarchy();
		m_Root = null;
		m_Glass = null;
		m_Pixels = null;
		m_aCommands.Clear();
	}

	//------------------------------------------------------------------------------------------------
	void BeginFrame(int color, float width, float height)
	{
		m_aCommands.Clear();
		if (!m_Pixels)
			return;
		m_Pixels.SetSizeInUnits(Vector(width, height, 0));
		PolygonDrawCommand glass = new PolygonDrawCommand();
		glass.m_iColor = color;
		glass.m_Vertices = {0, 0, width, 0, width, height, 0, height};
		m_aCommands.Insert(glass);
	}

	//------------------------------------------------------------------------------------------------
	void Draw(CanvasWidgetCommand command)
	{
		m_aCommands.Insert(command);
	}

	//------------------------------------------------------------------------------------------------
	void EndFrame()
	{
		if (!m_Glass || !m_Pixels)
			return;
		m_Glass.SetEnabled(true);
		m_Pixels.SetDrawCommands(m_aCommands);
		m_Glass.SetEnabled(false);
	}
}

//! 80 by 32 dot character module. Other front panels can draw directly to a GRAY_RadioSurface.
class GRAY_RadioLCD : GRAY_RadioSurface
{
	protected string m_sLastFrame;
	protected float m_fGlassWidth;
	protected int m_iInk;
	protected static const int INK[5] = {0xFF19211A, 0xFF0A120A, 0xFF020502, 0xFF010201, 0xFF000000};
	protected static const int GLOW[5] = {0xFF324725, 0xFF527B37, 0xFF79AE4A, 0xFF91CE5A, 0xFFB2E97C};
	// Coordinates are in the visible dot matrix. The render target also includes the glass
	// behind the bezel. Each housing keeps its own margins, including the lower lip.
	protected float m_fDotX = 7;
	protected float m_fDotY = 7.5;
	protected float m_fLeft = 24;
	protected float m_fTop = 14;
	protected int m_iColumns = 16;
	protected float m_fWidth = 640;
	protected float m_fHeight = 288;
	protected ref TriMeshDrawCommand m_Ink;
	protected static const string GLYPHS = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:.-/><+%=?!*#[]@^_()|";
	// Each hex digit is one four-dot row, most significant bit on the left.
	protected static const ref array<int> FONT = BuildFont();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildFont()
	{
		array<int> values = {
			0x69DB96, // 0
			0x4C444E, // 1
			0x69168F, // 2
			0xE1611E, // 3
			0x26AF22, // 4
			0xF8E11E, // 5
			0x68E996, // 6
			0xF11244, // 7
			0x696996, // 8
			0x699716, // 9
			0x699F99, // A
			0xE9E99E, // B
			0x788887, // C
			0xE9999E, // D
			0xF8E88F, // E
			0xF8E888, // F
			0x78B997, // G
			0x99F999, // H
			0xE4444E, // I
			0x111196, // J
			0x9ACCA9, // K
			0x88888F, // L
			0x9FF999, // M
			0x9DDBB9, // N
			0x699996, // O
			0xE99E88, // P
			0x6999B7, // Q
			0xE99EA9, // R
			0x78611E, // S
			0xF44444, // T
			0x999996, // U
			0x999964, // V
			0x999FF9, // W
			0x996699, // X
			0x996444, // Y
			0xF1248F, // Z
			0x040040, // :
			0x000004, // .
			0x00F000, // -
			0x112488, // /
			0x842248, // >
			0x124421, // <
			0x004E40, // +
			0x912489, // %
			0x0F0F00, // =
			0x691204, // ?
			0x444404, // !
			0x096F69, // *
			0x6F66F6, // #
			0x644446, // [
			0x622226, // ]
			0x6FF996, // @
			0x04EA00, // ^
			0x00000F, // _
			0x244442, // (
			0x422224, // )
			0x444444 // |
		};
		return values;
	}

	// Five-column capitals for the two larger operational readouts. Bit 0 is the top row.
	protected static const ref array<int> LARGE = BuildLarge();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildLarge()
	{
		array<int> values = {
			0x3e,0x51,0x49,0x45,0x3e, 0x00,0x42,0x7f,0x40,0x00, // 0 1
			0x62,0x51,0x49,0x49,0x46, 0x22,0x41,0x49,0x49,0x36, // 2 3
			0x18,0x14,0x12,0x7f,0x10, 0x27,0x45,0x45,0x45,0x39, // 4 5
			0x3e,0x49,0x49,0x49,0x32, 0x01,0x71,0x09,0x05,0x03, // 6 7
			0x36,0x49,0x49,0x49,0x36, 0x26,0x49,0x49,0x49,0x3e, // 8 9
			0x7e,0x09,0x09,0x09,0x7e, 0x7f,0x49,0x49,0x49,0x36, // A B
			0x3e,0x41,0x41,0x41,0x22, 0x7f,0x41,0x41,0x22,0x1c, // C D
			0x7f,0x49,0x49,0x49,0x41, 0x7f,0x09,0x09,0x09,0x01, // E F
			0x3e,0x41,0x49,0x49,0x7a, 0x7f,0x08,0x08,0x08,0x7f, // G H
			0x00,0x41,0x7f,0x41,0x00, 0x20,0x40,0x41,0x3f,0x01, // I J
			0x7f,0x08,0x14,0x22,0x41, 0x7f,0x40,0x40,0x40,0x40, // K L
			0x7f,0x02,0x0c,0x02,0x7f, 0x7f,0x04,0x08,0x10,0x7f, // M N
			0x3e,0x41,0x41,0x41,0x3e, 0x7f,0x09,0x09,0x09,0x06, // O P
			0x3e,0x41,0x51,0x21,0x5e, 0x7f,0x09,0x19,0x29,0x46, // Q R
			0x46,0x49,0x49,0x49,0x31, 0x01,0x01,0x7f,0x01,0x01, // S T
			0x3f,0x40,0x40,0x40,0x3f, 0x1f,0x20,0x40,0x20,0x1f, // U V
			0x7f,0x20,0x18,0x20,0x7f, 0x63,0x14,0x08,0x14,0x63, // W X
			0x03,0x04,0x78,0x04,0x03, 0x61,0x51,0x49,0x45,0x43  // Y Z
		};
		return values;
	}

	//------------------------------------------------------------------------------------------------
	// Bound batches below CanvasWidget's 2400-index limit, including inverted text.
	protected void Block(float x, float y, float width, float height)
	{
		if (width <= 0 || height <= 0)
			return;
		if (!m_Ink || m_Ink.m_Indices.Count() >= 2394)
		{
			m_Ink = new TriMeshDrawCommand();
			m_Ink.m_iColor = m_iInk;
			m_Ink.m_Vertices = {};
			m_Ink.m_Indices = {};
			Draw(m_Ink);
		}
		int index = m_Ink.m_Vertices.Count() / 2;
		float l = Math.Round(m_fLeft + x * m_fDotX);
		float t = Math.Round(m_fTop + y * m_fDotY);
		float r = Math.Round(m_fLeft + (x + width) * m_fDotX);
		float b = Math.Round(m_fTop + (y + height) * m_fDotY);
		m_Ink.m_Vertices.Insert(l);
		m_Ink.m_Vertices.Insert(t);
		m_Ink.m_Vertices.Insert(r);
		m_Ink.m_Vertices.Insert(t);
		m_Ink.m_Vertices.Insert(r);
		m_Ink.m_Vertices.Insert(b);
		m_Ink.m_Vertices.Insert(l);
		m_Ink.m_Vertices.Insert(b);
		m_Ink.m_Indices.Insert(index);
		m_Ink.m_Indices.Insert(index + 1);
		m_Ink.m_Indices.Insert(index + 2);
		m_Ink.m_Indices.Insert(index);
		m_Ink.m_Indices.Insert(index + 2);
		m_Ink.m_Indices.Insert(index + 3);
	}

	//------------------------------------------------------------------------------------------------
	protected void Box(float x, float y, float width, float height, float stroke = 0.7)
	{
		Block(x, y, width, stroke);
		Block(x, y + height - stroke, width, stroke);
		Block(x, y + stroke, stroke, height - 2 * stroke);
		Block(x + width - stroke, y + stroke, stroke, height - 2 * stroke);
	}

	//------------------------------------------------------------------------------------------------
	protected void Letter(int glyph, float left, float top, bool inverse, bool large, float scale = 1)
	{
		// Adjacent lit pixels share an edge, so the slant and minification of the real
		// glass can't open white seams in the middle of a stroke.
		int bits;
		if (glyph >= 0)
			bits = FONT[glyph];
		int cols = 5;
		if (large)
			cols = 6;
		for (int y; y < 8; y++)
		{
			int run = -1;
			for (int x; x <= cols; x++)
			{
				bool on;
				if (large && glyph >= 0 && glyph < 36)
					on = x < 5 && (LARGE[glyph * 5 + x] & (1 << y)) != 0;
				else
					on = y > 0 && y < 7 && x < 4 && (bits & (1 << ((6 - y) * 4 + 3 - x))) != 0;
				if (x < cols && on != inverse)
				{
					if (run < 0)
						run = x;
				}
				else if (run >= 0)
				{
					Block(left + run * scale, top + y * scale, (x - run) * scale, scale);
					run = -1;
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TextAt(string label, float x, float y, bool large = false, float scale = 1)
	{
		float step = 5;
		if (large)
			step = 6;
		step *= scale;
		for (int i; i < label.Length() && x + step <= m_iColumns * 5 + 1; i++)
		{
			int glyph = GLYPHS.IndexOf(label.Substring(i, 1));
			if (glyph >= 0)
				Letter(glyph, x, y, false, large, scale);
			x += step;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Row(int row, string label, int start = 0, int count = 0)
	{
		for (int col; col < m_iColumns; col++)
		{
			bool inverse = col >= start && col < start + count;
			int glyph = -1;
			if (col < label.Length())
				glyph = GLYPHS.IndexOf(label.Substring(col, 1));
			if (glyph >= 0 || inverse)
				Letter(glyph, col * 5 + 0.5, row * 8, inverse, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool Start(string frame, bool lit, int brightness, int contrast)
	{
		if (!m_Glass)
			return false;

		// The material uses physical texels. FrameSlot sizes are workspace units.
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float width = workspace.DPIUnscale(m_fWidth);
		if (width != m_fGlassWidth)
		{
			m_fGlassWidth = width;
			FrameSlot.SetSize(m_Glass, width, workspace.DPIUnscale(m_fHeight));
		}
		else if (m_sLastFrame == frame)
			return false;
		m_sLastFrame = frame;
		m_Ink = null;
		if (m_Backlight)
		{
			int intensity;
			if (lit)
				intensity = Math.ClampInt(brightness, 1, 5);
			if (intensity != m_Backlight.GetEmissiveM())
				m_Backlight.SetEmissiveMultiplier(intensity);
		}
		int glass = 0xFF394635;
		if (lit)
			glass = GLOW[Math.ClampInt(brightness, 1, 5) - 1];
		m_iInk = INK[Math.ClampInt(contrast, 1, 5) - 1];
		BeginFrame(glass, m_fWidth, m_fHeight);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Arrows(bool above, bool below)
	{
		// Keep the arrows inside the physical opening, even seen from below.
		float edge = m_iColumns * 5 - 3.6;
		for (int i; i < 3; i++)
		{
			if (above)
				Block(edge - i, 1 + i, 1 + 2 * i, 1);
			if (below)
				Block(edge - i, 30 - i, 1 + 2 * i, 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Show(string first, string second, string third, string fourth, bool lit, int selected = -1, int start = 0, int count = 16, bool outline = false, int brightness = 3, int contrast = 3, bool above = false, bool below = false)
	{
		string frame = string.Format("%1\n%2\n%3\n%4\n%5/%6/%7/%8/%9", first, second, third, fourth, lit, selected, start, count, outline);
		frame += string.Format("/%1/%2/%3/%4", brightness, contrast, above, below);
		if (!Start(frame, lit, brightness, contrast))
			return;
		string lines[4];
		lines[0] = first;
		lines[1] = second;
		lines[2] = third;
		lines[3] = fourth;
		for (int i; i < 4; i++)
		{
			int length = 0;
			if (i == selected && !outline)
				length = count;
			if (lines[i] != string.Empty || length)
				Row(i, lines[i], start, length);
		}
		if (outline && selected >= 0 && selected < 4)
		{
			string label = lines[selected];
			int cells = Math.ClampInt(label.Length(), 1, m_iColumns);
			int offset;
			while (offset < cells - 1 && label.Substring(offset, 1) == " ")
				offset++;
			Box(offset * 5 - 1, selected * 8, (cells - offset) * 5 + 2, 8, 0.65);
		}
		Arrows(above, below);
		EndFrame();
	}

	//------------------------------------------------------------------------------------------------
	// The JEM operational page reserves the left column for the battery and keeps
	// a clear band below the two names for call, scan and fault indicators.
	void JEM(string group, string channel, string alert, string footer, int flags, bool lit, int brightness, int contrast)
	{
		string frame = string.Format("%1\n%2\n%3\n%4\nJEM/%5/%6/%7/%8", group, channel, alert, footer, flags, lit, brightness, contrast);
		if (!Start(frame, lit, brightness, contrast))
			return;

		// Reforger has no depletion curve for this radio. A powered set shows a full cell.
		Block(5, 2, 4, 1);
		Box(2, 3, 10, 17, 1);
		Block(4, 5, 6, 13);
		TextAt(group, 15, 0.6, true);
		TextAt(channel, 15, 9.1, true);
		TextAt(alert, 15, 16.75);
		if (footer == "PT     FM")
		{
			TextAt("PT", 29, 24);
			TextAt("FM", 55, 24);
		}
		else
			TextAt(footer, 1, 24);

		if (flags & 1)
		{
			Box(72, 24, 8, 8);
			for (int i; i < 4; i++)
			{
				Block(74 + i, 26 + i, 1, 1);
				Block(77 - i, 26 + i, 1, 1);
			}
		}
		if (flags & 2)
		{
			// External audio connected.
			Block(72, 1, 5, 1);
			Block(71, 2, 1, 4);
			Block(77, 2, 1, 4);
			Block(71, 4, 2, 3);
			Block(76, 4, 2, 3);
		}
		if (flags & 4)
			TextAt("S", 64, 0);
		if (flags & 8)
		{
			Block(71, 11, 3, 3);
			for (int j; j < 3; j++)
				Block(74 + j, 11 - j, 1, 3 + 2 * j);
			Block(78, 11, 1, 3);
		}
		EndFrame();
	}
}

//! A wide Harris operational display has its own status strip and page structure.
//! The 24-cell menu layout remains independent of the JEM glass and indicators.
class GRAY_PRC152LCD : GRAY_RadioLCD
{
	//------------------------------------------------------------------------------------------------
	override bool Open(IEntity owner, ResourceName layout = "{AC152100FDFE0030}UI/layouts/Radio/H152LCD.layout")
	{
		m_fLeft = 30;
		m_fDotX = 6.92;
		m_fTop = 14;
		m_fDotY = 7.1;
		m_iColumns = 24;
		m_fWidth = 944;
		m_fHeight = 272;
		return super.Open(owner, "{AC152100FDFE0030}UI/layouts/Radio/H152LCD.layout");
	}

	//------------------------------------------------------------------------------------------------
	// The online options pages keep the operating strip. PGM uses the same
	// separator but replaces status and the meter with the current menu path.
	protected void Header(string first, int meter)
	{
		Row(0, first);
		Block(0, 7.6, 120, 0.55);
		if (meter < -1)
			return;
		Box(26, 1.4, 24, 5.2);
		if (meter < 0)
		{
			Block(50, 3, 1.5, 2);
			for (int i; i < 5; i++)
				Block(27.5 + 4.3 * i, 2.7, 3.6, 2.6);
		}
		else
			Block(27.5, 2.7, 21 * Math.ClampInt(meter, 0, 100) * 0.01, 2.6);
	}

	//------------------------------------------------------------------------------------------------
	void Panel(string first, string second, string third, string fourth, bool lit, int brightness, int contrast, int selected, int start, int count, int meter = -2, bool above = false, bool below = false)
	{
		string frame = string.Format("%1\n%2\n%3\n%4\nP%5/%6/%7/%8/%9", first, second, third, fourth, lit, brightness, contrast, selected, start);
		frame += string.Format("/%1/%2/%3/%4", count, meter, above, below);
		if (!Start(frame, lit, brightness, contrast))
			return;
		Header(first, meter);
		string lines[3];
		lines[0] = second;
		lines[1] = third;
		lines[2] = fourth;
		for (int i; i < 3; i++)
		{
			int length = 0;
			if (selected == i + 1)
			{
				length = count;
				if (count < 0)
					length = lines[i].Length() - start;
			}
			PanelRow(i + 1, lines[i], start, length);
		}
		// Arrows occupy the final cell of the list, clear of PT in the header.
		for (int j; j < 3; j++)
		{
			if (above)
				Block(117 - j, 10 + j, 1 + 2 * j, 1);
			if (below)
				Block(117 - j, 29 - j, 1 + 2 * j, 1);
		}
		EndFrame();
	}

	//------------------------------------------------------------------------------------------------
	protected void PanelRow(int row, string label, int start, int length)
	{
		// A character cell includes its trailing gap. Give the first inverse
		// character a matching leading gap so its left stroke stays visible.
		if (length > 0 && start > 0)
			Block(start * 5 - 0.5, row * 8, 1, 8);
		Row(row, label, start, length);
	}

	//------------------------------------------------------------------------------------------------
	protected void Preset(string label, float left, float top, float scale, bool preview)
	{
		if (preview && label.Length() >= 2)
		{
			Block(left - scale, top, scale, 8 * scale);
			if (top - scale >= 8)
				Block(left - scale, top - scale, 13 * scale, scale);
			for (int i; i < 2; i++)
			{
				int glyph = GLYPHS.IndexOf(label.Substring(i, 1));
				Letter(glyph, left, top, true, true, scale);
				left += 6 * scale;
			}
			label = label.Substring(2, label.Length() - 2);
		}
		TextAt(label, left, top, true, scale);
	}

	//------------------------------------------------------------------------------------------------
	void Harris(string first, string second, string third, string fourth, bool lit, int brightness, int contrast, int meter, int activity, int page, bool preview = false)
	{
		string frame = string.Format("%1\n%2\n%3\n%4\nH%5/%6/%7/%8/%9", first, second, third, fourth, page, lit, brightness, contrast, meter);
		frame += string.Format("/%1/%2", activity, preview);
		if (!Start(frame, lit, brightness, contrast))
			return;
		Header(first, meter);

		if (page == 4)
		{
			float scale = Math.Min(1.75, 113.0 / (6 * Math.Max(1, second.Length())));
			float middle = 20;
			if (!fourth.IsEmpty())
				middle = 16;
			Preset(second, (120 - second.Length() * 6 * scale) / 2, middle - 3.5 * scale, scale, preview);
		}
		else if (page == 1)
		{
			Preset(second, 1, 8.6, 1, preview);
			if (activity && second.Length() <= 16)
			{
				// The icon marks traffic. It does not imply a measured signal level.
				for (int n; n < 4; n++)
					Block(98 + n * 3, 14 - n, 2, 1 + n);
			}
		}
		else if (preview)
			PanelRow(1, second, 17, 5);
		else
			Row(1, second);
		if (page != 4)
			Row(2, third);
		Row(3, fourth);
		if (page != 4)
		{
			for (int j; j < 3; j++)
				Block(115 + j, 10 + j, 1, 5 - j * 2);
		}
		EndFrame();
	}
}

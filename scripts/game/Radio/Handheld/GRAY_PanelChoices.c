// A transient choice on the existing panel canvas. Neither the cursor nor
// the candidate list owns an item. The server checks both ends on click.
class GRAY_PanelChoices
{
	protected ref array<string> m_Labels = {};
	protected ref array<ref PolygonDrawCommand> m_Rows;
	protected ref array<ref TextDrawCommand> m_Captions;
	protected IEntity m_Owner;
	protected vector m_Contact;
	protected vector m_Offset;
	protected vector m_Start;
	protected int m_Aimed = -1;
	protected float m_Row;
	protected float m_Width;
	protected float m_Pitch;
	protected int m_Hover = -1;

	void Add(string label)
	{
		m_Labels.Insert(label);
	}

	int Count()
	{
		return m_Labels.Count();
	}

	// Keep the clicked surface point in its own model space. The sight
	// stays on the normal camera axis while the vehicle and camera move.
	bool Anchor(GRAY_PanelControl part, GRAY_PanelProjection projection, vector dot)
	{
		if (!part)
			return false;
		m_Owner = part.HighlightParent();
		if (!m_Owner)
			return false;
		float depth = part.HitDepth(dot, projection);
		if (depth <= 0 || depth == float.MAX)
			return false;
		vector eye, ray;
		projection.ControlRay(m_Owner, dot, eye, ray);
		m_Contact = eye + ray * depth;
		return true;
	}

	bool Project(GRAY_PanelProjection projection)
	{
		if (!m_Owner || m_Owner.IsDeleted())
			return false;
		projection.Use(m_Owner);
		if (projection.Depth(m_Contact) <= 0)
			return false;
		m_Start = projection.Point(m_Contact) + m_Offset;
		return true;
	}

	void Place(vector dot, float width, float height, float scale, TextWidget measure)
	{
		m_Row = Math.Round(34 * scale);
		m_Pitch = m_Row + Math.Max(2, Math.Round(3 * scale));
		// Measure once at a known size. The dot sits in the left margin.
		float longest;
		if (measure)
		{
			measure.SetOpacity(0);
			measure.SetExactFontSize(64);
			foreach (string label : m_Labels)
			{
				float w, h;
				measure.SetText(label);
				measure.Update();
				measure.GetTextSize(w, h);
				longest = Math.Max(longest, w);
			}
		}
		if (!longest)
			longest = 400;
		m_Width = Math.Ceil(longest * m_Row * 0.55 / 64 + m_Row * 0.92);
		float total = m_Pitch * (Count() - 1) + m_Row;
		m_Start = Vector(Math.Clamp(dot[0] - m_Row * 0.27, 0, width - m_Width),
			Math.Clamp(dot[1] - m_Row * 0.5, 0, height - total), 0);
		m_Offset = m_Start - dot;
		Hover(dot);
		m_Aimed = m_Hover;
	}

	protected void Hover(vector dot)
	{
		vector delta = dot - m_Start;
		m_Hover = -1;
		if (delta[0] < 0 || delta[0] >= m_Width || delta[1] < 0)
			return;
		int row = Math.Floor(delta[1] / m_Pitch);
		if (row < Count() && delta[1] - row * m_Pitch < m_Row)
			m_Hover = row;
	}

	bool Valid() { return true; }
	void Choose(int index) {}

	bool Update(vector dot, int pressed, float wheel = 0)
	{
		int selected = m_Hover;
		Hover(dot);
		int aimed = m_Hover;
		// The stationary sight must not undo a wheel step on the next frame.
		if (aimed == m_Aimed)
			m_Hover = selected;
		m_Aimed = aimed;
		if (wheel > 0)
			m_Hover = Math.Max(0, m_Hover - 1);
		else if (wheel < 0)
			m_Hover = Math.Min(Count() - 1, m_Hover + 1);
		if (!Valid() || (pressed & 2))
			return false;
		if (!(pressed & 1))
			return true;
		if (m_Hover >= 0)
			Choose(m_Hover);
		return false;
	}

	void Draw(array<ref CanvasWidgetCommand> commands)
	{
		// A single option is used immediately and never needs a canvas.
		// Keep commands only for the lifetime of an open choice list.
		if (!m_Rows)
		{
			m_Rows = {};
			m_Captions = {};
		}
		float x = m_Start[0], y = m_Start[1];
		foreach (int i, string label : m_Labels)
		{
			if (i == m_Rows.Count())
			{
				PolygonDrawCommand background = new PolygonDrawCommand();
				background.m_Vertices = {};
				background.m_Vertices.Resize(8);
				m_Rows.Insert(background);
				m_Captions.Insert(new TextDrawCommand());
			}
			PolygonDrawCommand row = m_Rows[i];
			TextDrawCommand caption = m_Captions[i];
			row.m_iColor = 0xF2000000;
			row.m_Vertices[0] = x;
			row.m_Vertices[1] = y;
			row.m_Vertices[2] = x + m_Width;
			row.m_Vertices[3] = y;
			row.m_Vertices[4] = x + m_Width;
			row.m_Vertices[5] = y + m_Row;
			row.m_Vertices[6] = x;
			row.m_Vertices[7] = y + m_Row;
			caption.m_Position = Vector(x + m_Row * 0.56, y + m_Row * 0.18, 0);
			caption.m_fSize = m_Row * 0.55;
			caption.m_iColor = 0xFFFFFFFF;
			caption.m_sText = label;
			if (m_Hover == i)
			{
				row.m_iColor = 0xFFFFFFFF;
				caption.m_iColor = 0xFF000000;
			}
			commands.Insert(row);
			commands.Insert(caption);
			y += m_Pitch;
		}
	}
}

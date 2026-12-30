// A transient choice on the existing panel canvas. Neither the cursor nor
// the candidate list owns an item. The server checks both ends on click.
class GRAY_PanelChoices
{
	protected ref array<string> m_Labels = {};
	protected vector m_Start;
	protected float m_Row;
	protected float m_Width;
	protected int m_Hover = -1;

	void Add(string label)
	{
		m_Labels.Insert(label);
	}

	int Count()
	{
		return m_Labels.Count();
	}

	void Place(vector dot, float width, float height, float scale)
	{
		m_Row = 34 * scale;
		m_Width = 204 * scale;
		m_Start = Vector(Math.Clamp(dot[0] - m_Row * 0.38, 0, width - m_Width),
			Math.Clamp(dot[1] - m_Row * 0.5, 0, height - m_Row * Count()), 0);
	}

	bool Valid() { return true; }
	void Choose(int index) {}

	bool Update(vector dot, int pressed)
	{
		vector delta = dot - m_Start;
		m_Hover = -1;
		if (delta[0] >= 0 && delta[0] < m_Width && delta[1] >= 0 && delta[1] < m_Row * Count())
			m_Hover = Math.Floor(delta[1] / m_Row);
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
		float x = m_Start[0], y = m_Start[1];
		foreach (int i, string label : m_Labels)
		{
			PolygonDrawCommand row = new PolygonDrawCommand();
			row.m_iColor = 0xF2000000;
			row.m_Vertices = {x,y,x+m_Width,y,x+m_Width,y+m_Row,x,y+m_Row};
			TextDrawCommand caption = new TextDrawCommand();
			caption.m_Position = Vector(x + m_Row * 0.82, y + m_Row * 0.18, 0);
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
			y += m_Row;
		}
	}
}

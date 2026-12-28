//! Reflective two-digit glass. The small CH annunciator stays visible during channel selection.
class GRAY_FR50LCD : GRAY_RadioSurface
{
	protected static const int GLASS = 0xFF46503C;
	protected static const int INK = 0xFF020402;
	protected float m_fGlassWidth;
	protected static const int DIGITS[10] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111};
	protected int m_iImage = -1;
	protected bool m_bPilot;

	//------------------------------------------------------------------------------------------------
	override bool Open(IEntity owner, ResourceName layout = "")
	{
		return super.Open(owner, "{ACF50100FDFE0030}UI/layouts/Radio/FR50LCD.layout");
	}

	//------------------------------------------------------------------------------------------------
	// The lamp has its own mask in the case material. It never lights the glass.
	void Show(int channel, bool blink, bool pilot)
	{
		if (!m_Glass)
			return;
		if (m_Backlight && pilot != m_bPilot)
		{
			m_bPilot = pilot;
			if (pilot)
				m_Backlight.SetEmissiveMultiplier(12);
			else
				m_Backlight.SetEmissiveMultiplier(0);
		}

		int frame = channel;
		if (blink && channel > 0)
			frame = 15;
		// Frame slots scale with the workspace. The mesh UVs span physical texels.
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float width = workspace.DPIUnscale(448);
		if (width != m_fGlassWidth)
		{
			m_fGlassWidth = width;
			FrameSlot.SetSize(m_Glass, width, workspace.DPIUnscale(320));
		}
		else if (frame == m_iImage)
			return;
		m_iImage = frame;

		BeginFrame(GLASS, 448, 320);
		if (channel > 0)
		{
			if (!blink)
			{
				if (channel >= 10)
					Digit(DIGITS[1], -40, 85, 92, 190, 18);
				Digit(DIGITS[channel % 10], 91, 85, 92, 190, 18);
			}
			Digit(57, 271, 48, 53, 91, 11);
			Digit(118, 345, 48, 53, 91, 11);
		}
		EndFrame();
	}

	//------------------------------------------------------------------------------------------------
	// A through G run clockwise from the top, ending on the middle bar.
	protected void Digit(int mask, float x, float y, float w, float h, float pen)
	{
		float mid = y + h * 0.5;
		if (mask & 1)
			Segment(x, y, w, 0, pen);
		if (mask & 2)
			Segment(x + w, y, 0, h * 0.5, pen);
		if (mask & 4)
			Segment(x + w, mid, 0, h * 0.5, pen);
		if (mask & 8)
			Segment(x, y + h, w, 0, pen);
		if (mask & 16)
			Segment(x, mid, 0, h * 0.5, pen);
		if (mask & 32)
			Segment(x, y, 0, h * 0.5, pen);
		if (mask & 64)
			Segment(x, mid, w, 0, pen);
	}

	//------------------------------------------------------------------------------------------------
	protected void Segment(float x, float y, float dx, float dy, float pen)
	{
		PolygonDrawCommand bar = new PolygonDrawCommand();
		bar.m_iColor = INK;
		float h = pen * 0.5;
		float gap = pen * 0.115;
		float inset = h + gap;
		if (dx > 0)
			bar.m_Vertices = {x + gap, y, x + inset, y - h, x + dx - inset, y - h, x + dx - gap, y, x + dx - inset, y + h, x + inset, y + h};
		else
			bar.m_Vertices = {x, y + gap, x + h, y + inset, x + h, y + dy - inset, x, y + dy - gap, x - h, y + dy - inset, x - h, y + inset};
		Draw(bar);
	}
}

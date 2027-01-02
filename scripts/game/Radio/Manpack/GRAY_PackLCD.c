//! A separate render target belongs to each exposed set. A rack mirror never
//! takes over the texture of the portable or creates a second native radio.
class GRAY_PackLCD : GRAY_RadioLCD
{

	//------------------------------------------------------------------------------------------------
	static GRAY_PackLCD ForRadio(GRAY_ASIPConsole console)
	{
		if (console && console.Kind() == GRAY_EPackType.RT1796)
			return new GRAY_FalconLCD();
		if (console && console.Kind() == GRAY_EPackType.RT841)
			return new GRAY_DrumGlass();
		return new GRAY_ASIPLCD();
	}

	//------------------------------------------------------------------------------------------------
	void Paint(GRAY_ASIPConsole console)
	{
	}

	protected string m_sPage;
	protected int m_iOptions = -1;
	protected int m_iSettings = -1;

	//------------------------------------------------------------------------------------------------
	protected bool Dirty(string label, int options, int settings)
	{
		if (label == m_sPage && options == m_iOptions && settings == m_iSettings && m_fGlassWidth == GetGame().GetWorkspace().DPIUnscale(m_fWidth))
			return false;
		m_iOptions = options;
		m_iSettings = settings;
		m_sPage = label;
		return true;
	}
}

//! Four rows of 24 cells. The status bar and inverse fields are part of
//! the KDU image, not widgets drawn over the player's view.
class GRAY_FalconLCD : GRAY_PackLCD
{
	protected ref array<string> m_aLines = {};

	//------------------------------------------------------------------------------------------------
	override bool Open(IEntity owner, ResourceName layout = "{AC152100FDFE0030}UI/layouts/Radio/H152LCD.layout")
	{
		m_iColumns = 24;
		m_fWidth = 944;
		m_fHeight = 272;
		m_fLeft = 24;
		m_fTop = 12;
		m_fDotX = 6.22;
		m_fDotY = 7.8;
		return super.Open(owner, "{AC152100FDFE0030}UI/layouts/Radio/H152LCD.layout");
	}

	//------------------------------------------------------------------------------------------------
	protected void StatusMeter(int volume, bool vah)
	{
		Box(37, 0.9, 34, 5.6, 0.66);
		if (volume < 0)
		{
			if (!vah)
				Block(71, 2.6, 1.6, 2.2);
			for (int j; j < 5; ++j)
				Block(38.25 + j * 6.4, 2.15, 5.5, 3.1);
		}
		else
			Block(38.2, 2.15, 3.15 * volume, 3.1);
	}

	//------------------------------------------------------------------------------------------------
	override void Paint(GRAY_ASIPConsole console)
	{
		if (!console)
			return;
		string label = console.Readout();
		int bits = console.Options();
		int level = console.Brightness();
		if (bits >> 17)
			level = (bits >> 17) & 7;
		int settings = level | (console.Level() << 4);
		if (!Dirty(label, bits, settings))
			return;
		if (!Start(label + "#" + bits.ToString() + "/" + settings.ToString(), level > 0 && !label.IsEmpty(), level, (bits >> 13) & 7))
			return;
		m_aLines.Clear();
		label.Split("|", m_aLines, false);
		int selected = bits & 7;
		int start = (bits >> 3) & 31;
		int count = (bits >> 8) & 31;
		foreach (int i, string line : m_aLines)
		{
			if (i >= 4)
				break;
			for (int j; j < m_iColumns; ++j)
			{
				bool inverse = i == selected && j >= start && j < start + count;
				int glyph = -1;
				if (j < line.Length())
					glyph = GLYPHS.IndexOf(line.Substring(j, 1));
				if (glyph >= 0 || inverse)
					Letter(glyph, j * 6 + 0.5, i * 8, inverse, true);
			}
			if (i == 0 && (line.Contains(" BAT ") || line.Contains(" VAU ") || line.Contains(" VOL ")))
			{
				int volume = -1;
				if (bits & (1 << 16))
					volume = console.Level();
				StatusMeter(volume, line.Contains(" VAU "));
			}
		}
		EndFrame();
	}
}

//! Two independent numbered drums behind the RT-841 magnifier. The ink and
//! graduation marks remain visible without power. LITE changes only the lamp.
class GRAY_DrumGlass : GRAY_PackLCD
{

	//------------------------------------------------------------------------------------------------
	override bool Open(IEntity owner, ResourceName layout = "{AC148100FDFE0030}UI/layouts/Radio/HandheldLCD.layout")
	{
		m_fWidth = 640;
		m_fHeight = 252;
		m_fLeft = 0;
		m_fTop = 0;
		m_fDotX = 1;
		m_fDotY = 1;
		return super.Open(owner, layout);
	}

	//------------------------------------------------------------------------------------------------
	override void BeginFrame(int color, float width, float height)
	{
		int paper = 0xFFADA989;
		if (m_iSettings)
			paper = 0xFFFFDA82;
		super.BeginFrame(paper, width, height);
	}

	//------------------------------------------------------------------------------------------------
	protected void Stroke(float x, array<float> points)
	{
		LineDrawCommand path = new LineDrawCommand();
		path.m_iColor = 0xFF171811;
		path.m_fWidth = 20;
		path.m_Vertices = {};
		for (int p; p < points.Count(); p += 2)
		{
			path.m_Vertices.Insert(x + points[p]);
			path.m_Vertices.Insert(51 + points[p + 1]);
		}
		Draw(path);
	}

	//------------------------------------------------------------------------------------------------
	protected void Number(float x, int n)
	{
		switch (n)
		{
			case 0:
				Stroke(x, {50,0, 68,4, 82,15, 91,37, 94,73, 92,105, 84,130, 70,145, 50,150, 30,145, 16,130, 8,105, 6,73, 9,37, 18,15, 32,4, 50,0});
				break;
			case 1:
				Stroke(x, {12,34, 37,22, 55,0, 55,147});
				Stroke(x, {16,148, 91,148});
				break;
			case 2:
				Stroke(x, {7,42, 11,23, 24,7, 42,0, 61,0, 79,8, 90,22, 92,42, 86,57, 71,74, 30,108, 12,130, 7,147, 96,147});
				break;
			case 3:
				// Separate the bowls at their shared horizontal stroke. A
				// reversing polyline produces a long miter across the drum.
				Stroke(x, {8,32, 15,16, 30,4, 48,0, 65,2, 79,9, 88,22, 90,36, 85,52, 74,64, 58,70, 39,70});
				Stroke(x, {39,70, 58,70, 75,77, 87,89, 93,104, 92,119, 83,135, 68,146, 49,150, 30,147, 15,136, 6,117});
				break;
			case 4:
				Stroke(x, {75,155, 75,0});
				Stroke(x, {75,2, 6,103, 102,103});
				break;
			case 5:
				Stroke(x, {93,2, 22,2, 11,70, 33,58, 52,55, 73,60, 87,74, 94,95, 92,116, 81,135, 65,146, 45,150, 25,144, 11,129, 5,115});
				break;
			case 6:
				Stroke(x, {89,26, 80,10, 64,1, 44,0, 25,10, 12,33, 6,68, 7,104, 15,130, 33,145, 51,150, 69,146, 86,132, 94,110, 91,90, 80,72, 61,62, 43,62, 24,70, 7,91});
				break;
			case 7:
				Stroke(x, {3,2, 95,2, 65,47, 44,97, 32,150});
				break;
			case 8:
				Stroke(x, {51,69, 23,57, 11,40, 12,23, 26,6, 49,0, 72,6, 86,22, 88,40, 78,57, 51,69, 23,78, 8,97, 6,116, 17,136, 34,147, 51,150, 72,144, 88,128, 94,108, 88,93, 76,80, 51,69});
				break;
			case 9:
				Stroke(x, {10,124, 22,141, 39,149, 60,148, 76,136, 88,113, 94,78, 92,42, 82,17, 67,4, 49,0, 28,5, 13,20, 6,40, 8,61, 17,79, 36,89, 55,90, 75,82, 93,61});
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Paint(GRAY_ASIPConsole console)
	{
		if (!console)
			return;
		string digits = console.Readout();
		int lamp = console.Brightness();
		if (!Dirty(digits, 0, lamp) || !Start(digits + lamp.ToString(), lamp > 0, 3, 4))
			return;
		m_iInk = 0xFF22251B;
		Block(314, 0, 12, 252);
		Box(0, 0, 640, 252, 10);
		if (digits.Length() == 4)
		{
			for (int i; i < 4; i++)
				Number(45 + 132 * i + 54 * (i / 2), digits.Substring(i, 1).ToInt());
		}
		EndFrame();
	}
}

// The one number that matters while testing: how well this listener hears the call,
// from 0 to 1. Every client can show it, so it stays outside the diagnostic build.
// See RADIO-PROPAGATION.md#signal-readout.
class GRAY_RadioReadout
{
	static const float TOP = 68;
	protected static const float WIDTH = 520;
	protected static const float HOLD_MS = 4000;
	protected static const int WHITE = 0xFFF3F5F4;
	protected static const int MUTED = 0xFFB5C2CA;
	protected static const int GREEN = 0xFF61E5B0;
	protected static const int YELLOW = 0xFFFFCC5C;
	protected static const int RED = 0xFFFF8274;
	protected static const int BACK = 0xE6090D11;
	protected static const int TRACK = 0xFF2A363F;

	// What is on screen, for automated checks.
	string Summary;
	protected Widget m_Root;
	protected CanvasWidget m_Canvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected float m_fNext;
	protected bool m_bFailed;
	// The current or last call.
	protected float m_fHeard = -1000000;
	protected int m_iSender;
	protected int m_iKHz;
	protected float m_fNative;
	protected bool m_bMeasured;
	protected float m_fQuality;
	protected float m_fDbm;
	protected string m_sWord;
	protected int m_iColor;

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_Root)
			m_Root.RemoveFromHierarchy();
		m_Root = null;
		m_Canvas = null;
		m_aCommands.Clear();
		m_fNext = 0;
		Summary = "";
	}

	//------------------------------------------------------------------------------------------------
	// Every delivered packet, including when the simulation is off.
	void Hear(int sender, int khz, float stock, float now)
	{
		if (now - m_fHeard > 150 || sender != m_iSender || khz != m_iKHz)
			m_bMeasured = false;
		m_fHeard = now;
		m_iSender = sender;
		m_iKHz = khz;
		m_fNative = stock;
	}

	//------------------------------------------------------------------------------------------------
	// The steps describe the default FM sound and are chosen by judgment.
	static string Word(float quality, bool open, out int color)
	{
		if (!open)
		{
			color = RED;
			return "NO SIGNAL";
		}
		color = GREEN;
		if (quality >= 0.7)
			return "CLEAR";
		if (quality >= 0.45)
			return "GOOD";
		color = YELLOW;
		if (quality >= 0.2)
			return "NOISY";
		color = RED;
		return "BARELY";
	}

	//------------------------------------------------------------------------------------------------
	void Update(GRAY_RadioField field, bool simulated, float now)
	{
		if (!GRAY_ListenerSettings.Get().SignalReadout)
		{
			if (m_Root)
				Close();
			return;
		}
		if (m_bFailed || (now < m_fNext && now > m_fNext - 1000))
			return;
		m_fNext = now + 200;
		bool live = now - m_fHeard < 150;
		GRAY_FieldLink heard;
		if (live && field)
			heard = field.Heard();
		if (heard)
		{
			m_bMeasured = true;
			m_iSender = heard.Sender;
			m_iKHz = heard.KHz;
			m_fQuality = field.Response.Input;
			m_fDbm = heard.ReceivedDbm + heard.Real.Total;
			m_sWord = Word(m_fQuality, field.Response.Open, m_iColor);
		}
		Draw(field, heard, simulated, live, now);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Begin()
	{
		m_aCommands.Clear();
		if (m_Canvas)
			return true;
		m_Root = GetGame().GetWorkspace().CreateWidgets("{BA216D83093A1140}UI/layouts/RadioProfile.layout");
		if (m_Root)
			m_Canvas = CanvasWidget.Cast(m_Root.FindAnyWidget("Profile"));
		if (!m_Canvas)
		{
			Close();
			m_bFailed = true;
			GRAY_VoiceLog.Warn("readout.layout", "Signal readout is unavailable because its layout did not load.");
			return false;
		}
		FrameSlot.SetPosY(m_Canvas, TOP);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(GRAY_RadioField field, GRAY_FieldLink heard, bool simulated, bool live, float now)
	{
		if (!Begin())
			return;
		if (now - m_fHeard > HOLD_MS)
		{
			Summary = "Waiting";
			Box(0, 0, WIDTH, 34, BACK);
			Text(16, 8, "RADIO SIGNAL    waiting for a call", MUTED, 17);
			m_Canvas.SetDrawCommands(m_aCommands);
			return;
		}
		string value = "--";
		string word = "MEASURING";
		int color = MUTED;
		float bar = 0;
		string power = "";
		if (!simulated)
		{
			// Only the game's own fade is acting on the voice.
			value = m_fNative.ToString(-1, 2);
			word = "SIMULATION OFF";
			bar = m_fNative;
#ifdef ENABLE_DIAG
			if (DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MODE))
				word = "SOURCE TEST IS ON";
#endif
		}
		else if (m_bMeasured)
		{
			value = m_fQuality.ToString(-1, 2);
			word = m_sWord;
			color = m_iColor;
			bar = m_fQuality;
			power = Math.Round(m_fDbm).ToString() + " dBm";
		}
		if (!live)
			color = MUTED;
		array<string> others = {};
		if (live && field)
		{
			foreach (GRAY_FieldLink row : field.Links)
			{
				if (row == heard || now - row.Last >= 150 || others.Count() >= 2)
					continue;
				string line = Name(row.Sender) + "    measuring";
				if (row.Ready)
					line = Name(row.Sender) + "    " + row.Quality(field.Response.Digital).ToString(-1, 2) + "    " + Math.Round(row.ReceivedDbm + row.Real.Total).ToString() + " dBm";
				if (heard || row.Sender != m_iSender)
					others.Insert("Also sending:  " + line);
			}
		}
		Box(0, 0, WIDTH, 88 + 22 * others.Count(), BACK);
		Text(16, 6, value, color, 46, 1);
		Text(126, 10, word, color, 24, 1);
		string who = Name(m_iSender) + "    " + (m_iKHz * 0.001).ToString(-1, 1) + " MHz";
		if (!live)
			who = "Last call:  " + who;
		Text(126, 40, who, WHITE, 16);
		if (!power.IsEmpty())
			Text(410, 13, power, MUTED, 19);
		Box(16, 68, WIDTH - 32, 8, TRACK);
		if (bar > 0)
			Box(16, 68, (WIDTH - 32) * Math.Clamp(bar, 0, 1), 8, color);
		foreach (int index, string other : others)
			Text(16, 84 + 22 * index, other, MUTED, 16);
		m_Canvas.SetDrawCommands(m_aCommands);
		Summary = value + " | " + word + " | " + power + " | " + who + " | others " + others.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected static string Name(int sender)
	{
		string name = GetGame().GetPlayerManager().GetPlayerName(sender);
		if (name.IsEmpty())
			return "Player " + sender;
		if (name.Length() > 24)
			return name.Substring(0, 24);
		return name;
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
	protected void Text(float x, float y, string label, int color, float size, int font = 0)
	{
		TextDrawCommand item = new TextDrawCommand();
		item.m_Position = Vector(x, y, 0);
		item.m_sText = label;
		item.m_iFontPropertiesId = font;
		item.m_fSize = size;
		item.m_iColor = color;
		m_aCommands.Insert(item);
	}
}

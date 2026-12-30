//! Enforce strings and the phone's saved and network limits count UTF-8 bytes.
//! Keep the last complete character when wrapping, clipping or deleting text.
class GRAY_MWText
{
	//------------------------------------------------------------------------------------------------
	static bool Continuation(string text, int index)
	{
		return (text.ToAscii(index) & 0xC0) == 0x80;
	}

	//------------------------------------------------------------------------------------------------
	static bool Multibyte(string text)
	{
		for (int i; i < text.Length(); i++)
		{
			if ((text.ToAscii(i) & 0x80) != 0)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static int Boundary(string text, int offset)
	{
		if (offset >= text.Length())
			return text.Length();
		while (offset > 0 && Continuation(text, offset))
			offset--;
		return offset;
	}

	//------------------------------------------------------------------------------------------------
	static string Clip(string text, int limit)
	{
		if (text.Length() <= limit)
			return text;
		return text.Substring(0, Boundary(text, limit));
	}

	//------------------------------------------------------------------------------------------------
	static string Filter(string text, int limit, bool grid)
	{
		// Keep one byte of look-ahead to detect a character crossing the limit.
		string result;
		for (int i; i < text.Length() && result.Length() <= limit; i++)
		{
			int code = text.ToAscii(i) & 0xFF;
			if (code < 32 || code == 127)
				continue;
			if (grid && code != 32 && !text.IsDigitAt(i))
				continue;
			result += text[i];
		}
		return Clip(result, limit);
	}
}

//! Canvas text indexes glyphs by byte. Use a native line for UTF-8, with a
//! transparent canvas above it to preserve list masks, popups and lock order.
class GRAY_MWLine
{
	Widget Root;
	protected TextWidget m_Text;
	CanvasWidget Above;
	ref array<ref CanvasWidgetCommand> Commands = {};

	//------------------------------------------------------------------------------------------------
	bool Open(WorkspaceWidget work, Widget glass, int order)
	{
		Root = work.CreateWidgets("{777D62F4C2A711B6}UI/layouts/Radio/MilkyWayLine.layout", glass);
		if (!Root)
			return false;
		Root.SetZOrder(order);
		m_Text = TextWidget.Cast(Root.FindAnyWidget("Line"));
		Above = CanvasWidget.Cast(Root.FindAnyWidget("AboveLine"));
		if (m_Text && Above)
		{
			m_Text.SetFlags(WidgetFlags.NO_LOCALIZATION | WidgetFlags.NOWRAP);
			return true;
		}
		Root.RemoveFromHierarchy();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void Show(WorkspaceWidget work, TextDrawCommand cmd, GRAY_MWViewport view)
	{
		Commands.Clear();
		Root.SetVisible(true);
		Above.SetSizeInUnits(Vector(view.Width(), view.Height(), 0));
		m_Text.SetVisible(cmd != null);
		if (!cmd)
			return;
		FrameSlot.SetPos(m_Text, work.DPIUnscale(cmd.m_Position[0]), work.DPIUnscale(cmd.m_Position[1]));
		FrameSlot.SetSize(m_Text, work.DPIUnscale(view.Width()), work.DPIUnscale(cmd.m_fSize * 2));
		if (cmd.m_iFontPropertiesId)
			m_Text.SetFont("{CD2634D279AB011A}UI/Fonts/Roboto/Roboto_Bold.fnt");
		else
			m_Text.SetFont("{E2CBA6F76AAA42AF}UI/Fonts/Roboto/Roboto_Regular.fnt");
		m_Text.SetExactFontSize(Math.Round(work.DPIUnscale(cmd.m_fSize)));
		Color ink = Color.FromInt(cmd.m_iColor);
		ink.LinearToSRGB();
		m_Text.SetColor(ink);
		m_Text.SetText(cmd.m_sText);
	}
}

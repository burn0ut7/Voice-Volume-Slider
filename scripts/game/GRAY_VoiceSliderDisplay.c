class GRAY_VoiceSliderDisplay : SCR_InfoDisplay
{
	protected bool m_LevelVisible;
	protected SCR_VoNComponent m_Speaking;
	protected int m_Segments;
	protected float m_From;
	protected float m_Value;
	protected float m_Target;
	protected float m_Start;

	static GRAY_VoiceSliderDisplay GetInstance()
	{
		SCR_HUDManagerComponent hud = GetGame().GetHUDManager();
		if (!hud)
			return null;

		return GRAY_VoiceSliderDisplay.Cast(hud.FindInfoDisplay(GRAY_VoiceSliderDisplay));
	}

	bool ShowLanguage(string language, SCR_VoNComponent mic)
	{
		Widget root = GetRootWidget();
		if (!root)
			return false;
		TextWidget caption = TextWidget.Cast(root.FindAnyWidget("SpokenLanguage"));
		if (!caption)
			return false;

		caption.SetText(language);
		m_Speaking = null;
		if (!language.IsEmpty())
			m_Speaking = mic;
		caption.SetVisible(m_Speaking != null && m_Segments != 10);
		if (!m_LevelVisible)
		{
			if (m_Speaking)
				m_Speaking.ShowDirectLevel(false);
			else
				Show(false);
		}
		return true;
	}

	bool IsRadioPreview()
	{
		return m_LevelVisible && m_Segments == 10;
	}

	void ShowLevel(string mode, int level, int maximum, string value, GRAY_EarRouting ear = GRAY_EarRouting.CENTER, bool transient = true, bool refresh = false)
	{
		if (refresh && !IsRadioPreview())
			return;
		Widget root = GetRootWidget();
		if (!root)
			return;
		TextWidget label = TextWidget.Cast(root.FindAnyWidget("Mode"));
		TextWidget caption = TextWidget.Cast(root.FindAnyWidget("RangeText"));
		if (!label || !caption)
			return;

		Widget language = root.FindAnyWidget("SpokenLanguage");
		if (language)
			language.SetVisible(m_Speaking != null && maximum != 10);
		m_LevelVisible = transient;
		label.SetText(mode);
		caption.SetText(value);
		ShowEar(root, "Left", maximum == 10, ear != GRAY_EarRouting.RIGHT);
		ShowEar(root, "Right", maximum == 10, ear != GRAY_EarRouting.LEFT);
		int segments = 10;
		if (maximum == 6)
			segments = 6;
		if (m_Segments != segments)
			m_Value = 0;
		m_Segments = segments;
		m_From = m_Value;
		m_Target = 0;
		if (maximum > 0)
			m_Target = Math.Clamp(1.0 * segments * level / maximum, 0, segments);

		m_Start = GetGame().GetWorld().GetWorldTime();
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(AnimateLevel);
		if (!refresh)
		{
			queue.Remove(Hide);
			Show(true);
		}
		for (int i = 0; i < 10; i++)
		{
			Widget track = root.FindAnyWidget("Track" + i);
			if (track)
				track.SetVisible(maximum > 0 && maximum != 6);
			Widget bar = root.FindAnyWidget("Bar" + i);
			if (bar)
				bar.SetVisible(maximum > 0 && maximum != 6);
			if (i >= 6)
				continue;
			Widget directTrack = root.FindAnyWidget("DirectTrack" + i);
			Widget directBar = root.FindAnyWidget("DirectBar" + i);
			if (directTrack && directBar)
			{
				directTrack.SetVisible(maximum == 6);
				directBar.SetVisible(maximum == 6);
			}
		}
		if (maximum == 0)
			m_From = 0;
		AnimateLevel();
		if (transient && !refresh)
			queue.CallLater(Hide, 2200);
	}

	protected void ShowEar(Widget root, string side, bool radio, bool active)
	{
		Widget fill = root.FindAnyWidget(side + "EarFill");
		TextWidget label = TextWidget.Cast(root.FindAnyWidget(side + "Ear"));
		if (!fill || !label)
			return;
		fill.SetVisible(radio);
		label.SetVisible(radio);
		if (active)
		{
			fill.SetColor(Color(0.96, 0.77, 0.28, 1));
			label.SetColor(Color(0.02, 0.02, 0.02, 1));
		}
		else
		{
			fill.SetColor(Color(1, 1, 1, 0.12));
			label.SetColor(Color(0.8, 0.8, 0.8, 1));
		}
	}

	protected void AnimateLevel()
	{
		Widget root = GetRootWidget();
		if (!root)
			return;
		float t = Math.Clamp((GetGame().GetWorld().GetWorldTime() - m_Start) / 155.0, 0, 1);
		m_Value = m_Target + (m_From - m_Target) * Math.Pow(1 - t, 3);
		string prefix = "Bar";
		if (m_Segments == 6)
			prefix = "DirectBar";
		for (int i = 0; i < m_Segments; i++)
		{
			Widget bar = root.FindAnyWidget(prefix + i);
			if (bar)
				bar.SetOpacity(Math.Clamp(m_Value - i, 0, 1));
		}
		if (t < 1)
			GetGame().GetCallqueue().CallLater(AnimateLevel, 16);
	}

	void Hide()
	{
		m_LevelVisible = false;
		if (!GetRootWidget())
			return;
		if (!m_Speaking)
			Show(false, UIConstants.FADE_RATE_DEFAULT);
		else if (m_Segments == 10)
			m_Speaking.ShowDirectLevel(false);
	}
}

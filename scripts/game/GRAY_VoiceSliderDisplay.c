class GRAY_VoiceSliderDisplay : SCR_InfoDisplay
{
	protected bool m_LevelVisible;
	protected bool m_Radio;

	static GRAY_VoiceSliderDisplay GetInstance()
	{
		SCR_HUDManagerComponent hud = GetGame().GetHUDManager();
		if (!hud)
			return null;

		return GRAY_VoiceSliderDisplay.Cast(hud.FindInfoDisplay(GRAY_VoiceSliderDisplay));
	}

	bool IsRadioPreview()
	{
		return m_LevelVisible && m_Radio;
	}

	void ShowLevel(string mode, int level, int maximum, string value, GRAY_EarRouting ear = GRAY_EarRouting.CENTER, bool refresh = false, string spoken = "")
	{
		if (!GRAY_Features.Enabled(GRAY_Features.HUD) || (refresh && !IsRadioPreview()))
			return;
		Widget root = GetRootWidget();
		if (!root)
			return;
		TextWidget label = TextWidget.Cast(root.FindAnyWidget("Mode"));
		TextWidget caption = TextWidget.Cast(root.FindAnyWidget("RangeText"));
		if (!label || !caption)
			return;

		TextWidget language = TextWidget.Cast(root.FindAnyWidget("SpokenLanguage"));
		if (language)
		{
			language.SetText(spoken);
			language.SetVisible(!spoken.IsEmpty());
		}
		m_LevelVisible = true;
		label.SetText(mode);
		bool radio = maximum == GRAY_ListenerSettings.MAX_DIAL_LEVEL;
		if (radio && !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
		{
			value = "";
			maximum = 0;
		}
		caption.SetText(value);
		bool ears = radio && GRAY_Features.Enabled(GRAY_Features.EAR_ROUTING);
		ShowEar(root, "Left", ears, ear != GRAY_EarRouting.RIGHT);
		ShowEar(root, "Right", ears, ear != GRAY_EarRouting.LEFT);
		m_Radio = radio;
		Widget fill = root.FindAnyWidget("LevelFill");
		if (fill)
		{
			float fraction = 0;
			if (maximum > 0)
				fraction = Math.Clamp(1.0 * level / maximum, 0, 1);
			FrameSlot.SetSizeX(fill, 267.0 * fraction);
			fill.SetVisible(fraction > 0);
		}

		ScriptCallQueue queue = GetGame().GetCallqueue();
		if (!refresh)
		{
			queue.Remove(Hide);
			Show(true);
			queue.CallLater(Hide, 2200);
		}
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

	void DismissRadioPreview()
	{
		GetGame().GetCallqueue().Remove(Hide);
		m_LevelVisible = false;
		if (GetRootWidget())
			Show(false, 0);
	}

	void Hide()
	{
		m_LevelVisible = false;
		if (!GetRootWidget())
			return;
		Show(false, UIConstants.FADE_RATE_DEFAULT);
	}
}

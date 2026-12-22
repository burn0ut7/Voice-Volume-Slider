class GRAY_VoiceSliderDisplay : SCR_InfoDisplay
{
	protected vector m_MaxSize;

	static GRAY_VoiceSliderDisplay GetInstance()
	{
		SCR_HUDManagerComponent hud = GetGame().GetHUDManager();
		if (!hud)
			return null;

		return GRAY_VoiceSliderDisplay.Cast(hud.FindInfoDisplay(GRAY_VoiceSliderDisplay));
	}

	void ShowLevel(string label, int level, int maximum)
	{
		if (!GetRootWidget() || maximum <= 0)
			return;

		ImageWidget slider = ImageWidget.Cast(GetRootWidget().FindAnyWidget("Slider"));
		RichTextWidget caption = RichTextWidget.Cast(GetRootWidget().FindAnyWidget("RangeText"));
		if (!slider || !caption)
			return;

		if (m_MaxSize[0] <= 0)
			m_MaxSize = slider.GetSize();

		float t = Math.Clamp(1.0 * level / maximum, 0, 1);
		slider.SetSize(m_MaxSize[0] * t, m_MaxSize[1]);
		slider.SetColor(Color(t, 1 - t, 0, 1));
		caption.SetText(label);
		Show(true);
		GetGame().GetCallqueue().Remove(Hide);
		GetGame().GetCallqueue().CallLater(Hide, 3000);
	}

	void Hide()
	{
		Show(false, UIConstants.FADE_RATE_DEFAULT);
	}
}

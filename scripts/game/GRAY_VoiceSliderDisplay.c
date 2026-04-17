class GRAY_VoiceSliderDisplay : SCR_InfoDisplay
{
	protected Gray_VoiceSlider m_voiceSliderComp;
	ImageWidget m_slider;
	RichTextWidget m_text;
	protected int m_index;
	protected int m_bounds;
	protected vector m_maxSize;

	static GRAY_VoiceSliderDisplay GetInstance()
	{
		SCR_HUDManagerComponent hud = GetGame().GetHUDManager();
		if(!hud)
			return null;
		
		return GRAY_VoiceSliderDisplay.Cast(hud.FindInfoDisplay(GRAY_VoiceSliderDisplay));
	}
	
	void Update()
	{
		if(!m_voiceSliderComp)
		{
			m_voiceSliderComp = Gray_VoiceSlider.GetInstance();
			
			if(!m_voiceSliderComp)
				return;
		}
		
		m_index = m_voiceSliderComp.GetIndex();
		m_bounds = m_voiceSliderComp.GetBounds();
		
		m_slider = ImageWidget.Cast(GetRootWidget().FindAnyWidget("Slider"));
		
		m_text = RichTextWidget.Cast(GetRootWidget().FindAnyWidget("RangeText"));

		UpdateText();
		UpdateSize();
		UpdateColor();
		
		Show(true);
		
		GetGame().GetCallqueue().Remove(Hide);
		GetGame().GetCallqueue().CallLater(Hide, 3000);
	}
	
	void UpdateText()
	{
		m_text.SetText(m_voiceSliderComp.GetRange().ToString() + "M");
	}
	
	void UpdateSize()
	{
		if(!m_maxSize)
			m_maxSize = m_slider.GetSize();
		
		float t = Math.Clamp(m_index / m_bounds, 0, 1);
		int sizeX = m_maxSize[0] * t;

		m_slider.SetSize(sizeX, m_maxSize[1]);
	}
		
	void UpdateColor()
	{
		float t = Math.Clamp(m_index / m_bounds, 0, 1);
        Color color = Color(0, 1, 0, 1);
		
		color.Lerp(Color(1, 0, 0, 1), t);

		m_slider.SetColor(color);
	}
	
	void Hide()
	{
		Show(false, UIConstants.FADE_RATE_DEFAULT);
	}
}
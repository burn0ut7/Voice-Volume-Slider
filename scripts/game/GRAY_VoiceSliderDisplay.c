
class GRAY_VoiceSliderDisplay : SCR_InfoDisplay
{
	protected SCR_VoNComponent m_VonComp;
	ImageWidget m_Slider;
	RichTextWidget m_Text;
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
	
	protected override void OnInit(IEntity owner)
	{
		super.OnInit(owner);
		
		//m_Slider = ImageWidget.Cast(GetRootWidget().FindAnyWidget("Slider"));
		//m_Text = RichTextWidget.Cast(GetRootWidget().FindAnyWidget("RangeText"));
	}
	
	void Update()
	{
		if(!m_VonComp)
		{
			m_VonComp = SCR_VoNComponent.GetInstance();
			if(!m_VonComp)
				return;
		}
		
		GRAY_Voice voice = m_VonComp.GetVoice();
		int index = m_VonComp.GetVoiceIndex();
		int bounds = m_VonComp.GetVoiceIndexBounds();

		UpdateText();
		UpdateSize(index, bounds);
		UpdateColor(index, bounds);
		
		Show(true);
		
		GetGame().GetCallqueue().Remove(Hide);
		GetGame().GetCallqueue().CallLater(Hide, 3000);
	}

	void UpdateText()
	{
		GRAY_Voice voice = m_VonComp.GetVoice();
		m_Text = RichTextWidget.Cast(GetRootWidget().FindAnyWidget("RangeText"));
		m_Text.SetText(voice.GetDistance().ToString() + "M");
	}
	
	void UpdateSize(int index, int bounds)
	{
		m_Slider = ImageWidget.Cast(GetRootWidget().FindAnyWidget("Slider"));
		
		if(!m_maxSize)
			m_maxSize = m_Slider.GetSize();
		
		float t = Math.Clamp(index / bounds, 0, 1);
		int sizeX = m_maxSize[0] * t;

		m_Slider.SetSize(sizeX, m_maxSize[1]);
	}
		
	void UpdateColor(int index, int bounds)
	{
		m_Slider = ImageWidget.Cast(GetRootWidget().FindAnyWidget("Slider"));
		
		float t = Math.Clamp(index / bounds, 0, 1);
        Color color = Color(0, 1, 0, 1);
		
		color.Lerp(Color(1, 0, 0, 1), t);

		m_Slider.SetColor(color);
	}
	
	void Hide()
	{
		Show(false, UIConstants.FADE_RATE_DEFAULT);
	}
}
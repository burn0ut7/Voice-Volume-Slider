[BaseContainerProps()]
class GRAY_Voice
{
	[Attribute("10", uiwidget: UIWidgets.Auto, "The Distance you can hear this voice from.")]
	protected float m_fDistance;
	
	[Attribute("1.5", UIWidgets.Auto, "Sound distance falloff curve. 1 = linear, 2 = inverse-square-ish, higher fades faster", params: "0.01 inf")]
	protected float m_fSoundFalloffPower;
	
	[Attribute("1", uiwidget: UIWidgets.Auto, "Volume multiplier")]
	protected float m_fVolumeMultiplier;

	float GetDistance()
	{
		return m_fDistance;
	}
	
	float GetVolumeMultiplier()
	{
		return m_fVolumeMultiplier;
	}
	
	float GetSoundFalloffPower()
	{
		return m_fSoundFalloffPower;
	}
}

enum GRAY_EarRouting
{
    CENTER = 0,
    RIGHT = 1,
    LEFT = 2
}

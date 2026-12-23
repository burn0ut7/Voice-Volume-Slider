[BaseContainerProps()]
class GRAY_Voice
{
	[Attribute("10", uiwidget: UIWidgets.Auto, "Direct speech cutoff in metres.", params: "1 inf")]
	protected float m_fDistance;

	[Attribute("1.5", UIWidgets.Auto, "Distance exponent after the near zone. Higher values fade faster.", params: "0.01 inf")]
	protected float m_fSoundFalloffPower;

	[Attribute("1", uiwidget: UIWidgets.Auto, "Close speech gain, 1 is normal.", params: "0 1.25")]
	protected float m_fVolumeMultiplier;

	[Attribute("DIRECT", UIWidgets.Auto, "Short name for the voice HUD")]
	protected string m_sMode;

	string GetMode()
	{
		return m_sMode;
	}

	float GetDistance()
	{
		return Math.Max(1.0, m_fDistance);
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

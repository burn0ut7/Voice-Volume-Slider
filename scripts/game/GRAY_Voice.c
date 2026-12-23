[BaseContainerProps()]
class GRAY_Voice
{
	[Attribute("10", uiwidget: UIWidgets.Auto, "Direct speech cutoff in metres.", params: "1 inf")]
	protected float m_fDistance;

	[Attribute("0", UIWidgets.Auto, "Full-level radius in metres. Zero scales with range.", params: "0 inf")]
	protected float m_fNearDistance;

	[Attribute("0", UIWidgets.Auto, "Combined body depth in metres for close speech. Positive values use a smooth fade from the near distance to the cutoff.", params: "0 1")]
	protected float m_fBodyAllowance;

	[Attribute("1", UIWidgets.Auto, "Amplitude exponent beyond the full-level radius. Higher values fade faster.", params: "0.01 inf")]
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

	float GetNearDistance()
	{
		return m_fNearDistance;
	}

	float GetBodyAllowance()
	{
		return m_fBodyAllowance;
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

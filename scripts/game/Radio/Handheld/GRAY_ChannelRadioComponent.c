//! A fixed channel plan controls both wheel directions and excludes numeric MHz entry.
[EntityEditorProps(category: "Voice Slider/Radio", description: "Channelized handheld radio")]
class GRAY_ChannelRadioComponentClass : GRAY_HandheldRadioComponentClass
{
}

class GRAY_ChannelRadioComponent : GRAY_HandheldRadioComponent
{
	//------------------------------------------------------------------------------------------------
	BaseTransceiver Dial()
	{
		return m_BaseRadioComp.GetTransceiver(0);
	}

	//------------------------------------------------------------------------------------------------
	bool SharedVolume()
	{
		return false;
	}

	void StepVolume(int step)
	{
	}

	//------------------------------------------------------------------------------------------------
	int WheelFrequency(int khz, int delta)
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	string NetLabel()
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	string DialMHz(int khz)
	{
		return GRAY_FrequencyEntry.TunedMHz(khz, true);
	}
}

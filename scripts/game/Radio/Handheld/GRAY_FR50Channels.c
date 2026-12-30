//! Original 14-channel FRS plan. Only the engine dial needs integer kHz.
class GRAY_FR50Channels
{
	static const int COUNT = 14;

	//------------------------------------------------------------------------------------------------
	static int Hz(int channel)
	{
		if (channel < 1 || channel > COUNT)
			return 0;
		if (channel <= 7)
			return 462562500 + (channel - 1) * 25000;
		return 467562500 + (channel - 8) * 25000;
	}

	//------------------------------------------------------------------------------------------------
	static int Carrier(int channel)
	{
		return (Hz(channel) + 500) / 1000;
	}

	//------------------------------------------------------------------------------------------------
	static int Number(int khz)
	{
		int channel = 1 + (khz - Carrier(1)) / 25;
		if (khz >= Carrier(8))
			channel = 8 + (khz - Carrier(8)) / 25;
		if (khz <= 0 || Carrier(channel) != khz)
			return 0;
		return channel;
	}

	//------------------------------------------------------------------------------------------------
	static int Step(int channel, int delta)
	{
		return 1 + (channel - 1 + COUNT + delta % COUNT) % COUNT;
	}

	//------------------------------------------------------------------------------------------------
	static string MHz(int channel)
	{
		int hz = Hz(channel);
		if (!hz)
			return "--";
		return (hz / 1000000).ToString() + "." + ((hz % 1000000) / 100).ToString(4);
	}
}

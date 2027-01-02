//! AN/PRC-117F LOS net. Retain the complete tuning value on recall and override.
enum GRAY_EFalconSQL
{
	TONE,
	NOISE,
	OFF
}

class GRAY_FalconNet
{
	// The KDU edits eight digits in 10 Hz units. Only the Enfusion
	// transceiver boundary drops the two sub-kHz digits.
	int Receive10Hz;
	int Transmit10Hz;
	bool ReceiveOnly;
	bool Active;
	string Label;
	bool AM;
	int Squelch;
	int Noise = 3;
	int Power = 10000;
	int Amplified = 50000;
	int Deviation;
	int Port;
	bool Async;
	int Rate;

	//------------------------------------------------------------------------------------------------
	void GRAY_FalconNet(int number = 0, int khz = 0)
	{
		Receive10Hz = khz * 100;
		Transmit10Hz = Receive10Hz;
		Active = (number < 10 && khz > 0);
		Label = "NET" + number.ToString();
		if (khz >= 90000)
			Squelch = GRAY_EFalconSQL.NOISE;
	}

	//------------------------------------------------------------------------------------------------
	static bool Valid(int khz)
	{
		return khz >= 30000 && khz < 512000;
	}

	//------------------------------------------------------------------------------------------------
	static string MHz(int units)
	{
		if (!Valid(units / 100))
			return "---.-----";
		return (units / 100000).ToString(3) + "." + (units % 100000).ToString(5);
	}

	int ReceiveKHz()
	{
		return Receive10Hz / 100;
	}

	int TransmitKHz()
	{
		return Transmit10Hz / 100;
	}

	//------------------------------------------------------------------------------------------------
	bool HighBand()
	{
		return ReceiveKHz() >= 90000 && TransmitKHz() >= 90000;
	}

	//! The 2009 student guide specifies the 400 MHz boundary for this software.
	int Limit(bool rack)
	{
		if (rack)
		{
			if (AM)
				return 20000;
			return 50000;
		}
		if (AM)
		{
			if (TransmitKHz() >= 400000)
				return 4000;
			return 10000;
		}
		if (TransmitKHz() >= 90000 && TransmitKHz() < 400000)
			return 20000;
		return 10000;
	}

	//------------------------------------------------------------------------------------------------
	int Output(bool rack)
	{
		if (rack)
			return Math.Min(Amplified, Limit(true));
		return Math.Min(Power, Limit(false));
	}

	//------------------------------------------------------------------------------------------------
	void Tune(int rx, int tx, bool listen)
	{
		bool high = HighBand();
		Receive10Hz = rx;
		Transmit10Hz = tx;
		ReceiveOnly = listen;
		if (!HighBand())
			AM = false;
		if (high != HighBand() && Squelch != GRAY_EFalconSQL.OFF)
		{
			Squelch = GRAY_EFalconSQL.TONE;
			if (HighBand())
				Squelch = GRAY_EFalconSQL.NOISE;
		}
	}

	//------------------------------------------------------------------------------------------------
	void CopyFrom(GRAY_FalconNet from)
	{
		Receive10Hz = from.Receive10Hz;
		Transmit10Hz = from.Transmit10Hz;
		ReceiveOnly = from.ReceiveOnly;
		Active = from.Active;
		Label = from.Label;
		AM = from.AM;
		Squelch = from.Squelch;
		Noise = from.Noise;
		Power = from.Power;
		Amplified = from.Amplified;
		Deviation = from.Deviation;
		Port = from.Port;
		Async = from.Async;
		Rate = from.Rate;
	}

	//------------------------------------------------------------------------------------------------
	static string SQLName(int sql)
	{
		if (sql == GRAY_EFalconSQL.OFF)
			return "OFF";
		if (sql == GRAY_EFalconSQL.NOISE)
			return "NOISE";
		return "TONE";
	}

	//------------------------------------------------------------------------------------------------
	static int PowerStep(int mw, int step, int limit, bool rack)
	{
		int best;
		if (rack)
		{
			for (int i; i < 6; i++)
			{
				if (GRAY_PackTables.Get().RACK_MW[i] <= mw)
					best = i;
			}
			return Math.Min(limit, GRAY_PackTables.Get().RACK_MW[Math.ClampInt(best + step, 0, 5)]);
		}
		for (int i; i < 14; i++)
		{
			if (GRAY_PackTables.Get().PACK_MW[i] <= mw)
				best = i;
		}
		return Math.Min(limit, GRAY_PackTables.Get().PACK_MW[Math.ClampInt(best + step, 0, 13)]);
	}

	//------------------------------------------------------------------------------------------------
	static string Watts(int mw)
	{
		if (mw == 1000)
			return "1 WATT";
		string value = (mw / 1000).ToString();
		if ((mw % 1000) != 0)
			value += "." + ((mw % 1000) / 100).ToString();
		return value + " WATTS";
	}

}

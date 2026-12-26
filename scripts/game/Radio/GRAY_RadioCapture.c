// One receiving channel, one control interval. Compare powers after path, antenna
// and applied fading, before receiver noise. Never add levels in dBm.
// See RADIO-PHYSICS.md#multiple-transmitters for limits and calibration.
class GRAY_RadioCapture
{
	// Match the existing receiver's audible capture window. At twice that
	// lead a separate marked source is fully suppressed. Neither is squelch.
	static const float WINDOW_DB = GRAY_RadioResponse.CAPTURE_WINDOW;
	static const float REJECTION_DB = 2 * WINDOW_DB;
	// A small reversal has to survive three control intervals. This is
	// gameplay hysteresis for the shared EQ, not a physical FM lock delay.
	static const float HOLD_DB = 2;
	static const int ACQUIRE_MS = 3 * GRAY_RadioResponse.STEP;

	int Count;
	int Hidden;
	int Other;
	float Strongest;
	float Lead;
	float Ratio;
	protected float m_fSum;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		Count = 0;
		Hidden = 0;
		Other = 0;
		Strongest = GRAY_RivalMessage.SILENT;
		Lead = GRAY_LinkReport.ALONE;
		Ratio = GRAY_LinkReport.ALONE;
		m_fSum = 0;
	}

	// The strongest interferer is the reference for the sum. Exponents
	// are always non-positive, including when the wanted signal disappears.
	// Zero is an anonymous interferer. No location or identity is retained.
	void Add(float dbm, int sender = 0)
	{
		if (dbm <= GRAY_RivalMessage.SILENT)
			return;
		if (!sender)
			Hidden++;
		if (!Count || dbm > Strongest)
		{
			if (Count)
				m_fSum *= Math.Pow(10, (Strongest - dbm) * 0.1);
			Strongest = dbm;
			Other = sender;
			m_fSum += 1;
		}
		else
			m_fSum += Math.Pow(10, (dbm - Strongest) * 0.1);
		Count++;
	}

	// Lead describes the strongest individual rival for capture texture.
	// Ratio is C / sum(I) for the demodulator. The noise floor enters once,
	// separately through the link. No exp/log for a single interferer.
	void Resolve(float wanted)
	{
		if (!Count)
			return;
		Lead = wanted - Strongest;
		Ratio = Lead;
		if (Count > 1)
			Ratio -= 10 * Math.Log10(m_fSum);
	}

	//------------------------------------------------------------------------------------------------
	static float Rejected(float lead)
	{
		float u = Math.Clamp(lead / REJECTION_DB, 0, 1);
		return u * u * (3 - 2 * u);
	}
}

// One receiving channel, one control interval. Compare powers after path, antenna
// and applied fading, before receiver noise. Never add levels in dBm.
// See RADIO-PHYSICS.md#multiple-transmitters for limits and calibration.
class GRAY_RadioCapture
{
	// The outer bound applies to both speech paths. The inner FM transition
	// also depends on the receiver noise and can be much narrower.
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
	// Voltage of the strongest delivered carrier, in units of RMS IF noise.
	// Stop sharpening beyond the top of the paired speech bench (24.14 dB
	// C/N). Tiny differences on excellent links should not flip a full gate.
	static const float TESTED_CN_DB = 24.14;
	static const float TESTED_VOLTS = 16.106; // 10^(TESTED_CN_DB/20)
	static const float ERF_SLOPE = 1.128379;
	static float Voltage(float carrier)
	{
		if (carrier >= TESTED_CN_DB)
			return TESTED_VOLTS;
		return Math.Pow(10, carrier * 0.05);
	}

	// In the narrow region where two carriers nearly cancel, the projection
	// of complex noise onto their difference has half the noise power.
	// P(weaker wins) ~ erfc(voltage gap)/2. Return odds relative to the
	// stronger talker. RadioField normalizes once across authorized voices.
	// The summed RF interference still reaches the demodulator separately.
	static float Relative(float amplitude, float behind)
	{
		if (behind <= 0)
			return 1;
		if (behind >= REJECTION_DB)
			return 0;
		float gap = 1 - Math.Pow(10, -0.05 * behind);
		// A finite IF leaves more of the rival than an ideal noise decision.
		// Bound rejection by the measured strong-pair envelope. The slope
		// 2/sqrt(pi) matches erf at the origin, without a hard handover.
		float z = ERF_SLOPE * TESTED_VOLTS * gap;
		float tail = 1 - z / Math.Sqrt(1 + z * z);
		if (amplitude < TESTED_VOLTS)
		{
			float x = amplitude * gap;
			tail = Math.Max(tail, GRAY_RadioHardware.NoiseTail(x, Math.Pow(2.718282, -x * x)));
		}
		return tail / (2 - tail);
	}

	// Below half a step the ordinary 100 percent marker rounds to silence.
	// Keep that gate independent of the listener's saved volume.
	static bool Suppressed(float share)
	{
		return share < 0.005;
	}

	// Legacy digital voice demo.
	static float Rejected(float lead)
	{
		float u = Math.Clamp(lead / REJECTION_DB, 0, 1);
		return u * u * (3 - 2 * u);
	}
}

// An analog retransmission is demodulated at the site. The second transmitter
// sends the recovered waveform, including the first receiver's noise.
class GRAY_RepeatedSignal : GRAY_HardwareHint
{
	int InputKHz;
	float InputDbm;
	float InputMargin;
	float InputLead;
	float Noise;
	float Clicks;
	float Rival;
	bool Live;
	// Weak link to the active receiver slot. A late site release may not
	// invalidate a slot already reused by a different call.
	GRAY_FieldLink Route;

	void Close()
	{
		Live = false;
		if (Route && Route.Repeated == this)
			Route.Last = Sampled - GRAY_RadioField.ROUTE_MS;
		Route = null;
	}

	//------------------------------------------------------------------------------------------------
	// Voice() reports SINAD = 10 log10(1 + S/N). Keep additive N/S,
	// not the UI percentage. CLEAN is a presentation ceiling, not an RF cap.
	static float Ratio(float sinad)
	{
		return 1 / (Math.Pow(10, 0.1 * sinad) - 1);
	}

	//------------------------------------------------------------------------------------------------
	float InputQuality()
	{
		if (!Live || Noise <= 0)
			return 0;
		return Math.Min(1, 10 * Math.Log10(1 + 1 / Noise) / GRAY_RadioHardware.CLEAN);
	}

	//------------------------------------------------------------------------------------------------
	float Combine(float sinad, GRAY_FMParts parts = null)
	{
		if (!Live || sinad < GRAY_RadioHardware.BURIED || Noise <= 0)
			return 0;
		float second = Ratio(sinad);
		if (parts && parts.Valid)
		{
			float hiss = Math.Max(0, 1 - Clicks - Rival);
			parts.Set(hiss * Noise + parts.Hiss * second, Clicks * Noise + parts.Clicks * second, Rival * Noise + parts.Rival * second);
		}
		return 10 * Math.Log10(1 + 1 / (Noise + second));
	}
}

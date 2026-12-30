//! One reciprocal S-band link. The native talk-group carriers are game
//! addresses. The propagation calculation always uses the RF centre.
class GRAY_MeshPath
{
	// MPU5 S-band module, minimum BPSK receive level at 5 MHz.
	static const float REFERENCE_DBM = -98;
	static const float REFERENCE_MHZ = 5;
	static const float LOST = -200;
	// Same 10 m nominal ground sample spacing as the ordinary radio path.
	static const int MAX_SEGMENTS = 64;
	static const int SPACING_M = 10;
	static const float MAX_BITS = 6;
	static const float FASTEST = 1.0 / MAX_BITS;

	//------------------------------------------------------------------------------------------------
	static float Sensitivity(int bandwidth)
	{
		return REFERENCE_DBM + 10.0 * Math.Log10(bandwidth / REFERENCE_MHZ);
	}

	//------------------------------------------------------------------------------------------------
	// Relative airtime at one spatial stream. Bound the spectral efficiency
	// between the robust BPSK reference and six bits per symbol (64-QAM).
	static float Airtime(float margin)
	{
		float ratio = Math.Pow(10, Math.Min(margin, 20) * 0.1);
		return 1.0 / Math.Clamp(Math.Log10(1 + ratio) / Math.Log10(2), 1, MAX_BITS);
	}

	//------------------------------------------------------------------------------------------------
	// At the sensitivity boundary there is a viable but marginal packet
	// channel. Use the existing digital decoder's knee and loss controls.
	static float Clarity(float margin)
	{
		if (margin < 0)
			return 0;
		float load = Airtime(margin);
		return Math.Lerp(GRAY_RadioResponse.DIGITAL_OPEN, 1, (1 - load) / (1 - FASTEST));
	}

	//------------------------------------------------------------------------------------------------
	// ITU-R P.1411 two-slope LOS approximation. On a flat path the
	// crossover is 4 h1 h2 / wavelength. A valley can clear the first
	// Fresnel zone even with both sets low on their respective hills.
	static float Excess(float distance, float wave, float tx, float rx, float clearance)
	{
		float fraction = 4 * tx * rx / (wave * distance);
		if (clearance > 0)
			fraction = Math.Max(fraction, clearance * clearance);
		if (fraction >= 1)
			return 0;
		return -20 * Math.Log10(fraction);
	}

	//------------------------------------------------------------------------------------------------
	// The ordinary ground term already includes a flat surface. Apply
	// only diffraction in excess of that plane, using one dominant edge.
	static float Reserve(BaseWorld world, GRAY_MeshNode a, GRAY_MeshNode b, inout int reads, bool linksOnly = false)
	{
		if (!a.Compatible(b) || a.Height <= 0 || b.Height <= 0 || a.Wave <= 0)
			return LOST;
		float span = Math.Max(1, vector.Distance(a.Point, b.Point));
		float wave = a.Wave;
		float loss = 20.0 * Math.Log10(4 * Math.PI * span / wave);
		float margin = Math.Min(a.Budget, b.Budget) + a.Gain + b.Gain - loss;
		if (margin < 0)
			return LOST;
		int steps = Math.ClampInt(Math.Round(span / SPACING_M), 2, MAX_SEGMENTS);
		float high = -100000;
		float plane = high;
		float bend = span * span / (2.0 * GRAY_RadioPath.EARTH * GRAY_RadioPath.ORDINARY);
		float sea = -100000;
		if (world.IsOcean())
			sea = world.GetOceanBaseHeight();

		// For edge admission an upper bound suffices to reject a path.
		// At any obstruction above the ray, valley relief is already
		// impossible. The smooth plane has its largest normalized height
		// at t = h1/(h1+h2). Its continuous maximum bounds every sample.
		float allowance;
		bool bounded;
		float rootTwo = Math.Sqrt(2);
		vector delta = b.Point - a.Point;
		// Coarse to fine on the same integer lattice. Every interior
		// index occurs exactly once, including non-power-of-two spans.
		int stride = 2;
		while (stride < steps)
			stride *= 2;
		for (; stride >= 2; stride /= 2)
		{
			for (int i = stride / 2; i < steps; i += stride)
			{
				float t = i * 1.0 / steps;
				vector sample = a.Point + delta * t;
				float product = t * (1 - t);
				float radius = Math.Sqrt(wave * span * product);
				float ground = Math.Max(sea, world.GetSurfaceY(sample[0], sample[2]));
				reads++;
				float obstruct = (ground + bend * product - sample[1]) / radius;
				plane = Math.Max(plane, -Math.Lerp(a.Height, b.Height, t) / radius);
				if (obstruct <= high)
					continue;
				high = obstruct;
				if (!linksOnly || high < 0)
					continue;
				if (!bounded)
				{
					float limit = -Math.Sqrt(8 * a.Height * b.Height / (wave * span));
					allowance = margin - Excess(span, wave, a.Height, b.Height, 0) + GRAY_RadioPath.KnifeLoss(limit);
					bounded = true;
				}
				// Keep near-equalities for the exact pass.
				if (GRAY_RadioPath.KnifeLoss(high * rootTwo) > allowance + 0.001)
					return LOST;
			}
		}
		float ridge = GRAY_RadioPath.KnifeLoss(high * rootTwo) - GRAY_RadioPath.KnifeLoss(plane * rootTwo);
		return margin - Excess(span, wave, a.Height, b.Height, -high) - Math.Max(0, ridge);
	}
}

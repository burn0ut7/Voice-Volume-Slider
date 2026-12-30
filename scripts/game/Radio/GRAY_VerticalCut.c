// A normalized vertical radiation pattern. The hardware catalogue owns
// each curve. Links only borrow a reference. No per-player copies or I/O.
class GRAY_VerticalCut
{
	protected ref array<float> m_Bands = {};
	protected ref array<float> m_Field = {};
	protected int m_iColumns;
	protected int m_iHorizon;

	//------------------------------------------------------------------------------------------------
	// One odd-length row per frequency, from straight down to straight up.
	// Signed angular coordinate = rise / (horizontal distance + |rise|).
	// Field amplitude relative to the horizon. The separate gain budget is
	// an upper bound, including for the server's safe rejection checks.
	static GRAY_VerticalCut Create(notnull array<float> bands, notnull array<float> amplitudes)
	{
		if (bands.IsEmpty())
			return null;
		int columns = amplitudes.Count() / bands.Count();
		if (columns < 3 || columns % 2 == 0 || columns * bands.Count() != amplitudes.Count())
			return null;
		int horizon = columns / 2;
		float last;
		foreach (int row, float mhz : bands)
		{
			if (!(mhz > last) || amplitudes[row * columns + horizon] != 1)
				return null;
			last = mhz;
		}
		foreach (float amplitude : amplitudes)
		{
			if (!(amplitude >= 0 && amplitude <= 1))
				return null;
		}
		GRAY_VerticalCut pattern = new GRAY_VerticalCut();
		// Retain the checked rows even if the author reuses their buffers.
		pattern.m_Bands.Copy(bands);
		pattern.m_Field.Copy(amplitudes);
		pattern.m_iColumns = columns;
		pattern.m_iHorizon = horizon;
		return pattern;
	}

	//------------------------------------------------------------------------------------------------
	// Fractional row in this cut. Resolve on tuning, before tracking a
	// moving ray. Out-of-band requests hold the nearest published row.
	float Band(float mhz)
	{
		int row;
		int last = m_Bands.Count() - 1;
		while (row < last && mhz >= m_Bands[row + 1])
			row++;
		if (row == last || mhz <= m_Bands[row])
			return row;
		float blend = (mhz - m_Bands[row]) / (m_Bands[row + 1] - m_Bands[row]);
		return blend + row;
	}

	//------------------------------------------------------------------------------------------------
	// Interpolate field amplitude before vector addition. The cost is
	// independent of the number of measured frequencies and angles.
	float At(float band, float run, float rise)
	{
		if (rise == 0)
			return 1;
		float column = m_iHorizon + m_iHorizon * (rise / (run + Math.AbsFloat(rise)));
		int cell = Math.Min(Math.Floor(column), m_iColumns - 2);
		float fraction = column - cell;
		int row = Math.Floor(band);
		int start = row * m_iColumns + cell;
		float low = Math.Lerp(m_Field[start], m_Field[start + 1], fraction);
		float blend = band - row;
		if (blend == 0)
			return low;
		start += m_iColumns;
		float high = Math.Lerp(m_Field[start], m_Field[start + 1], fraction);
		return Math.Lerp(low, high, blend);
	}
}

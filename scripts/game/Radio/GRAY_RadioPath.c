// One link, stored from TX to RX. Terrain is reusable across height and frequency changes.
class GRAY_RadioPath
{
	ref array<float> Ground = {};
	protected ref array<float> m_aResiduals = {};
	protected vector m_vStart;
	protected vector m_vEnd;
	protected int m_iLimit;
	protected float m_fDominant;
	protected float m_fRelief;
	protected float m_fPairHeight;
	protected int m_iOtherPeak;
	protected float m_fBull;
	protected float m_fSubTX;
	protected float m_fSubRX;
	int Segments;
	float Step;
	float Roughness;
	vector Source;
	vector Listener;
	float Distance;
	float TxEffective;
	float RxEffective;
	int TxHorizon;
	int RxHorizon;
	int Primary;
	int Secondary;
	float Clearance;
	float FresnelRatio;
	float Wavelength;
	float Free;
	float Single;
	float Extra;
	float Hybrid;
	float Deygout;
	float Bullington;
	string Mechanism;

	//------------------------------------------------------------------------------------------------
	// Use only horizontal movement to invalidate the sampled profile.
	bool NeedsTerrain(vector start, vector end, int limit, float tolerance = 1)
	{
		start[1] = 0;
		end[1] = 0;
		return limit != m_iLimit || vector.DistanceSq(start, m_vStart) >= tolerance * tolerance || vector.DistanceSq(end, m_vEnd) >= tolerance * tolerance;
	}

	//------------------------------------------------------------------------------------------------
	void Sample(BaseWorld world, vector start, vector end, int limit, bool measureSpread = true)
	{
		start[1] = 0;
		end[1] = 0;
		m_vStart = start;
		m_vEnd = end;
		m_iLimit = limit;
		float span = vector.Distance(start, end);
		Segments = Math.ClampInt(Math.Round(span / 10.0), 2, limit);
		Step = span / Segments;
		Ground.Clear();
		for (int i = 0; i <= Segments; i++)
		{
			vector pos = vector.Lerp(start, end, i * 1.0 / Segments);
			Ground.Insert(world.GetSurfaceY(pos[0], pos[2]));
		}
		Roughness = 0;
		if (measureSpread)
			MeasureTerrain();
	}

	//------------------------------------------------------------------------------------------------
	// Central 80% spread after removing the mean slope. Diagnostic only.
	protected void MeasureTerrain()
	{
		m_aResiduals.Clear();
		float center = 0.5 * Segments;
		float slope;
		float weight;
		for (int i = 0; i <= Segments; i++)
		{
			float x = i - center;
			slope += x * Ground[i];
			weight += x * x;
		}
		slope /= weight;
		for (int i = 0; i <= Segments; i++)
			m_aResiduals.Insert(Ground[i] - slope * i);

		m_aResiduals.Sort();
		int trim = Math.Floor(Segments * 0.1);
		Roughness = m_aResiduals[Segments - trim] - m_aResiduals[trim];
	}

	//------------------------------------------------------------------------------------------------
	vector Point(int index)
	{
		vector point = vector.Lerp(m_vStart, m_vEnd, index * 1.0 / Segments);
		point[1] = Ground[index];
		return point;
	}

	//------------------------------------------------------------------------------------------------
	// TX and RX are absolute antenna elevations. Horizons use the steepest
	// apparent slope from each terminal, initially looking at the opposite antenna.
	void Analyze(float tx, float rx)
	{
		Source = m_vStart;
		Listener = m_vEnd;
		Source[1] = tx;
		Listener[1] = rx;
		Distance = vector.Distance(Source, Listener);
		// A vertical link has no horizontal diffraction profile. Keep its
		// actual slant range and avoid division by a zero terrain step.
		if (Step * Segments < 2)
		{
			TxHorizon = Segments;
			RxHorizon = 0;
			TxEffective = tx - Ground[0];
			RxEffective = rx - Ground[Segments];
			Primary = 0;
			Secondary = 0;
			Clearance = 0;
			return;
		}
		float txSlope = (rx - tx) / Segments;
		float rxSlope = -txSlope;
		TxHorizon = Segments;
		RxHorizon = 0;
		float txMean;
		float rxMean;
		int window = Math.ClampInt(Math.Round(0.1 * Segments), 1, 10);
		for (int i = 1; i <= window; i++)
		{
			txMean += Ground[i];
			rxMean += Ground[Segments - i];
		}
		TxEffective = tx - txMean / window;
		RxEffective = rx - rxMean / window;

		Primary = 0;
		Secondary = 0;
		m_fRelief = 0;
		m_fPairHeight = 0;
		m_iOtherPeak = 0;
		float peak;
		float valley;
		int peakIndex;
		int valleyIndex;
		int firstEdge;
		int secondEdge;
		int split;
		float groundStart = Ground[0];
		float groundRise = Ground[Segments] - groundStart;
		for (int i = 1; i < Segments; i++)
		{
			float ground = Ground[i];
			float left = (ground - tx) / i;
			float right = (ground - rx) / (Segments - i);
			if (left > txSlope)
			{
				txSlope = left;
				TxHorizon = i;
			}
			if (right > rxSlope)
			{
				rxSlope = right;
				RxHorizon = i;
			}
			float t = i * 1.0 / Segments;
			float height = ground - Math.Lerp(tx, rx, t);
			float relief = ground - (groundStart + t * groundRise);
			if (relief > m_fRelief)
				m_fRelief = relief;

			// Measure the deepest valley between two obstructions above
			// the direct ray. A higher peak completes every earlier dip,
			// so only one running peak and its lowest trough are needed.
			if (height < valley)
			{
				valley = Math.Max(0, height);
				valleyIndex = i;
			}
			if (height > valley + m_fPairHeight && peak > valley + m_fPairHeight)
			{
				m_fPairHeight = Math.Min(peak, height) - valley;
				firstEdge = peakIndex;
				secondEdge = i;
				split = valleyIndex;
			}
			if (height > peak)
			{
				peak = height;
				peakIndex = i;
				valley = peak;
			}

			float geometry = height * Math.Sqrt(2.0 / (Step * i * (1.0 - t)));
			if (!Primary || geometry > m_fDominant)
			{
				m_fDominant = geometry;
				Primary = i;
				Clearance = -height;
			}
		}

		// Flat-earth Bullington point where the terminal horizon rays meet.
		m_fBull = m_fDominant;
		m_fSubTX = 0;
		m_fSubRX = 0;
		if (Clearance < 0)
		{
			float x = (rx - tx + rxSlope * Segments) / (txSlope + rxSlope);
			if (x > 0 && x < Segments)
			{
				float t = x / Segments;
				float rise = tx + x * txSlope - Math.Lerp(tx, rx, t);
				m_fBull = rise * Math.Sqrt(2.0 / (Step * x * (1.0 - t)));
			}
			m_fSubTX = Subpath(0, Primary, tx, Ground[Primary]);
			m_fSubRX = Subpath(Primary, Segments, Ground[Primary], rx);
		}

		m_iOtherPeak = firstEdge;
		if (Primary < split)
			m_iOtherPeak = secondEdge;
	}

	//------------------------------------------------------------------------------------------------
	protected float Subpath(int first, int last, float low, float high)
	{
		float best;
		for (int j = first + 1; j < last; j++)
		{
			float t = (j - first) * 1.0 / (last - first);
			float height = Ground[j] - Math.Lerp(low, high, t);
			if (height > 0)
				best = Math.Max(best, height * Math.Sqrt(2.0 / (Step * (j - first) * (1.0 - t))));
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	protected float KnifeLoss(float v)
	{
		if (v <= -0.78)
			return 0;

		float x = v - 0.1;
		return 6.9 + 20.0 * Math.Log10(Math.Sqrt(x * x + 1.0) + x);
	}

	//------------------------------------------------------------------------------------------------
	float Loss(int model)
	{
		if (model == 1)
			return Free + Single;
		if (model == 2)
			return Free;
		if (model == 3)
			return Free + Deygout;
		if (model == 4)
			return Free + Bullington;
		return Free + Hybrid;
	}

	//------------------------------------------------------------------------------------------------
	void Tune(float mhz)
	{
		Wavelength = 299.792458 / mhz;
		Free = 20.0 * Math.Log10(4.0 * Math.PI * Math.Max(1, Distance) / Wavelength);
		if (Step * Segments < 2)
		{
			Single = 0;
			Extra = 0;
			Hybrid = 0;
			Deygout = 0;
			Bullington = 0;
			FresnelRatio = 0;
			Mechanism = "Vertical";
			return;
		}
		float v = m_fDominant / Math.Sqrt(Wavelength);
		FresnelRatio = -v / Math.Sqrt(2.0);
		Single = KnifeLoss(v);
		// One subdivision of each obstructed leg. No unbounded recursion.
		Deygout = Single;
		if (m_fSubTX > 0)
			Deygout += KnifeLoss(m_fSubTX / Math.Sqrt(Wavelength));
		if (m_fSubRX > 0)
			Deygout += KnifeLoss(m_fSubRX / Math.Sqrt(Wavelength));
		float knife = KnifeLoss(m_fBull / Math.Sqrt(Wavelength));
		Bullington = knife + (1 - Math.Pow(2.7182818, -knife / 6.0)) * (10 + 0.00002 * Step * Segments);
		Extra = 0;
		Secondary = 0;
		if (m_fPairHeight > 1)
		{
			// Equivalent equal peaks at 1/4 and 3/4 span. Relative to
			// the near antenna-to-far peak ray the rise is 2/3 depth.
			float vPair = m_fPairHeight * Math.Sqrt(16.0 / (3.0 * Step * Segments * Wavelength));
			float weight = Math.Clamp((m_fPairHeight - 1) / 4, 0, 1);
			Extra = Math.Min(8.0, 0.5 * KnifeLoss(vPair)) * weight;
			Secondary = m_iOtherPeak;
		}

		// Game tuning, not ITM. Fade out the false knife edge over smooth ground.
		float prominence = Math.Clamp(m_fRelief / 3.0, 0, 1);
		Hybrid = Single * prominence + Extra;
		Mechanism = "Clear";
		if (Clearance < 0)
			Mechanism = "Ridge";
		else if (FresnelRatio < 0.6)
			Mechanism = "Fresnel intrusion";
		if (Secondary)
			Mechanism = "Two ridges";
	}
}

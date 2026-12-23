#ifdef ENABLE_DIAG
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
	protected float m_fLeftGeometry;
	protected float m_fRightGeometry;
	protected float m_fLeftWeight;
	protected float m_fRightWeight;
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
	bool NeedsTerrain(vector start, vector end, int limit)
	{
		start[1] = 0;
		end[1] = 0;
		return limit != m_iLimit || vector.DistanceSq(start, m_vStart) >= 1 || vector.DistanceSq(end, m_vEnd) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	void Sample(BaseWorld world, vector start, vector end, int limit)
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
		m_fLeftWeight = 0;
		m_fRightWeight = 0;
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
			float geometry = height * Math.Sqrt(2.0 / (Step * i * (1.0 - t)));
			if (!Primary || geometry > m_fDominant)
			{
				m_fDominant = geometry;
				Primary = i;
				Clearance = -height;
				m_fRelief = ground - Math.Lerp(Ground[0], Ground[Segments], t);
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

		// One extra obstruction at most. Adjacent samples on a broad crest
		// should not be charged as if they were two separate hills.
		if (Clearance >= 0 || TxHorizon == RxHorizon)
			return;

		if (TxHorizon < Primary)
			m_fLeftWeight = CheckHorizon(TxHorizon, 0, Primary, tx, Ground[Primary], m_fLeftGeometry);
		if (RxHorizon > Primary)
			m_fRightWeight = CheckHorizon(RxHorizon, Primary, Segments, Ground[Primary], rx, m_fRightGeometry);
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
	protected float CheckHorizon(int index, int first, int last, float low, float high, out float geometry)
	{
		float t = (index - first) * 1.0 / (last - first);
		float height = Ground[index] - Math.Lerp(low, high, t);
		if (height <= 0)
			return 0;

		int a = Math.Min(index, Primary);
		int b = Math.Max(index, Primary);
		float dip;
		for (int i = a + 1; i < b; i++)
		{
			float chord = Math.Lerp(Ground[a], Ground[b], (i - a) * 1.0 / (b - a));
			dip = Math.Max(dip, chord - Ground[i]);
		}
		geometry = height * Math.Sqrt(2.0 / (Step * (index - first) * (1.0 - t)));
		return Math.Clamp((dip - 1) / 4, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected float SecondaryLoss(float geometry, float weight)
	{
		if (weight <= 0)
			return 0;

		return Math.Min(8.0, 0.5 * KnifeLoss(geometry / Math.Sqrt(Wavelength))) * weight;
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
		Free = 20.0 * Math.Log10(4.0 * Math.PI * Distance / Wavelength);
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
		// Rank by actual contribution. A barely separated shoulder can have
		// higher normalized height than a distant ridge but much less loss.
		float left = SecondaryLoss(m_fLeftGeometry, m_fLeftWeight);
		float right = SecondaryLoss(m_fRightGeometry, m_fRightWeight);
		Extra = Math.Max(left, right);
		Secondary = 0;
		if (Extra > 0)
		{
			Secondary = TxHorizon;
			if (right > left)
				Secondary = RxHorizon;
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
#endif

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
	// Site model. See GRAY_FieldLink.Model and RADIO-PROPAGATION.md.
	float TxClear;
	float RxClear;
	float SmoothKnife;
	float Woods;
	float Town;
	// Site terrain and cover, booked above free space and the ground fit.
	float Site;
	float SiteGround;
	bool UseSite = true;
	bool HasCover;
	// Live calls need only the Site loss. Panels and Hybrid also need the comparison models.
	bool Detailed = true;
	// The engine's density map has cells of about 30 m. Finer reads add no information.
	static const float COVER_STEP = 30;
	protected ref array<float> m_aForest = {};
	protected ref array<float> m_aCity = {};
	protected int m_iCover;
	protected int m_iRubble;
	protected float m_fSiteBull;
	protected float m_fTxWoods;
	protected float m_fRxWoods;
	protected float m_fTxTown;
	protected float m_fRxTown;

	//------------------------------------------------------------------------------------------------
	// Use only horizontal movement to invalidate the sampled profile.
	bool NeedsTerrain(vector start, vector end, int limit, float tolerance = 1)
	{
		start[1] = 0;
		end[1] = 0;
		return limit != m_iLimit || m_iRubble != GRAY_RadioRubble.Version || vector.DistanceSq(start, m_vStart) >= tolerance * tolerance || vector.DistanceSq(end, m_vEnd) >= tolerance * tolerance;
	}

	//------------------------------------------------------------------------------------------------
	void Sample(BaseWorld world, vector start, vector end, int limit, bool measureSpread = true)
	{
		start[1] = 0;
		end[1] = 0;
		m_vStart = start;
		m_vEnd = end;
		m_iLimit = limit;
		m_iRubble = GRAY_RadioRubble.Version;
		float span = vector.Distance(start, end);
		Segments = Math.ClampInt(Math.Round(span / 10.0), 2, limit);
		Step = span / Segments;
		Ground.Resize(Segments + 1);
		float x = start[0];
		float z = start[2];
		float dx = (end[0] - x) / Segments;
		float dz = (end[2] - z) / Segments;
		for (int i = 0; i <= Segments; i++)
			Ground[i] = world.GetSurfaceY(x + dx * i, z + dz * i);
		Roughness = 0;
		if (measureSpread)
			MeasureTerrain();
		HasCover = false;
		if (UseSite)
			SampleCover(world, span);
	}

	//------------------------------------------------------------------------------------------------
	// Read the engine's ambient sound map along the path. It holds local
	// tree and building density, is loaded on dedicated servers and needs no traces.
	// Worlds without a sound map keep bare terrain.
	protected void SampleCover(BaseWorld world, float span)
	{
		ChimeraWorld chimera = ChimeraWorld.CastFrom(world);
		if (!chimera)
			return;
		SoundWorld sound = chimera.GetSoundWorld();
		if (!sound)
			return;
		m_iCover = Math.ClampInt(Math.Ceil(span / COVER_STEP), 2, Segments);
		m_aForest.Resize(m_iCover + 1);
		m_aCity.Resize(m_iCover + 1);
		vector at = m_vStart;
		float dx = (m_vEnd[0] - m_vStart[0]) / m_iCover;
		float dz = (m_vEnd[2] - m_vStart[2]) / m_iCover;
		float sea, forest, city, meadow;
		for (int i = 0; i <= m_iCover; i++)
		{
			at[0] = m_vStart[0] + dx * i;
			at[2] = m_vStart[2] + dz * i;
			sound.GetMapValuesAtPos(at, sea, forest, city, meadow);
			m_aForest[i] = forest;
			m_aCity[i] = city;
			// Open country leaves nothing for Obstruct to add up.
			if (forest > 0 || city > 0)
				HasCover = true;
		}
		// Buildings that fell since the map was made.
		if (HasCover && GRAY_RadioRubble.Any())
		{
			for (int i = 0; i <= m_iCover; i++)
			{
				if (m_aCity[i] > 0)
					m_aCity[i] = m_aCity[i] * GRAY_RadioRubble.Standing(m_vStart[0] + dx * i, m_vStart[2] + dz * i);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// One pass over the terrain for everything the Site model needs.
	// Antenna heights are above the smooth surface fitted to the profile, ITU-R
	// P.1812-8 5.6. A hilltop stands far above that surface. Flat ground returns
	// plain AGL. The same slopes give the point where the horizon rays meet.
	protected void Survey()
	{
		float tx = Source[1];
		float rx = Listener[1];
		float first = Ground[0];
		float last = Ground[Segments];
		TxClear = tx - first;
		RxClear = rx - last;
		m_fSiteBull = 0;
		if (Step * Segments < 2)
			return;
		float slope = (rx - tx) / Segments;
		float v1, v2, top, left, right;
		// Nearest miss below the direct ray, as height squared over i * (n - i).
		float miss = float.MAX;
		for (int i = 1; i < Segments; i++)
		{
			float ground = Ground[i];
			v1 += ground;
			v2 += ground * i;
			float height = ground - tx - slope * i;
			if (height > 0)
			{
				if (height > top)
					top = height;
				if (height > left * i)
					left = height / i;
				if (height > right * (Segments - i))
					right = height / (Segments - i);
			}
			else if (top <= 0 && height * height < miss * i * (Segments - i))
				miss = height * height / (i * (Segments - i));
		}
		float n = Segments;
		v1 = 2 * v1 + first + last;
		v2 = 6 * v2 + first + last * (3 * n - 1);
		float start = (2 * v1 * n - v2) / (n * n);
		float end = (v2 - v1 * n) / (n * n);
		if (top > 0)
		{
			float x = right * n / (left + right);
			m_fSiteBull = x * left * Math.Sqrt(2.0 / (Step * x * (1 - x / n)));
			start -= top * left / (left + right);
			end -= top * right / (left + right);
		}
		else
			m_fSiteBull = -Math.Sqrt(2 * n * miss / Step);
		TxClear = tx - Math.Min(start, first);
		RxClear = rx - Math.Min(end, last);
	}

	//------------------------------------------------------------------------------------------------
	// Depth of woods and town the ray crosses below canopy or roof height. Each half
	// of the path belongs to its nearer antenna.
	protected void Obstruct()
	{
		m_fTxWoods = 0;
		m_fRxWoods = 0;
		m_fTxTown = 0;
		m_fRxTown = 0;
		if (!HasCover)
			return;
		float width = Step * Segments / m_iCover;
		float slope = (Listener[1] - Source[1]) / m_iCover;
		float ratio = Segments * 1.0 / m_iCover;
		for (int i = 0; i <= m_iCover; i++)
		{
			float forest = m_aForest[i];
			float city = m_aCity[i];
			if (forest <= 0 && city <= 0)
				continue;
			float above = Source[1] + slope * i - Ground[Math.Round(i * ratio)];
			if (above > 15)
				continue;
			if (above > 10)
				city = 0;
			float part = width;
			if (i == 0 || i == m_iCover)
				part *= 0.5;
			// The midpoint belongs equally to both ends, so the link stays reciprocal.
			if (2 * i == m_iCover)
			{
				part *= 0.5;
				m_fTxWoods += forest * part;
				m_fTxTown += city * part;
			}
			if (2 * i < m_iCover)
			{
				m_fTxWoods += forest * part;
				m_fTxTown += city * part;
			}
			else
			{
				m_fRxWoods += forest * part;
				m_fRxTown += city * part;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected float BullingtonLoss(float v)
	{
		float knife = KnifeLoss(v);
		return knife + (1 - Math.Pow(2.7182818, -knife / 6.0)) * (10 + 0.00002 * Step * Segments);
	}

	//------------------------------------------------------------------------------------------------
	// Terrain and ground loss, combined like delta-Bullington in P.1812-8 eq. 39.
	// The portable fit stands in for the spherical-Earth term. Loss close to a low
	// antenna stays even on a summit. Reforger terrain has no curvature.
	protected void Solve(float mhz)
	{
		float tx = Source[1] - Ground[0];
		float rx = Listener[1] - Ground[Segments];
		float local = GRAY_RadioHardware.Excess(Distance, GRAY_RadioHardware.HeightGain(mhz, tx, rx));
		SiteGround = local;
		Site = 0;
		Woods = 0;
		Town = 0;
		if (Step * Segments < 2)
			return;
		float txClear = Math.Max(0.1, TxClear);
		float rxClear = Math.Max(0.1, RxClear);
		float t = Math.Clamp(txClear / (txClear + rxClear), 1.0 / Segments, 1 - 1.0 / Segments);
		float height = txClear * (1 - t) + rxClear * t;
		SmoothKnife = BullingtonLoss(-height * Math.Sqrt(2.0 / (Wavelength * Step * Segments * t * (1 - t))));
		float near = GRAY_RadioHardware.NearLoss(mhz, tx, rx);
		float smooth = GRAY_RadioHardware.Spread(Distance, GRAY_RadioHardware.HeightGain(mhz, txClear, rxClear));
		SiteGround = near + Math.Max(smooth - near - SmoothKnife, 0);
		Cover(mhz);
		Site = BullingtonLoss(m_fSiteBull / Math.Sqrt(Wavelength)) + SiteGround - local + Woods + Town;
	}

	//------------------------------------------------------------------------------------------------
	// Woods and town loss saturates, as signal arriving over the top limits it
	// (P.833-10 eq. 1).
	protected void Cover(float mhz)
	{
		Woods = 0;
		Town = 0;
		if (m_fTxWoods + m_fRxWoods > 0)
		{
			float gamma = 0.04 * Math.Pow(Math.Max(30, mhz) / 105.9, 0.714);
			float most = 1.37 * Math.Pow(mhz, 0.42);
			Woods = Saturate(m_fTxWoods, gamma, most) + Saturate(m_fRxWoods, gamma, most);
		}
		// Rooftop knife edge into a 27 m street, 10 m buildings, less 6 dB.
		if (m_fTxTown > 0)
			Town = Rooftop(mhz, Source[1] - Ground[0]) * (1 - Math.Pow(2.7182818, -m_fTxTown / 30.0));
		if (m_fRxTown > 0)
			Town += Rooftop(mhz, Listener[1] - Ground[Segments]) * (1 - Math.Pow(2.7182818, -m_fRxTown / 30.0));
	}

	//------------------------------------------------------------------------------------------------
	protected static float Saturate(float depth, float gamma, float most)
	{
		return most * (1 - Math.Pow(2.7182818, -depth * gamma / most));
	}

	//------------------------------------------------------------------------------------------------
	protected float Rooftop(float mhz, float height)
	{
		float drop = 10 - height;
		if (drop <= 0)
			return 0;
		float angle = Math.Atan2(drop, 27) * Math.RAD2DEG;
		float v = 0.342 * Math.Sqrt(mhz * 0.001) * Math.Sqrt(drop * angle);
		return Math.Max(0, KnifeLoss(v) - 6.03);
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
		if (UseSite)
		{
			Survey();
			Obstruct();
			if (!Detailed)
				return;
		}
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
		if (model == 5)
			return Free + Site;
		return Free + Hybrid;
	}

	//------------------------------------------------------------------------------------------------
	void Tune(float mhz)
	{
		Wavelength = 299.792458 / mhz;
		Free = 20.0 * Math.Log10(4.0 * Math.PI * Math.Max(1, Distance) / Wavelength);
		if (UseSite && !Detailed)
		{
			Solve(mhz);
			return;
		}
		if (Step * Segments < 2)
		{
			Single = 0;
			Extra = 0;
			Hybrid = 0;
			Deygout = 0;
			Bullington = 0;
			FresnelRatio = 0;
			Mechanism = "Vertical";
			if (UseSite)
				Solve(mhz);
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
		Bullington = BullingtonLoss(m_fBull / Math.Sqrt(Wavelength));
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

		if (UseSite)
			Solve(mhz);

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

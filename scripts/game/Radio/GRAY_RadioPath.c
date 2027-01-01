// One link, stored from TX to RX. Terrain is reusable across height and frequency changes.
class GRAY_RadioPath
{
	ref array<float> Ground = {};
	protected ref array<float> m_aResiduals = {};
	protected vector m_vStart;
	protected vector m_vEnd;
	// Index and surface after each shoreline in the sampled profile. Dry and
	// all-water profiles need no list or extra world query at the reflection.
	protected ref array<int> m_aShore;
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
	float MHz;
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
	// Heights credited to the ground wave, after checking the local slopes.
	float TxSite;
	float RxSite;
	float SmoothKnife;
	// Diffraction due to actual obstructions, above the equivalent smooth path.
	float RidgeLoss;
	float Woods;
	float Town;
	// Site terrain and cover, booked above free space and the ground fit.
	float Site;
	// Ground terms above free space in dB. Antenna gains belong to the link.
	float LocalGround;
	float SiteGround;
	// Loss removed by sea or lake under the path, and loss of a submerged antenna.
	float WaterGain;
	float Submerged;
	bool UseSite = true;
	// Site with up to three ridges in place of one stand-in ridge behind real hills.
	bool Ridges;
	bool HasCover;
	// Live calls need only the Site loss. Panels and Hybrid also need the comparison models.
	bool Detailed = true;
	// The engine's density map has cells of about 30 m. Finer reads add no information.
	static const float COVER_STEP = 30;
	// A swimmer's antenna bobs about 0.35 m around still water. Keep it steady there
	// and call it submerged only below this depth.
	static const float SWELL = 0.6;
	// How far air bends radio waves around the Earth, as a factor on its radius. 4/3 is ordinary air.
	static const float ORDINARY = 1.33333;
	static float Bend = ORDINARY;
	// Site models only. The original Hybrid stays flat.
	static bool Curved = true;
	static const float EARTH = 6371000;
	// Metres per microsecond. Divide by the carrier in MHz for metres.
	static const float LIGHT = 299.792458;
	// Bulk materials for ground wave, Fresnel reflection and the floor in
	// building loss. Relative permittivity and conductivity in S/m. Nominal
	// environments, not local measurements. See ANTENNA-PATTERNS.md.
	static const float SOIL_EPS = 15;
	static const float SOIL_SIGMA = 0.005;
	// Local wet-ground approximation at full saturation. The dry and
	// saturated endpoints are shared by all devices, in the same units.
	static const float WET_EPS = 20;
	static const float WET_SIGMA = 0.01;
	static const float SEA_EPS = 70;
	static const float SEA_SIGMA = 5;
	static const float LAKE_EPS = 80;
	static const float LAKE_SIGMA = 0.01;
	// Free-space impedance / 2π, rounded in the propagation approximation.
	// The imaginary permittivity magnitude is this times wavelength times σ.
	static const float LOSS_FACTOR = 60;
	// P.526 single knife-edge approximation J(v). Separate from the
	// 60% first-zone clearance used for the full free-space response.
	static const float KNIFE_CLEAR = -0.78;
	static const float CLEAR_F1 = 0.6;
	// Earth's bulge above a straight line is this times i * (n - i).
	float Bulge;
	protected float m_fBend = -1;
	protected ref array<float> m_aForest = {};
	protected ref array<float> m_aCity = {};
	protected int m_iCover;
	protected int m_iRubble;
	// Last density cell this path needs, or -1 if complete.
	protected int m_iGroves = -1;
	// Share of each half of the path over sea and over lakes or rivers.
	protected float m_fTxSea;
	protected float m_fRxSea;
	protected float m_fTxLake;
	protected float m_fRxLake;
	// Water at each antenna: 0 dry, 1 sea, 2 inland.
	protected int m_iTxWater;
	protected int m_iRxWater;
	protected float m_fSiteBull;
	protected float m_fMainEdge;
	protected float m_fTxEdge;
	protected float m_fRxEdge;
	// Blocked paths use the sampled ridge for the side-edge search. On
	// clear paths the tightest clearance may be between samples.
	int Crest;
	float Closest;
	int SiteTxHorizon;
	int SiteRxHorizon;
	// Centre of the edge weights, in samples. Zero when the side paths are unused.
	float Split;
	// For a strong edge, 0.8 of the peak squared Fresnel parameter is about 1 dB down.
	protected static const float RIDGE_BAND = 0.8;
	protected float m_fTiedBest;
	protected int m_iTieStart, m_iTieEnd;
	protected float m_fShare;
	protected float m_fOtherTx;
	protected float m_fOtherRx;
	float SplitA;
	float SplitB;
	float SplitShare;
	protected float m_fUpperShare;
	protected float m_fUpperTx;
	protected float m_fUpperRx;
	protected float m_fLastTx;
	protected float m_fLastRx;
	// How steeply each horizon stands above the ground around its antenna.
	protected float m_fTxRise;
	protected float m_fRxRise;
	protected float m_fTxWoods;
	protected float m_fRxWoods;
	protected float m_fTxTown;
	protected float m_fRxTown;

	//------------------------------------------------------------------------------------------------
	// Use only horizontal movement to invalidate the sampled profile.
	bool NeedsTerrain(vector start, vector end, int limit, float tolerance = 1, bool includeCover = true)
	{
		start[1] = 0;
		end[1] = 0;
		return limit != m_iLimit || (includeCover && CoverChanged()) || vector.DistanceSq(start, m_vStart) >= tolerance * tolerance || vector.DistanceSq(end, m_vEnd) >= tolerance * tolerance;
	}

	//------------------------------------------------------------------------------------------------
	bool PendingCover()
	{
		return m_iGroves >= 0;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CoverChanged()
	{
		return UseSite && (m_iRubble != GRAY_RadioRubble.Version || (m_iGroves >= 0 && GRAY_RadioGroves.Ready(m_iGroves)));
	}

	//------------------------------------------------------------------------------------------------
	// A density result or a collapsed building changes the cover layer only.
	// Keep the existing terrain, water samples and ridge geometry.
	bool RefreshCover(BaseWorld world)
	{
		if (!CoverChanged())
			return false;
		m_iRubble = GRAY_RadioRubble.Version;
		m_iGroves = -1;
		HasCover = false;
		SampleCover(world, Step * Segments);
		Obstruct();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Keep the original horizontal anchors for the resample threshold. Both the
	// portable fit and Site must see the same ground under a moving antenna.
	// Crossing a shoreline also changes the water fractions along the path.
	bool RefreshEnd(BaseWorld world, vector at, bool source, inout bool changed)
	{
		int water;
		float ground = Surface(world, at[0], at[2], water);
		int index = Segments;
		int previous = m_iRxWater;
		if (source)
		{
			index = 0;
			previous = m_iTxWater;
		}
		if (water != previous)
			return false;
		if (Ground[index] != ground)
		{
			Ground[index] = ground;
			changed = true;
		}
		return true;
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
		m_iGroves = -1;
		float span = vector.Distance(start, end);
		Segments = Math.ClampInt(Math.Round(span / 10.0), 2, limit);
		Step = span / Segments;
		Ground.Resize(Segments + 1);
		float x = start[0];
		float z = start[2];
		float dx = (end[0] - x) / Segments;
		float dz = (end[2] - z) / Segments;
		m_fTxSea = 0;
		m_fRxSea = 0;
		m_fTxLake = 0;
		m_fRxLake = 0;
		if (m_aShore)
			m_aShore.Clear();
		int water, run;
		float began;
		vector at;
		float sea = -float.MAX;
		if (world.IsOcean())
			sea = world.GetOceanBaseHeight();
		int count = Segments;
		array<float> profile = Ground;
		for (int i = 0; i <= count; i++)
		{
			// Same as Surface, written out because this runs for every point.
			at[0] = x + dx * i;
			at[2] = z + dz * i;
			at[1] = world.GetSurfaceY(at[0], at[2]);
			water = 0;
			if (at[1] < sea)
			{
				water = 1;
				at[1] = sea;
			}
			else if (ChimeraWorldUtils.TryGetWaterSurfaceSimple(world, at))
				at[1] = Surface(world, at[0], at[2], water);
			profile[i] = at[1];
			if (i == 0)
			{
				m_iTxWater = water;
				run = water;
			}
			if (water != run)
			{
				if (!m_aShore)
					m_aShore = {};
				m_aShore.Insert(i);
				m_aShore.Insert(water);
				float edge = (i - 0.5) / Segments;
				if (run)
					Wet(run, began, edge);
				run = water;
				began = edge;
			}
		}
		if (run)
			Wet(run, began, 1);
		m_iRxWater = water;
		Roughness = 0;
		if (measureSpread)
			MeasureTerrain();
		HasCover = false;
		if (UseSite)
			SampleCover(world, span);
	}

	//------------------------------------------------------------------------------------------------
	// Match the half-cell boundary used by Wet. At a tie prefer the wetter
	// material in either travel direction.
	int SurfaceAt(float t)
	{
		int water = m_iTxWater;
		if (!m_aShore)
			return water;
		float sample = t * Segments + 0.5;
		for (int i = 0; i < m_aShore.Count(); i += 2)
		{
			float edge = m_aShore[i];
			if (sample < edge)
				break;
			if (sample == edge)
				return Math.Max(water, m_aShore[i + 1]);
			water = m_aShore[i + 1];
		}
		return water;
	}

	//------------------------------------------------------------------------------------------------
	// Height of the ground, or of the water above it. The terrain alone is the seabed.
	// Waves are left out so a link does not flutter. Water is 1 for sea and 2 for inland.
	static float Surface(BaseWorld world, float x, float z, out int water = 0)
	{
		water = 0;
		float y = world.GetSurfaceY(x, z);
		if (world.IsOcean() && y < world.GetOceanBaseHeight())
		{
			water = 1;
			return world.GetOceanBaseHeight();
		}
		vector bed = Vector(x, y, z);
		if (!ChimeraWorldUtils.TryGetWaterSurfaceSimple(world, bed))
			return y;
		vector top, size;
		vector pose[4];
		EWaterSurfaceType type;
		if (!ChimeraWorldUtils.TryGetWaterSurface(world, bed, top, type, pose, size))
			return y;
		water = 2;
		return Math.Max(y, top[1]);
	}

	//------------------------------------------------------------------------------------------------
	// Book one stretch of water, given as shares of the path. Each half belongs to its
	// nearer antenna, and the ground close to that antenna counts most. The cube root
	// follows Millington's mixed land and sea method within a few dB.
	protected void Wet(int water, float from, float to)
	{
		float tx = Math.Pow(Math.Min(1, 2 * to), 0.333) - Math.Pow(Math.Min(1, 2 * from), 0.333);
		float rx = Math.Pow(Math.Min(1, 2 - 2 * from), 0.333) - Math.Pow(Math.Min(1, 2 - 2 * to), 0.333);
		if (water == 1)
		{
			m_fTxSea += tx;
			m_fRxSea += rx;
			return;
		}
		m_fTxLake += tx;
		m_fRxLake += rx;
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
		GRAY_RadioGroves groves = GRAY_RadioGroves.Get(world, sound);
		if (!sound && !groves)
			return;
		if (groves)
			groves.Missing = false;
		m_iCover = Math.ClampInt(Math.Ceil(span / COVER_STEP), 2, Segments);
		m_aForest.Resize(m_iCover + 1);
		m_aCity.Resize(m_iCover + 1);
		vector at = m_vStart;
		float dx = (m_vEnd[0] - m_vStart[0]) / m_iCover;
		float dz = (m_vEnd[2] - m_vStart[2]) / m_iCover;
		float sea, forest, city, meadow;
		int count = m_iCover;
		float x = m_vStart[0];
		float z = m_vStart[2];
		array<float> forests = m_aForest;
		array<float> cities = m_aCity;
		for (int i = 0; i <= count; i++)
		{
			at[0] = x + dx * i;
			at[2] = z + dz * i;
			if (sound)
				sound.GetMapValuesAtPos(at, sea, forest, city, meadow);
			if (groves)
				groves.Read(at[0], at[2], forest, city);
			forests[i] = forest;
			cities[i] = city;
			// Open country leaves nothing for Obstruct to add up.
			if (forest > 0 || city > 0)
				HasCover = true;
		}
		if (groves && groves.Missing)
			m_iGroves = groves.Pending();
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
	// Radius factor to use now, or 0 for a flat Earth.
	protected float Round()
	{
		if (!UseSite || !Curved)
			return 0;
		return Bend;
	}

	//------------------------------------------------------------------------------------------------
	// The Earth or the air changed since the last Analyze.
	bool Bent()
	{
		return m_fBend != Round();
	}

	//------------------------------------------------------------------------------------------------
	// Ground as a straight ray sees it, raised by the curve of the Earth between the ends.
	float Level(int i)
	{
		return Ground[i] + Bulge * i * (Segments - i);
	}

	//------------------------------------------------------------------------------------------------
	// Positive clearance is above terrain. A vertical link has no profile (Crest == 0).
	float SiteGap()
	{
		if (!UseSite || Crest <= 0)
			return 0;
		int i = Math.Min(Math.Floor(Closest), Segments - 1);
		float surface = Math.Lerp(Level(i), Level(i + 1), Closest - i);
		return Math.Lerp(Source[1], Listener[1], Closest / Segments) - surface;
	}

	//------------------------------------------------------------------------------------------------
	float SiteRatio()
	{
		if (!UseSite || Crest <= 0 || Wavelength <= 0)
			return 0;
		return -m_fMainEdge / Math.Sqrt(2 * Wavelength);
	}

	//------------------------------------------------------------------------------------------------
	// A few centimetres mean little on a road but can cost more than 10 dB
	// under salt water. Reuse the profile and revisit only the antenna heights.
	bool HeightsChanged(float tx, float rx)
	{
		float from = Source[1];
		float to = Listener[1];
		if (from == tx && to == rx)
			return false;
		if (Math.AbsFloat(from - tx) > 0.05 || Math.AbsFloat(to - rx) > 0.05)
			return true;
		if (m_iTxWater && from != tx && Math.Min(from, tx) - Ground[0] < -SWELL)
			return true;
		return m_iRxWater && to != rx && Math.Min(to, rx) - Ground[Segments] < -SWELL;
	}

	//------------------------------------------------------------------------------------------------
	// Surface captured with the profile. 0 land, 1 sea, 2 inland water.
	int TransmitterWater()
	{
		return m_iTxWater;
	}

	int ReceiverWater()
	{
		return m_iRxWater;
	}

#ifdef ENABLE_DIAG
	//------------------------------------------------------------------------------------------------
	static string SiteColumns()
	{
		return ",site_gap_m,site_f1,crest_m,split_m,tx_credited_m,rx_credited_m,split_a_m,split_b_m,split_b_weight";
	}

	//------------------------------------------------------------------------------------------------
	static string EmptySite()
	{
		return ",,,,,,,,,";
	}

	//------------------------------------------------------------------------------------------------
	string SiteValues()
	{
		if (!UseSite || !Crest)
			return EmptySite();
		string values = string.Format(",%1,%2,%3,", SiteGap(), SiteRatio(), Closest * Step);
		if (Split > 0)
			values += (Split * Step).ToString();
		values += string.Format(",%1,%2,", TxSite, RxSite);
		if (Split > 0)
			values += (SplitA * Step).ToString();
		if (Split > 0 && SplitShare > 0)
			return values + string.Format(",%1,%2", SplitB * Step, SplitShare);
		return values + ",,";
	}
#endif

	//------------------------------------------------------------------------------------------------
	// On a straight terrain segment, extend the clearance line to the
	// terminals. Its gap at path fraction t is a(1-t)+bt. Dividing by
	// sqrt(t(1-t)), the minimum occurs at a/(a+b) and squares to 4ab.
	// Keep it only inside this cell. The terrain samples include curvature.
	protected float ClearCell(int start, float best)
	{
		float first = Level(start);
		float slope = Level(start + 1) - first;
		float a = Source[1] - first + start * slope;
		float b = Listener[1] - first - (Segments - start) * slope;
		if (a <= 0 || b <= 0)
			return best;
		float cell = Segments * a / (a + b);
		if (cell <= start || cell >= start + 1)
			return best;
		float score = 4 * a * b / (Segments * Segments);
		if (score >= best)
			return best;
		Closest = cell;
		return score;
	}

	//------------------------------------------------------------------------------------------------
	// Fit the Site surface, horizons and strongest Fresnel obstruction in one pass.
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
		Crest = 0;
		Closest = 0;
		SiteTxHorizon = Segments;
		SiteRxHorizon = 0;
		Split = 0;
		m_fTiedBest = 0;
		m_fShare = 0;
		SplitA = 0;
		SplitB = 0;
		SplitShare = 0;
		m_fMainEdge = 0;
		m_fTxRise = 0;
		m_fRxRise = 0;
		if (Step * Segments < 2)
			return;
		float slope = (rx - tx) / Segments;
		float v1, v2, top, left, right, best, cut;
		int tieStart, tieEnd;
		// The same without the bulge.
		float hill, hillLeft, hillRight;
		// Nearest miss below the direct ray, as height squared over i * (n - i).
		float miss = float.MAX;
		float previous = -TxClear;
		// Locals because member reads dominate this loop.
		int count = Segments;
		float bulge = Bulge;
		array<float> profile = Ground;
		float half = count * 0.5;
		for (int i = 1; i < count; i++)
		{
			int rest = count - i;
			int product = i * rest;
			float ground = profile[i];
			v1 += ground;
			v2 += ground * i;
			float height = ground - tx - slope * i;
			// The fitted surface stays free of the bulge, as in P.1812.
			if (height > 0)
			{
				if (height > hill)
					hill = height;
				float rise = height / i;
				if (rise > hillLeft)
					hillLeft = rise;
				rise = height / rest;
				if (rise > hillRight)
					hillRight = rise;
			}
			height += bulge * product;
			if (height > 0)
			{
				if (height > top)
					top = height;
				if (height > left * i)
				{
					left = height / i;
					SiteTxHorizon = i;
				}
				if (height > right * rest)
				{
					right = height / rest;
					SiteRxHorizon = i;
				}
				// Rank by squared Fresnel obstruction in the same pass as the horizons.
				float score = height * height / product;
				if (score > best)
				{
					// The cutoff only rises. Discard the prefix only when
					// even its largest score no longer contributes.
					cut = RIDGE_BAND * score;
					if (best <= cut)
						tieStart = i;
					tieEnd = i;
					best = score;
					Crest = i;
				}
				else if (score > cut)
					tieEnd = i;
			}
			else if (top <= 0)
			{
				float shape = product;
				if (height * height < miss * shape)
				{
					miss = height * height / shape;
					Crest = i;
					Closest = i;
				}
				// For a cell ending at i, compare gap² with miss*x*(n-x).
				// Both endpoint differences are now nonnegative. The
				// quadratic can dip below zero only if its cross term
				// is negative. Check just those cells in the existing pass.
				if (previous * height < miss * (shape + i - half))
					miss = ClearCell(i - 1, miss);
				previous = height;
			}
		}
		float n = Segments;
		v1 = 2 * v1 + first + last;
		v2 = 6 * v2 + first + last * (3 * n - 1);
		float start = (2 * v1 * n - v2) / (n * n);
		float end = (v2 - v1 * n) / (n * n);
		if (top > 0)
		{
			Closest = Crest;
			float x = right * n / (left + right);
			m_fSiteBull = x * left * Math.Sqrt(2.0 / (Step * x * (1 - x / n)));
			m_fMainEdge = Math.Sqrt(2 * n * best / Step);
			if (tieEnd > tieStart)
			{
				m_fTiedBest = best;
				m_iTieStart = tieStart;
				m_iTieEnd = tieEnd;
			}
		}
		else
		{
			// The loop stops at the last interior vertex.
			if (-previous * RxClear < miss * half)
				miss = ClearCell(Segments - 1, miss);
			m_fSiteBull = -Math.Sqrt(2 * n * miss / Step);
			m_fMainEdge = m_fSiteBull;
		}
		if (Ridges)
		{
			// Measure departure above local ground at both antennas, including line of sight.
			// Interpolate so a small movement cannot jump to a different 30 m sample.
			float near = Math.Clamp(30 / Step, 1, Segments);
			int j = Math.Floor(near);
			int next = Math.ClampInt(j + 1, 1, Segments);
			float txLocal = Math.Lerp(Level(j), Level(next), near - j);
			float rxLocal = Math.Lerp(Level(Segments - j), Level(Segments - next), near - j);
			m_fTxRise = (left + slope - (txLocal - first) / near) / Step;
			m_fRxRise = (right - slope - (rxLocal - last) / near) / Step;
		}
		if (hill > 0)
		{
			start -= hill * hillLeft / (hillLeft + hillRight);
			end -= hill * hillRight / (hillLeft + hillRight);
		}
		TxClear = tx - Math.Min(start, first);
		RxClear = rx - Math.Min(end, last);
	}

	//------------------------------------------------------------------------------------------------
	// Site model only. True when no ground reaches near enough to the direct ray to cost anything.
	bool IsClear()
	{
		return UseSite && Step * Segments >= 2 && m_fSiteBull <= KNIFE_CLEAR * Math.Sqrt(Wavelength);
	}

	//------------------------------------------------------------------------------------------------
	float ForestAt(float t)
	{
		if (!HasCover)
			return 0;
		return Math.Clamp(m_aForest[Math.Round(Math.Clamp(t, 0, 1) * m_iCover)], 0, 1);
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
		int count = m_iCover;
		int segments = Segments;
		array<float> forests = m_aForest;
		array<float> cities = m_aCity;
		array<float> profile = Ground;
		float inverse = 1.0 / count;
		float ratio = segments * inverse;
		float curve = Bulge * ratio * ratio;
		float width = Step * Segments / count;
		float tx = Source[1];
		float slope = (Listener[1] - tx) / count;
		for (int i = 0; i <= count; i++)
		{
			float forest = forests[i];
			float city = cities[i];
			if (forest <= 0 && city <= 0)
				continue;
			// Cover and terrain use different steps. Rounding half a step selected
			// opposite slopes when the same path was traced in reverse.
			int product = i * segments;
			int left = product / count;
			int partStep = product - left * count;
			float surface = profile[left];
			if (partStep > 0)
				surface += (profile[left + 1] - surface) * partStep * inverse;
			float above = tx - surface + (slope - curve * (count - i)) * i;
			if (above >= 35)
				continue;
			// The sound map provides density, not height. Approximate the fraction
			// still above the ray using Everon's crown widths and roof survey.
			// See RADIO-EXPERIMENTS.md#canopy-height.
			if (above > 5)
				forest *= (35 - above) / 30;
			// Only rooftops near the terminals obstruct the street exit.
			if (city > 0)
			{
				if (above >= 15 || Math.Min(i, count - i) * width > 100)
					city = 0;
				else if (above > 5)
					city *= (15 - above) * 0.1;
			}
			float part = width;
			if (i == 0 || i == count)
				part *= 0.5;
			// The midpoint belongs equally to both ends, so the link stays reciprocal.
			if (2 * i == count)
			{
				part *= 0.5;
				m_fTxWoods += forest * part;
				m_fTxTown += city * part;
			}
			if (2 * i < count)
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
	// The main ridge and the worst one on each side of it, ITU-R P.526-9 4.4.2. A side
	// edge just below its ray still counts, so these can be negative.
	protected void FindRidges()
	{
		Split = Crest;
		SplitA = Crest;
		float best = m_fTiedBest;
		if (best <= 0)
		{
			float high = Level(Crest);
			m_fTxEdge = Edge(0, Crest, Source[1], high, 1, Crest);
			m_fRxEdge = Edge(Crest, Segments, high, Listener[1], Crest + 1, Segments);
			return;
		}

		// Switching winners can change both side paths in a single step. Keep the
		// measured obstruction and blend solutions near that maximum. A single
		// averaged position can land in the valley between two distinct ridges.
		float sum, first, second, third;
		int start, end, count;
		float tx = Source[1];
		float slope = (Listener[1] - tx) / Segments;
		float cut = RIDGE_BAND * best;
		int last = Segments;
		float bulge = Bulge;
		array<float> profile = Ground;
		// Keep the original order and weights inside the candidate interval.
		int stop = m_iTieEnd;
		for (int i = m_iTieStart; i <= stop; i++)
		{
			int product = i * (last - i);
			float h = profile[i] - tx - slope * i + bulge * product;
			if (h <= 0)
				continue;
			float weight = h * h / product - cut;
			if (weight <= 0)
				continue;
			if (!count)
				start = i;
			end = i;
			count++;
			sum += weight;
			float dx = i - Crest;
			float weighted = weight * dx;
			first += weighted;
			second += weighted * dx;
			third += weighted * dx * dx;
		}
		if (sum > 0)
		{
			float mean = first / sum;
			Split = Math.Clamp(Crest + mean, start, end);
			SplitA = Split;
			float variance = second / sum - mean * mean;
			if (count == 2)
			{
				SplitA = start;
				SplitB = end;
				SplitShare = (Split - start) / (end - start);
			}
			else if (variance > 0.0001)
			{
				// Two-point Gaussian quadrature matches the first three moments of
				// the competing positions. Round-off below 0.01 sample RMS can use
				// the mean. Coordinates are relative to the winning crest.
				float skew = (third / sum - mean * (3 * variance + mean * mean)) / variance;
				float length = Math.Sqrt(skew * skew + 4 * variance);
				float shift = (length - skew) * 0.5;
				SplitA = Math.Clamp(Split - shift, start, end);
				SplitB = Math.Clamp(Split + length - shift, start, end);
				SplitShare = shift / length;
			}
		}
		// Two continuous splits at most. Only the sample between adjacent integer
		// splits can enter or leave a side path. Share its contribution over that cell.
		m_fShare = SideEdges(SplitA, tx, slope, best, m_fTxEdge, m_fRxEdge, m_fOtherTx, m_fOtherRx);
		if (SplitShare > 0)
			m_fUpperShare = SideEdges(SplitB, tx, slope, best, m_fUpperTx, m_fUpperRx, m_fLastTx, m_fLastRx);
	}

	//------------------------------------------------------------------------------------------------
	protected float SideEdges(float where, float tx, float slope, float best, out float nearTx, out float nearRx, out float farTx, out float farRx)
	{
		int a = Math.Floor(where);
		float share = where - a;
		float top = tx + slope * where + Math.Sqrt(best * where * (Segments - where));
		nearTx = Edge(0, where, tx, top, 1, a);
		int b = a;
		if (share > 0)
			b++;
		nearRx = Edge(where, Segments, top, Listener[1], b+1, Segments);
		if (share > 0)
		{
			float dx = Level(a) - tx - (top - tx) * a / where;
			float dy = Level(b) - Listener[1] - (top - Listener[1]) * (Segments - b) / (Segments - where);
			farTx = dx * Math.Sqrt(2 * where / (Step * a * share));
			farRx = dy * Math.Sqrt(2 * (Segments - where) / (Step * (Segments - b) * (1 - share)));
		}
		return share;
	}

	//------------------------------------------------------------------------------------------------
	protected float Edge(float first, float last, float low, float high, int start, int end)
	{
		if (start >= end)
			return -1000;
		float slope = (high - low) / (last - first);
		float best = -float.MAX;
		float bulge = Bulge;
		int count = Segments;
		array<float> profile = Ground;
		for (int i = start; i < end; i++)
		{
			float height = profile[i] + bulge * i * (count - i) - low - slope * (i - first);
			if (height <= 0 && best >= 0)
				continue;
			float score = height * Math.AbsFloat(height) / ((i - first) * (last - i));
			if (score > best)
				best = score;
		}
		float size = Math.Sqrt(2 * (last - first) * Math.AbsFloat(best) / Step);
		if (best < 0)
			return -size;
		return size;
	}

	//------------------------------------------------------------------------------------------------
	protected float SideLoss(float root, float first, float last, float left, float right, float share)
	{
		float a = KnifeLoss(first / root);
		float b = KnifeLoss(last / root);
		if (share > 0)
		{
			if (left > first)
				a = Math.Lerp(a, KnifeLoss(left / root), share);
			if (right > last)
				b = Math.Lerp(KnifeLoss(right / root), b, share);
		}
		return a + b;
	}

	//------------------------------------------------------------------------------------------------
	// One stand-in ridge is too kind behind real hills and three are too harsh on small
	// rises. Blend from one to the other as the main ridge costs 10 to 20 dB.
	protected float TerrainLoss(float root, float main, float weight)
	{
		float single = BullingtonLoss(m_fSiteBull / root);
		if (weight <= 0)
		{
			Split = 0;
			return single;
		}
		// Weak obstructions have no multi-edge term. Resolve the sides only on the
		// first channel that needs them and reuse the result across strong retunes.
		if (Split <= 0)
			FindRidges();
		// Replaces ITU-R's flat 10 dB. Grows with distance and shrinks where the horizon
		// stands steeply above the ground nearby. See RADIO-EXPERIMENTS.md#steep-ground.
		float extra = 0.0045 * Math.Min(3500, Step * Segments) - 10.5;
		extra -= 0.2 * (Lifted(m_fTxRise, Source[1] - Ground[0]) + Lifted(m_fRxRise, Listener[1] - Ground[Segments]));
		float sides = SideLoss(root, m_fTxEdge, m_fRxEdge, m_fOtherTx, m_fOtherRx, m_fShare);
		if (SplitShare > 0)
		{
			float other = SideLoss(root, m_fUpperTx, m_fUpperRx, m_fLastTx, m_fLastRx, m_fUpperShare);
			sides = Math.Lerp(sides, other, SplitShare);
		}
		float several = main + (1 - Math.Pow(2.7182818, -main / 6.0)) * Math.Max(0, sides + extra);
		return Math.Lerp(single, several, weight);
	}

	//------------------------------------------------------------------------------------------------
	// Ground reflection cancels a ray that leaves along the ground and adds to one that
	// leaves steeply. From -20 to 6 dB. An aircraft is clear of its own ground.
	protected float Lifted(float rise, float height)
	{
		float part = Math.Min(2, 2 * Math.PI2 / Wavelength * 4 * Math.Max(0, rise));
		float gain = 10 * Math.Log10(part * part + 0.01);
		return Math.Lerp(gain, 6, Math.Clamp((height - 2) / 20, 0, 1));
	}

	//------------------------------------------------------------------------------------------------
	protected float BullingtonLoss(float v)
	{
		float knife = KnifeLoss(v);
		return knife + (1 - Math.Pow(2.7182818, -knife / 6.0)) * (10 + 0.00002 * Step * Segments);
	}

	//------------------------------------------------------------------------------------------------
	// A shallow valley can put the fitted plane tens of metres below a low whip.
	// Bound its height gain by how steeply the wave leaves the local ground.
	// The image amplitude 2kh sin(theta) squared divided by the grazing power
	// factor 2kh²/d gives 2kd sin²(theta) per end. Keep the ground height term.
	// This is a game approximation. See RADIO-EXPERIMENTS.md#terminal-exposure.
	protected static float Exposed(float site, float height, float rise, float scale, float ground, float keep)
	{
		if (site <= height)
			return site;
		float angle = Math.Max(0, rise);
		angle *= angle;
		float h2 = height * height;
		float limit = h2 + scale * (h2 + ground) * angle / (1 + angle);
		if (limit >= site * site)
			return site;
		return Math.Lerp(Math.Sqrt(limit), site, keep);
	}

	//------------------------------------------------------------------------------------------------
	// Terrain and ground loss, combined like delta-Bullington in P.1812-8 eq. 39.
	// The flat ground wave stands in for the spherical-Earth term.
	protected void Solve(float mhz)
	{
		float tx = Source[1] - Ground[0];
		float rx = Listener[1] - Ground[Segments];
		LocalGround = FlatGround(mhz, Distance, tx, rx);
		SiteGround = LocalGround;
		TxSite = Math.Max(0.1, TxClear);
		RxSite = Math.Max(0.1, RxClear);
		Woods = 0;
		Town = 0;
		WaterGain = 0;
		SmoothKnife = 0;
		RidgeLoss = 0;
		// A vertical path skips terrain diffraction but still crosses the water.
		Submerged = Sunk(mhz, tx, m_iTxWater) + Sunk(mhz, rx, m_iRxWater);
		Site = Submerged;
		if (Step * Segments < 2)
			return;
		float txClear = TxSite;
		float rxClear = RxSite;
		if (m_iTxWater)
		{
			tx = Math.Max(tx, SWELL);
			txClear = Math.Max(txClear, SWELL);
		}
		if (m_iRxWater)
		{
			rx = Math.Max(rx, SWELL);
			rxClear = Math.Max(rxClear, SWELL);
		}
		float span = Step * Segments;
		float root = Math.Sqrt(Wavelength);
		float main, weight;
		if (Ridges && m_fSiteBull > 0)
		{
			main = KnifeLoss(m_fMainEdge / root);
			weight = Math.Clamp((main - 10) * 0.1, 0, 1);
		}
		// The multi-edge branch already accounts for local cancellation.
		if (Ridges && weight < 1 && (txClear > tx || rxClear > rx))
		{
			float ground = SurfaceHeight(mhz, SOIL_EPS, SOIL_SIGMA);
			ground *= ground;
			float scale = 2 * Math.PI2 * span / Wavelength;
			if (!m_iTxWater && tx >= 0.1)
				txClear = Exposed(txClear, tx, m_fTxRise, scale, ground, weight);
			if (!m_iRxWater && rx >= 0.1)
				rxClear = Exposed(rxClear, rx, m_fRxRise, scale, ground, weight);
		}
		TxSite = txClear;
		RxSite = rxClear;
		// The smooth reference is continuous. With t = tx / (tx + rx),
		// t(1-t) and the gap at t are symmetric even on steep links.
		float sum = txClear + rxClear;
		float product = txClear * rxClear / sum;
		float shape = product / sum;
		float height = 2 * product;
		float edge = Math.Sqrt(2.0 / (Wavelength * span * shape));
		SmoothKnife = BullingtonLoss(-height * edge);
		// Diffraction already includes the smooth-path edge. Only charge
		// the remaining ground loss. No hardware term enters the path.
		float smooth = FlatGround(mhz, Distance, txClear, rxClear);
		SiteGround = Math.Max(smooth - SmoothKnife, 0);
		if (m_fBend > 0)
		{
			// Smooth Earth's extra loss for low antennas, P.526 eq. 14 and 17b. It fades out as
			// the path clears the ground, eq. 21.
			height -= span * span * shape / (2 * m_fBend * EARTH);
			float curve = 5.65 * Math.Pow(2.188 * Math.Pow(mhz, 0.33333) * Math.Pow(m_fBend * EARTH * 0.001, -0.66667) * span * 0.001, 1.425);
			curve *= Math.Clamp(1 - height / (0.552 * Math.Sqrt(shape * span * Wavelength)), 0, 1);
			// The terrain edges already hold the bulge's share of it.
			float bent = BullingtonLoss(-height * edge);
			SiteGround = Math.Max(SiteGround + curve - bent + SmoothKnife, 0);
			SmoothKnife = bent;
		}
		Cover(mhz);
		float hills = TerrainLoss(root, main, weight);
		// The host can ease what hills, woods and towns take. The smooth ground keeps its loss.
		float kept = GRAY_Features.TerrainLoss();
		if (kept < 1)
		{
			hills -= (1 - kept) * Math.Max(0, hills - Math.Max(0, SmoothKnife));
			Woods *= kept;
			Town *= kept;
		}
		float shared = Math.Min(hills, SmoothKnife);
		RidgeLoss = hills - shared;
		if (m_fTxSea + m_fRxSea + m_fTxLake + m_fRxLake > 0)
		{
			// A smooth surface already pays part of the ground loss through the
			// Bullington term. Credit both portions, preserving the extra diffraction
			// from real ridges, curvature and the radio's own antenna loss.
			float lift = Lift(mhz, txClear, m_fTxSea, m_fTxLake) + Lift(mhz, rxClear, m_fRxSea, m_fRxLake);
			float groundBudget = SiteGround + shared;
			float excess = Math.Pow(10, smooth * 0.1) - 1;
			float wet = 10 * Math.Log10(1 + excess * Math.Pow(10, -lift * 0.1));
			WaterGain = Math.Clamp(smooth - wet, 0, Math.Max(0, groundBudget));
			SiteGround -= WaterGain;
		}
		Site = hills + SiteGround - LocalGround + Woods + Town + Submerged;
	}

	//------------------------------------------------------------------------------------------------
	// Excess over free space on flat dry ground, dB. The reflected wave
	// nearly cancels the direct one near grazing. The surface impedance
	// limits this effect for low terminals. See RADIO-EXPERIMENTS.md#ground-wave.
	static float FlatGround(float mhz, float distance, float tx, float rx)
	{
		float wave = LIGHT / mhz;
		float ground = SurfaceHeight(mhz, SOIL_EPS, SOIL_SIGMA);
		ground *= ground;
		float part = Math.Max(1, distance) * wave / (4 * Math.PI);
		return 10 * Math.Log10(1 + part * part / ((tx * tx + ground) * (rx * rx + ground)));
	}

	//------------------------------------------------------------------------------------------------
	// Height a low vertical antenna gains from the surface wave, by ground permittivity
	// and conductivity. See RADIO-PROPAGATION.md#water.
	static float SurfaceHeight(float mhz, float permittivity, float conductivity)
	{
		float wave = LIGHT / mhz;
		float loss = LOSS_FACTOR * wave * conductivity;
		float size = Math.Sqrt(permittivity * permittivity + loss * loss);
		return wave / Math.PI2 * size / Math.Sqrt(size - 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static float Lift(float mhz, float height, float sea, float lake)
	{
		if (sea + lake <= 0)
			return 0;
		float square = height * height;
		float land = SurfaceHeight(mhz, SOIL_EPS, SOIL_SIGMA);
		float base = square + land * land;
		float salt = SurfaceHeight(mhz, SEA_EPS, SEA_SIGMA);
		float fresh = SurfaceHeight(mhz, LAKE_EPS, LAKE_SIGMA);
		return 10 * sea * Math.Log10((square + salt * salt) / base) + 10 * lake * Math.Log10((square + fresh * fresh) / base);
	}

	//------------------------------------------------------------------------------------------------
	// What soaked ground and leaves add to this link, in dB. Soaked is 0 to 1. Rain wets only the
	// top of the soil, so full wetness is moist ground and not a marsh. Leaves gain up to a fifth.
	// Both sizes are guesses. See RADIO-EXPERIMENTS.md#weather-and-lightning.
	float Soak(float mhz, float soaked)
	{
		if (!UseSite || soaked <= 0 || Step * Segments < 2)
			return 0;
		float dry = SurfaceHeight(mhz, SOIL_EPS, SOIL_SIGMA);
		float moist = SurfaceHeight(mhz, Math.Lerp(SOIL_EPS, WET_EPS, soaked), Math.Lerp(SOIL_SIGMA, WET_SIGMA, soaked));
		float gain;
		float tx = TxSite;
		float rx = RxSite;
		gain += Math.Max(0, 1 - m_fTxSea - m_fTxLake) * 10 * Math.Log10((tx * tx + moist * moist) / (tx * tx + dry * dry));
		gain += Math.Max(0, 1 - m_fRxSea - m_fRxLake) * 10 * Math.Log10((rx * rx + moist * moist) / (rx * rx + dry * dry));
		return Math.Clamp(gain, 0, Math.Max(0, SiteGround)) - 0.2 * soaked * Woods;
	}

	//------------------------------------------------------------------------------------------------
	// Antenna below the water. Salt water ends a call within centimetres. Fresh water
	// costs the crossing plus about 2 dB per metre.
	protected static float Sunk(float mhz, float height, int water)
	{
		float depth = -height - SWELL;
		if (!water || depth <= 0)
			return 0;
		if (water == 1)
			return Math.Min(100, 10.6 + depth * 38 * Math.Sqrt(mhz));
		return Math.Min(100, 4.4 + depth * 1.8);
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
		// Rooftop knife edge into a 27 m street, 10 m buildings, less 6 dB. Gaps between houses
		// let most of the signal through. See RADIO-EXPERIMENTS.md#towns-and-rooms.
		if (m_fTxTown > 0)
			Town = Rooftop(mhz, Source[1] - Ground[0]) * (1 - Math.Pow(2.7182818, -m_fTxTown / 150.0));
		if (m_fRxTown > 0)
			Town += Rooftop(mhz, Listener[1] - Ground[Segments]) * (1 - Math.Pow(2.7182818, -m_fRxTown / 150.0));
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
	// Position the debug marker at the same interpolated point as the path.
#ifdef ENABLE_DIAG
	vector ClosestPoint()
	{
		int i = Math.Min(Math.Floor(Closest), Segments - 1);
		return vector.Lerp(Point(i), Point(i + 1), Closest - i);
	}
#endif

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
		m_fBend = Round();
		Bulge = 0;
		if (m_fBend > 0)
			Bulge = Step * Step / (2 * m_fBend * EARTH);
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
	static float KnifeLoss(float v)
	{
		if (v <= KNIFE_CLEAR)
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
		MHz = mhz;
		Wavelength = LIGHT / mhz;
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
		else if (FresnelRatio < CLEAR_F1)
			Mechanism = "Fresnel intrusion";
		if (Secondary)
			Mechanism = "Two ridges";
	}
}

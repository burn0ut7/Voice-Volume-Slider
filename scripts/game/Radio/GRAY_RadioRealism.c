// Slopes that both ends can see, each lit by one end and re-radiating to the other.
// Terrain only, ITU-R P.1406-2 eq. 8. A full search reads the ground about 100,000
// times, so a few bearings run per tick. Publish only a complete, nearby solution.
class GRAY_RadioBounce
{
	static const int BEARINGS = 180;
	static const float RING = 25;
	static const float REACH = 4000;
	static const float NEAREST = 150;
	static const int CHECKS = 24;
	// Slopes under 8 degrees act as the ground a direct path already accounts for.
	static const float STEEP = 0.99027;
	// Share of the power a slope returns. Woods soak up most of it.
	static const float BARE = 0.2;
	static const float WOODED = 0.05;
	// Path loss over the slopes in dB, or NONE.
	static const float NONE = 1000;
	float Loss = NONE;
	// Strongest contributing slope, for the world marker.
	vector Best;
	int Slopes;
	// Mean woods on the contributing slopes.
	float Woods;
	int Searches;
	bool Running;
	bool Current;
	protected float m_fBestPower;
#ifdef ENABLE_DIAG
	// Keep the three largest power contributions only for a diagnostic
	// drawing. Never feed a guessed hillside phase to the receiver.
	static const int DETAILS = 3;
	float Peaks[DETAILS];
	vector Sites[DETAILS];
	protected float m_fTop[DETAILS];
	protected vector m_vTop[DETAILS];
#endif
	protected vector m_vBest;
	protected float m_fSum;
	// First and second power-weighted moments of excess path length, metres.
	protected float m_fDirect;
	protected float m_fFirst;
	protected float m_fSecond;
	protected int m_iSlopes;
	protected float m_fWoods;
	protected int m_iRay;
	protected vector m_vA;
	protected vector m_vB;
	protected float m_fMHz;
	protected float m_fWave;
	protected float m_fHeightA, m_fHeightB;
	protected int m_iWaterA, m_iWaterB;
	protected bool m_bFlatA, m_bFlatB;
	protected GRAY_VerticalCut m_CutA, m_CutB;
	protected float m_fBandA, m_fBandB;
	protected float m_fSea;
	protected vector m_vLow;
	protected vector m_vHigh;
	protected SoundWorld m_Sound;
	protected GRAY_RadioGroves m_Groves;

	//------------------------------------------------------------------------------------------------
	// A search may span several updates. Never use a former frequency,
	// antenna orientation or surface after a retune or installation change.
	void Work(BaseWorld world, GRAY_FieldLink link, int rays)
	{
		GRAY_RadioPath path = link.Path;
		if (path.Segments < 2 || path.Ground.Count() <= path.Segments || path.Wavelength <= 0 || link.KHz <= 0)
		{
			Current = false;
			Running = false;
			Loss = NONE;
			return;
		}
		vector a = path.Source;
		vector b = path.Listener;
		float mhz = link.KHz * 0.001;
		int waterA = path.TransmitterWater();
		int waterB = path.ReceiverWater();
		bool flatA = link.TxFit < 0;
		bool flatB = link.RxFit < 0;
		float heightA = Math.Max(0, a[1] - path.Ground[0]);
		float heightB = Math.Max(0, b[1] - path.Ground[path.Segments]);
		if (waterA)
			heightA = Math.Max(heightA, GRAY_RadioPath.SWELL);
		if (waterB)
			heightB = Math.Max(heightB, GRAY_RadioPath.SWELL);
		bool changed = mhz != m_fMHz || flatA != m_bFlatA || flatB != m_bFlatB || waterA != m_iWaterA || waterB != m_iWaterB
			|| link.TxCut != m_CutA || link.RxCut != m_CutB;
		// A height shift of lambda/32 can move the ground image's phase
		// by pi/8 at most. Keep smaller motion within the current search.
		float slack = m_fWave / 32;
		bool nearby = vector.DistanceSq(a, m_vA) < RING * RING && vector.DistanceSq(b, m_vB) < RING * RING
			&& Math.AbsFloat(heightA - m_fHeightA) <= slack && Math.AbsFloat(heightB - m_fHeightB) <= slack;
		if (Current && nearby && !changed)
			return;
		if (!Running || changed)
		{
			Begin(world, a, b, mhz);
			m_fWave = path.Wavelength;
			m_iWaterA = waterA;
			m_iWaterB = waterB;
			m_bFlatA = flatA;
			m_bFlatB = flatB;
			m_CutA = link.TxCut;
			m_CutB = link.RxCut;
			if (m_CutA)
				m_fBandA = m_CutA.Band(mhz);
			if (m_CutB)
				m_fBandB = m_CutB.Band(mhz);
			m_fHeightA = heightA;
			m_fHeightB = heightB;
			nearby = true;
		}
		for (int i = 0; i < rays && Running; i++)
		{
			if (m_iRay < BEARINGS)
				Ray(world, m_vA, m_vB, m_iRay);
			else
				Ray(world, m_vB, m_vA, m_iRay - BEARINGS, true);
			m_iRay++;
			if (m_iRay >= 2 * BEARINGS)
			{
				Finish();
				Current = nearby;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Begin(BaseWorld world, vector a, vector b, float mhz)
	{
		m_vA = a;
		m_vB = b;
		m_fMHz = mhz;
		Current = false;
		Loss = NONE;
		m_vBest = vector.Zero;
		m_fDirect = vector.Distance(a, b);
		m_fFirst = 0;
		m_fSecond = 0;
		m_iRay = 0;
		m_fSum = 0;
		m_iSlopes = 0;
		m_fWoods = 0;
		m_fBestPower = 0;
#ifdef ENABLE_DIAG
		for (int i = 0; i < DETAILS; i++)
			m_fTop[i] = 0;
#endif
		Running = true;
		m_fSea = -float.MAX;
		if (world.IsOcean())
			m_fSea = world.GetOceanBaseHeight();
		world.GetBoundBox(m_vLow, m_vHigh);
		m_Sound = null;
		ChimeraWorld chimera = ChimeraWorld.CastFrom(world);
		if (chimera)
			m_Sound = chimera.GetSoundWorld();
		m_Groves = GRAY_RadioGroves.Get(world, m_Sound);
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish()
	{
		Running = false;
		Searches++;
		Slopes = m_iSlopes;
		Best = m_vBest;
		Loss = NONE;
		Woods = m_fWoods / Math.Max(1, m_iSlopes);
		if (m_fSum <= 0)
			return;
#ifdef ENABLE_DIAG
		for (int i = 0; i < DETAILS; i++)
		{
			Peaks[i] = m_fTop[i] / m_fSum;
			Sites[i] = m_vTop[i];
		}
#endif
		Loss = -10 * Math.Log10(m_fSum) - 10 * Math.Log10(m_fWave * m_fWave / (32 * Math.PI * Math.PI * Math.PI));
	}

#ifdef ENABLE_DIAG
	//------------------------------------------------------------------------------------------------
	protected void Rank(float power, vector point)
	{
		int slot = DETAILS - 1;
		while (slot > 0 && power > m_fTop[slot - 1])
		{
			m_fTop[slot] = m_fTop[slot - 1];
			m_vTop[slot] = m_vTop[slot - 1];
			slot--;
		}
		m_fTop[slot] = power;
		m_vTop[slot] = point;
	}

	//------------------------------------------------------------------------------------------------
	float ExcessAt(int index)
	{
		return Math.Max(0, vector.Distance(Sites[index], m_vA) + vector.Distance(Sites[index], m_vB) - m_fDirect);
	}
#endif

	//------------------------------------------------------------------------------------------------
	// RMS delay spread of the direct ray and the resolved terrain returns only.
	// The direct ray is at zero excess delay. Its power fraction is 10^(-gain/10).
	float Spread(float gain)
	{
		if (!Current || m_fSum <= 0 || gain <= 0)
			return 0;
		float scale = (1 - Math.Pow(10, -0.1 * gain)) / m_fSum;
		float mean = m_fFirst * scale;
		return Math.Sqrt(Math.Max(0, m_fSecond * scale - mean * mean)) / GRAY_LinkReport.LIGHT;
	}

	//------------------------------------------------------------------------------------------------
	// Ground image at one end of a mountain path. Power, relative
	// to a single ray. Use the terminal's actual height above the
	// local surface and the same Fresnel coefficient as aircraft lobes.
	static float Launch(float sine, float wave, float height, int water, bool horizontal, GRAY_VerticalCut cut = null, float band = 0)
	{
		float real, imaginary;
		GRAY_RadioRealism.Mirror(sine, wave, water, real, imaginary, horizontal);
		float phase = 2 * Math.PI2 * height * sine / wave;
		float c = Math.Cos(phase);
		float s = Math.Sin(phase);
		float inPhase = real * c + imaginary * s;
		float y = imaginary * c - real * s;
		if (cut && !horizontal)
		{
			// The slope is above the terminal. The ground image leaves
			// below it. Apply each signed field before summing waves.
			float run = Math.Sqrt(Math.Max(0, 1 - sine * sine));
			float main = cut.At(band, run, sine);
			float reflected = cut.At(band, run, -sine);
			float combined = main + reflected * inPhase;
			return combined * combined + reflected * reflected * y * y;
		}
		float x = 1 + inPhase;
		float power = x * x + y * y;
		// A vertical whip has cos^2(elevation) power in this leg.
		// A horizontal whip has no recorded azimuth. Use broadside
		// here as for HH on the direct and specular paths.
		if (!horizontal)
			power *= Math.Max(0, 1 - sine * sine);
		return power;
	}

	//------------------------------------------------------------------------------------------------
	protected float Ground(BaseWorld world, float x, float z)
	{
		return Math.Max(world.GetSurfaceY(x, z), m_fSea);
	}

	//------------------------------------------------------------------------------------------------
	// Walk outward from the lit end. The nearer end always does the lighting, so each
	// slope counts once and swapping the ends gives the same answer.
	protected void Ray(BaseWorld world, vector from, vector to, int bearing, bool reverse = false)
	{
		float angle = (bearing + 0.5) * Math.PI2 / BEARINGS;
		float ux = Math.Cos(angle);
		float uz = Math.Sin(angle);
		// Past the perpendicular bisector the other end owns every remaining
		// slope on this bearing. Keep one ring of slack and the exact tie check.
		float dx = to[0] - from[0];
		float dz = to[2] - from[2];
		float toward = dx * ux + dz * uz;
		float reach = REACH;
		if (toward > 0)
			reach = Math.Min(reach, (dx * dx + dz * dz) / (2 * toward) + RING);
		float higher = Math.Max(from[1], to[1]);
		float horizon = -float.MAX;
		float sea, forest, city, meadow;
		for (float r = RING; r < reach; r += RING)
		{
			float x = from[0] + ux * r;
			float z = from[2] + uz * r;
			if (x < m_vLow[0] + 30 || z < m_vLow[2] + 30 || x > m_vHigh[0] - 30 || z > m_vHigh[2] - 30)
				return;
			float y = Math.Max(world.GetSurfaceY(x, z), m_fSea);
			// This upslope search requires both rays to climb. A point above
			// the near antenna can still hide a farther slope, so keep its rise.
			if (y <= from[1])
				continue;

			float rise = (y - from[1]) / r;
			bool seen = rise > horizon - 0.5 / r;
			horizon = Math.Max(horizon, rise);
			if (!seen || r <= NEAREST || y <= higher)
				continue;
			float bx = to[0] - x;
			float bz = to[2] - z;
			float flat = Math.Sqrt(bx * bx + bz * bz);
			if (flat < r)
				continue;
			float sx = (Ground(world, x + 12, z) - Ground(world, x - 12, z)) / 24;
			float sz = (Ground(world, x, z + 12) - Ground(world, x, z - 12)) / 24;
			float size = Math.Sqrt(1 + sx * sx + sz * sz);
			if (size * STEEP <= 1)
				continue;
			float ay = from[1] - y;
			float by = to[1] - y;
			float near = Math.Sqrt(r * r + ay * ay);
			float far = Math.Sqrt(flat * flat + by * by);
			float lit = (sx * ux * r + ay + sz * uz * r) / (size * near);
			float seenBy = (by - sx * bx - sz * bz) / (size * far);
			if (lit <= 0 || seenBy <= 0)
				continue;
			if (!Clear(world, x, y, z, bx, by, bz))
				continue;
			if (m_Sound)
				m_Sound.GetMapValuesAtPos(Vector(x, y, z), sea, forest, city, meadow);
			if (m_Groves)
				m_Groves.Read(x, z, forest, city);
			float give = Math.Lerp(BARE, WOODED, Math.Clamp(forest * 2, 0, 1));
			float sineA = -ay / near;
			float sineB = -by / far;
			if (reverse)
			{
				sineA = -by / far;
				sineB = -ay / near;
			}
			float one = Launch(sineA, m_fWave, m_fHeightA, m_iWaterA, m_bFlatA, m_CutA, m_fBandA);
			float two = Launch(sineB, m_fWave, m_fHeightB, m_iWaterB, m_bFlatB, m_CutB, m_fBandB);
			float area = r * RING * Math.PI2 / BEARINGS * size;
			float power = give * area * lit * seenBy * one * two / (near * near * far * far);
#ifdef ENABLE_DIAG
			if (power > m_fTop[DETAILS - 1])
				Rank(power, Vector(x, y, z));
#endif
			m_fSum += power;
			float extra = Math.Max(0, near + far - m_fDirect);
			m_fFirst += power * extra;
			m_fSecond += power * extra * extra;
			m_iSlopes++;
			m_fWoods += forest;
			if (power > m_fBestPower)
			{
				m_fBestPower = power;
				m_vBest = Vector(x, y, z);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool Clear(BaseWorld world, float x, float y, float z, float dx, float dy, float dz)
	{
		for (int i = 0; i < CHECKS; i++)
		{
			float t = 0.03 + 0.94 * i / (CHECKS - 1);
			float spare = 0.5;
			if (t < 0.06)
				spare = 2;
			if (Ground(world, x + dx * t, z + dz * t) > y + dy * t + spare)
				return false;
		}
		return true;
	}
}

// Listener-side effects on top of the terrain model. Mission policy controls
// small-scale fading and ground reflection. The mountain search stays diagnostic.
class GRAY_RadioRealism
{
	static bool Fading = true;
	static bool Bounces;
#ifdef ENABLE_DIAG
	// Zero follows the replicated policy, including for late joiners.
	protected static int s_iFlutterMode;
	protected static int s_iGroundMode;
#endif
	static bool Noises = true;
	// Waves come in mirrored pairs, so swapping the ends gives the same fade.
	static const int PAIRS = 6;
	static const float DEEPEST = -30;
	// Gameplay tuning in dB. The wave model still runs at full depth.
	static const float FLUTTER_LIMIT = 0.5;
	static const float FLUTTER_HALF = 3;
	float RawFade;
	// Every effect's size in dB, worked out even while its switch is off in the panel.
	float Fade;
	float Bounce;
	float Lobe;
	float Noise;
	// Strength of the steady signal over the scattered one, in dB.
	float Steady;
	float Town;
	ref GRAY_RadioBounce Echo;
	// Soaked ground and leaves.
	float Air;
	// Rise in the noise floor from rain.
	float Static;
	// Lightning right now, in dBm.
	float Pulse = GRAY_RadioStatic.NONE;
	ref GRAY_RadioStatic Ear;
	// Enabled effects only. Power leaves out fading and noise, for comparing two callers.
	float Power;
	float Total;
	protected vector m_vHeard;
	protected float m_fHeardMHz;
	protected float m_fLocalNoise;
	protected int m_iHeardModel;
	protected float m_fHeardLoss;
	protected int m_iTownWait = -1;
	// Two horizontal directions and one excess distance per mirrored pair.
	protected static const int WAVE_VALUES = PAIRS * 5;
	protected static float s_aWave[WAVE_VALUES];
	protected static bool s_bWavesReady;
	protected vector m_vFadeTx, m_vFadeRx;
	protected float m_fFadeMHz, m_fFadeSteady;
#ifdef ENABLE_DIAG
	float FittedAt;
#endif
	protected bool m_bGroundReady;
	protected bool m_bTxFlat, m_bRxFlat;
	ref GRAY_GroundRay Ground;

	//------------------------------------------------------------------------------------------------
	static bool FullFlutter()
	{
#ifdef ENABLE_DIAG
		if (s_iFlutterMode != 0)
			return s_iFlutterMode == 2;
#endif
		return GRAY_Features.Enabled(GRAY_Features.REALISTIC_RADIO_FADING);
	}

	//------------------------------------------------------------------------------------------------
	static bool GroundReflection()
	{
#ifdef ENABLE_DIAG
		if (s_iGroundMode != 0)
			return s_iGroundMode == 2;
#endif
		return GRAY_Features.Enabled(GRAY_Features.RADIO_GROUND_REFLECTION);
	}

	//------------------------------------------------------------------------------------------------
	static bool Any()
	{
		return Fading || Bounces || Noises || GRAY_RadioSky.Weather || GRAY_RadioSky.Storms || GroundReflection();
	}
#ifdef ENABLE_DIAG
	//------------------------------------------------------------------------------------------------
	static void FlutterSwitch()
	{
		s_iFlutterMode = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REAL_FADE);
		Fading = s_iFlutterMode != 1;
	}

	//------------------------------------------------------------------------------------------------
	static void Switches()
	{
		FlutterSwitch();
		Bounces = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_REAL_BOUNCE);
		s_iGroundMode = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REAL_LOBE);
		Noises = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REAL_NOISE) == 0;
		GRAY_RadioSky.Weather = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REAL_WEATHER) == 0;
		GRAY_RadioSky.Storms = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REAL_STORM) == 0;
		GRAY_RadioSky.Preset = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REAL_SKY);
	}
#endif

	//------------------------------------------------------------------------------------------------
	// Only the plane is fixed between terrain updates. The reflected
	// voltage follows the antenna positions on the voice control clock.
	void InvalidateGround()
	{
		m_bGroundReady = false;
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		InvalidateGround();
		Ground = null;
		RawFade = 0;
		Fade = 0;
		Bounce = 0;
		Lobe = 0;
		Noise = 0;
		Air = 0;
		Static = 0;
		Pulse = GRAY_RadioStatic.NONE;
		Power = 0;
		Total = 0;
		Echo = null;
		Ear = null;
		m_fHeardMHz = 0;
		m_fFadeMHz = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Everything is worked out for the panel. Live calls ask only for what is switched on.
	void Advance(BaseWorld world, GRAY_FieldLink link, vector tx, vector rx, bool everything, int rays = 8)
	{
		AdvanceWithPolicy(world, link, tx, rx, GroundReflection(), Fading && !FullFlutter(), everything, rays);
	}

	//------------------------------------------------------------------------------------------------
	// All active links on a receiver share the switches for this control only.
	void AdvanceWithPolicy(BaseWorld world, GRAY_FieldLink link, vector tx, vector rx, bool reflection, bool reduced, bool everything = false, int rays = 8)
	{
		Power = 0;
		Total = 0;
		Pulse = GRAY_RadioStatic.NONE;
		if (!link.Ready)
			return;
		float mhz = link.KHz * 0.001;
		Bounce = 0;
		Noise = 0;
		Air = 0;
		Static = 0;
		if (!reflection && !everything)
		{
			Lobe = 0;
			Ground = null;
			InvalidateGround();
		}
		else
		{
			if (!m_bGroundReady || m_bTxFlat != (link.TxFit < 0) || m_bRxFlat != (link.RxFit < 0))
			{
				m_bTxFlat = link.TxFit < 0;
				m_bRxFlat = link.RxFit < 0;
				if (!Ground && (everything || link.Path.IsClear()))
					Ground = new GRAY_GroundRay();
				if (Ground)
					Ground.Solve(link.Path, m_bTxFlat, m_bRxFlat, link.TxCut, link.RxCut);
#ifdef ENABLE_DIAG
				FittedAt = link.Surveyed;
#endif
				m_bGroundReady = true;
			}
			Lobe = 0;
			if (Ground)
			{
				Ground.Track(link.Path, tx, rx);
				Lobe = Ground.Value;
			}
		}
		if (GRAY_RadioSky.Weather || everything)
			Air = link.Path.Soak(mhz, GRAY_RadioSky.Wet);
		float direct = link.ReceivedDbm;
		if (GRAY_RadioSky.Weather)
			direct += Air;
		if (reflection)
			direct += Lobe;
		if (Bounces || everything)
		{
			if (!Echo)
				Echo = new GRAY_RadioBounce();
			Echo.Work(world, link, rays);
			if (Echo.Current && Echo.Loss < GRAY_RadioBounce.NONE)
			{
				// A reflection can bypass the ridge, but still has to reach both antennas.
				float echo = GRAY_RadioHardware.PowerDbm(link.PowerMW) + link.Antennas - Echo.Loss - link.BuildingLoss;
				// Preserve the terminal mismatch once. A sloping ray does
				// not have the direct ray's elevation angle.
				if ((link.TxFit < 0) != (link.RxFit < 0))
					echo -= link.ElevationLoss;
				if (link.Path.UseSite)
					echo -= link.Path.Woods + link.Path.Town + link.Path.Submerged;
				Bounce = 10 * Math.Log10(1 + Math.Pow(10, Math.Clamp((echo - direct) * 0.1, -9, 9)));
			}
		}
		if (Fading || everything)
		{
			Steady = SteadyOf(link);
			if (Bounces && Bounce > 0)
				Steady = Math.Min(Steady, -10 * Math.Log10(Math.Pow(10, Bounce * 0.1) - 0.999));
			if (m_fFadeMHz != mhz || m_fFadeSteady != Steady || vector.DistanceSq(tx, m_vFadeTx) > 0 || vector.DistanceSq(rx, m_vFadeRx) > 0)
			{
				m_vFadeTx = tx;
				m_vFadeRx = rx;
				m_fFadeMHz = mhz;
				m_fFadeSteady = Steady;
				RawFade = FadeAt(tx, rx, mhz, Steady);
			}
		}
		else
		{
			m_fFadeMHz = 0;
			RawFade = 0;
		}

		if (Noises || everything)
		{
			if (mhz != m_fHeardMHz || link.RxModel != m_iHeardModel || link.RxLoss != m_fHeardLoss
				|| vector.DistanceSq(rx, m_vHeard) > 100 || (m_iTownWait >= 0 && GRAY_RadioGroves.Ready(m_iTownWait)))
			{
				m_vHeard = rx;
				m_fHeardMHz = mhz;
				m_iHeardModel = link.RxModel;
				m_fHeardLoss = link.RxLoss;
				Town = TownAt(world, rx, m_iTownWait);
				m_fLocalNoise = NoiseOf(mhz, Town, link.RxModel, link.RxLoss);
			}
			Noise = m_fLocalNoise;
		}
		if (GRAY_RadioSky.Storms || everything)
		{
			if (!Ear)
				Ear = new GRAY_RadioStatic();
			Ear.Listen(mhz, rx, link.RxMount);
			float added = Ear.Added(link.RxLoss);
			if (added > 0)
			{
				float quiet = Usual(mhz, link.RxModel, link.RxRack, link.RxLoss);
				if (Noises)
					quiet += Noise;
				Static = Rise(quiet, added);
			}
			if (GRAY_RadioSky.Storms)
				Pulse = Ear.Heard(link.RxModel, link.RxLoss);
		}
		if (GRAY_RadioSky.Weather)
			Power += Air;
		if (reflection)
			Power += Lobe;
		if (Bounces)
			Power += Bounce;
		Total = Power;
		if (Noises)
			Total -= Noise;
		if (GRAY_RadioSky.Storms)
			Total -= Static;

		// Reapply even at rest. Noise and the receiver can change at a fixed position.
		Fade = 0;
		if (Fading)
		{
			Fade = RawFade;
			if (reduced)
				Fade = LimitedFade(RawFade, link.ReceivedDbm + Total - link.Squelch());
			Total += Fade;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Preserve the independent power of the optional hillside returns
	// when the direct-plus-ground level changes under them.
	protected float BounceAt(float value)
	{
		if (!Bounces || Bounce <= 0)
			return Bounce;
		float extra = Math.Pow(10, Bounce * 0.1) - 1;
		return 10 * Math.Log10(1 + extra * Math.Pow(10, (Lobe - value) * 0.1));
	}

	//------------------------------------------------------------------------------------------------
	// Relative to the confirmed ground return at the same instant. In
	// reduced flutter mode the fade itself depends on the gate margin.
	float ProjectionDelta(GRAY_FieldLink link)
	{
		return ProjectionWithPolicy(link, Fading && !FullFlutter());
	}

	//------------------------------------------------------------------------------------------------
	float ProjectionWithPolicy(GRAY_FieldLink link, bool reduced)
	{
		float change = Lobe - Ground.Confirmed;
		if (Bounces)
			change += Bounce - BounceAt(Ground.Confirmed);
		if (!reduced || RawFade == 0)
			return change;
		float dry = link.ReceivedDbm + Total - Fade - change - link.Squelch();
		return change + Fade - LimitedFade(RawFade, dry);
	}

	//------------------------------------------------------------------------------------------------
	// A background relay can move on a silent push-to-talk. Refresh
	// just the ground term and the effects that depend on it when
	// an event arrives between measurements.
	void ApplyGround(GRAY_FieldLink link, float value)
	{
		float change = value - Lobe;
		if (Bounces)
		{
			float next = BounceAt(value);
			change += next - Bounce;
			Bounce = next;
		}
		Lobe = value;
		Power += change;
		Total += change - Fade;
		Fade = AppliedFade(RawFade, link.ReceivedDbm + Total - link.Squelch());
		Total += Fade;
	}

	//------------------------------------------------------------------------------------------------
	// Reduced mode preserves the locations and signs of fades. Within 1 dB
	// of squelch it spends at most half the remaining margin on either side.
	static float AppliedFade(float raw, float margin)
	{
		if (!Fading)
			return 0;
		if (FullFlutter())
			return raw;
		return LimitedFade(raw, margin);
	}

	//------------------------------------------------------------------------------------------------
	protected static float LimitedFade(float raw, float margin)
	{
		float depth = Math.Min(FLUTTER_LIMIT, 0.5 * Math.AbsFloat(margin));
		return depth * raw / (FLUTTER_HALF + Math.AbsFloat(raw));
	}

	//------------------------------------------------------------------------------------------------
	// Noise floor in ordinary countryside, in dB over thermal noise.
	static float Usual(float mhz, int model, bool rack, float loss = -100)
	{
		if (loss < GRAY_Antenna.MIN_LOSS)
			loss = GRAY_Antenna.Loss(GRAY_RadioKit.Aerial(0, model, rack), mhz, rack);
		return Floor(mhz, 67.2 - 27.7 * Math.Log10(mhz), model, loss);
	}

	//------------------------------------------------------------------------------------------------
	// What extra noise power does to a floor given in dB.
	static float Rise(float quiet, float added)
	{
		return 10 * Math.Log10(Math.Max(0.1, 1 + added / Math.Pow(10, quiet * 0.1)));
	}

	//------------------------------------------------------------------------------------------------
	// An open path is mostly one steady wave. Behind hills, woods and walls the signal arrives
	// from many sides. Game tuning. No measurement backs these numbers.
	protected static float SteadyOf(GRAY_FieldLink link)
	{
		float blocked = link.TerrainLoss;
		if (link.Path.UseSite)
		{
			// Smooth-ground cancellation is coherent. Only additional obstructions
			// belong in the diffuse scattering estimate, including over open water.
			blocked = link.Path.RidgeLoss + link.Path.Woods + link.Path.Town + link.Path.Submerged;
		}
		return Math.Clamp(12 - 0.6 * (Math.Max(blocked, 0) + link.BuildingLoss), -10, 12);
	}

	//------------------------------------------------------------------------------------------------
	// Many weak waves crossing one steady wave make a pattern that is fixed in the world, with
	// dips about half a wavelength apart. Standing still holds the level. Moving runs through it.
	// The typical level stays at zero, since the terrain model already predicts that.
	static float FadeAt(vector tx, vector rx, float mhz, float steady)
	{
		if (!s_bWavesReady)
		{
			RandomGenerator dice = new RandomGenerator();
			dice.SetSeed(46);
			for (int i = 0; i < WAVE_VALUES; i += 5)
			{
				// Directions are fixed for the lifetime of the wave pattern.
				float angle = dice.RandFloatXY(0, Math.PI2);
				s_aWave[i] = Math.Cos(angle);
				s_aWave[i + 1] = Math.Sin(angle);
				angle = dice.RandFloatXY(0, Math.PI2);
				s_aWave[i + 2] = Math.Cos(angle);
				s_aWave[i + 3] = Math.Sin(angle);
				// Extra distance travelled. It makes the pattern change with frequency.
				s_aWave[i + 4] = dice.RandFloatXY(50, 600);
			}
			s_bWavesReady = true;
		}
		float k = Math.PI2 * mhz / GRAY_RadioPath.LIGHT;
		float strong = Math.Pow(10, steady * 0.1);
		float main = Math.Sqrt(strong / (strong + 1));
		float weak = Math.Sqrt(1 / ((strong + 1) * 2 * PAIRS));
		// Aircraft and vertical separation change the direct ray. The diffuse
		// directions still represent scatterers spread around the horizon.
		float phase = -k * vector.Distance(tx, rx);
		float real = main * Math.Cos(phase);
		float imaginary = main * Math.Sin(phase);
		for (int i = 0; i < WAVE_VALUES; i += 5)
		{
			float ax = s_aWave[i];
			float az = s_aWave[i + 1];
			float bx = s_aWave[i + 2];
			float bz = s_aWave[i + 3];
			float extra = s_aWave[i + 4];
			// Sum mirrored paths as a pair. Near a null even the order of rounded
			// world-coordinate products can otherwise change the answer on reversal.
			float forward = k * ((rx[0] * ax + rx[2] * az) + (tx[0] * bx + tx[2] * bz) + extra);
			float reverse = k * ((rx[0] * bx + rx[2] * bz) + (tx[0] * ax + tx[2] * az) + extra);
			real += weak * (Math.Cos(forward) + Math.Cos(reverse));
			imaginary += weak * (Math.Sin(forward) + Math.Sin(reverse));
		}
		float level = 10 * Math.Log10(Math.Max(real * real + imaginary * imaginary, 0.000001));
		return Math.Max(DEEPEST, level + 1.6 / (strong + 1));
	}

	//------------------------------------------------------------------------------------------------
#ifdef ENABLE_DIAG
	// The diffuse model has no fitted impact points. Expose its actual
	// directions as phase relative to its own steady wave, on demand.
	float ScatterAngle(int index)
	{
		if (!s_bWavesReady || m_fFadeMHz <= 0 || index < 0 || index >= 2 * PAIRS)
			return 0;
		int start = (index / 2) * 5;
		int a = start + (index % 2) * 2;
		int b = 2 * start + 2 - a;
		float k = Math.PI2 * m_fFadeMHz / GRAY_LinkReport.LIGHT;
		float first = m_vFadeRx[0] * s_aWave[a] + m_vFadeRx[2] * s_aWave[a + 1];
		float last = m_vFadeTx[0] * s_aWave[b] + m_vFadeTx[2] * s_aWave[b + 1];
		float phase = k * (first + last + s_aWave[start + 4]);
		float direct = -k * vector.Distance(m_vFadeTx, m_vFadeRx);
		float x = Math.Cos(phase) * Math.Cos(direct) + Math.Sin(phase) * Math.Sin(direct);
		float y = Math.Sin(phase) * Math.Cos(direct) - Math.Cos(phase) * Math.Sin(direct);
		return Math.Atan2(y, x) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
#endif
	// Fresnel reflection by land, sea or fresh water. Vertical by default.
	static void Mirror(float sine, float wave, int water, out float real, out float imaginary, bool horizontal = false)
	{
		float permittivity = GRAY_RadioPath.SOIL_EPS;
		float conductivity = GRAY_RadioPath.SOIL_SIGMA;
		if (water == 1)
		{
			permittivity = GRAY_RadioPath.SEA_EPS;
			conductivity = GRAY_RadioPath.SEA_SIGMA;
		}
		else if (water == 2)
		{
			permittivity = GRAY_RadioPath.LAKE_EPS;
			conductivity = GRAY_RadioPath.LAKE_SIGMA;
		}
		float loss = GRAY_RadioPath.LOSS_FACTOR * wave * conductivity;
		float a = permittivity - 1 + sine * sine;
		float size = Math.Sqrt(a * a + loss * loss);
		float rootReal = Math.Sqrt((size + a) * 0.5);
		// Product of the two components is -loss / 2. Avoid subtracting
		// nearly equal floats for fresh water at high frequencies.
		float rootImaginary = -loss / (2 * rootReal);
		if (horizontal)
		{
			permittivity = 1;
			loss = 0;
		}
		float topReal = permittivity * sine - rootReal;
		float topImaginary = -loss * sine - rootImaginary;
		float baseReal = permittivity * sine + rootReal;
		float baseImaginary = -loss * sine + rootImaginary;
		float square = baseReal * baseReal + baseImaginary * baseImaginary;
		real = (topReal * baseReal + topImaginary * baseImaginary) / square;
		imaginary = (topImaginary * baseReal - topReal * baseImaginary) / square;
	}

	//------------------------------------------------------------------------------------------------
	// Average town density here and 100 m around.
	static float TownAt(BaseWorld world, vector at, out int waitFor = -1)
	{
		waitFor = -1;
		ChimeraWorld chimera = ChimeraWorld.CastFrom(world);
		if (!chimera)
			return 0;
		SoundWorld sound = chimera.GetSoundWorld();
		GRAY_RadioGroves groves = GRAY_RadioGroves.Get(world, sound);
		if (groves)
			groves.Missing = false;
		float sum;
		for (int i = 0; i < 9; i++)
		{
			vector spot = at;
			if (i > 0)
			{
				spot[0] = spot[0] + 100 * Math.Cos(i * Math.PI * 0.25);
				spot[2] = spot[2] + 100 * Math.Sin(i * Math.PI * 0.25);
			}
			float sea, forest, city, meadow;
			if (sound)
				sound.GetMapValuesAtPos(spot, sea, forest, city, meadow);
			if (groves)
				groves.Read(spot[0], spot[2], forest, city);
			sum += city;
		}
		if (groves && groves.Missing)
			waitFor = groves.Pending();
		return sum / 9;
	}

	//------------------------------------------------------------------------------------------------
	// Extra receiver noise over ordinary countryside, from the man-made and galactic medians in
	// ITU-R P.372. Which density counts as which kind of place is a guess.
	static float NoiseOf(float mhz, float town, int model, float loss)
	{
		float decade = Math.Log10(mhz);
		float quiet = 53.6 - 28.6 * decade;
		float rural = 67.2 - 27.7 * decade;
		float homes = 72.5 - 27.7 * decade;
		float city = 76.8 - 27.7 * decade;
		float outside;
		if (town < 0.1)
			outside = Math.Lerp(quiet, rural, town * 10);
		else if (town < 0.3)
			outside = Math.Lerp(rural, homes, (town - 0.1) * 5);
		else
			outside = Math.Lerp(homes, city, Math.Min(1, (town - 0.3) * 5));
		return Floor(mhz, outside, model, loss) - Floor(mhz, rural, model, loss);
	}

	//------------------------------------------------------------------------------------------------
	protected static float Floor(float mhz, float outside, int model, float whip)
	{
		// A short whip hides outside noise as much as it hides the call.
		float own = GRAY_RadioHardware.Figure(model);
		float sky = 52 - 23 * Math.Log10(mhz);
		return 10 * Math.Log10(Math.Pow(10, own * 0.1) + Math.Pow(10, (outside - whip) * 0.1) + Math.Pow(10, (sky - whip) * 0.1));
	}

	//------------------------------------------------------------------------------------------------
	// Signal for the listening preview. A weak call behind a hill while driving at 54 km/h.
	static float Drive(int age)
	{
		float raw = FadeAt("0 0 0", Vector(3000 + age * 0.015, 0, 800), 46, 0);
		return GRAY_FieldLink.Analog(GRAY_FieldLink.ReferenceSquelch() + 3 + AppliedFade(raw, 3));
	}
}
#ifdef ENABLE_DIAG
// Runs the prototypes on a pinned or virtual sender, so one person can compare them.
class GRAY_RadioRealismProbe
{
	static const int PANEL = 12;
	static const int HISTORY = 120;
	ref GRAY_FieldLink Link = new GRAY_FieldLink();
	protected ref GRAY_FieldLink Other = new GRAY_FieldLink();
	// What the curve of the Earth does to this link, in dB.
	float Curvature;
	float Base[HISTORY];
	float Level[HISTORY];
	// Negative for no impulse. Zero marks a pulse the carrier suppressed.
	float Hit[HISTORY];
	int Cursor;
	int Samples;
	protected float m_fNext;
	protected float m_fMeasure;
	protected int m_iAxes;

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioRealismProbe()
	{
		Link.TxModel = GRAY_RadioHardware.PRC68;
		Link.RxModel = GRAY_RadioHardware.PRC68;
		Other.TxModel = GRAY_RadioHardware.PRC68;
		Other.RxModel = GRAY_RadioHardware.PRC68;
	}

	//------------------------------------------------------------------------------------------------
	// Store each sample relative to its own threshold, even as the floor moves.
	void Record()
	{
		Base[Cursor] = Link.ReceivedDbm - Link.Squelch();
		Level[Cursor] = Link.Reception.OpenMargin;
		Hit[Cursor] = -1;
		if (Link.Real.Pulse > GRAY_RadioStatic.NONE)
			Hit[Cursor] = Link.PulseStrength();
		Cursor = (Cursor + 1) % HISTORY;
		Samples = Math.Min(Samples + 1, HISTORY);
	}

	//------------------------------------------------------------------------------------------------
	// Antenna heights follow the panel's own path. True when there is something new to draw.
	bool Update(BaseWorld world, vector tx, vector rx, GRAY_RadioPath panel, float mhz, float now, bool groundOnly = false)
	{
		if (now < m_fNext)
			return false;
		m_fNext = now + 50;
		GRAY_RadioRealism.Switches();
		GRAY_RadioSky.Update(world, rx);
		tx[1] = panel.Source[1];
		// The ray pages own this comparison. Preserve the issued aerial
		// and output, and never write the real dial or a live field link.
		int axes;
		if (groundOnly)
			axes = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_PROBE_AXES);
		if (axes != m_iAxes)
		{
			int fit = GRAY_RadioKit.Pack(GRAY_RadioKit.Power(0, Link.TxModel), GRAY_RadioKit.Aerial(0, Link.TxModel, false));
			Link.TxFit = GRAY_RadioKit.Lay(fit, (axes & 1) != 0);
			Link.RxFit = GRAY_RadioKit.Lay(fit, (axes & 2) != 0);
			m_iAxes = axes;
			Samples = 0;
			m_fMeasure = 0;
		}
		int khz = Math.Round(mhz * 1000);
		if (now >= m_fMeasure || Link.KHz != khz)
		{
			m_fMeasure = now + 200;
			if (Link.KHz != khz)
				Samples = 0;
			Link.KHz = khz;
			Link.Surveyed = now;
			Link.Limit = GRAY_RadioDiagnostics.Limit();
			Link.Evaluate(world, tx, rx, 0, GRAY_RadioDiagnostics.RxHeight(), 0, false);
			if (!groundOnly)
				CompareEarth(world, tx, rx);
		}
		rx[1] = rx[1] + GRAY_RadioDiagnostics.RxHeight();
		Link.Real.Advance(world, Link, tx, rx, !groundOnly, 16);
		Link.Reception.Take(Link, tx, rx, now);
		Record();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void CompareEarth(BaseWorld world, vector tx, vector rx)
	{
		Other.Limit = Link.Limit;
		// The same link on a flat or curved Earth, whichever is not in use.
		Other.KHz = Link.KHz;
		bool curved = GRAY_RadioPath.Curved;
		GRAY_RadioPath.Curved = !curved;
		Other.Evaluate(world, tx, rx, 0, GRAY_RadioDiagnostics.RxHeight(), 0, false);
		GRAY_RadioPath.Curved = curved;
		Curvature = Link.ReceivedDbm - Other.ReceivedDbm;
		if (!curved)
			Curvature = -Curvature;
	}
}
#endif

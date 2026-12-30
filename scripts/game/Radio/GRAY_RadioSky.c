// One lightning strike from the game's own weather, with its flashes in seconds.
class GRAY_RadioStrike
{
	vector At;
	float Began;
	// Preserve the 50 ms minimum pulse envelope for short flashes.
	static const float MIN_SECONDS = 0.05;
	protected ref array<float> m_aStart = {};
	protected ref array<float> m_aEnd = {};
	protected float m_fLast;

	//------------------------------------------------------------------------------------------------
	void AddFlash(float offset, float seconds)
	{
		float until = offset + Math.Max(seconds, MIN_SECONDS);
		m_aStart.Insert(offset);
		m_aEnd.Insert(until);
		m_fLast = Math.Max(m_fLast, until);
	}

	//------------------------------------------------------------------------------------------------
	bool Expired(float now)
	{
		return now < Began || (now - Began) * 0.001 >= m_fLast;
	}

	//------------------------------------------------------------------------------------------------
	bool Flashing(float now)
	{
		float age = (now - Began) * 0.001;
		if (age < 0 || age >= m_fLast)
			return false;
		for (int i = 0; i < m_aStart.Count(); i++)
		{
			if (age >= m_aStart[i] && age < m_aEnd[i])
				return true;
		}
		return false;
	}
}

// The game already spawns and replicates every strike, on any map with a storm.
modded class SCR_LightningComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnFlashesRpl()
	{
		int first = m_iCurFlashIndex;
		super.OnFlashesRpl();
		if (m_iCurFlashIndex <= first || m_iCurFlashIndex > m_aFlashesStartTime.Count() || m_iCurFlashIndex > m_aFlashesDuration.Count())
			return;
		GRAY_RadioStrike strike = new GRAY_RadioStrike();
		strike.At = GetOwner().GetOrigin();
		strike.Began = System.GetTickCount();
		for (int i = first; i < m_iCurFlashIndex; i++)
			strike.AddFlash(m_aFlashesStartTime[i] - m_aFlashesStartTime[first], m_aFlashesDuration[i]);
		GRAY_RadioSky.Struck(GetOwner().GetWorld(), strike);
	}
}

// Weather as the radio needs it, read from the game about once a second.
// See RADIO-EXPERIMENTS.md#weather-and-lightning.
class GRAY_RadioSky
{
	static bool Weather = true;
	static bool Storms = true;
	// Test skies, in menu order. 0 follows the game.
	static const int GAME = 0;
	static const int STORM = 1;
	static const int NIGHT = 2;
	static int Preset;

	static float Rain;
	static float Wet;
	static float Overcast;
	static float Fog;
	static float Wind;
	static float Hour;
	// Hours since sunset at night, or -1 by day.
	static float Dark;
	static bool Found;
	static bool Thunder;
	// Server clock in seconds.
	static float Clock;
	static int Strikes;
	static ref array<ref GRAY_RadioStrike> Bolts = {};
	protected static float s_fNext;
	protected static float s_fThunder = -10000000;
	protected static BaseWorld s_World;
	protected static ref GRAY_DistantFlash s_Distant;
	protected static ref LocalWeatherSituation s_Local;

	//------------------------------------------------------------------------------------------------
	// A lightning callback can precede the first call in this world.
	protected static void Enter(BaseWorld world)
	{
		if (world == s_World)
			return;
		s_World = world;
		s_fNext = 0;
		s_fThunder = -10000000;
		Strikes = 0;
		Bolts.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static void Struck(BaseWorld world, GRAY_RadioStrike strike)
	{
		Enter(world);
		Strikes++;
		s_fThunder = strike.Began;
		if (Bolts.Count() >= 8)
			Bolts.RemoveOrdered(0);
		Bolts.Insert(strike);
	}

	//------------------------------------------------------------------------------------------------
	static void Update(BaseWorld world, vector at)
	{
		float now = System.GetTickCount();
		ChimeraWorld chimera = ChimeraWorld.CastFrom(world);
		if (!chimera)
			return;
		WorldTimestamp zero;
		Clock = chimera.GetServerTimestamp().DiffSeconds(zero);
		Enter(world);
		if (now < s_fNext && now > s_fNext - 2000)
			return;
		s_fNext = now + 1000;
		// Keep the ten-minute storm clock independent of the short flash lists.
		for (int i = Bolts.Count() - 1; i >= 0; i--)
		{
			if (Bolts[i].Expired(now))
				Bolts.RemoveOrdered(i);
		}
		Read(chimera, at);
		Pretend();
		Thunder = Thunder || (now >= s_fThunder && now - s_fThunder < 600000);
		if (Weather)
			GRAY_RadioPath.Bend = Air();
		else
			GRAY_RadioPath.Bend = GRAY_RadioPath.ORDINARY;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Read(ChimeraWorld world, vector at)
	{
		Rain = 0;
		Wet = 0;
		Overcast = 0.5;
		Fog = 0;
		Wind = 3;
		Hour = 12;
		Dark = -1;
		Thunder = false;
		TimeAndWeatherManagerEntity manager = world.GetTimeAndWeatherManager();
		Found = manager != null;
		if (!manager)
			return;
		Rain = Math.Clamp(manager.GetRainIntensity(), 0, 1);
		Wet = Math.Clamp(manager.GetCurrentWetness(), 0, 1);
		Fog = Math.Clamp(manager.GetFogAmount(), 0, 1);
		Wind = manager.GetWindSpeed();
		Hour = manager.GetTimeOfTheDay();
		if (!s_Local)
			s_Local = new LocalWeatherSituation();
		if (manager.TryGetCompleteLocalWeather(s_Local, 0, at))
			Overcast = Math.Clamp(s_Local.GetOvercast(), 0, 1);
		float rise, sunset;
		if (manager.GetSunriseHour(rise) && manager.GetSunsetHour(sunset) && (Hour < rise || Hour > sunset))
		{
			Dark = Hour - sunset;
			if (Dark < 0)
				Dark += 24;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Swap in a test sky for this listener. The game's weather is left alone.
	protected static void Pretend()
	{
		if (Preset == GAME)
			return;
		Rain = 0;
		Wet = 0;
		Fog = 0;
		Overcast = 0.1;
		Wind = 1;
		Dark = -1;
		Hour = 13;
		if (Preset == STORM)
		{
			Rain = 1;
			Wet = 1;
			Overcast = 1;
			Wind = 9;
			Thunder = true;
		}
		else
		{
			Hour = 3;
			Dark = 6;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Radius factor of the bent ray. Clear calm nights and fog lay warm air over cold, which
	// bends it further round the Earth. Hot clear afternoons bend it a little less. The 4/3
	// middle is standard. The spread around it is a guess.
	static float Air()
	{
		float calm = (1 - Overcast) * Math.Clamp(1 - Wind / 6, 0, 1) * (1 - Rain);
		float bend = GRAY_RadioPath.ORDINARY + 0.4 * Fog;
		if (Dark >= 0)
			bend += 0.9 * calm * Math.Clamp(Dark / 2, 0, 1);
		else if (Hour > 11 && Hour < 17)
			bend -= 0.08 * (1 - Overcast);
		// Whole steps, so a slow drift does not redo every link each second.
		return Math.Round(bend * 20) / 20;
	}

	//------------------------------------------------------------------------------------------------
	// Simulated distant activity only. Actual local lightning uses the
	// game's replicated flashes. The server clock keeps receivers in sync.
	static float Elsewhere()
	{
		if (!Thunder)
			return 0;
		if (!s_Distant)
			s_Distant = new GRAY_DistantFlash();
		return s_Distant.At(Clock);
	}
}

// One distant flash, sampled once per time window and reused across all
// receivers. Negative ground flashes in Saba et al. (2006) had 3.8 strokes
// on average, 20% singles, 61 ms geometric and 83 ms arithmetic mean gaps.
class GRAY_DistantFlash
{
	// The storm's rate and distance span are scenario assumptions.
	static const float WINDOW = 5;
	static const float MEAN_SPACING = 10;
	static const float NEAR_M = 8000;
	static const float FAR_M = 60000;
	static const int MAX_STROKES = 20;
	static const float MEAN_STROKES = 3.8;
	static const float MULTIPLE = 0.8;
	static const float GEOMETRIC_MS = 61;
	static const float MEAN_MS = 83;

	protected ref RandomGenerator m_Dice = new RandomGenerator();
	protected int m_iSlot = -1;
	protected float m_aStart[MAX_STROKES];
	protected int m_iCount;
	protected float m_fFirst;
	protected float m_fEnd;
	protected float m_fMetres;

	//------------------------------------------------------------------------------------------------
	protected void Sample(int slot)
	{
		m_iSlot = slot;
		m_iCount = 0;
		// Linear seeds made the engine alternate active and silent windows
		// 89% of the time. Keep the upper bits so the next 65,536 slots differ.
		int epoch = slot & 0x3FFF0000;
		m_Dice.SetSeed(1 + epoch + GRAY_RadioSeed.Mix(slot));
		m_Dice.RandFloat01();
		if (m_Dice.RandFloat01() >= WINDOW / MEAN_SPACING)
			return;
		m_fMetres = m_Dice.RandFloatXY(NEAR_M, FAR_M);
		m_iCount = 1;
		m_aStart[0] = 0;
		float more = MULTIPLE;
		float seconds;
		float sigma = Math.Sqrt(2 * Math.Log(MEAN_MS / GEOMETRIC_MS));
		while (m_iCount < MAX_STROKES && m_Dice.RandFloat01() < more)
		{
			// A lognormal interval with both measured means. Convert
			// a pair of uniform draws to a standard normal first.
			float u = Math.Max(0.000001, m_Dice.RandFloat01());
			float normal = Math.Sqrt(-2 * Math.Log(u)) * Math.Cos(Math.PI2 * m_Dice.RandFloat01());
			float next = seconds + GEOMETRIC_MS * 0.001 * Math.Pow(2.71828183, sigma * normal);
			if (next + GRAY_RadioStrike.MIN_SECONDS > WINDOW)
				break;
			seconds = next;
			m_aStart[m_iCount] = seconds;
			m_iCount++;
			// Conditional geometric tail chosen to preserve the mean.
			more = 1 - MULTIPLE / (MEAN_STROKES - 1);
		}
		float duration = seconds + GRAY_RadioStrike.MIN_SECONDS;
		m_fFirst = m_Dice.RandFloat01() * (WINDOW - duration);
		m_fEnd = m_fFirst + duration;
	}

	//------------------------------------------------------------------------------------------------
	float At(float clock)
	{
		int slot = Math.Floor(clock / WINDOW);
		if (slot != m_iSlot)
			Sample(slot);
		float within = clock - slot * WINDOW;
		if (!m_iCount || within < m_fFirst || within >= m_fEnd)
			return 0;
		float age = within - m_fFirst;
		for (int i = 0; i < m_iCount; i++)
		{
			if (age < m_aStart[i])
				break;
			if (age < m_aStart[i] + GRAY_RadioStrike.MIN_SECONDS)
				return m_fMetres;
		}
		return 0;
	}
}

// Lightning and rain as one receiver hears them. Rain is in dB over thermal noise as P.372
// counts it, before the whip's own loss. Lightning is in dBm.
class GRAY_RadioStatic
{
	static const float NONE = -200;
	// Nagoya 48/78 MHz peak detector, reported field at 50 km. Treat
	// the receiver's IF width as its impulse bandwidth for a short pulse.
	static const float SURVEY_FIELD = 70;
	static const float SURVEY_METRES = 50000;
	static const float SURVEY_KHZ = 200;
	// P.525-5 eq. 9, dBuV/m and MHz to dBm at an isotropic terminal.
	static const float FIELD_TO_DBM = -77.2;
	// Close bolts fall outside the survey. Bound the inverse-distance law.
	static const float CLOSEST_METRES = 500;
	// Gameplay estimates for rain noise over kTB at maximum intensity.
	static const float RAIN_DB = 20;
	static const float AIRFRAME_EXTRA_DB = 15;
	static const float AIRFRAME_START_MPS = 30;
	static const float AIRFRAME_FULL_MPS = 70;
	static const int SAMPLE_MS = 250;
	float Drops = NONE;
	float Crash = NONE;
	protected IEntity m_Mount;
	protected float m_fNext;
	protected float m_fSpeed;
	protected vector m_vEar;

	//------------------------------------------------------------------------------------------------
	void Listen(float mhz, vector ear, IEntity mount = null)
	{
		Drops = NONE;
		Crash = NONE;
		m_vEar = ear;
		float now = System.GetTickCount();
		if (GRAY_RadioSky.Rain > 0)
		{
			float speed;
			if (mount)
			{
				// Only an antenna on an actual aircraft gets the speed term.
				// A moving boat, truck or handset can be just as fast.
				if (mount != m_Mount || now >= m_fNext || now < m_fNext - SAMPLE_MS)
				{
					m_Mount = mount;
					m_fNext = now + SAMPLE_MS;
					m_fSpeed = AircraftSpeed(mount);
				}
				speed = m_fSpeed;
			}
			Drops = Precipitation(GRAY_RadioSky.Rain, speed);
		}
		Storm(now, mhz);
	}

	//------------------------------------------------------------------------------------------------
	static float AircraftSpeed(IEntity mount)
	{
		if (!mount || !mount.FindComponent(VehicleHelicopterSimulation))
			return 0;
		Physics physics = mount.GetPhysics();
		if (!physics)
			return 0;
		vector velocity = physics.GetVelocity();
		return velocity.Length();
	}

	//------------------------------------------------------------------------------------------------
	static float Precipitation(float rain, float speed)
	{
		if (rain <= 0)
			return NONE;
		float flying = Math.Clamp((speed - AIRFRAME_START_MPS) / (AIRFRAME_FULL_MPS - AIRFRAME_START_MPS), 0, 1);
		return RAIN_DB + AIRFRAME_EXTRA_DB * flying + 10 * Math.Log10(rain);
	}

	//------------------------------------------------------------------------------------------------
	// Isotropic received peak at the survey bandwidth. Antenna and
	// receiver bandwidth enter once, after choosing the strongest flash.
	static float Crackle(float metres, float mhz)
	{
		float distance = Math.Max(metres, CLOSEST_METRES);
		return SURVEY_FIELD + FIELD_TO_DBM + 20 * Math.Log10(SURVEY_METRES / (distance * mhz));
	}

	//------------------------------------------------------------------------------------------------
	protected void Storm(float now, float mhz)
	{
		foreach (GRAY_RadioStrike bolt : GRAY_RadioSky.Bolts)
		{
			if (bolt.Flashing(now))
				Crash = Math.Max(Crash, Crackle(vector.Distance(m_vEar, bolt.At), mhz));
		}
		float far = GRAY_RadioSky.Elsewhere();
		if (far > 0)
			Crash = Math.Max(Crash, Crackle(far, mhz));
	}

	//------------------------------------------------------------------------------------------------
	// A short impulse's peak voltage scales with IF bandwidth. Its
	// power therefore uses 20 log10, unlike the continuous noise floor.
	float Heard(int model, float loss)
	{
		if (Crash <= NONE)
			return NONE;
		return Crash - loss + 20 * Math.Log10(GRAY_RadioHardware.BAND[model] / SURVEY_KHZ);
	}

	//------------------------------------------------------------------------------------------------
	// Rain noise power reaching the set, over thermal noise.
	float Added(float whip)
	{
		if (Drops <= NONE)
			return 0;
		return Math.Pow(10, (Drops - whip) * 0.1);
	}

	//------------------------------------------------------------------------------------------------
	// How hard a pulse hits a call, 0 to 1. FM ignores pulses well under the signal.
	static float Hit(float pulse, float signal)
	{
		return Math.Clamp((pulse - signal + 6) / 20, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	// Two strikes for the listening preview, one near and one far.
	static float Rumble(int age)
	{
		if (age > 450 && age < 900 && (age / 25) % 5 < 3)
			return 1;
		if (age > 1400 && age < 1700 && (age / 25) % 4 < 2)
			return 0.4;
		return 0;
	}
}

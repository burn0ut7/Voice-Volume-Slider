// One lightning strike from the game's own weather, with its flashes in seconds.
class GRAY_RadioStrike
{
	vector At;
	float Began;
	ref array<float> Flash = {};
	ref array<float> Length = {};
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
		{
			strike.Flash.Insert(m_aFlashesStartTime[i] - m_aFlashesStartTime[first]);
			strike.Length.Insert(m_aFlashesDuration[i]);
		}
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
	protected static ref RandomGenerator s_Dice = new RandomGenerator();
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
		Read(chimera, at);
		Pretend();
		Thunder = Thunder || now - s_fThunder < 600000;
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
	// The same number between 0 and 1 for everyone, from a slot of server time.
	static float Roll(int slot, int salt)
	{
		s_Dice.SetSeed((slot % 100000) * 7919 + salt * 1299709 + 17);
		s_Dice.RandFloat01();
		return s_Dice.RandFloat01();
	}

	//------------------------------------------------------------------------------------------------
	// Metres to a strike elsewhere in the storm if one is flashing now, or 0. About one every ten
	// seconds, 8 to 60 km out, drawn from the shared server clock so everyone hears the same ones.
	static float Elsewhere()
	{
		if (!Thunder)
			return 0;
		int slot = Math.Floor(Clock / 5);
		if (Roll(slot, 0) < 0.5)
			return 0;
		float length = 0.15 + 0.65 * Roll(slot, 1);
		float age = Clock - slot * 5.0 - Roll(slot, 2) * (5 - length);
		// Several strokes with gaps between them.
		if (age < 0 || age > length || Math.Repeat(age, 0.12) > 0.07)
			return 0;
		return 8000 + 52000 * Roll(slot, 3);
	}
}

// Lightning and rain as one receiver hears them. Rain is in dB over thermal noise as P.372
// counts it, before the whip's own loss. Lightning is in dBm.
class GRAY_RadioStatic
{
	static const float NONE = -200;
	static const float WHIP_LOSS = 14;
	float Drops = NONE;
	float Crash = NONE;
	protected vector m_vWas;
	protected float m_fWas;
	protected float m_fSpeed;
	protected vector m_vEar;

	//------------------------------------------------------------------------------------------------
	void Listen(float mhz, vector ear)
	{
		Drops = NONE;
		Crash = NONE;
		m_vEar = ear;
		float now = System.GetTickCount();
		if (m_fWas > 0 && now - m_fWas >= 250)
			m_fSpeed = vector.Distance(ear, m_vWas) * 1000 / (now - m_fWas);
		if (m_fWas <= 0 || now - m_fWas >= 250)
		{
			// A teleport is not a flight.
			if (m_fSpeed > 350)
				m_fSpeed = 0;
			m_vWas = ear;
			m_fWas = now;
		}
		Storm(now, mhz);
	}

	//------------------------------------------------------------------------------------------------
	// Lightning is heard as crackle. A 48 MHz survey in Nagoya measured about 70 dB over 1 uV/m
	// in 200 kHz at 50 km, falling with distance. In a 25 kHz radio on a short whip that is -73 dBm.
	static float Crackle(float metres, float mhz)
	{
		return -73 + 20 * Math.Log10(50000 / Math.Max(metres, 500)) - 20 * Math.Log10(mhz / 48);
	}

	//------------------------------------------------------------------------------------------------
	protected void Storm(float now, float mhz)
	{
		foreach (GRAY_RadioStrike bolt : GRAY_RadioSky.Bolts)
		{
			float age = (now - bolt.Began) * 0.001;
			for (int i = 0; i < bolt.Flash.Count(); i++)
			{
				if (age >= bolt.Flash[i] && age < bolt.Flash[i] + Math.Max(bolt.Length[i], 0.05))
					Crash = Math.Max(Crash, Crackle(vector.Distance(m_vEar, bolt.At), mhz));
			}
		}
		float far = GRAY_RadioSky.Elsewhere();
		if (far > 0)
			Crash = Math.Max(Crash, Crackle(far, mhz));
		// Charged rain on the whip, and far more of it on aircraft. Both sizes are guesses.
		if (GRAY_RadioSky.Rain > 0.02)
		{
			float flying = Math.Clamp((m_fSpeed - 30) / 40, 0, 1);
			Drops = 20 + 15 * flying + 10 * Math.Log10(GRAY_RadioSky.Rain);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Lightning as this receiver gets it. Crackle() describes a 25 kHz set on a 14 dB whip.
	float Heard(int model, bool rack)
	{
		if (Crash <= NONE)
			return NONE;
		return Crash + WHIP_LOSS - GRAY_RadioHardware.Whip(model, rack) + 10 * Math.Log10(GRAY_RadioHardware.BAND[model] / 25);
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

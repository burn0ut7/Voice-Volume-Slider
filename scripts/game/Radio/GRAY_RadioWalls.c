// Loss into a building, from the real walls and ceilings around a point. Rays leave in all upward
// directions and add up what each surface lets through and soaks up. What a wall turns back stays inside
// and tries again, so only soaked up power is lost. Sources and limits are in RADIO-EXPERIMENTS.md#walls.
//
// A place is worked out once, a few rays at a time, and shared by everyone near it. Outdoors costs nothing.
class GRAY_RadioWalls
{
	// Rays per place, and how many of them one visit may trace.
	static const int RAYS = 32;
	static const int BATCH = 8;
	// Side and height of one place in metres.
	static const float CELL = 2;
	static const float STOREY = 2.5;
	// A destroyed wall is noticed after this many milliseconds.
	static const int LIFE = 30000;
	static const int PLACES = 256;
	static const float REACH = 40;
	// Sheet metal stops everything. A share this small is of no use to a receiver.
	static const float OPAQUE = 0.0001;
	// Step past one wall before looking for the next, in metres.
	static const float SKIP = 0.5;

	protected static ref map<string, ref GRAY_RadioWalls> s_mPlaces = new map<string, ref GRAY_RadioWalls>();
	protected static int s_iBatchTick;
	// Counters for the cost check.
	static int Traces;
	static int Batches;

	protected int m_iMade;
	protected int m_iRays;
	protected float m_fPower;
	protected float m_fSoak;

	//------------------------------------------------------------------------------------------------
	static float Loss(BaseWorld world, vector at, float mhz)
	{
		int now = System.GetTickCount();
		// Wall losses change slowly with frequency.
		string key = string.Format("%1 %2 %3 %4", Math.Floor(at[0] / CELL), Math.Floor(at[1] / STOREY), Math.Floor(at[2] / CELL), Math.Round(mhz / 8));
		GRAY_RadioWalls place = s_mPlaces.Get(key);
		if (!place || now - place.m_iMade > LIFE || now < place.m_iMade)
		{
			if (s_mPlaces.Count() >= PLACES)
				s_mPlaces.Clear();
			place = new GRAY_RadioWalls();
			place.m_iMade = now;
			s_mPlaces.Set(key, place);
		}
		// A new place needs an answer now. Finish the others one batch at a time.
		if (place.m_iRays == 0 || (place.m_iRays < RAYS && now - s_iBatchTick >= 25))
		{
			s_iBatchTick = now;
			place.Look(world, at, mhz);
		}
		// Power entering equals power leaking back out plus power soaked up. The floor soaks up as
		// much as the open ground outside does, so with no walls at all this is zero.
		float way = place.m_fPower / place.m_iRays;
		float soak = place.m_fSoak / place.m_iRays;
		float floor = Soil(mhz);
		return 10 * Math.Log10((way + soak + floor) / (way * (1 + floor)));
	}

	//------------------------------------------------------------------------------------------------
	static void Forget()
	{
		s_mPlaces.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void Look(BaseWorld world, vector at, float mhz)
	{
		Batches++;
		TraceParam ray = new TraceParam();
		ray.Flags = TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		for (int i = 0; i < BATCH; i++)
		{
			// Golden angle steps keep every batch spread around the whole circle, at four heights.
			int step = m_iRays;
			float up = (step - step / 4 * 4) * 0.25;
			float flat = Math.Sqrt(1 - up * up);
			vector way = Vector(Math.Cos(step * 2.399963) * flat, up, Math.Sin(step * 2.399963) * flat);
			float gone = 0;
			// Share of the wave still going, and the share lost as heat.
			float left = 1;
			float took = 0;
			while (gone < REACH && left > OPAQUE)
			{
				ray.Start = at + way * gone;
				ray.End = at + way * REACH;
				ray.SurfaceProps = null;
				Traces++;
				float hit = world.TraceMove(ray, Solid);
				if (hit >= 1)
					break;
				GameMaterial skin = ray.SurfaceProps;
				if (skin)
				{
					// Steel turns the wave back before the wall around it can soak up much.
					float soak;
					left *= Math.Pow(10, -Surface(skin.GetName(), mhz, soak) * 0.1);
					float part = left * (1 - Math.Pow(10, -soak * 0.1));
					took += part;
					left -= part;
				}
				gone += hit * (REACH - gone) + SKIP;
			}
			m_fPower += Math.Max(left, OPAQUE);
			m_fSoak += took;
			m_iRays++;
		}
	}

	//------------------------------------------------------------------------------------------------
	// People, vehicles and loose things are too small to stop a 6 m wave.
	protected bool Solid(notnull IEntity hit, vector start = "0 0 0", vector dir = "0 0 0")
	{
		return GRAY_RadioCover.House(hit) != null;
	}

	//------------------------------------------------------------------------------------------------
	// What one crossing costs in dB, by the game's own surface material. Returns the part turned back.
	// soak is the part turned into heat.
	static float Surface(string name, float mhz, out float soak)
	{
		soak = 0;
		name.ToLower();
		if (name.Contains("metal"))
			return 40;
		if (name.Contains("concrete") || name.Contains("asphalt"))
		{
			soak = Slab(mhz, 5.24, 0.0462, 0.7822, 0.2);
			return Mesh(mhz, 0.25, 0.012);
		}
		if (name.Contains("brick") || name.Contains("stone") || name.Contains("ceramic"))
			soak = Slab(mhz, 3.91, 0.0238, 0.16, 0.3);
		else if (name.Contains("soil") || name.Contains("dirt") || name.Contains("grass"))
			soak = Slab(mhz, GRAY_RadioPath.SOIL_EPS, GRAY_RadioPath.SOIL_SIGMA, 0, 1);
		else if (name.Contains("wood"))
			soak = Slab(mhz, 1.99, 0.0047, 1.0718, 0.1);
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	// Share of a wave that average ground soaks up, from its reflection straight down.
	static float Soil(float mhz)
	{
		// Relative complex permittivity at normal incidence. Here the
		// conversion is 1/(2π ε0 × 10^6) for MHz, with σ in S/m.
		float lossy = 17975.1 * GRAY_RadioPath.SOIL_SIGMA / mhz;
		float size = Math.Sqrt(GRAY_RadioPath.SOIL_EPS * GRAY_RadioPath.SOIL_EPS + lossy * lossy);
		float re = Math.Sqrt((size + GRAY_RadioPath.SOIL_EPS) * 0.5);
		float im = Math.Sqrt((size - GRAY_RadioPath.SOIL_EPS) * 0.5);
		return 1 - ((re - 1) * (re - 1) + im * im) / ((re + 1) * (re + 1) + im * im);
	}

	//------------------------------------------------------------------------------------------------
	// Absorption in a slab, from permittivity and conductivity (ITU-R P.2040). Thickness in metres.
	protected static float Slab(float mhz, float permittivity, float c, float d, float thickness)
	{
		return 1636 * c * Math.Pow(mhz * 0.001, d) / Math.Sqrt(permittivity) * thickness;
	}

	//------------------------------------------------------------------------------------------------
	// A square grid of steel bars much finer than the wave. Bar spacing and width in metres.
	protected static float Mesh(float mhz, float gap, float bar)
	{
		float open = 2 * gap * mhz / GRAY_RadioPath.LIGHT * Math.Log(gap / (Math.PI * bar));
		return 10 * Math.Log10(1 + 1 / (open * open));
	}
}

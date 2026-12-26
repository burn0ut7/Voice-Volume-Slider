// Loss into a building, from the real walls and ceilings around a point. Rays leave in all upward
// directions and add up what each surface costs. A 6 m wave gets in by whichever side is easiest, so
// the rays are averaged as power. Sources and limits are in RADIO-EXPERIMENTS.md#walls.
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
	// Sheet metal stops everything. The receiver could not use what is left past this many dB.
	static const float OPAQUE = 40;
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
		return -10 * Math.Log10(place.m_fPower / place.m_iRays);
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
			float loss = 0;
			while (gone < REACH && loss < OPAQUE)
			{
				ray.Start = at + way * gone;
				ray.End = at + way * REACH;
				ray.SurfaceProps = null;
				Traces++;
				float part = world.TraceMove(ray, Solid);
				if (part >= 1)
					break;
				GameMaterial skin = ray.SurfaceProps;
				if (skin)
					loss += Surface(skin.GetName(), mhz);
				gone += part * (REACH - gone) + SKIP;
			}
			m_fPower += Math.Pow(10, -Math.Min(loss, OPAQUE) * 0.1);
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
	// Loss of one crossing in dB, by the game's own surface material.
	static float Surface(string name, float mhz)
	{
		name.ToLower();
		if (name.Contains("metal"))
			return OPAQUE;
		if (name.Contains("concrete") || name.Contains("asphalt"))
			return Slab(mhz, 5.24, 0.0462, 0.7822, 0.2) + Mesh(mhz, 0.25, 0.012);
		if (name.Contains("brick") || name.Contains("stone") || name.Contains("ceramic"))
			return Slab(mhz, 3.91, 0.0238, 0.16, 0.3);
		if (name.Contains("soil") || name.Contains("dirt") || name.Contains("grass"))
			return Slab(mhz, 15, 0.005, 0, 1);
		if (name.Contains("wood"))
			return Slab(mhz, 1.99, 0.0047, 1.0718, 0.1);
		return 0;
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
		float open = 2 * gap * mhz / 299.792458 * Math.Log(gap / (Math.PI * bar));
		return 10 * Math.Log10(1 + 1 / (open * open));
	}
}

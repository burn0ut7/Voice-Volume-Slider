// Woods and towns for maps whose engine density map lacks them, which some modded
// terrain does. A sample of real trees and buildings decides, so no map needs
// preparation. Where the map falls short, the ground near a signal path is counted a
// few cells per frame and remembered. Other maps only pay for the sample.
class GRAY_RadioGroves
{
	static const float CELL = 50;
	static const int HALF = 1024;
	// Full-size trees within 25 m where the engine map starts to show woods and where it
	// reads full. Fitted to Everon, Ruha, Zarichne and Mogadishu.
	static const float FEW = 20;
	static const float MANY = 52;
	static const float TALL = 5;
	// Building footprint within 25 m, in square metres, per unit of town density.
	static const float BUILT = 2000;
	static const float TOWN_CAP = 0.5;
	static const int SAMPLE = 30;
	// Share of the counted density the map must show. Good maps show 0.75 or more of their
	// woods and poor ones under 0.4. Towns are small, so their sample is rougher.
	static const float WOODS_TRUST = 0.6;
	static const float TOWN_TRUST = 0.25;
	static const int PER_FRAME = 6;
	// Waiting paths resample this often while a long queue is counted.
	static const int BATCH = 120;
	static const int MAX_QUEUE = 4096;
	// Paths that crossed uncounted ground resample when this changes.
	static int Settled;
	protected static ref GRAY_RadioGroves s_Instance;
	protected BaseWorld m_World;
	protected ref map<int, float> m_mWoods = new map<int, float>();
	protected ref map<int, float> m_mTown = new map<int, float>();
	protected ref array<int> m_aQueue = {};
	protected int m_iNext;
	protected int m_iBatch;
	protected int m_iTrees;
	protected float m_fBuilt;
	protected string m_sSample;
	bool Woods;
	bool Town;
	// Set when Read meets uncounted ground.
	bool Missing;

	//------------------------------------------------------------------------------------------------
	// Null when the engine's map can be used as it is.
	static GRAY_RadioGroves Get(BaseWorld world, SoundWorld sound)
	{
		if (!s_Instance || s_Instance.m_World != world)
		{
			s_Instance = new GRAY_RadioGroves();
			s_Instance.m_World = world;
			s_Instance.Judge(sound);
		}
		if (s_Instance.Woods || s_Instance.Town)
			return s_Instance;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static string State()
	{
		if (!s_Instance)
			return "not sampled";
		return string.Format("woods=%1 town=%2 cells=%3 queued=%4 %5", s_Instance.Woods, s_Instance.Town, s_Instance.m_mWoods.Count(), s_Instance.m_aQueue.Count() - s_Instance.m_iNext, s_Instance.m_sSample);
	}

	//------------------------------------------------------------------------------------------------
	// Once per world. The points are fixed, so server and clients agree.
	protected void Judge(SoundWorld sound)
	{
		int began = System.GetTickCount();
		vector mins, maxs, at;
		m_World.GetBoundBox(mins, maxs);
		bool ocean = m_World.IsOcean();
		float level = m_World.GetOceanBaseHeight();
		float sea, forest, city, meadow;
		float mapWoods, mapTown, realWoods, realTown;
		for (int x = 0; x < SAMPLE; x++)
		{
			for (int z = 0; z < SAMPLE; z++)
			{
				at[0] = mins[0] + (maxs[0] - mins[0]) * (x + 0.5) / SAMPLE;
				at[2] = mins[2] + (maxs[2] - mins[2]) * (z + 0.5) / SAMPLE;
				at[1] = m_World.GetSurfaceY(at[0], at[2]);
				if (ocean && at[1] < level)
					continue;
				CountAt(at);
				realWoods += WoodsOf(m_iTrees);
				realTown += TownOf(m_fBuilt);
				if (!sound)
					continue;
				sound.GetMapValuesAtPos(at, sea, forest, city, meadow);
				mapWoods += forest;
				mapTown += city;
			}
		}
		Woods = mapWoods < realWoods * WOODS_TRUST;
		Town = mapTown < realTown * TOWN_TRUST;
		m_sSample = string.Format("map woods=%1 town=%2 counted woods=%3 town=%4 ms=%5", mapWoods, mapTown, realWoods, realTown, System.GetTickCount(began));
	}

	//------------------------------------------------------------------------------------------------
	protected static float WoodsOf(int trees)
	{
		return Math.Clamp((trees - FEW) / (MANY - FEW), 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static float TownOf(float built)
	{
		return Math.Min(built / BUILT, TOWN_CAP);
	}

	//------------------------------------------------------------------------------------------------
	// Replaces whichever density the map lacks. Uncounted ground reads clear and is queued.
	void Read(float x, float z, inout float forest, inout float city)
	{
		int column = Math.ClampInt(Math.Floor(x / CELL) + HALF, 0, 2047);
		int row = Math.ClampInt(Math.Floor(z / CELL) + HALF, 0, 2047);
		int key = column * 2048 + row;
		float woods;
		// Minus one marks a queued cell.
		if (!m_mWoods.Find(key, woods))
		{
			woods = -1;
			if (m_aQueue.Count() < MAX_QUEUE)
			{
				m_mWoods.Set(key, -1);
				m_aQueue.Insert(key);
				if (m_aQueue.Count() == 1)
					GetGame().GetCallqueue().CallLater(Work, 0, false);
			}
		}
		float town;
		if (woods < 0)
		{
			Missing = true;
			woods = 0;
		}
		else
		{
			town = m_mTown.Get(key);
		}
		if (Woods)
			forest = woods;
		if (Town)
			city = town;
	}

	//------------------------------------------------------------------------------------------------
	protected void Work()
	{
		if (s_Instance != this || GetGame().GetWorld() != m_World)
			return;
		for (int i = 0; i < PER_FRAME && m_iNext < m_aQueue.Count(); i++)
		{
			int key = m_aQueue[m_iNext];
			m_iNext++;
			m_iBatch++;
			int column = key / 2048;
			int row = key - column * 2048;
			vector middle = Vector((column - HALF + 0.5) * CELL, 0, (row - HALF + 0.5) * CELL);
			middle[1] = m_World.GetSurfaceY(middle[0], middle[2]);
			CountAt(middle);
			m_mTown.Set(key, TownOf(m_fBuilt));
			m_mWoods.Set(key, WoodsOf(m_iTrees));
		}
		bool done = m_iNext >= m_aQueue.Count();
		if (done || m_iBatch >= BATCH)
		{
			m_iBatch = 0;
			Settled++;
		}
		if (!done)
		{
			GetGame().GetCallqueue().CallLater(Work, 0, false);
			return;
		}
		m_aQueue.Clear();
		m_iNext = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void CountAt(vector at)
	{
		m_iTrees = 0;
		m_fBuilt = 0;
		m_World.QueryEntitiesBySphere(at, 25, CountOne, null, EQueryEntitiesFlags.STATIC);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CountOne(IEntity e)
	{
		if (e.IsInherited(Tree))
		{
			vector mins, maxs;
			e.GetBounds(mins, maxs);
			if (maxs[1] - mins[1] > TALL)
				m_iTrees++;
		}
		else if (e.IsInherited(Building))
		{
			m_fBuilt += GRAY_RadioRubble.Footprint(e);
		}
		return true;
	}
}

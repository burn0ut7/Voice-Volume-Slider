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
	// One callback at a time. Stop at the next millisecond clock tick, or
	// after twelve points even when the map is very cheap to read.
	static const int PER_FRAME = 12;
	static const int MAX_QUEUE = 1024;
	static const int MAX_CELLS = 8192;
	protected static ref GRAY_RadioGroves s_Instance;
	protected BaseWorld m_World;
	protected SoundWorld m_Sound;
	protected ref map<int, float> m_mWoods = new map<int, float>();
	protected ref map<int, float> m_mTown = new map<int, float>();
	protected ref array<int> m_aCache = {};
	protected ref array<int> m_aQueue = {};
	protected int m_iNext;
	protected int m_iCounted;
	protected int m_iSurvey;
	protected int m_iTrees;
	protected float m_fBuilt;
	protected vector m_vMin;
	protected vector m_vMax;
	protected float m_fSea;
	protected float m_fMapWoods, m_fMapTown, m_fRealWoods, m_fRealTown;
	protected string m_sSample;
	bool Woods;
	bool Town;
	bool Missing;

	//------------------------------------------------------------------------------------------------
	// A dedicated server never listens. Let clients use the native densities
	// immediately while checking this world in small, asynchronous slices.
	static GRAY_RadioGroves Get(BaseWorld world, SoundWorld sound)
	{
		if (RplSession.Mode() == RplMode.Dedicated)
			return null;
		if (!s_Instance || s_Instance.m_World != world)
		{
			s_Instance = new GRAY_RadioGroves();
			s_Instance.m_World = world;
			s_Instance.m_Sound = sound;
			world.GetBoundBox(s_Instance.m_vMin, s_Instance.m_vMax);
			s_Instance.m_fSea = -float.MAX;
			if (world.IsOcean())
				s_Instance.m_fSea = world.GetOceanBaseHeight();
			GetGame().GetCallqueue().CallLater(s_Instance.Work, 1, false);
		}
		if (s_Instance.Woods || s_Instance.Town || s_Instance.m_iSurvey < SAMPLE * SAMPLE)
			return s_Instance;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static string State()
	{
		if (!s_Instance)
			return "not sampled";
		return string.Format("woods=%1 town=%2 cells=%3 queued=%4 counted=%5 survey=%6 %7", s_Instance.Woods, s_Instance.Town, s_Instance.m_aCache.Count(), s_Instance.m_aQueue.Count() - s_Instance.m_iNext, s_Instance.m_iCounted, s_Instance.m_iSurvey, s_Instance.m_sSample);
	}

	//------------------------------------------------------------------------------------------------
	// Mark the end of the work this path actually needs. New work behind
	// it cannot postpone a refresh. Zero means the initial survey.
	int Pending()
	{
		return m_iCounted + m_aQueue.Count() - m_iNext;
	}

	//------------------------------------------------------------------------------------------------
	static bool Ready(int waitFor)
	{
		return s_Instance && s_Instance.m_iSurvey >= SAMPLE * SAMPLE && s_Instance.m_iCounted >= waitFor;
	}

	//------------------------------------------------------------------------------------------------
	protected void Judge(int point)
	{
		int x = point / SAMPLE;
		int z = point % SAMPLE;
		vector at;
		at[0] = m_vMin[0] + (m_vMax[0] - m_vMin[0]) * (x + 0.5) / SAMPLE;
		at[2] = m_vMin[2] + (m_vMax[2] - m_vMin[2]) * (z + 0.5) / SAMPLE;
		at[1] = m_World.GetSurfaceY(at[0], at[2]);
		if (at[1] < m_fSea)
			return;
		CountAt(at);
		m_fRealWoods += WoodsOf(m_iTrees);
		m_fRealTown += TownOf(m_fBuilt);
		if (!m_Sound)
			return;
		float sea, forest, city, meadow;
		m_Sound.GetMapValuesAtPos(at, sea, forest, city, meadow);
		m_fMapWoods += forest;
		m_fMapTown += city;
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
		if (m_iSurvey < SAMPLE * SAMPLE)
		{
			Missing = true;
			return;
		}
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
					GetGame().GetCallqueue().CallLater(Work, 1, false);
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
		int began = System.GetTickCount();
		for (int i = 0; i < PER_FRAME; i++)
		{
			if (m_iSurvey < SAMPLE * SAMPLE)
			{
				Judge(m_iSurvey);
				m_iSurvey++;
				if (m_iSurvey == SAMPLE * SAMPLE)
				{
					Woods = m_fMapWoods < m_fRealWoods * WOODS_TRUST;
					Town = m_fMapTown < m_fRealTown * TOWN_TRUST;
					m_sSample = string.Format("map woods=%1 town=%2 counted woods=%3 town=%4", m_fMapWoods, m_fMapTown, m_fRealWoods, m_fRealTown);
					PrintFormat("GRAY radio cover: %1", State());
					return;
				}
			}
			else
			{
				if (m_iNext >= m_aQueue.Count())
					break;
				CountCell(m_aQueue[m_iNext]);
				m_iNext++;
			}
			if (System.GetTickCount(began) > 0)
				break;
		}
		if (m_iSurvey < SAMPLE * SAMPLE || m_iNext < m_aQueue.Count())
		{
			GetGame().GetCallqueue().CallLater(Work, 1, false);
			return;
		}
		m_aQueue.Clear();
		m_iNext = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void CountCell(int key)
	{
		int column = key / 2048;
		int row = key - column * 2048;
		vector middle = Vector((column - HALF + 0.5) * CELL, 0, (row - HALF + 0.5) * CELL);
		middle[1] = m_World.GetSurfaceY(middle[0], middle[2]);
		CountAt(middle);
		if (m_aCache.Count() == MAX_CELLS)
		{
			int slot = m_iCounted % MAX_CELLS;
			int old = m_aCache[slot];
			m_mWoods.Remove(old);
			m_mTown.Remove(old);
			m_aCache[slot] = key;
		}
		else
			m_aCache.Insert(key);
		m_mTown.Set(key, TownOf(m_fBuilt));
		m_mWoods.Set(key, WoodsOf(m_iTrees));
		m_iCounted++;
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

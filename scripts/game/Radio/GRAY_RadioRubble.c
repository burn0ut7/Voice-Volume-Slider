// The engine's town density map is baked and ignores destruction. The server
// compares what fell with what still stands nearby and replicates one percentage
// per affected cell. Works on any map without preparation. Nothing runs until a
// building falls. Everon's full-size trees have no damage state, so woods stay fixed.
class GRAY_RadioRubble
{
	static const float CELL = 32;
	static const float REACH = 40;
	// Modded terrain can start at negative coordinates. Covers 32 km each way from zero.
	static const int HALF = 1024;
	// Paths resample when this changes.
	static int Version;
	protected static ref map<int, float> s_Standing = new map<int, float>();

	//------------------------------------------------------------------------------------------------
	static int Key(float x, float z)
	{
		return Math.ClampInt(Math.Floor(x / CELL) + HALF, 0, 2047) * 2048 + Math.ClampInt(Math.Floor(z / CELL) + HALF, 0, 2047);
	}

	//------------------------------------------------------------------------------------------------
	static bool Any()
	{
		return !s_Standing.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	// Share of the original buildings still standing, 0 to 1.
	static float Standing(float x, float z)
	{
		float share;
		if (s_Standing.Find(Key(x, z), share))
			return share;
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	// Packed as key * 128 + percent.
	static void Load(notnull array<int> cells)
	{
		s_Standing.Clear();
		foreach (int cell : cells)
		{
			int key = cell / 128;
			int percent = cell - key * 128;
			s_Standing.Set(key, percent * 0.01);
		}
		Version++;
	}

	//------------------------------------------------------------------------------------------------
	// Ground area of anything big enough to matter. Fences, retaining walls and huts score zero.
	static float Footprint(IEntity building)
	{
		vector mins, maxs;
		building.GetBounds(mins, maxs);
		float width = maxs[0] - mins[0];
		float depth = maxs[2] - mins[2];
		if (maxs[1] - mins[1] < 2.5 || width < 3 || depth < 3)
			return 0;
		return width * depth;
	}
}

modded class SCR_DestructibleBuildingComponent
{
	override protected void GoToDestroyedState(bool immediate, bool spawnEffects = true)
	{
		bool fell = !m_bDestroyed && Replication.IsServer() && !SCR_Global.IsEditMode();
		IEntity owner = GetOwner();
		if (fell && owner)
		{
			SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
			if (mode)
				mode.GRAY_BuildingFell(owner);
		}
		super.GoToDestroyedState(immediate, spawnEffects);
	}
}

modded class SCR_BaseGameMode
{
	[RplProp(onRplName: "GRAY_LoadRubble")]
	protected ref array<int> m_aGRAYRubble = {};
	protected ref array<vector> m_aGRAYFallen = {};
	protected ref array<float> m_aGRAYFallenArea = {};
	protected ref array<IEntity> m_aGRAYFalling = {};
	protected ref array<IEntity> m_aGRAYNear;
	protected int m_iGRAYSettled;

	//------------------------------------------------------------------------------------------------
	// Clears the previous world's rubble and keeps anything a late joiner already received.
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (SCR_Global.IsEditMode())
			return;
		GRAY_LoadRubble();
		// Sampled while the world settles, not on the first transmission.
		GetGame().GetCallqueue().CallLater(GRAY_SampleGroves, 2000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_SampleGroves()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return;
		GRAY_RadioGroves.Get(world, world.GetSoundWorld());
		PrintFormat("GRAY radio cover: %1", GRAY_RadioGroves.State());
	}

	//------------------------------------------------------------------------------------------------
	string GRAY_RubbleState()
	{
		int sum;
		foreach (int cell : m_aGRAYRubble)
			sum += cell;
		return string.Format("cells=%1 sum=%2 version=%3", m_aGRAYRubble.Count(), sum, GRAY_RadioRubble.Version);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_LoadRubble()
	{
		GRAY_RadioRubble.Load(m_aGRAYRubble);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_BuildingFell(notnull IEntity building)
	{
		float area = GRAY_RadioRubble.Footprint(building);
		if (area <= 0)
			return;
		vector mins, maxs;
		building.GetWorldBounds(mins, maxs);
		m_aGRAYFallen.Insert((mins + maxs) * 0.5);
		m_aGRAYFallenArea.Insert(area);
		m_aGRAYFalling.Insert(building);
		// A barrage settles in one pass.
		if (m_aGRAYFallen.Count() == m_iGRAYSettled + 1)
			GetGame().GetCallqueue().CallLater(GRAY_SettleRubble, 1000, false);
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_NearBuilding(IEntity e)
	{
		if (e.IsInherited(Building) && !m_aGRAYFalling.Contains(e))
			m_aGRAYNear.Insert(e);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_SettleRubble()
	{
		if (SCR_BaseGameMode.GRAY_FeatureOwner() != this)
			return;
		ref set<int> cells = new set<int>();
		float cell = GRAY_RadioRubble.CELL;
		for (int i = m_iGRAYSettled; i < m_aGRAYFallen.Count(); i++)
		{
			for (int x = -1; x <= 1; x++)
			{
				for (int z = -1; z <= 1; z++)
					cells.Insert(GRAY_RadioRubble.Key(m_aGRAYFallen[i][0] + x * cell, m_aGRAYFallen[i][2] + z * cell));
			}
		}
		m_iGRAYSettled = m_aGRAYFallen.Count();
		float reach = GRAY_RadioRubble.REACH;
		vector mins, maxs;
		foreach (int key : cells)
		{
			// Separate integers: division inside a float expression keeps its fraction.
			int column = key / 2048;
			int row = key - column * 2048;
			vector middle = Vector((column - GRAY_RadioRubble.HALF + 0.5) * cell, 0, (row - GRAY_RadioRubble.HALF + 0.5) * cell);
			float fallen, standing;
			fallen = 0;
			standing = 0;
			for (int i = 0; i < m_aGRAYFallen.Count(); i++)
			{
				if (vector.DistanceXZ(m_aGRAYFallen[i], middle) <= reach)
					fallen += m_aGRAYFallenArea[i];
			}
			if (fallen <= 0)
				continue;
			middle[1] = GetWorld().GetSurfaceY(middle[0], middle[2]);
			m_aGRAYNear = {};
			GetWorld().QueryEntitiesBySphere(middle, reach + 20, GRAY_NearBuilding, null, EQueryEntitiesFlags.ALL);
			foreach (IEntity e : m_aGRAYNear)
			{
				e.GetWorldBounds(mins, maxs);
				if (vector.DistanceXZ((mins + maxs) * 0.5, middle) <= reach)
					standing += GRAY_RadioRubble.Footprint(e);
			}
			// Whole numbers only: a float cannot hold a packed cell exactly.
			int percent = Math.Round(100 * standing / (standing + fallen));
			int packed = key * 128 + percent;
			int at = -1;
			foreach (int i, int old : m_aGRAYRubble)
			{
				int oldKey = old / 128;
				if (oldKey == key)
					at = i;
			}
			if (at < 0)
				m_aGRAYRubble.Insert(packed);
			else
				m_aGRAYRubble[at] = packed;
		}
		m_aGRAYNear = null;
		GRAY_LoadRubble();
		Replication.BumpMe();
	}
}

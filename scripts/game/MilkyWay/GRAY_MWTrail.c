//! One local breadcrumb log per handset. GPS fixes are sampled from the
//! holder or an authorized contact. No position history is written to disk.
class GRAY_MWTrail
{
	static const int LIMIT = 128;
	int Key;
	int Owner;
	int Tint;
	string Name;
	string Start;
	bool Recording = true;
	bool Visible = true;
	float Metres;
	ref array<vector> Points = {};

	//------------------------------------------------------------------------------------------------
	bool Add(vector point)
	{
		if (!Recording)
			return false;
		if (!Points.IsEmpty())
		{
			float step = vector.DistanceXZ(Points[Points.Count() - 1], point);
			if (step < 3)
				return false;
			Metres += step;
		}
		Points.Insert(point);
		if (Points.Count() >= LIMIT)
			Recording = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Route(array<vector> result)
	{
		result.Clear();
		int count = Math.Min(Points.Count(), GRAY_MWMap.MAX_LEGS);
		for (int i; i < count; i++)
		{
			// Preserve both endpoints when a log is longer than a route.
			int sample = Math.Round(i * (Points.Count() - 1.0) / Math.Max(count - 1, 1));
			result.Insert(Points[sample]);
		}
	}
}

//! Additional field tools share the same device session, transport and OS.
class GRAY_MWFieldLog
{
	static const int MAX_LOGS = 12;
	protected int m_iNext;
	ref array<ref GRAY_MWTrail> Trails = {};
	GRAY_MWTrail Selected;

	//------------------------------------------------------------------------------------------------
	GRAY_MWTrail Recording(int owner)
	{
		foreach (GRAY_MWTrail path : Trails)
		{
			if (path.Recording && path.Owner == owner)
				return path;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	void Stop(int owner = -1)
	{
		foreach (GRAY_MWTrail path : Trails)
		{
			if (owner < 0 || owner == path.Owner)
				path.Recording = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	bool Start(int owner, string name, string time, int color, vector pos)
	{
		if (Trails.Count() >= MAX_LOGS)
			return false;
		Stop(owner);
		GRAY_MWTrail path = new GRAY_MWTrail();
		path.Key = ++m_iNext;
		path.Owner = owner;
		path.Name = name;
		path.Start = time;
		path.Tint = color;
		path.Add(pos);
		Trails.InsertAt(path, 0);
		Selected = path;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		Selected = null;
		Trails.Clear();
	}
}

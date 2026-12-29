//! Local presentation of the saved route. The game message format carries
//! geometry only. A received path gets fresh labels and no local remarks.
class GRAY_MWRoute
{
	string Name = "Route 1";
	string Remarks;
	int Shade;
	int Weight;
	ref array<int> Checks = {};

	//------------------------------------------------------------------------------------------------
	int Tint()
	{
		array<int> colors = {0xFFFFFFFF, 0xFFFFA52A, 0xFF24DCFB, 0xFF66FF64};
		return colors[Shade];
	}

	//------------------------------------------------------------------------------------------------
	string Label(int i, int count)
	{
		if (!i)
			return Name + " SP";
		if (i == count - 1)
			return "VDO";
		if (Checks.Contains(i))
			return "CP " + (i + 1).ToString(2);
		return (i + 1).ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	void Flip(array<vector> points)
	{
		int last = points.Count() - 1;
		for (int i; i < points.Count() / 2; i++)
		{
			vector previous = points[i];
			points[i] = points[last - i];
			points[last - i] = previous;
		}
		for (int j; j < Checks.Count(); j++)
			Checks[j] = last - Checks[j];
	}
}

//! RT-1523F control outlines measured on the exported LOD0. In the radio
//! frame X points to the operator's left, Y up, Z out of the face plate.
//! Millimetre tables are converted only when a control is built.
class GRAY_ASIPContours
{
	protected static void Cylinder(GRAY_PanelSolid shape, vector axis, array<vector> profile, int corners = 6)
	{
		shape.Begin(corners);
		foreach (vector sample : profile)
		{
			float radius = sample[1] * 0.001;
			shape.Ring(axis + Vector(0, 0, sample[0] * 0.001), Vector(radius, 0, 0), Vector(0, radius, 0));
		}
		shape.End();
	}

	static GRAY_PanelSolid Socket()
	{
		GRAY_PanelSolid shape = new GRAY_PanelSolid();
		Cylinder(shape, "0.04601 0.01462 0", {"4.18 10.54 0","6.32 10.54 0","6.45 9.85 0","10.14 9.85 0","13.43 9.08 0","13.65 8.48 0","21.42 8.48 0"});
		return shape;
	}

	protected static void Round(GRAY_PanelSolid shape, vector base, vector up, vector along, float at, float radius)
	{
		shape.Ring(base + along * (at * 0.001), Vector(radius * 0.001, 0, 0), up * (radius * 0.001));
	}

	static GRAY_PanelSolid Antenna(IEntity fitting, bool longWhip)
	{
		GRAY_PanelSolid shape = new GRAY_PanelSolid();
		Cylinder(shape, vector.Zero, {"-4.81 10.65 0","-3.8 11.3 0","9.6 11.3 0","10.87 9.4 0","14.06 9.4 0","15.38 11.1 0","36.12 11.1 0","38.3 9.73 0","48.67 8.64 0","56.91 7.15 0"}, 5);
		// Sample the same ten joints as the rendered flex skin. The tip is
		// rigid to the last one in both the straight and bent configurations.
		Animation anim = fitting.GetAnimation();
		vector end = "0 0 0.189";
		vector up = "0 1 0";
		vector along = "0 0 1";
		shape.Begin(3);
		Round(shape, vector.Zero, up, along, 54.7, 6.98);
		for (int i = 1; i <= 10; i++)
		{
			vector joint[4];
			if (!anim || !anim.GetBoneMatrix(anim.GetBoneIndex("i_flex_" + i.ToString(2)), joint))
				continue;
			end = joint[3];
			up = joint[1];
			along = joint[2];
			Round(shape, end, up, along, 0, 6.98);
		}
		Round(shape, end, up, along, 8.1, 6.98);
		shape.End();

		shape.Begin(4);
		Round(shape, end, up, along, 6.5, 8.1);
		Round(shape, end, up, along, 12, 8.44);
		Round(shape, end, up, along, 26, 11.11);
		Round(shape, end, up, along, 58, 11.45);
		Round(shape, end, up, along, 77, 10.83);
		Round(shape, end, up, along, 121, 8.91);
		Round(shape, end, up, along, 126, 6.95);
		shape.End();
		shape.Begin(3);
		if (longWhip)
		{
			for (int j; j < 6; j++)
			{
				float station = 120 + 385 * j;
				float radius = 5.32 - j * 0.56;
				if (j)
				{
					Round(shape, end, up, along, station - 28, radius + 1.22);
					Round(shape, end, up, along, station + 27, radius + 1.22);
				}
				if (!j)
					Round(shape, end, up, along, station, radius);
				else
					Round(shape, end, up, along, station + 28, radius);
				Round(shape, end, up, along, station + 356, radius - 0.22);
			}
			Round(shape, end, up, along, 2448, 3.13);
		}
		else
		{
			// The spring steel blade is a wide, shallow strip, not a round rod.
			vector across = "0.00679 0 0";
			shape.Ring(end + along * 0.123, across, up * 0.00258, 0.00096);
			shape.Ring(end + along * 0.838, across, up * 0.00258, 0.00096);
			shape.Ring(end + along * 0.841, "0.00736 0 0", up * 0.00315, 0.00223);
			shape.Ring(end + along * 0.86, "0.00736 0 0", up * 0.00315, 0.00223);
		}
		shape.End();
		return shape;
	}
}

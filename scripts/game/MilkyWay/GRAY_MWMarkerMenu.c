//! Map controls shared by temporary fixes and saved points. All bearings
//! here are clockwise from the top of the phone, independent of map heading.
class GRAY_MWMarkerMenu : GRAY_MWPreferences
{
	protected static const int EXPAND_INK = 0xFFFFEA77;

	//------------------------------------------------------------------------------------------------
	protected void MenuArc(float start, float span, float inner, float outer, int tint)
	{
		int count = Math.Ceil(span / 5.625);
		float step = span / count;
		for (int i; i < count; i++)
		{
			float a = (start + i * step) * Math.DEG2RAD;
			float b = (start + (i + 1) * step) * Math.DEG2RAD;
			float u = Math.Sin(a);
			float v = -Math.Cos(a);
			float p = Math.Sin(b);
			float q = -Math.Cos(b);
			Fill({u * inner, v * inner, u * outer, v * outer, p * outer, q * outer, p * inner, q * inner}, tint);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void MarkIcon(GRAY_MWMap chart, int action, int value, float x, float y)
	{
		int tint = SAND;
		GRAY_MWPoint point = chart.RingPoint();
		switch (action)
		{
			case GRAY_EMWAction.MARK_FINE:
			case GRAY_EMWAction.MOVE:
				for (int j; j < 4; j++)
				{
					float dx = Math.Sin(j * 90 * Math.DEG2RAD);
					float dy = Math.Cos(j * 90 * Math.DEG2RAD);
					Bar(x, y, x + dx * 28, y + dy * 28, 4, SAND);
					Stroke({x + dx * 17 - dy * 10, y + dy * 17 + dx * 10, x + dx * 28, y + dy * 28, x + dx * 17 + dy * 10, y + dy * 17 - dx * 10}, 4, SAND);
				}
				break;
			case GRAY_EMWAction.MARK_GRID:
				Box(x - 25, y - 25, 50, 50, SAND, 3);
				Box(x - 21, y - 21, 42, 42, INK);
				for (int line = -8; line <= 8; line += 16)
				{
					Bar(x + line, y - 24, x + line, y + 24, 3, SAND);
					Bar(x - 24, y + line, x + 24, y + line, 3, SAND);
				}
				break;
			case GRAY_EMWAction.MARK_LINE:
				Bar(x - 24, y + 24, x + 24, y - 24, 4, SAND);
				Stroke({x + 8, y - 24, x + 24, y - 24, x + 24, y - 8}, 5, SAND);
				Stroke({x - 8, y + 24, x - 24, y + 24, x - 24, y + 8}, 5, SAND);
				break;
			case GRAY_EMWAction.RED_NAV:
				if (chart.m_Destination == point)
					tint = ACTIVE;
				ToolIcon(8, x, y, tint);
				break;
			case GRAY_EMWAction.RED_PLACE:
				if (value < 0)
					value = 3;
				PointIcon(x, y, value, 25);
				break;
			case GRAY_EMWAction.RED_CLEAR:
				Bin(x, y);
				break;
			case GRAY_EMWAction.MARK_POLAR:
				Dot(x, y, 30, SAND, 4);
				Arrow(x, y, 25, 21, SAND);
				break;
			case GRAY_EMWAction.MARK_PAIR:
				if (chart.m_Paired == point)
					tint = ACTIVE;
				Bar(x - 13, y + 13, x + 16, y - 16, 3, tint);
				Arrow(x - 17, y + 17, 45, 15, tint);
				Bar(x + 9, y - 29, x + 29, y - 9, 5, tint);
				Bar(x + 29, y - 29, x + 9, y - 9, 5, tint);
				break;
			case GRAY_EMWAction.MARK_COMPASS:
				if (chart.m_CompassPoint == point)
					tint = ACTIVE;
				Dot(x, y, 30, tint, 4);
				Center("N", x, y - 11, 22, tint, true);
				Arrow(x, y + 9, 0, 11, tint);
				break;
			case GRAY_EMWAction.MARK_BULL:
				Dot(x, y, 28, SAND, 4);
				Dot(x, y, 16, SAND, 4);
				Dot(x, y, 5, SAND);
				break;
			case GRAY_EMWAction.POINT_HEIGHT:
				Stroke({x - 30, y + 18, x - 8, y - 18, x + 14, y + 18}, 4, SAND, true);
				Bar(x + 22, y + 18, x + 22, y - 25, 4, SAND);
				Stroke({x + 11, y - 13, x + 22, y - 25, x + 33, y - 13}, 4, SAND);
				break;
			case GRAY_EMWAction.POINT_REMARKS:
				Pencil(x, y);
				Bar(x - 25, y + 27, x + 26, y + 27, 4, SAND);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The little arrow is also a tap target for users who don't long-press.
	protected void BranchControl(GRAY_MWMap chart, int sector, GRAY_EMWBranch branch)
	{
		foreach (GRAY_MWTarget root : m_aAreas)
		{
			if (root.m_iSector == sector)
			{
				root.m_eExpand = branch;
				break;
			}
		}
		float bearing = sector * 45;
		if (chart.m_eBranch == branch)
		{
			array<int> choices = {};
			switch (branch)
			{
				case GRAY_EMWBranch.ADJUST:
					choices = {GRAY_EMWAction.MARK_FINE, GRAY_EMWAction.MARK_GRID};
					break;
				case GRAY_EMWBranch.PAIR:
					choices = {GRAY_EMWAction.MARK_COMPASS, GRAY_EMWAction.MARK_BULL, GRAY_EMWAction.MARK_PAIR};
					if (chart.m_eSheet == GRAY_EMWSheet.RADIAL)
					{
						choices.Insert(GRAY_EMWAction.MARK_LINE);
						choices.Insert(GRAY_EMWAction.MARK_POLAR);
					}
					break;
				case GRAY_EMWBranch.PLACE:
					choices = {GRAY_EMWAction.RED_PLACE, GRAY_EMWAction.RED_PLACE, GRAY_EMWAction.RED_PLACE, GRAY_EMWAction.RED_PLACE};
					break;
				case GRAY_EMWBranch.INFO:
					choices = {GRAY_EMWAction.MARK_GRID, GRAY_EMWAction.POINT_HEIGHT, GRAY_EMWAction.POINT_REMARKS};
					break;
			}
			foreach (int i, int action : choices)
			{
				float direction = bearing + (i - (choices.Count() - 1) * 0.5) * 24;
				if (direction > 180)
					direction -= 360;
				MenuArc(direction - 11.8, 23.6, 224, 330, 0xEE100E0C);
				float cx = Math.Sin(direction * Math.DEG2RAD) * 277;
				float cy = -Math.Cos(direction * Math.DEG2RAD) * 277;
				int value = 0;
				if (branch == GRAY_EMWBranch.PLACE)
					value = i;
				MarkIcon(chart, action, value, cx, cy);
				Zone(action, cx - 46, cy - 46, 92, 92, value);
				GRAY_MWTarget target = m_aAreas[m_aAreas.Count() - 1];
				target.m_iSector = 8 + i;
				target.m_bOuter = true;
				target.m_fBearing = direction;
			}
		}

		MenuArc(bearing - 17, 34, 219, 224, EXPAND_INK);
		float dx = Math.Sin(bearing * Math.DEG2RAD);
		float dy = -Math.Cos(bearing * Math.DEG2RAD);
		float x = dx * 221;
		float y = dy * 221;
		Dot(x, y, 24, 0xDC151410);
		Dot(x, y, 22, EXPAND_INK);
		if (chart.m_eBranch == branch)
		{
			dx = -dx;
			dy = -dy;
		}
		Stroke({x - dx * 5 - dy * 8, y - dy * 5 + dx * 8, x + dx * 5, y + dy * 5, x - dx * 5 + dy * 8, y - dy * 5 - dx * 8}, 5, INK);
		Zone(GRAY_EMWAction.MARK_MORE, x - 27, y - 27, 54, 54, branch);
		m_aAreas[m_aAreas.Count() - 1].m_eExpand = branch;
	}

	//------------------------------------------------------------------------------------------------
	protected void PolarEntry(GRAY_MWMap chart)
	{
		GRAY_MWPolar entry = chart.m_Polar;
		if (!entry || !entry.Source)
			return;
		Heading("Polar Coordinate Entry", 608, true);
		float h = Math.Min(88, (m_fPaneEnd - m_fHead - 10) / 7);
		float y = m_fHead + 3;
		Label("From", 14, y + h * 0.5, 28, DIM);
		Label(entry.Source.m_sName, 202, y + h * 0.5, 30, SAND, true, 0, 240);
		Center(GRAY_MWMap.Grid(entry.Source.m_vPosition), 577, y + h * 0.5, 28, ACTIVE);
		array<string> names = {"Bearing", "Range", "Inclination"};
		array<string> units = {"deg", "m"};
		if (entry.Mils)
			units[0] = "mils";
		if (entry.Kilometres)
			units[1] = "km";
		foreach (int field, string caption : names)
		{
			y += h;
			Label(caption, 14, y + h * 0.5, 29);
			Cell(GRAY_EMWAction.POLAR_FIELD, entry.Value(field), 198, y, 342, field, false, h);
			if (field < 2)
				Cell(GRAY_EMWAction.POLAR_UNIT, units[field], 544, y, 169, field, false, h);
			else
				Center("deg", 628, y + h * 0.5, 30, DIM);
		}
		y += h;
		array<string> outputs = {"Point", "Line", "Both"};
		foreach (int output, string mode : outputs)
			Cell(GRAY_EMWAction.POLAR_MODE, mode, 6 + output * 236, y, 236, output, output == entry.Output, h);
		y += h;
		if (entry.Output != 1)
		{
			for (int kind; kind < 4; kind++)
			{
				float x = 6 + kind * 177;
				Cell(GRAY_EMWAction.POLAR_KIND, "", x, y, 177, kind, kind == entry.Kind, h);
				PointIcon(x + 88, y + h * 0.5, kind, Math.Min(24, h * 0.33));
			}
		}
		Cell(GRAY_EMWAction.BACK, "Cancel", 6, y + h, 354, 0, false, h);
		Cell(GRAY_EMWAction.POLAR_APPLY, "Apply", 360, y + h, 354, 0, true, h);
	}
}

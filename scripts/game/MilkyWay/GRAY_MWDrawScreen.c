//! Drawing objects, local boundary checks and multi-item map selection.
class GRAY_MWDrawScreen : GRAY_MWCommsScreen
{
	//------------------------------------------------------------------------------------------------
	protected void Eye(int action, int value, float y, bool visible)
	{
		int tint = SAND;
		if (!visible)
			tint = RULE;
		Stroke({22, y, 41, y - 14, 58, y - 17, 77, y - 13, 94, y, 77, y + 13, 58, y + 17, 41, y + 14}, 4, tint, true);
		Dot(58, y, 10, tint);
		if (!visible)
			Bar(32, y + 23, 82, y - 23, 5, WHITE);
		Zone(action, 0, y - 45, 114, 90, value);
	}

	//------------------------------------------------------------------------------------------------
	protected string FenceState(GRAY_MWDrawing drawing)
	{
		if (!drawing.Watch)
			return "Off";
		if (!drawing.HasFix)
			return "Location off";
		if (drawing.Inside)
			return "Inside";
		return "Outside";
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawingTools(GRAY_MWMap chart)
	{
		bool fences = chart.m_eSheet == GRAY_EMWSheet.FENCES;
		GRAY_MWGraphics graphics = chart.m_Graphics;
		string title = "Drawing Tools";
		int page = GRAY_EMWList.SHAPES;
		float top = m_fHead + 98;
		array<int> ids = {};
		foreach (int n, GRAY_MWDrawing drawing : graphics.Items)
		{
			if (!fences || drawing.Watch)
				ids.Insert(n);
		}
		if (fences)
		{
			title = "Geo Fences";
			page = GRAY_EMWList.FENCES;
			top = m_fHead;
		}
		float y = Rows(page, top, ids.Count() * 109);
		foreach (int i : ids)
		{
			if (InList(y + 54, 55))
			{
				GRAY_MWDrawing item = graphics.Items[i];
				Eye(GRAY_EMWAction.SHAPE_VISIBLE, i, y + 54, graphics.Visible && item.Visible);
				Label(item.Name, 132, y + 36, 36, WHITE, true, 0, 337);
				Label(GRAY_MWMap.Grid(item.Center()), 132, y + 78, 28, DIM);
				if (item.Watch)
				{
					Label(FenceState(item), 659, y + 32, 29, ACTIVE, false, 1, 185);
					Label(item.Last + "  " + item.Events, 659, y + 73, 28, DIM, false, 1, 185);
				}
				else
					Label(GRAY_MWMap.Distance(item.Length()), 659, y + 54, 31, DIM, false, 1, 185);
				Zone(GRAY_EMWAction.DRAW_ITEM, 113, y, 560, 109, i);
				Box(12, y + 106, 657, 2, HEADER);
			}
			y += 109;
		}
		EndRows();
		Heading(title);
		if (fences)
		{
			if (ids.IsEmpty())
			{
				Center("No geo fences", 360, m_fHead + 90, 34, DIM);
				Cell(GRAY_EMWAction.DRAWINGS, "Drawing Tools", 86, m_fHead + 142, 548);
			}
			return;
		}
		Box(0, m_fHead, 720, 98, DARK);
		array<string> choices = {"Circle", "Rectangle", "Shape", "Freehand"};
		foreach (int k, string name : choices)
			Cell(GRAY_EMWAction.DRAW_TYPE, name, k * 180, m_fHead + 7, 180, k);
		if (graphics.Items.IsEmpty())
			Center("No drawing objects", 360, m_fHead + 226, 35, DIM);
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawingCard(GRAY_MWMap chart)
	{
		GRAY_MWGraphics graphics = chart.m_Graphics;
		GRAY_MWDrawing item = graphics.Current;
		if (!item)
		{
			Heading("Drawing unavailable");
			return;
		}
		if (chart.m_eSheet == GRAY_EMWSheet.SHAPE_REMOVE)
		{
			Heading("Delete drawing?");
			Center(item.Name, 360, m_fHead + 80, 39, WHITE, true, 611);
			Cell(GRAY_EMWAction.BACK, "Cancel", 12, m_fHead + 196, 335);
			Cell(GRAY_EMWAction.CLEAR_SHAPE, "Delete", 359, m_fHead + 196, 348);
			return;
		}
		Heading(item.Name, 498, true);
		Pencil(555, m_fHead * 0.5);
		Zone(GRAY_EMWAction.DRAW_NAME, 502, 0, 111, m_fHead);
		float y = m_fHead + 8;
		Eye(GRAY_EMWAction.SHAPE_VISIBLE, graphics.Items.Find(item), y + 41, item.Visible && graphics.Visible);
		Cell(GRAY_EMWAction.SHAPE_LABEL, "Label", 121, y, 188, 0, item.Label);
		Cell(GRAY_EMWAction.DRAW_MOVE, "Move", 312, y, 181);
		Cell(GRAY_EMWAction.CLEAR_SHAPE, "Delete", 496, y, 218);
		Label(GRAY_MWMap.Grid(item.Center()), 23, y + 131, 34, CYAN);
		float length = item.Length();
		string measure = "Perimeter";
		if (item.Kind == 0)
		{
			measure = "Radius";
			Label("Circumference", 23, y + 236, 30);
			Label(GRAY_MWMap.Distance(6.283185 * length), 686, y + 236, 30, WHITE, false, 1);
		}
		if (item.Kind == 3)
			measure = "Length";
		Label(measure, 23, y + 184, 30);
		Label(GRAY_MWMap.Distance(length), 686, y + 184, 30, WHITE, false, 1);
		if (item.Kind == 3)
			return;
		float sqm = item.Area();
		string area = Math.Round(sqm).ToString() + " sq m";
		if (sqm >= 100000)
			area = (sqm * 0.000001).ToString(0, 3) + " sq km";
		Label("Area", 23, y + 288, 30);
		Label(area, 686, y + 288, 30, WHITE, false, 1);
		array<string> modes = {"Off", "Entry", "Exit", "Both"};
		Cell(GRAY_EMWAction.FENCE_MODE, "Geo Fence   " + modes[item.Watch], 10, m_fPaneEnd - 102, 396, 0, item.Watch != 0);
		Label(FenceState(item), 689, m_fPaneEnd - 83, 30, SAND, false, 1, 255);
		if (item.Watch)
			Label(item.Last + "  " + item.Events, 689, m_fPaneEnd - 40, 28, DIM, false, 1, 252);
	}

	//------------------------------------------------------------------------------------------------
	protected void LassoItems(GRAY_MWMap chart)
	{
		GRAY_MWGraphics graphics = chart.m_Graphics;
		int checked = graphics.CheckedCount();
		if (chart.m_eSheet == GRAY_EMWSheet.DELETE_SELECTION)
		{
			Heading("Delete Items");
			Center("Delete " + checked + " selected map items?", 360, m_fHead + 97, 37, WHITE, false, 663);
			Cell(GRAY_EMWAction.BACK, "Cancel", 13, m_fHead + 180, 337);
			Cell(GRAY_EMWAction.LASSO_DELETE, "Delete", 356, m_fHead + 180, 354);
			return;
		}
		float y = Rows(GRAY_EMWList.SELECTION, m_fHead, graphics.Selection.Count() * 95, 96);
		int share = -1;
		foreach (int index, GRAY_MWSelection item : graphics.Selection)
		{
			if (item.Checked && checked == 1)
			{
				if (item.Point)
					share = chart.m_aPoints.Find(item.Point);
				else if (item.Layer == GRAY_MWMap.L_ROUTE)
					share = -2;
			}
			if (InList(y + 47, 48))
			{
				Box(27, y + 29, 38, 38, WHITE);
				Box(31, y + 33, 30, 30, HEADER);
				if (item.Checked)
					Stroke({36, y + 45, 48, y + 57, 72, y + 32}, 6, CYAN);
				Label(item.Name, 106, y + 47, 34, WHITE, false, 0, 423);
				Zone(GRAY_EMWAction.LASSO_SELECT, 0, y, 548, 95, index);
				Crosshair(615, y + 47, 27, SAND);
				Zone(GRAY_EMWAction.LASSO_FOCUS, 550, y, 124, 95, index);
				Box(10, y + 92, 657, 2, HEADER);
			}
			y += 95;
		}
		EndRows();
		Heading("Select Items    " + checked);
		if (graphics.Selection.IsEmpty())
		{
			Center("No items selected", 360, m_fHead + 107, 36, DIM);
			Cell(GRAY_EMWAction.LASSO, "Lasso Select", 140, m_fHead + 196, 440);
			return;
		}
		Cell(GRAY_EMWAction.LASSO_ALL, "Select All", 0, m_fPaneEnd - 91, 248, 0, checked == graphics.Selection.Count());
		if (share != -1)
			Cell(GRAY_EMWAction.ATTACH_POINT, "Send", 250, m_fPaneEnd - 91, 223, share);
		if (checked)
			Cell(GRAY_EMWAction.LASSO_DELETE, "Delete", 475, m_fPaneEnd - 91, 245);
	}
}

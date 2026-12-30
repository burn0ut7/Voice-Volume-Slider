//! A second MapWidget would take over the main chart. Read only the authored raster,
//! public place names and local road geometry. Never collect unit descriptors.
class GRAY_MWAtlas
{
	protected SCR_MapEntity m_Carto;
	protected ref SharedItemRef m_Image;
	protected vector m_vMin;
	protected vector m_vSize;
	protected ref array<ref GRAY_MWPoint> m_aNames = {};
	protected ref array<GRAY_MWPoint> m_aNearby = {};
	protected vector m_vNameCenter;
	protected float m_fNameScale;
	protected ref array<ref array<vector>> m_aRoads = {};
	protected ref array<vector> m_aBounds = {};
	protected vector m_vRoadCenter;
	protected float m_fRoadScale;
	protected vector m_vTileCenter;
	protected float m_fTileScale;
	protected ref array<ref GRAY_MWContour> m_aBands = {};
	protected static const int SIDE = 55;
	protected static const int HEIGHTS[10] = {0, 15, 35, 60, 90, 125, 165, 210, 260, 330};
	protected static const int PALETTE[10] = {
		0xFF758D6C, 0xFF819979, 0xFF90A37E, 0xFFA1AF88, 0xFFB3B792,
		0xFFC1B792, 0xFFCEB897, 0xFFD5C2A2, 0xFFE0D0AE, 0xFFE5DCBF
	};

	//------------------------------------------------------------------------------------------------
	void GRAY_MWAtlas()
	{
		m_Carto = SCR_MapEntity.GetMapInstance();
		if (!m_Carto)
			return;
		m_vMin = m_Carto.Offset();
		m_vSize = m_Carto.Size();
		ResourceName raster;
		if (m_Carto.GetPrefabData() && m_Carto.GetPrefabData().GetPrefab())
			m_Carto.GetPrefabData().GetPrefab().Get("Satellite background image", raster);

		if (!raster.IsEmpty() && m_vSize[0] > 0 && m_vSize[2] > 0)
			m_Image = CanvasWidget.LoadTexture(raster);

		array<int> types = {EMapDescriptorType.MDT_NAME_CITY, EMapDescriptorType.MDT_NAME_TOWN, EMapDescriptorType.MDT_NAME_VILLAGE, EMapDescriptorType.MDT_NAME_SETTLEMENT, EMapDescriptorType.MDT_NAME_HILL};
		foreach (int type : types)
		{
			array<MapItem> labels = {};
			m_Carto.GetByType(labels, type);
			foreach (MapItem item : labels)
			{
				if (!item || item.GetDisplayName().IsEmpty())
					continue;
				string name = WidgetManager.Translate(item.GetDisplayName());
				if (!name.IsEmpty())
					m_aNames.Insert(new GRAY_MWPoint(name, item.GetPos(), type));
				if (m_aNames.Count() >= 320)
					return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Satellite(GRAY_MWCanvas canvas, GRAY_MWMap chart)
	{
		float scale = chart.m_fMetres;
		float radius = scale * 900;
		float x1 = Math.Max(m_vMin[0], chart.m_vCenter[0] - radius);
		float z1 = Math.Max(m_vMin[2], chart.m_vCenter[2] - radius);
		float x2 = Math.Min(m_vMin[0] + m_vSize[0], chart.m_vCenter[0] + radius);
		float z2 = Math.Min(m_vMin[2] + m_vSize[2], chart.m_vCenter[2] + radius);
		if (x1 >= x2 || z1 >= z2)
			return;
		ImageDrawCommand tile = new ImageDrawCommand();
		tile.m_pTexture = m_Image;
		tile.m_Position = chart.Project(Vector(x1, 0, z2));
		tile.m_Size = Vector((x2 - x1) / scale, (z2 - z1) / scale, 0);
		tile.m_fRotation = -chart.Rotation();
		tile.m_fUV[0] = (x1 - m_vMin[0]) / m_vSize[0];
		tile.m_fUV[1] = 1 - (z2 - m_vMin[2]) / m_vSize[2];
		tile.m_fUV[2] = (x2 - m_vMin[0]) / m_vSize[0];
		tile.m_fUV[3] = 1 - (z1 - m_vMin[2]) / m_vSize[2];
		tile.m_iColor = 0xFF242F28;
		canvas.Draw(tile);
	}

	//------------------------------------------------------------------------------------------------
	// World-aligned 40 pixel cells keep the shoreline still between tile changes.
	// Group adjacent cells into strips and only subdivide actual contour crossings.
	protected void Sample(vector center, float step)
	{
		BaseWorld world = GetGame().GetWorld();
		float sea = world.GetOceanBaseHeight();
		m_vTileCenter = Vector(Math.Round(center[0] / step) * step, 0, Math.Round(center[2] / step) * step);
		m_fTileScale = step;
		m_aBands.Clear();
		foreach (int threshold : HEIGHTS)
			m_aBands.Insert(new GRAY_MWContour());

		float previous[SIDE];
		for (int y; y < SIDE; y++)
		{
			int run = -1;
			int first;
			float last, aboveLeft;
			for (int x; x < SIDE; x++)
			{
				float east = m_vTileCenter[0] + (x - 27) * step;
				float north = m_vTileCenter[2] - (y - 27) * step;
				float height = world.GetSurfaceY(east, north) - sea;
				float above = previous[x];
				if (x && y)
				{
					float low = Math.Min(Math.Min(aboveLeft, above), Math.Min(last, height));
					float high = Math.Max(Math.Max(aboveLeft, above), Math.Max(last, height));
					int full = -1;
					while (full < 9 && low > HEIGHTS[full + 1])
						full++;
					if (full != run)
					{
						if (run >= 0)
							m_aBands[run].Strip(first, x - 1, y - 1);
						first = x - 1;
						run = full;
					}
					for (int i = full + 1; i < 10 && high > HEIGHTS[i]; i++)
					{
						vector nw = Vector(x - 1, y - 1, aboveLeft);
						vector ne = Vector(x, y - 1, above);
						vector se = Vector(x, y, height);
						vector sw = Vector(x - 1, y, last);
						m_aBands[i].Clip(nw, ne, se, HEIGHTS[i]);
						m_aBands[i].Clip(nw, se, sw, HEIGHTS[i]);
					}
				}
				aboveLeft = above;
				last = height;
				previous[x] = height;
			}
			if (run >= 0)
				m_aBands[run].Strip(first, SIDE - 1, y - 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Terrain(GRAY_MWCanvas canvas, GRAY_MWMap chart)
	{
		float step = 40 * chart.m_fMetres;
		if (m_fTileScale != step || vector.DistanceXZ(chart.m_vCenter, m_vTileCenter) > 4 * step)
			Sample(chart.m_vCenter, step);
		vector top = m_vTileCenter + Vector(-27 * step, 0, 27 * step);
		vector start = chart.Project(top);
		vector right = chart.Project(top + Vector(step, 0, 0)) - start;
		vector down = chart.Project(top - Vector(0, 0, step)) - start;
		foreach (int band, GRAY_MWContour contour : m_aBands)
			contour.Paint(canvas, start, right, down, PALETTE[band]);
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshRoads(GRAY_MWMap chart)
	{
		m_vRoadCenter = chart.m_vCenter;
		m_fRoadScale = chart.m_fMetres;
		m_aRoads.Clear();
		m_aBounds.Clear();
		ChimeraAIWorld ai = ChimeraAIWorld.Cast(GetGame().GetAIWorld());
		if (!ai || !ai.GetRoadNetworkManager() || m_fRoadScale > 4)
			return;

		vector extent = Vector(1120 * m_fRoadScale, 1800, 1120 * m_fRoadScale);
		array<BaseRoad> roads = {};
		ai.GetRoadNetworkManager().GetRoadsInAABB(m_vRoadCenter - extent, m_vRoadCenter + extent, roads);
		int count;
		foreach (BaseRoad road : roads)
		{
			if (!road || road.GetWidth() < 1.2)
				continue;
			array<vector> points = {};
			if (road.GetPoints(points) < 2)
				continue;
			// Simplification depends only on scale. Partition long roads so
			// rotating the phone visits the visible sections, not the whole town.
			array<vector> strip = {points[0]};
			float spacingSq = 28 * m_fRoadScale * m_fRoadScale;
			float radius;
			vector previous = points[0];
			for (int i = 1; i < points.Count(); i++)
			{
				vector pos = points[i];
				if (i + 1 < points.Count() && vector.DistanceSq(previous, pos) < spacingSq)
					continue;
				strip.Insert(pos);
				previous = pos;
				radius = Math.Max(radius, vector.DistanceXZ(strip[0], pos));
				if (i + 1 < points.Count() && radius < 180 * m_fRoadScale)
					continue;
				m_aRoads.Insert(strip);
				m_aBounds.Insert(Vector(strip[0][0], radius / m_fRoadScale + 9, strip[0][2]));
				count += strip.Count();
				strip = {pos};
				radius = 0;
			}
			if (count > 5400 || m_aRoads.Count() >= 256)
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Roads(GRAY_MWCanvas canvas, GRAY_MWMap chart)
	{
		if (m_fRoadScale != chart.m_fMetres || vector.DistanceXZ(m_vRoadCenter, chart.m_vCenter) > 200 * chart.m_fMetres)
			RefreshRoads(chart);

		float width = Math.Clamp(4 / chart.m_fMetres, 3, 12);
		foreach (int i, vector bound : m_aBounds)
		{
			vector anchor = chart.Project(bound);
			float r = bound[1];
			if (anchor[0] < -r || anchor[0] > chart.m_iWidth + r || anchor[1] < -r || anchor[1] > chart.m_iHeight + r)
				continue;
			array<float> line = {};
			foreach (vector pos : m_aRoads[i])
			{
				vector p = chart.Project(pos);
				line.Insert(p[0]);
				line.Insert(p[1]);
			}
			canvas.Stroke(line, width, 0xEAD9CEB5, false, 0.8);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Grid(GRAY_MWCanvas canvas, GRAY_MWMap chart)
	{
		float step = 1000;
		if (chart.m_fMetres <= 2)
			step = 500;
		if (chart.m_fMetres <= 0.5)
			step = 100;
		float range = chart.m_fMetres * 900;
		vector center = chart.m_vCenter;
		for (int axis = 0; axis <= 2; axis += 2)
		{
			float start = Math.Floor((center[axis] - range) / step) * step;
			for (float tick = start; tick <= center[axis] + range; tick += step)
			{
				vector a = center;
				a[axis] = tick;
				vector b = a;
				a[2 - axis] = a[2 - axis] - range;
				b[2 - axis] = b[2 - axis] + range;
				vector u = chart.Project(a);
				vector v = chart.Project(b);
				canvas.Bar(u[0], u[1], v[0], v[1], 2, 0x8653646C);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Place names are optional. Keep their entire 246-unit text box clear
	// of opaque chrome, even when the same map is projected on the tray.
	protected bool NameFits(GRAY_MWViewport view, GRAY_MWMap chart, vector p)
	{
		float x = p[0];
		float y = p[1];
		bool guiding = chart.m_bLocated && (chart.m_Destination || chart.m_iLeg >= 0);
		if (view.Mounted())
		{
			if (x < 268 && y < 180 || x < 375 && y > 552)
				return false;
			return !guiding || y > 196 || x < 320;
		}

		// Data, scale and navigation sit on the exposed map, even with a drawer.
		if (x + 116 > chart.m_fRight || y + 28 > chart.m_fBottom)
			return false;
		if (x < 201 && y < view.Top() + 458)
			return false;
		if (chart.m_eSheet == GRAY_EMWSheet.RADIAL)
			return vector.Distance(p, chart.Origin()) >= 339;
		if (chart.m_bToolbar)
		{
			if (y < view.Top() + 111 && x > view.Right() - 771)
				return false;
			if (x > chart.m_fRight - 413 && y > chart.m_fBottom - 176)
				return false;
			if (x < view.Left() + 486 && y > chart.m_fBottom - 68)
				return false;
			if (guiding && x < view.Left() + 480 && y > chart.m_fBottom - 177)
				return false;
		}
		if (!chart.m_fPaneWidth && (chart.m_eTool != GRAY_EMWTool.PAN || chart.m_bRedActive) && y < view.Top() + 197 && x > view.Right() - 630)
			return false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Names(GRAY_MWCanvas canvas, GRAY_MWMap chart)
	{
		array<vector> occupied = {};
		if (chart.m_bLocated)
			occupied.Insert(chart.Project(chart.m_vFix));
		if (chart.Visible(GRAY_MWMap.L_POINTS))
		{
			foreach (GRAY_MWPoint point : chart.m_aPoints)
				occupied.Insert(chart.Project(point.m_vPosition) - "0 36 0");
		}
		if (m_fNameScale != chart.m_fMetres || vector.DistanceXZ(m_vNameCenter, chart.m_vCenter) > 180 * chart.m_fMetres)
		{
			m_vNameCenter = chart.m_vCenter;
			m_fNameScale = chart.m_fMetres;
			m_aNearby.Clear();
			foreach (GRAY_MWPoint place : m_aNames)
			{
				if (vector.DistanceXZ(place.m_vPosition, m_vNameCenter) < 1070 * chart.m_fMetres)
					m_aNearby.Insert(place);
			}
		}
		int drawn;
		foreach (GRAY_MWPoint label : m_aNearby)
		{
			vector p = chart.Project(label.m_vPosition);
			if (p[0] < 12 || p[0] > chart.m_iWidth - 12 || p[1] < 80 || p[1] > chart.m_iHeight - 80)
				continue;
			p[0] = Math.Clamp(p[0], 124, chart.m_iWidth - 124);
			if (!NameFits(canvas.View(), chart, p))
				continue;
			bool skip;
			foreach (vector used : occupied)
			{
				if (Math.AbsFloat(used[0] - p[0]) < 225 && Math.AbsFloat(used[1] - p[1]) < 72)
				{
					skip = true;
					break;
				}
			}
			if (skip)
				continue;
			occupied.Insert(p);
			canvas.Center(label.m_sName, p[0] + 2, p[1] + 3, 35, 0xEE0B151A, true, 246);
			canvas.Center(label.m_sName, p[0], p[1], 35, 0xFFFAF1D8, true, 246);
			drawn++;
			if (drawn >= 18)
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Paint(GRAY_MWCanvas canvas, GRAY_MWMap chart)
	{
		chart.m_bRaster = m_Image != null;
		// Stock map textures end at the authored world boundary. Continue the
		// water outside their footprint without repeating the edge texels.
		int water = 0xFF73B9B3;
		if (m_Image && chart.Visible(GRAY_MWMap.L_RASTER))
			water = 0xFF61B9B5;
		canvas.Box(0, 0, chart.m_iWidth, chart.m_iHeight, water);
		if (m_Image && chart.Visible(GRAY_MWMap.L_RASTER))
			Satellite(canvas, chart);
		else
			Terrain(canvas, chart);
		if (chart.Visible(GRAY_MWMap.L_GRID))
			Grid(canvas, chart);
		if (chart.Visible(GRAY_MWMap.L_ROADS))
			Roads(canvas, chart);
		if (chart.Visible(GRAY_MWMap.L_NAMES))
			Names(canvas, chart);
	}
}

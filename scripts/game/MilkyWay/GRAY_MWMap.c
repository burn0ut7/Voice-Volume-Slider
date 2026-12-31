class GRAY_MWPoint
{
	string m_sName;
	vector m_vPosition;
	int m_iKind;
	bool m_bReceived;
	bool m_bMedical;
	string m_sRemarks;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWPoint(string name, vector pos, int kind)
	{
		m_sName = name;
		m_vPosition = pos;
		m_iKind = kind;
	}
}

class GRAY_MWBookmark
{
	vector Center;
	int Zoom;
	float Metres;
	string Name;
}

//! Coordinates use world metres. Never changes the player's main MapEntity view or markers.
class GRAY_MWMap
{
	static const int CAPACITY = 48;
	// Point contacts are one-based. Keep the temporary X outside that array
	// and away from the negative numbers reserved for people.
	static const int RED_CONTACT = CAPACITY + 1;
	static const int MAX_LEGS = 32;
	static const vector ORIGIN = "360 780 0";
	static const int MOUNT_WIDTH = 1040;
	protected vector m_vOrigin = ORIGIN;
	int m_iWidth = 720;
	int m_iHeight = 1560;
	static const int L_RASTER = 0;
	static const int L_GRID = 1;
	static const int L_NAMES = 2;
	static const int L_ROADS = 3;
	static const int L_POINTS = 4;
	static const int L_ROUTE = 5;
	static const int L_RANGE = 6;
	static const int L_TRACKS = 7;

	ref array<ref GRAY_MWPoint> m_aPoints = {};
	ref array<vector> m_aRoute = {};
	ref GRAY_MWRoute m_Route = new GRAY_MWRoute();
	ref array<int> m_aDraftChecks = {};
	bool m_bEditingRoute;
	bool m_bReceivedRoute;
	ref array<vector> m_aDraft = {};
	ref array<vector> m_aMeasure = {};
	// Range palette order follows the four icons in the handset toolbar.
	static const int R_CIRCLE = 0;
	static const int R_DYNAMIC = 1;
	static const int R_LINE = 2;
	static const int R_BULL = 3;
	int m_iRangeMode = R_LINE;
	int m_iMeasureMode = R_LINE;
	protected int m_iLayers = 0xFD; // Everything except the coordinate grid.
	GRAY_EMWTool m_eTool;
	GRAY_EMWSheet m_eSheet;
	ref GRAY_MWPoint m_Selected;
	GRAY_MWPoint m_Destination;
	ref GRAY_MWPoint m_Quick;
	int m_iLeg = -1;
	int m_iNumber;
	int m_iKind;
	ref GRAY_MWGraphics m_Graphics = new GRAY_MWGraphics();
	int m_iDrawing;
	protected GRAY_EMWSheet m_eShapeParent;
	bool m_bRouteDraw;
	int m_iClearLocks;
	int m_iClearGroups;
	bool m_bPointer;
	bool m_bPinned;
	vector m_vPointer;
	string m_sPrefix;
	bool m_bToolList;
	bool m_bEditTools;
	int m_iFirstSlot = -1;
	ref array<int> m_aToolOrder = {};
	protected ref array<int> m_aPreviousOrder = {};
	int m_iPreferencePage;
	GRAY_EMWChoice m_eChoice;
	int m_iViewEdit = -1;
	string m_sPreferenceFilter;
	int m_iMapTab;
	int m_iFolder = -1;
	int m_iHiddenKinds;
	ref array<ref GRAY_MWBookmark> m_aViews = {};
	ref GRAY_MWPoint m_RedX;
	bool m_bRedActive;
	bool m_bRedLock;
	GRAY_EMWBranch m_eBranch;
	bool m_bRecentActions;
	ref GRAY_MWPolar m_Polar;
	GRAY_MWPoint m_CompassPoint;
	GRAY_MWPoint m_Paired;
	protected GRAY_MWPoint m_FromPoint;
	protected GRAY_MWPoint m_LineStart;
	protected GRAY_MWPoint m_LineEnd;
	GRAY_MWPoint m_Target;
	float m_fRight = 720;
	float m_fBottom = 1520;
	float m_fPaneTop;
	float m_fPaneWidth;
	float m_fPaneHeight;
	int m_iZoom = 3;
	float m_fMetres = 2;
	vector m_vCenter;
	vector m_vFix;
	float m_fHeading;
	float m_fSpeed;
	bool m_bLocated;
	bool m_bFollow = true;
	bool m_bTrackUp;
	bool m_bToolbar = true;
	bool m_bRaster;
	string m_sNotice;
	protected bool m_bInitialized;
	protected bool m_bHasHeading;
	protected float m_fFiltered;
	protected GRAY_EMWSheet m_eDetailParent;
	protected GRAY_EMWSheet m_eDeleteParent;
	protected float m_fAngle;
	protected float m_fCos = 1;
	protected float m_fSin;

	//------------------------------------------------------------------------------------------------
	bool Visible(int layer)
	{
		int flag = 1 << layer;
		return (m_iLayers & flag) != 0;
	}

	//------------------------------------------------------------------------------------------------
	void Enable(int layer)
	{
		int flag = 1 << layer;
		m_iLayers = m_iLayers | flag;
	}

	//------------------------------------------------------------------------------------------------
	static string Grid(vector pos)
	{
		int east, north;
		SCR_MapEntity.GetGridPos(pos, east, north, 0, 4);
		return east.ToString(5) + "  " + north.ToString(5);
	}

	//------------------------------------------------------------------------------------------------
	static float Bearing(vector start, vector end)
	{
		float angle = Math.Atan2(end[0] - start[0], end[2] - start[2]) * Math.RAD2DEG;
		if (angle < 0)
			angle += 360;
		return angle;
	}

	//------------------------------------------------------------------------------------------------
	static string Degrees(float angle)
	{
		int degrees = Math.Round(angle);
		return ((degrees + 360) % 360).ToString(3) + " deg";
	}

	//------------------------------------------------------------------------------------------------
	static string Distance(float metres)
	{
		if (metres < 1000)
			return Math.Round(metres).ToString() + " m";
		return (metres / 1000).ToString(0, 2) + " km";
	}

	//------------------------------------------------------------------------------------------------
	static float Length(array<vector> path)
	{
		float length;
		for (int i = 1; i < path.Count(); i++)
			length += vector.DistanceXZ(path[i - 1], path[i]);
		return length;
	}

	//------------------------------------------------------------------------------------------------
	float Rotation()
	{
		if (m_bTrackUp && m_bLocated)
			return m_fHeading;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	vector Project(vector pos)
	{
		vector offset = (pos - m_vCenter) / m_fMetres;
		// All road vertices in a frame share the same bearing.
		float angle = Rotation();
		if (m_fAngle != angle)
		{
			m_fAngle = angle;
			m_fCos = Math.Cos(angle * Math.DEG2RAD);
			m_fSin = Math.Sin(angle * Math.DEG2RAD);
		}
		return Origin() + Vector(offset[0] * m_fCos - offset[2] * m_fSin, -offset[0] * m_fSin - offset[2] * m_fCos, 0);
	}

	//------------------------------------------------------------------------------------------------
	vector Offset(vector pixels)
	{
		float a = Rotation() * Math.DEG2RAD;
		float c = Math.Cos(a);
		float s = Math.Sin(a);
		return Vector(pixels[0] * c - pixels[1] * s, 0, -pixels[0] * s - pixels[1] * c) * m_fMetres;
	}

	//------------------------------------------------------------------------------------------------
	vector Ground(vector screen)
	{
		return Terrain(m_vCenter + Offset(screen - Origin()));
	}

	//------------------------------------------------------------------------------------------------
	protected vector Terrain(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		pos[1] = Math.Max(world.GetSurfaceY(pos[0], pos[2]), world.GetOceanBaseHeight());
		return pos;
	}

	//------------------------------------------------------------------------------------------------
	void Pan(vector start, vector delta)
	{
		m_bFollow = false;
		m_vCenter = start - Offset(delta);
		SCR_MapEntity carto = SCR_MapEntity.GetMapInstance();
		if (!carto)
			return;
		vector low = carto.Offset();
		vector high = low + carto.Size();
		m_vCenter[0] = Math.Clamp(m_vCenter[0], low[0], high[0]);
		m_vCenter[2] = Math.Clamp(m_vCenter[2], low[2], high[2]);
	}

	//------------------------------------------------------------------------------------------------
	void Zoom(int step, vector pivot)
	{
		vector anchor = m_vCenter + Offset(pivot - Origin());
		m_iZoom = Math.ClampInt(m_iZoom + step, 0, 9);
		m_fMetres = 16.0 / Math.Pow(2, m_iZoom);
		if (m_iZoom == 0 && step < 0)
		{
			FitTerrain();
			return;
		}
		if (!m_bFollow)
			Pan(anchor, pivot - Origin());
	}

	//------------------------------------------------------------------------------------------------
	void FitTerrain()
	{
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (!mapEntity)
			return;
		vector size = mapEntity.Size();
		if (size[0] <= 0 || size[2] <= 0)
			return;
		// Reserve room around the island for the tool strip and scale.
		if (Ring())
			ShowPointSheet(GRAY_EMWSheet.NONE);
		m_bFollow = false;
		m_vCenter = mapEntity.Offset() + size * 0.5;
		m_iZoom = 0;
		m_fMetres = Math.Max(8, Math.Max(size[0], size[2]) / 459);
		m_bTrackUp = false;
	}

	//------------------------------------------------------------------------------------------------
	void Resize(GRAY_MWViewport view)
	{
		m_iWidth = view.Width();
		m_iHeight = view.Height();
		m_vOrigin = Vector(view.Right() * 0.5, (view.Top() + view.Bottom()) * 0.5, 0);
	}

	//------------------------------------------------------------------------------------------------
	bool Ring()
	{
		return m_eSheet == GRAY_EMWSheet.RADIAL || m_eSheet == GRAY_EMWSheet.SELF_RING || m_eSheet == GRAY_EMWSheet.RED_RING;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWPoint RingPoint()
	{
		if (m_eSheet == GRAY_EMWSheet.RED_RING && m_bRedActive)
			return m_RedX;
		if (m_eSheet == GRAY_EMWSheet.RADIAL && m_Selected && m_aPoints.Contains(m_Selected))
			return m_Selected;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The wheel is drawn at the map origin. A child pane can pan or
	//! recenter independently, so re-anchor on every return to the wheel.
	protected void ShowPointSheet(GRAY_EMWSheet sheet, bool closeUp = false)
	{
		m_eBranch = GRAY_EMWBranch.NONE;
		m_eSheet = sheet;
		if (sheet != GRAY_EMWSheet.RADIAL && sheet != GRAY_EMWSheet.RED_RING)
			return;
		GRAY_MWPoint point = RingPoint();
		if (point)
			Focus(point.m_vPosition, closeUp);
		else
			m_eSheet = GRAY_EMWSheet.NONE;
	}

	//------------------------------------------------------------------------------------------------
	void Layout(GRAY_MWViewport view, GRAY_EMWTakView panel)
	{
		Resize(view);
		m_fRight = view.Right();
		m_fBottom = view.Bottom();
		m_fPaneTop = view.Top() + 84;
		m_fPaneWidth = 0;
		m_fPaneHeight = 0;
		if (panel == GRAY_EMWTakView.MAP && (m_eSheet == GRAY_EMWSheet.NONE || Ring()))
			return;

		if (view.Landscape())
		{
			float fraction = 0.5;
			if (panel == GRAY_EMWTakView.CONTACTS || panel == GRAY_EMWTakView.MULTI)
				fraction = 0.4;
			else if (m_eSheet == GRAY_EMWSheet.TOOLS || m_eSheet == GRAY_EMWSheet.PINS || m_eSheet == GRAY_EMWSheet.HISTORY)
				fraction = 1.0 / 3;
			else if (m_eSheet == GRAY_EMWSheet.DETAIL || m_eSheet == GRAY_EMWSheet.ROUTE_CARD || m_eSheet == GRAY_EMWSheet.ROUTES || m_eSheet == GRAY_EMWSheet.ROUTE_TYPE)
				fraction = 0.375;
			m_fPaneWidth = Math.Round(view.Right() * fraction);
			m_fRight -= m_fPaneWidth;
		}
		else
		{
			m_fPaneTop = Math.Round((view.Bottom() + view.Top()) * 0.5);
			m_fBottom = m_fPaneTop;
			m_fPaneWidth = view.Right();
		}
		m_fPaneHeight = view.Bottom() - m_fPaneTop;
		m_vOrigin = Vector((m_fRight + view.Left()) * 0.5, (m_fBottom + view.Top()) * 0.5, 0);
	}

	//------------------------------------------------------------------------------------------------
	vector Origin()
	{
		return m_vOrigin;
	}

	// Undo the in-plane hand roll using the actual device axes.
	// Level it against world up to recover azimuth without euler pitch flips.
	// Looking away from the device must never turn the compass.
	bool Orient(IEntity device, float dt, float roll = 0)
	{
		if (!device || device.IsDeleted())
			return false;
		vector pose[4];
		device.GetWorldTransform(pose);
		vector left = pose[0];
		if (roll)
		{
			float a = roll * Math.DEG2RAD;
			left = pose[0] * Math.Cos(a) + pose[1] * Math.Sin(a);
		}
		return ReadHeading(Vector(left[2], 0, -left[0]), dt);
	}

	//------------------------------------------------------------------------------------------------
	protected bool ReadHeading(vector forward, float dt)
	{
		forward[1] = 0;
		if (forward.LengthSq() < 0.0144)
			return false;
		float target = Bearing(vector.Zero, forward);
		float delta = target - m_fFiltered;
		if (delta > 180)
			delta -= 360;
		else if (delta < -180)
			delta += 360;

		if (!m_bHasHeading || dt <= 0 || dt > 0.35)
			m_fFiltered = target;
		else
			m_fFiltered += delta * (1 - Math.Pow(0.5, dt / 0.036));
		m_bHasHeading = true;
		if (m_fFiltered < 0)
			m_fFiltered += 360;
		else if (m_fFiltered >= 360)
			m_fFiltered -= 360;
		// Suppress sub-pixel jitter, never the accumulation of a slow turn.
		float distance = Math.AbsFloat(m_fFiltered - m_fHeading);
		if (Math.Min(distance, 360 - distance) < 0.065 && Math.Round(m_fFiltered) == Math.Round(m_fHeading))
			return false;
		m_fHeading = m_fFiltered;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Locate(IEntity body, bool gps)
	{
		m_bLocated = gps && body;
		if (!m_bLocated)
		{
			if (m_eSheet == GRAY_EMWSheet.SELF_RING)
				Cancel();
			foreach (GRAY_MWDrawing hidden : m_Graphics.Items)
				hidden.HasFix = false;
			m_bFollow = false;
			m_bTrackUp = false;
			if (!m_bInitialized && !Ring())
			{
				SCR_MapEntity carto = SCR_MapEntity.GetMapInstance();
				if (carto)
					m_vCenter = carto.Offset() + carto.Size() * 0.5;
			}
			return;
		}
		m_vFix = body.GetOrigin();
		foreach (GRAY_MWDrawing shape : m_Graphics.Items)
		{
			if (shape.Watch)
				shape.Sample(m_vFix, true);
		}
		Physics motion = body.GetPhysics();
		if (motion)
			m_fSpeed = motion.GetVelocity().Length() * 3.6;
		if (m_bFollow || (!m_bInitialized && !Ring()))
			m_vCenter = m_vFix;
		m_bInitialized = true;
		if (m_iLeg >= 0 && vector.DistanceXZ(m_vFix, m_aRoute[m_iLeg]) < 12)
		{
			m_iLeg++;
			if (m_iLeg >= m_aRoute.Count())
			{
				m_iLeg = -1;
				m_sNotice = "Route complete";
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void Recenter()
	{
		if (!m_bLocated)
		{
			m_sNotice = "Location off";
			return;
		}
		if (Ring())
			ShowPointSheet(GRAY_EMWSheet.NONE);
		if (!m_iZoom)
			Zoom(3, Origin());
		m_bFollow = true;
		m_vCenter = m_vFix;
	}

	//------------------------------------------------------------------------------------------------
	bool Back()
	{
		if (m_eSheet != GRAY_EMWSheet.NONE)
		{
			if (Ring() && m_eBranch != GRAY_EMWBranch.NONE)
				m_eBranch = GRAY_EMWBranch.NONE;
			else if (m_eSheet == GRAY_EMWSheet.RED_RING)
				m_eSheet = GRAY_EMWSheet.NONE;
			else if (m_eSheet == GRAY_EMWSheet.POLAR && m_Polar && m_Polar.Source)
			{
				if (m_Polar.Source == m_RedX)
					ShowPointSheet(GRAY_EMWSheet.RED_RING);
				else
					ShowPointSheet(GRAY_EMWSheet.RADIAL);
				m_Polar = null;
			}
			else if (m_eSheet == GRAY_EMWSheet.PREFERENCES && m_eChoice)
				m_eChoice = GRAY_EMWChoice.NONE;
			else if (m_eSheet == GRAY_EMWSheet.PREFERENCES && m_iPreferencePage == 6)
				m_iPreferencePage = 4;
			else if (m_eSheet == GRAY_EMWSheet.REMOVE_VIEW)
				m_eSheet = GRAY_EMWSheet.LAYERS;
			else if (m_eSheet == GRAY_EMWSheet.PREFERENCES && m_iPreferencePage)
				m_iPreferencePage = 0;
			else if (m_eSheet == GRAY_EMWSheet.PREFERENCES && !m_sPreferenceFilter.IsEmpty())
				m_sPreferenceFilter = "";
			else if (m_eSheet == GRAY_EMWSheet.REMOVE)
				ShowPointSheet(m_eDeleteParent);
			else if (m_eSheet == GRAY_EMWSheet.SHAPE_CARD)
				m_eSheet = m_eShapeParent;
			else if (m_eSheet == GRAY_EMWSheet.SHAPE_REMOVE)
				m_eSheet = GRAY_EMWSheet.SHAPE_CARD;
			else if (m_eSheet == GRAY_EMWSheet.DELETE_SELECTION)
				m_eSheet = GRAY_EMWSheet.SELECTION;
			else if (m_eSheet == GRAY_EMWSheet.ROUTE_CARD || m_eSheet == GRAY_EMWSheet.ROUTE_TYPE)
				m_eSheet = GRAY_EMWSheet.ROUTES;
			else if (m_eSheet == GRAY_EMWSheet.ROUTE_REMOVE)
				m_eSheet = GRAY_EMWSheet.ROUTE_CARD;
			else if (m_eSheet == GRAY_EMWSheet.ERASE_MAP)
				m_eSheet = GRAY_EMWSheet.OBJECTS;
			else if (m_eSheet == GRAY_EMWSheet.PACK_ITEMS)
				m_eSheet = GRAY_EMWSheet.PACKAGES;
			else if (m_eSheet == GRAY_EMWSheet.HISTORY)
				m_eSheet = GRAY_EMWSheet.PINS;
			else if (m_eSheet == GRAY_EMWSheet.FOLDERS)
				m_eSheet = GRAY_EMWSheet.OBJECTS;
			else if (m_eSheet == GRAY_EMWSheet.MARKERS)
				m_eSheet = GRAY_EMWSheet.FOLDERS;
			else if (m_eSheet == GRAY_EMWSheet.SYMBOL)
				ShowPointSheet(GRAY_EMWSheet.RADIAL);
			else if (m_eSheet == GRAY_EMWSheet.DETAIL)
				ShowPointSheet(m_eDetailParent);
			else
				Cancel();
			return true;
		}
		if (m_eTool != GRAY_EMWTool.PAN)
		{
			Cancel();
			return true;
		}
		if (!m_bToolbar)
		{
			m_bToolbar = true;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void Cancel()
	{
		if (m_eTool == GRAY_EMWTool.RED_X && m_bRedActive)
			m_bRedLock = true;
		if (m_eTool == GRAY_EMWTool.POINTER && !m_bPinned)
			m_bPointer = false;
		m_eChoice = GRAY_EMWChoice.NONE;
		m_eBranch = GRAY_EMWBranch.NONE;
		m_bRecentActions = false;
		m_Polar = null;
		m_FromPoint = null;
		m_bRouteDraw = false;
		m_Graphics.Selection.Clear();
		m_aDraftChecks.Clear();
		m_bEditingRoute = false;
		if (m_bEditTools)
			m_aToolOrder.Copy(m_aPreviousOrder);
		m_bEditTools = false;
		m_iFirstSlot = -1;
		m_eTool = GRAY_EMWTool.PAN;
		m_eSheet = GRAY_EMWSheet.NONE;
		m_aDraft.Clear();
	}

	//------------------------------------------------------------------------------------------------
	void Tool(GRAY_EMWTool tool)
	{
		Cancel();
		m_eTool = tool;
		m_bToolbar = true;
	}

	//------------------------------------------------------------------------------------------------
	void ResetRoute(bool received = false)
	{
		m_iLeg = -1;
		m_Route = new GRAY_MWRoute();
		m_aRoute.Clear();
		m_bReceivedRoute = received;
	}

	//------------------------------------------------------------------------------------------------
	protected void SaveRoute()
	{
		if (m_aDraft.Count() < 2)
			return;
		if (!m_bEditingRoute)
			ResetRoute();
		m_iLeg = -1;
		m_aRoute.Copy(m_aDraft);
		m_Route.Checks.Copy(m_aDraftChecks);
		Enable(L_ROUTE);
		Cancel();
		m_eSheet = GRAY_EMWSheet.ROUTE_CARD;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearOverlays()
	{
		if (m_eSheet != GRAY_EMWSheet.CLEAR_CONTENT || m_iClearLocks != 3 || !m_iClearGroups)
			return;
		Cancel();
		if (m_iClearGroups & 1)
		{
			m_Target = null;
			m_Selected = null;
			m_Destination = null;
			m_Quick = null;
			ClearRed(true);
			m_Paired = null;
			m_CompassPoint = null;
			if (m_LineStart || m_LineEnd)
				ClearRange();
			m_bPointer = false;
			m_bPinned = false;
			m_aPoints.Clear();
		}
		if (m_iClearGroups & 2)
			ResetRoute();
		if (m_iClearGroups & 4)
		{
			m_Paired = null;
			ClearRange();
		}
		if (m_iClearGroups & 8)
			m_Graphics.Items.Clear();
		if (m_iClearGroups & 16)
			m_aViews.Clear();
		m_iClearLocks = 0;
	}

	//------------------------------------------------------------------------------------------------
	// A faction change revokes the previous network's imported overlays.
	// Locally authored map points and routes stay with their author.
	void ClearShared()
	{
		m_Target = null;
		if (m_eSheet == GRAY_EMWSheet.HOUND || m_eSheet == GRAY_EMWSheet.SELECTION || m_eSheet == GRAY_EMWSheet.DELETE_SELECTION)
			Cancel();
		if (m_bReceivedRoute)
		{
			if (m_bEditingRoute || m_eSheet == GRAY_EMWSheet.ROUTE_CARD || m_eSheet == GRAY_EMWSheet.ROUTE_REMOVE)
				Cancel();
			ResetRoute();
		}
		for (int i = m_aPoints.Count() - 1; i >= 0; i--)
		{
			GRAY_MWPoint point = m_aPoints[i];
			if (!point.m_bReceived)
				continue;
			if (point == m_Selected)
				Cancel();
			RemovePoint(point);
		}
	}

	//------------------------------------------------------------------------------------------------
	void RemovePoint(GRAY_MWPoint point)
	{
		if (!point)
			return;
		DetachPoint(point);
		if (point == m_Destination)
			m_Destination = null;
		if (point == m_Selected)
			m_Selected = null;
		if (point == m_Target)
			m_Target = null;
		m_aPoints.RemoveItemOrdered(point);
	}

	//------------------------------------------------------------------------------------------------
	void Mark(vector position, int kind, string code = "")
	{
		if (kind < 0 || kind > 4 || !InBounds(position))
		{
			m_sNotice = "Invalid map point";
			return;
		}
		if (m_aPoints.Count() >= CAPACITY)
		{
			m_sNotice = "Point limit reached";
			return;
		}
		m_iNumber++;
		array<string> codes = {"F", "N", "H", "U", "X"};
		if (code.IsEmpty())
			code = m_sPrefix;
		if (code.IsEmpty())
			code = codes[kind];
		m_Selected = new GRAY_MWPoint(code + "." + m_iNumber.ToString(2), position, kind);
		m_iHiddenKinds &= ~(1 << kind);
		m_aPoints.Insert(m_Selected);
		Enable(L_POINTS);
	}

	//------------------------------------------------------------------------------------------------
	bool KindVisible(int kind)
	{
		return (m_iHiddenKinds & (1 << kind)) == 0;
	}

	//------------------------------------------------------------------------------------------------
	bool InBounds(vector pos)
	{
		SCR_MapEntity carto = SCR_MapEntity.GetMapInstance();
		if (!carto)
			return true;
		vector low = carto.Offset();
		vector high = low + carto.Size();
		return pos[0] >= low[0] && pos[0] <= high[0] && pos[2] >= low[2] && pos[2] <= high[2];
	}

	//------------------------------------------------------------------------------------------------
	void Focus(vector pos, bool closeUp = false)
	{
		m_bFollow = false;
		m_vCenter = pos;
		if (closeUp)
			Zoom(9 - m_iZoom, Origin());
	}

	//------------------------------------------------------------------------------------------------
	protected void SetRange(vector start, vector end, int mode, GRAY_MWPoint first = null, GRAY_MWPoint last = null)
	{
		m_aMeasure.Clear();
		m_aMeasure.Insert(start);
		m_aMeasure.Insert(end);
		m_iMeasureMode = mode;
		m_LineStart = first;
		m_LineEnd = last;
		Enable(L_RANGE);
	}

	//------------------------------------------------------------------------------------------------
	void ClearRange()
	{
		m_LineStart = null;
		m_LineEnd = null;
		m_aMeasure.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshRange()
	{
		if (m_aMeasure.Count() != 2)
			return;
		if (m_LineStart)
			m_aMeasure[0] = m_LineStart.m_vPosition;
		if (m_LineEnd)
			m_aMeasure[1] = m_LineEnd.m_vPosition;
	}

	//------------------------------------------------------------------------------------------------
	protected void DetachPoint(GRAY_MWPoint point)
	{
		if (m_Paired == point)
			m_Paired = null;
		if (m_CompassPoint == point)
			m_CompassPoint = null;
		if (m_FromPoint == point || (m_Polar && m_Polar.Source == point))
			Cancel();
		if (m_LineStart == point || m_LineEnd == point)
			ClearRange();
	}

	//------------------------------------------------------------------------------------------------
	//! Holding the toolbar remembers the last fix. Delete and Quit forget it.
	void ClearRed(bool forget)
	{
		if (m_RedX)
		{
			DetachPoint(m_RedX);
			if (m_Destination == m_RedX)
				m_Destination = null;
			if (m_Target == m_RedX)
				m_Target = null;
		}
		m_bRedActive = false;
		m_bRedLock = false;
		if (forget)
			m_RedX = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveMark(GRAY_MWPoint point, vector pos)
	{
		point.m_vPosition = pos;
		RefreshRange();
		if (m_eSheet != GRAY_EMWSheet.DETAIL)
			Cancel();
		Focus(pos);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWPoint EditPoint()
	{
		if (m_eSheet == GRAY_EMWSheet.DETAIL && m_Selected && m_aPoints.Contains(m_Selected))
			return m_Selected;
		return RingPoint();
	}

	//------------------------------------------------------------------------------------------------
	void SetPointHeight(float height)
	{
		GRAY_MWPoint point = EditPoint();
		if (!point || point == m_RedX)
			return;
		vector pos = point.m_vPosition;
		pos[1] = height;
		point.m_vPosition = pos;
		RefreshRange();
	}

	//------------------------------------------------------------------------------------------------
	void FineAdjust(GRAY_MWPoint point)
	{
		if (!point)
			return;
		if (point == m_RedX)
			Tool(GRAY_EMWTool.MOVE_RED);
		else
		{
			m_Selected = point;
			Tool(GRAY_EMWTool.MOVE);
		}
		Focus(point.m_vPosition, true);
	}

	//------------------------------------------------------------------------------------------------
	void ToggleBranch(GRAY_EMWBranch branch)
	{
		if (!RingPoint())
			return;
		if (m_eBranch == branch)
			m_eBranch = GRAY_EMWBranch.NONE;
		else
			m_eBranch = branch;
	}

	//------------------------------------------------------------------------------------------------
	//! Red X is never inserted into the persistent point list. Place Marker
	//! makes an independent point at that fix, leaving the X available.
	void MarkAction(GRAY_EMWAction action, int value)
	{
		GRAY_MWPoint point = RingPoint();
		if (!point)
			return;
		bool red = point == m_RedX;
		switch (action)
		{
			case GRAY_EMWAction.MARK_MORE:
				ToggleBranch(value);
				break;
			case GRAY_EMWAction.MARK_FINE:
				FineAdjust(point);
				break;
			case GRAY_EMWAction.MARK_LINE:
			case GRAY_EMWAction.MARK_BULL:
				Tool(GRAY_EMWTool.RANGE);
				m_iRangeMode = R_LINE;
				if (action == GRAY_EMWAction.MARK_BULL)
					m_iRangeMode = R_BULL;
				m_FromPoint = point;
				m_aDraft.Insert(point.m_vPosition);
				break;
			case GRAY_EMWAction.MARK_PAIR:
				if (m_Paired == point)
					m_Paired = null;
				else if (!m_bLocated)
				{
					m_sNotice = "Location off";
					return;
				}
				else
				{
					m_Paired = point;
					Enable(L_RANGE);
				}
				Cancel();
				break;
			case GRAY_EMWAction.MARK_COMPASS:
				if (m_CompassPoint == point)
					m_CompassPoint = null;
				else
					m_CompassPoint = point;
				Cancel();
				break;
			case GRAY_EMWAction.MARK_POLAR:
				Cancel();
				m_Polar = new GRAY_MWPolar();
				m_Polar.Source = point;
				m_eSheet = GRAY_EMWSheet.POLAR;
				break;
			case GRAY_EMWAction.RED_NAV:
				if (!red)
					return;
				if (m_Destination == point)
				{
					m_Destination = null;
					Cancel();
					return;
				}
				if (!m_bLocated)
				{
					m_sNotice = "Location off";
					return;
				}
				m_Target = point;
				Choose(GRAY_EMWAction.TRACK, 0);
				break;
			case GRAY_EMWAction.RED_PLACE:
				if (!red)
					return;
				if (m_aPoints.Count() >= CAPACITY)
				{
					m_sNotice = "Point limit reached";
					return;
				}
				if (value < 0)
					value = 3;
				Mark(point.m_vPosition, value);
				Cancel();
				ShowPointSheet(GRAY_EMWSheet.RADIAL);
				break;
			case GRAY_EMWAction.RED_CLEAR:
				if (red)
				{
					Cancel();
					ClearRed(true);
				}
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void ApplyPolar()
	{
		if (m_eSheet != GRAY_EMWSheet.POLAR || !m_Polar || !m_Polar.Source)
			return;
		GRAY_MWPoint point = m_Polar.Source;
		vector pos = m_Polar.Destination();
		if (!InBounds(pos) || vector.DistanceXZ(point.m_vPosition, pos) < 0.05)
		{
			m_sNotice = "Invalid map position";
			return;
		}
		GRAY_MWPoint end;
		if (m_Polar.Output != 1)
		{
			if (m_aPoints.Count() >= CAPACITY)
			{
				m_sNotice = "Point limit reached";
				return;
			}
			Mark(pos, m_Polar.Kind);
			end = m_Selected;
		}
		if (m_Polar.Output != 0)
			SetRange(point.m_vPosition, pos, R_LINE, point, end);
		Cancel();
		Focus(pos);
	}

	//------------------------------------------------------------------------------------------------
	void RedControl(bool held)
	{
		bool placing = m_eTool == GRAY_EMWTool.RED_X;
		Cancel();
		if (held)
		{
			if (m_bRedActive || placing)
			{
				ClearRed(false);
				return;
			}
			if (!m_RedX)
				return;
			m_bRedActive = true;
		}
		else if (placing)
			return;

		m_bRedLock = false;
		Tool(GRAY_EMWTool.RED_X);
	}

	//------------------------------------------------------------------------------------------------
	bool EnterGrid(string entry)
	{
		entry.Replace(" ", "");
		if (entry.Length() != 10)
			return false;
		for (int i; i < entry.Length(); i++)
		{
			if (!"0123456789".Contains(entry[i]))
				return false;
		}
		vector pos = Vector(entry.Substring(0, 5).ToInt(), 0, entry.Substring(5, 5).ToInt());
		if (!InBounds(pos))
			return false;
		GRAY_MWPoint point = EditPoint();
		if (point)
		{
			MoveMark(point, Terrain(pos));
			return true;
		}
		Focus(pos);
		if (m_eTool == GRAY_EMWTool.PIN || m_eTool == GRAY_EMWTool.CASEVAC || m_eTool == GRAY_EMWTool.QUICK_NAV)
			Touch(Origin(), false);
		else
			Cancel();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void CompleteShape()
	{
		if (m_aDraft.Count() < 2 || (m_iDrawing == 2 && m_aDraft.Count() < 3))
			return;
		if (m_Graphics.Add(m_iDrawing, m_aDraft))
			Cancel();
		else
		{
			m_sNotice = "Expand the drawing";
			if (m_iDrawing < 2)
				m_aDraft.RemoveOrdered(1);
		}
	}

	//------------------------------------------------------------------------------------------------
	void FinishLasso()
	{
		if (m_eTool != GRAY_EMWTool.LASSO || m_aDraft.Count() < 3)
			return;
		m_Graphics.Enclose(this);
		m_eTool = GRAY_EMWTool.PAN;
		m_eSheet = GRAY_EMWSheet.SELECTION;
		m_aDraft.Clear();
	}

	//------------------------------------------------------------------------------------------------
	bool Sketching()
	{
		return m_eTool == GRAY_EMWTool.LASSO || (m_eTool == GRAY_EMWTool.DRAW && m_iDrawing == 3) || (m_eTool == GRAY_EMWTool.ROUTE && m_bRouteDraw);
	}

	//------------------------------------------------------------------------------------------------
	void TracePoint(vector pixel)
	{
		if (m_aDraft.Count() >= 96 || (m_eTool == GRAY_EMWTool.ROUTE && m_aDraft.Count() >= MAX_LEGS))
			return;
		vector pos = Ground(pixel);
		if (!InBounds(pos))
			return;
		float spacing = 14;
		if (m_eTool == GRAY_EMWTool.ROUTE)
			spacing = 36;
		if (m_aDraft.IsEmpty() || vector.DistanceXZ(m_aDraft[m_aDraft.Count() - 1], pos) >= spacing * m_fMetres)
			m_aDraft.Insert(pos);
	}

	//------------------------------------------------------------------------------------------------
	bool CanLinkRange(GRAY_MWPoint point = null)
	{
		return m_eTool == GRAY_EMWTool.RANGE && (m_iRangeMode == R_LINE || m_iRangeMode == R_BULL) && (!point || point != m_FromPoint);
	}

	//------------------------------------------------------------------------------------------------
	//! Reuse the same projected hit as a marker tap. Dynamic range handles
	//! and circles keep free placement even when they lie over a marker.
	void LinkRange(int id)
	{
		if (!CanLinkRange())
			return;
		GRAY_MWPoint point;
		if (id == RED_CONTACT && m_bRedActive)
			point = m_RedX;
		else if (m_aPoints.IsIndexValid(id - 1))
			point = m_aPoints[id - 1];
		if (point)
			Measure(point.m_vPosition, point);
	}

	//------------------------------------------------------------------------------------------------
	protected void Measure(vector pos, GRAY_MWPoint point = null)
	{
		if (m_aDraft.IsEmpty())
		{
			m_FromPoint = point;
			m_aDraft.Insert(pos);
			return;
		}
		float length = vector.DistanceXZ(m_aDraft[0], pos);
		if (length < 0.05 || (m_iRangeMode == R_BULL && length < 10))
		{
			m_sNotice = "Choose a farther point";
			return;
		}
		m_aDraft.Insert(pos);
		if (m_iRangeMode == R_CIRCLE)
		{
			if (!m_Graphics.Add(0, m_aDraft))
				m_sNotice = "Drawing limit reached";
			else
				m_Graphics.Current.Name = "R&B " + m_Graphics.Current.Name;
		}
		else
		{
			SetRange(m_aDraft[0], pos, m_iRangeMode, m_FromPoint, point);
		}
		Cancel();
	}

	//------------------------------------------------------------------------------------------------
	void Touch(vector pixels, bool held, int holdAction = 0)
	{
		vector pos = Ground(pixels);
		if (m_eTool != GRAY_EMWTool.PAN && !InBounds(pos))
		{
			m_sNotice = "Outside map";
			return;
		}
		switch (m_eTool)
		{
			case GRAY_EMWTool.QUICK_NAV:
				if (!m_bLocated)
				{
					m_sNotice = "Location off";
					return;
				}
				m_Quick = new GRAY_MWPoint("Quick Nav", pos, 4);
				m_Destination = m_Quick;
				m_iLeg = -1;
				Cancel();
				return;
			case GRAY_EMWTool.CASEVAC:
				if (m_aPoints.Count() >= CAPACITY)
				{
					m_sNotice = "Point limit reached";
					return;
				}
				Mark(pos, 0, "CASEVAC");
				m_Selected.m_bMedical = true;
				Cancel();
				Focus(pos);
				m_eDetailParent = GRAY_EMWSheet.NONE;
				m_eSheet = GRAY_EMWSheet.DETAIL;
				return;
			case GRAY_EMWTool.POINTER:
				m_vPointer = pos;
				m_bPointer = true;
				m_bPinned = true;
				Cancel();
				return;
			case GRAY_EMWTool.ELEVATION:
				Focus(pos);
				return;
			case GRAY_EMWTool.MOVE_DRAWING:
				if (m_Graphics.Move(pos, this))
					Cancel();
				else
					m_sNotice = "Outside map";
				return;
			case GRAY_EMWTool.LASSO:
				TracePoint(pixels);
				return;
			case GRAY_EMWTool.DRAW:
				if (m_aDraft.Count() < 96)
					m_aDraft.Insert(pos);
				if (m_iDrawing < 2 && m_aDraft.Count() == 2)
					CompleteShape();
				return;
			case GRAY_EMWTool.RANGE:
				Measure(pos);
				return;
			case GRAY_EMWTool.ROUTE:
			{
				if (m_aDraft.Count() >= MAX_LEGS)
				{
					m_sNotice = "Route limit reached";
					return;
				}
				if (held && !m_aDraft.IsEmpty())
					m_aDraftChecks.Insert(m_aDraft.Count());
				m_aDraft.Insert(pos);
				return;
			}
			case GRAY_EMWTool.MOVE:
			{
				if (m_Selected)
					MoveMark(m_Selected, pos);
				return;
			}
			case GRAY_EMWTool.MOVE_RED:
			{
				if (m_bRedActive && m_RedX)
					MoveMark(m_RedX, pos);
				return;
			}
			case GRAY_EMWTool.RED_X:
				if (!m_RedX)
					m_RedX = new GRAY_MWPoint("Red X", pos, 4);
				m_RedX.m_vPosition = pos;
				m_bRedActive = true;
				RefreshRange();
				return;
			case GRAY_EMWTool.PIN:
			{
				Mark(pos, m_iKind);
				return;
			}
		}

		if (held && !m_fPaneWidth && m_eSheet == GRAY_EMWSheet.NONE)
		{
			if (!holdAction || !m_bToolbar)
				m_bToolbar = !m_bToolbar;
			else if (holdAction == 1)
				Mark(pos, m_iKind);
			else if (holdAction == 2 && InBounds(pos))
			{
				Tool(GRAY_EMWTool.RED_X);
				Touch(pixels, false);
				Cancel();
			}
		}
		else if (!held && m_eSheet == GRAY_EMWSheet.NONE && !m_fPaneWidth && m_Graphics.Pick(pos, 20 * m_fMetres))
		{
			m_eShapeParent = GRAY_EMWSheet.NONE;
			m_eSheet = GRAY_EMWSheet.SHAPE_CARD;
			Focus(m_Graphics.Current.Center());
		}
	}

	//------------------------------------------------------------------------------------------------
	// Negative is the live self marker. Placed points use their one-based list index.
	void Pick(int index)
	{
		if (index == RED_CONTACT && m_bRedActive && m_RedX)
		{
			// Opening and dismissing the wheel alone must not lock a movable X.
			if (m_eTool != GRAY_EMWTool.RED_X)
				Cancel();
			ShowPointSheet(GRAY_EMWSheet.RED_RING);
			return;
		}
		if (index < 0 && m_bLocated)
		{
			Cancel();
			Recenter();
			m_eSheet = GRAY_EMWSheet.SELF_RING;
			return;
		}
		if (!Visible(L_POINTS) || !m_aPoints.IsIndexValid(index - 1))
			return;
		Cancel();
		m_Selected = m_aPoints[index - 1];
		ShowPointSheet(GRAY_EMWSheet.RADIAL);
	}

	//------------------------------------------------------------------------------------------------
	void SaveView(string name)
	{
		if (m_aViews.IsIndexValid(m_iViewEdit))
		{
			m_aViews[m_iViewEdit].Name = name;
			return;
		}
		if (m_aViews.Count() >= 24)
			return;
		GRAY_MWBookmark saved = new GRAY_MWBookmark();
		saved.Name = name;
		saved.Center = m_vCenter;
		saved.Zoom = m_iZoom;
		saved.Metres = m_fMetres;
		m_aViews.InsertAt(saved, 0);
	}

	//------------------------------------------------------------------------------------------------
	void ShowPane(GRAY_EMWSheet sheet)
	{
		bool close = m_eSheet == sheet;
		Cancel();
		m_bToolbar = true;
		if (!close)
			m_eSheet = sheet;
	}

	//------------------------------------------------------------------------------------------------
	void Choose(GRAY_EMWAction action, int value, bool held = false)
	{
		switch (action)
		{
			case GRAY_EMWAction.CANCEL: Cancel(); break;
			case GRAY_EMWAction.TOOLS:
				if (!m_bToolbar && !held)
					m_bToolbar = true;
				else
					ShowPane(GRAY_EMWSheet.TOOLS);
				break;
			case GRAY_EMWAction.LAYERS: ShowPane(GRAY_EMWSheet.LAYERS); break;
			case GRAY_EMWAction.OBJECTS: ShowPane(GRAY_EMWSheet.OBJECTS); break;
			case GRAY_EMWAction.PREFERENCES:
				if (m_eSheet != GRAY_EMWSheet.PREFERENCES)
					m_sPreferenceFilter = "";
				Cancel();
				m_eSheet = GRAY_EMWSheet.PREFERENCES;
				m_iPreferencePage = value;
				break;
			case GRAY_EMWAction.EDIT_TOOLS:
				m_bEditTools = !m_bEditTools;
				if (m_bEditTools)
					m_aPreviousOrder.Copy(m_aToolOrder);
				m_iFirstSlot = -1;
				break;
			case GRAY_EMWAction.TOOL_SLOT:
				if (!m_bEditTools || !m_aToolOrder.IsIndexValid(value))
					break;
				if (!m_aToolOrder.IsIndexValid(m_iFirstSlot))
					m_iFirstSlot = value;
				else
				{
					int from = m_aToolOrder[m_iFirstSlot];
					m_aToolOrder[m_iFirstSlot] = m_aToolOrder[value];
					m_aToolOrder[value] = from;
					m_iFirstSlot = -1;
				}
				break;
			case GRAY_EMWAction.TOOLBARS:
				ShowPane(GRAY_EMWSheet.TOOLBARS);
				if (value)
					m_aToolOrder.Clear();
				break;
			case GRAY_EMWAction.GRID_LIST: m_bToolList = !m_bToolList; break;
			case GRAY_EMWAction.BASEMAP:
				if (value)
					m_iLayers &= ~(1 << L_RASTER);
				else
					Enable(L_RASTER);
				break;
			case GRAY_EMWAction.MAP_TAB: m_iMapTab = value; break;
			case GRAY_EMWAction.BRIGHTNESS: ShowPane(GRAY_EMWSheet.BRIGHTNESS); break;
			case GRAY_EMWAction.EXIT_TAK: ShowPane(GRAY_EMWSheet.EXIT); break;
			case GRAY_EMWAction.HISTORY:
				m_bRecentActions = false;
				m_eTool = GRAY_EMWTool.PAN;
				m_eSheet = GRAY_EMWSheet.HISTORY;
				break;
			case GRAY_EMWAction.POINT_ACTIONS:
				if (m_eSheet == GRAY_EMWSheet.HISTORY && m_aPoints.IsIndexValid(value))
				{
					m_bRecentActions = !m_bRecentActions || m_Selected != m_aPoints[value];
					m_Selected = m_aPoints[value];
				}
				break;
			case GRAY_EMWAction.OPEN_KIND:
				m_iFolder = value;
				m_eSheet = GRAY_EMWSheet.FOLDERS;
				if (value >= 0)
					m_eSheet = GRAY_EMWSheet.MARKERS;
				break;
			case GRAY_EMWAction.TOGGLE_KIND:
				m_iHiddenKinds = m_iHiddenKinds ^ (1 << value);
				Enable(L_POINTS);
				break;
			case GRAY_EMWAction.SYMBOL:
				m_eBranch = GRAY_EMWBranch.NONE;
				m_eSheet = GRAY_EMWSheet.SYMBOL;
				break;
			case GRAY_EMWAction.CHANGE_KIND:
				if (m_Selected)
				{
					m_Selected.m_iKind = value;
					m_iHiddenKinds &= ~(1 << value);
				}
				ShowPointSheet(GRAY_EMWSheet.RADIAL);
				break;
			case GRAY_EMWAction.MEASURE_POINT:
				if (m_Selected && m_bLocated)
				{
					SetRange(m_vFix, m_Selected.m_vPosition, R_LINE, null, m_Selected);
					Cancel();
				}
				else if (!m_bLocated)
					m_sNotice = "Location off";
				break;
			case GRAY_EMWAction.CENTER_POINT:
				if (m_Selected)
					Focus(m_Selected.m_vPosition, held);
				break;
			case GRAY_EMWAction.REMOVE_VIEW:
				if (m_aViews.IsIndexValid(value))
				{
					m_iViewEdit = value;
					m_eSheet = GRAY_EMWSheet.REMOVE_VIEW;
				}
				break;
			case GRAY_EMWAction.DELETE_VIEW:
				if (m_eSheet == GRAY_EMWSheet.REMOVE_VIEW && m_aViews.IsIndexValid(m_iViewEdit))
					m_aViews.RemoveOrdered(m_iViewEdit);
				Back();
				break;
			case GRAY_EMWAction.BOOKMARK:
				if (m_aViews.IsIndexValid(value))
				{
					Focus(m_aViews[value].Center);
					m_iZoom = m_aViews[value].Zoom;
					m_fMetres = m_aViews[value].Metres;
				}
				break;
			case GRAY_EMWAction.ROUTE_DRAW: m_bRouteDraw = !m_bRouteDraw; break;
			case GRAY_EMWAction.DRAWINGS: ShowPane(GRAY_EMWSheet.DRAWINGS); break;
			case GRAY_EMWAction.DRAW_TYPE:
				if (m_Graphics.Items.Count() >= GRAY_MWGraphics.LIMIT)
				{
					m_sNotice = "Drawing limit reached";
					break;
				}
				m_iDrawing = value;
				Tool(GRAY_EMWTool.DRAW);
				break;
			case GRAY_EMWAction.DRAW_ITEM:
				if (m_Graphics.Items.IsIndexValid(value))
				{
					m_Graphics.Current = m_Graphics.Items[value];
					m_eShapeParent = m_eSheet;
					m_eSheet = GRAY_EMWSheet.SHAPE_CARD;
					Focus(m_Graphics.Current.Center(), held);
				}
				break;
			case GRAY_EMWAction.DRAW_HIDE_ALL: m_Graphics.Visible = !m_Graphics.Visible; break;
			case GRAY_EMWAction.SHAPE_LABEL:
				if (m_Graphics.Current)
					m_Graphics.Current.Label = !m_Graphics.Current.Label;
				break;
			case GRAY_EMWAction.SHAPE_VISIBLE:
				if (m_Graphics.Items.IsIndexValid(value))
				{
					GRAY_MWDrawing shape = m_Graphics.Items[value];
					shape.Visible = !shape.Visible;
					m_Graphics.Visible = true;
				}
				break;
			case GRAY_EMWAction.GEOFENCE: ShowPane(GRAY_EMWSheet.FENCES); break;
			case GRAY_EMWAction.FENCE_MODE:
				if (m_Graphics.Current && m_Graphics.Current.Kind != 3)
				{
					m_Graphics.Current.Watch = (m_Graphics.Current.Watch + 1) % 4;
					m_Graphics.Current.HasFix = false;
					m_Graphics.Current.Sample(m_vFix, m_bLocated);
				}
				break;
			case GRAY_EMWAction.DRAW_MOVE:
				if (m_Graphics.Current)
					Tool(GRAY_EMWTool.MOVE_DRAWING);
				break;
			case GRAY_EMWAction.CLEAR_SHAPE:
				if (m_eSheet == GRAY_EMWSheet.SHAPE_REMOVE && m_Graphics.Current)
				{
					m_Graphics.Items.RemoveItemOrdered(m_Graphics.Current);
					m_eSheet = GRAY_EMWSheet.DRAWINGS;
				}
				else if (m_Graphics.Current)
					m_eSheet = GRAY_EMWSheet.SHAPE_REMOVE;
				break;
			case GRAY_EMWAction.LASSO: Tool(GRAY_EMWTool.LASSO); break;
			case GRAY_EMWAction.LASSO_DONE: FinishLasso(); break;
			case GRAY_EMWAction.LASSO_SELECT:
				if (m_Graphics.Selection.IsIndexValid(value))
				{
					GRAY_MWSelection row = m_Graphics.Selection[value];
					row.Checked = !row.Checked;
				}
				break;
			case GRAY_EMWAction.LASSO_FOCUS:
				if (m_Graphics.Selection.IsIndexValid(value))
					Focus(m_Graphics.Selection[value].Position, held);
				break;
			case GRAY_EMWAction.LASSO_ALL:
				bool all = m_Graphics.CheckedCount() == m_Graphics.Selection.Count();
				foreach (GRAY_MWSelection entry : m_Graphics.Selection)
					entry.Checked = !all;
				break;
			case GRAY_EMWAction.LASSO_DELETE:
				if (m_eSheet == GRAY_EMWSheet.DELETE_SELECTION)
				{
					m_Graphics.DeleteChecked(this);
					Cancel();
				}
				else if (m_Graphics.CheckedCount() > 0)
					m_eSheet = GRAY_EMWSheet.DELETE_SELECTION;
				break;
			case GRAY_EMWAction.POINTER:
				if (held)
				{
					m_bPointer = false;
					Cancel();
					break;
				}
				if (m_eTool == GRAY_EMWTool.POINTER)
				{
					m_bPinned = true;
					m_vPointer = m_vCenter;
					Cancel();
					break;
				}
				m_bPinned = false;
				m_bPointer = true;
				Tool(GRAY_EMWTool.POINTER);
				break;
			case GRAY_EMWAction.ELEVATION: Tool(GRAY_EMWTool.ELEVATION); break;
			case GRAY_EMWAction.HOUND:
				if (m_Destination || m_iLeg >= 0)
				{
					m_Destination = null;
					m_iLeg = -1;
					break;
				}
				m_Target = null;
				ShowPane(GRAY_EMWSheet.HOUND);
				break;
			case GRAY_EMWAction.DESTINATION:
				if (value < 0 && m_bRedActive)
					m_Target = m_RedX;
				else if (m_aPoints.IsIndexValid(value))
					m_Target = m_aPoints[value];
				break;
			case GRAY_EMWAction.TRACK:
				if (m_Target && m_bLocated && ((m_Target == m_RedX && m_bRedActive) || m_aPoints.Contains(m_Target)))
				{
					m_Destination = m_Target;
					m_iLeg = -1;
					Cancel();
					Recenter();
				}
				break;
			case GRAY_EMWAction.SELF: ShowPane(GRAY_EMWSheet.SELF); break;
			case GRAY_EMWAction.DETAILS:
				m_eBranch = GRAY_EMWBranch.NONE;
				m_eDetailParent = m_eSheet;
				m_eSheet = GRAY_EMWSheet.DETAIL;
				break;
			case GRAY_EMWAction.COMPASS:
				if (held)
					ShowPane(GRAY_EMWSheet.ORIENTATION);
				else if (m_bLocated)
					m_bTrackUp = !m_bTrackUp;
				else
					m_sNotice = "Location off";
				break;
			case GRAY_EMWAction.CENTER: Recenter(); break;
			case GRAY_EMWAction.ZOOM: Zoom(value, Origin()); break;
			case GRAY_EMWAction.RANGE_MODE:
				if (value >= R_CIRCLE && value <= R_BULL)
				{
					m_FromPoint = null;
					m_iRangeMode = value;
					m_aDraft.Clear();
				}
				break;
			case GRAY_EMWAction.RANGE:
				Tool(GRAY_EMWTool.RANGE);
				m_iRangeMode = R_LINE;
				if (value && m_bLocated)
					m_aDraft.Insert(m_vFix);
				break;
			case GRAY_EMWAction.QUICK_NAV: Tool(GRAY_EMWTool.QUICK_NAV); break;
			case GRAY_EMWAction.CASEVAC: Tool(GRAY_EMWTool.CASEVAC); break;
			case GRAY_EMWAction.PACKAGES: ShowPane(GRAY_EMWSheet.PACKAGES); break;
			case GRAY_EMWAction.PACK_ITEMS: ShowPane(GRAY_EMWSheet.PACK_ITEMS); break;
			case GRAY_EMWAction.CLEAR_CONTENT:
				m_iClearLocks = 0;
				if (m_eSheet == GRAY_EMWSheet.ERASE_MAP)
					m_eSheet = GRAY_EMWSheet.CLEAR_CONTENT;
				else
				{
					m_iClearGroups = 15;
					ShowPane(GRAY_EMWSheet.CLEAR_CONTENT);
				}
				break;
			case GRAY_EMWAction.CLEAR_LOCK: m_iClearLocks = m_iClearLocks ^ value; break;
			case GRAY_EMWAction.CLEAR_GROUP:
				m_iClearGroups = m_iClearGroups ^ value;
				m_iClearLocks = 0;
				break;
			case GRAY_EMWAction.CLEAR_PICK:
				m_iClearGroups = 0;
				m_iClearLocks = 0;
				m_eSheet = GRAY_EMWSheet.ERASE_MAP;
				break;
			case GRAY_EMWAction.ERASE_MAP: ClearOverlays(); break;
			case GRAY_EMWAction.ROUTES: ShowPane(GRAY_EMWSheet.ROUTES); break;
			case GRAY_EMWAction.ROUTE_TYPE: ShowPane(GRAY_EMWSheet.ROUTE_TYPE); break;
			case GRAY_EMWAction.ROUTE: Tool(GRAY_EMWTool.ROUTE); break;
			case GRAY_EMWAction.ROUTE_POINT:
				if (!m_aRoute.IsIndexValid(value))
					break;
				if (m_eSheet != GRAY_EMWSheet.ROUTE_CARD)
					ShowPane(GRAY_EMWSheet.ROUTE_CARD);
				Enable(L_ROUTE);
				Focus(m_aRoute[value], held);
				break;
			case GRAY_EMWAction.ROUTE_EDIT:
				Tool(GRAY_EMWTool.ROUTE);
				m_bEditingRoute = true;
				m_aDraft.Copy(m_aRoute);
				m_aDraftChecks.Copy(m_Route.Checks);
				break;
			case GRAY_EMWAction.ROUTE_COLOR: m_Route.Shade = (m_Route.Shade + 1) % 4; break;
			case GRAY_EMWAction.ROUTE_WIDTH: m_Route.Weight = (m_Route.Weight + 1) % 3; break;
			case GRAY_EMWAction.ROUTE_REVERSE:
				m_iLeg = -1;
				m_Route.Flip(m_aRoute);
				break;
			case GRAY_EMWAction.ROUTE_REMOVE:
				if (m_eSheet == GRAY_EMWSheet.ROUTE_REMOVE)
				{
					ResetRoute();
					m_eSheet = GRAY_EMWSheet.ROUTES;
				}
				else
					m_eSheet = GRAY_EMWSheet.ROUTE_REMOVE;
				break;
			case GRAY_EMWAction.PIN:
				ShowPane(GRAY_EMWSheet.PINS);
				if (!m_aPoints.IsEmpty())
					m_Selected = m_aPoints[m_aPoints.Count() - 1];
				break;
			case GRAY_EMWAction.KIND:
				m_iKind = value;
				Tool(GRAY_EMWTool.PIN);
				m_eSheet = GRAY_EMWSheet.PINS;
				break;
			case GRAY_EMWAction.QUICK:
				RedControl(held);
				break;
			case GRAY_EMWAction.MOVE: Tool(GRAY_EMWTool.MOVE); break;
			case GRAY_EMWAction.REMOVE:
				m_eBranch = GRAY_EMWBranch.NONE;
				m_eDeleteParent = m_eSheet;
				m_eSheet = GRAY_EMWSheet.REMOVE;
				break;
			case GRAY_EMWAction.CONFIRM:
				RemovePoint(m_Selected);
				Cancel();
				if (m_eDeleteParent == GRAY_EMWSheet.HISTORY)
					m_eSheet = GRAY_EMWSheet.HISTORY;
				break;
			case GRAY_EMWAction.LAYER:
				if (value >= L_RASTER && value <= L_TRACKS)
				{
					int flag = 1 << value;
					m_iLayers = m_iLayers ^ flag;
				}
				break;
			case GRAY_EMWAction.RED_OPEN:
				Pick(RED_CONTACT);
				break;
			case GRAY_EMWAction.SELECT:
				m_bRecentActions = false;
				if (!m_aPoints.IsIndexValid(value))
					break;
				m_Selected = m_aPoints[value];
				Enable(L_POINTS);
				m_iHiddenKinds &= ~(1 << m_Selected.m_iKind);
				if (m_eSheet == GRAY_EMWSheet.HISTORY)
					Focus(m_Selected.m_vPosition, held);
				else
					ShowPointSheet(GRAY_EMWSheet.RADIAL, held);
				break;
			case GRAY_EMWAction.UNDO:
				if (!m_aDraft.IsEmpty())
				{
					m_aDraftChecks.RemoveItemOrdered(m_aDraft.Count() - 1);
					m_aDraft.RemoveOrdered(m_aDraft.Count() - 1);
					if (m_aDraft.IsEmpty())
						m_FromPoint = null;
				}
				break;
			case GRAY_EMWAction.FINISH:
				if (m_eTool == GRAY_EMWTool.DRAW)
				{
					CompleteShape();
					break;
				}
				if (m_eTool == GRAY_EMWTool.ROUTE)
					SaveRoute();
				break;
			case GRAY_EMWAction.CLEAR:
				if (value == L_RANGE)
					ClearRange();
				else if (value == L_ROUTE)
					ResetRoute();
				break;
			case GRAY_EMWAction.NAVIGATE:
			case GRAY_EMWAction.TARGET:
				if (!m_bLocated)
				{
					m_sNotice = "Location off";
					break;
				}
				m_iLeg = -1;
				m_Destination = null;
				if (action == GRAY_EMWAction.NAVIGATE)
				{
					m_Destination = m_Selected;
					Enable(L_POINTS);
				}
				else if (!m_aRoute.IsEmpty())
				{
					m_iLeg = 0;
					Enable(L_ROUTE);
				}
				Cancel();
				Recenter();
				break;
			case GRAY_EMWAction.STOP:
				m_Destination = null;
				m_iLeg = -1;
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	// A separate projection keeps the handheld pan, toolbar, sheet and draft
	// intact while the passive display follows the wearer.
	void Mirror(GRAY_MWMap source)
	{
		m_iWidth = MOUNT_WIDTH;
		m_iHeight = 720;
		m_vOrigin = "520 360 0";
		m_vCenter = source.m_vCenter;
		m_vFix = source.m_vFix;
		m_bLocated = source.m_bLocated;
		if (m_bLocated)
			m_vCenter = m_vFix;
		m_fMetres = source.m_fMetres;
		m_fHeading = source.m_fHeading;
		m_fSpeed = source.m_fSpeed;
		m_bTrackUp = source.m_bTrackUp;
		m_iLayers = source.m_iLayers;
		m_iLeg = source.m_iLeg;
		m_Destination = source.m_Destination;
		m_aRoute = source.m_aRoute;
		m_Route = source.m_Route;
		m_Quick = source.m_Quick;
		m_iHiddenKinds = source.m_iHiddenKinds;
		m_RedX = source.m_RedX;
		m_bRedActive = source.m_bRedActive;
		m_bRedLock = source.m_bRedLock;
		m_CompassPoint = source.m_CompassPoint;
		m_Paired = source.m_Paired;
		m_Graphics = source.m_Graphics;
		m_bPointer = source.m_bPointer && source.m_bPinned;
		m_bPinned = m_bPointer;
		m_vPointer = source.m_vPointer;
		m_aPoints = source.m_aPoints;
		m_aMeasure = source.m_aMeasure;
		m_iMeasureMode = source.m_iMeasureMode;
	}
}

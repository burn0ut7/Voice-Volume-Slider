class GRAY_MWPoint
{
	string m_sName;
	vector m_vPosition;
	int m_iKind;
	bool m_bReceived;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWPoint(string name, vector pos, int kind)
	{
		m_sName = name;
		m_vPosition = pos;
		m_iKind = kind;
	}
}

//! Coordinates use world metres. Never changes the player's main MapEntity view or markers.
class GRAY_MWMap
{
	static const int CAPACITY = 48;
	static const int MAX_LEGS = 32;
	static const vector ORIGIN = "360 785 0";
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
	bool m_bReceivedRoute;
	ref array<vector> m_aDraft = {};
	ref array<vector> m_aMeasure = {};
	protected int m_iLayers = 0xFD; // Everything except the coordinate grid.
	GRAY_EMWTool m_eTool;
	GRAY_EMWSheet m_eSheet;
	ref GRAY_MWPoint m_Selected;
	GRAY_MWPoint m_Destination;
	int m_iLeg = -1;
	int m_iNumber;
	int m_iKind;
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
		vector pos = m_vCenter + Offset(screen - Origin());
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
		m_iZoom = Math.ClampInt(m_iZoom + step, 0, 6);
		m_fMetres = 16.0 / Math.Pow(2, m_iZoom);
		if (!m_bFollow)
			Pan(anchor, pivot - Origin());
	}

	//------------------------------------------------------------------------------------------------
	void Resize(GRAY_MWViewport view)
	{
		m_iWidth = view.Width();
		m_iHeight = view.Height();
		m_vOrigin = ORIGIN;
		if (view.Landscape())
		{
			m_iWidth = view.Right();
			m_vOrigin = "732 380 0";
		}
	}

	//------------------------------------------------------------------------------------------------
	vector Origin()
	{
		// Keep the focal point visible beside an open tool sheet.
		if (m_iWidth > MOUNT_WIDTH && m_eSheet != GRAY_EMWSheet.NONE && m_eSheet != GRAY_EMWSheet.RADIAL)
			return "390 488 0";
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
			m_bFollow = false;
			m_bTrackUp = false;
			if (!m_bInitialized)
			{
				SCR_MapEntity carto = SCR_MapEntity.GetMapInstance();
				if (carto)
					m_vCenter = carto.Offset() + carto.Size() * 0.5;
			}
			return;
		}
		m_vFix = body.GetOrigin();
		Physics motion = body.GetPhysics();
		if (motion)
			m_fSpeed = motion.GetVelocity().Length() * 3.6;
		if (m_bFollow || !m_bInitialized)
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
		m_bFollow = true;
		m_vCenter = m_vFix;
		m_eSheet = GRAY_EMWSheet.NONE;
	}

	//------------------------------------------------------------------------------------------------
	bool Back()
	{
		if (m_eSheet != GRAY_EMWSheet.NONE)
		{
			if (m_eSheet == GRAY_EMWSheet.REMOVE)
				m_eSheet = m_eDeleteParent;
			else if (m_eSheet == GRAY_EMWSheet.DETAIL)
				m_eSheet = m_eDetailParent;
			else
				m_eSheet = GRAY_EMWSheet.NONE;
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
	// A faction change revokes the previous network's imported overlays.
	// Locally authored map points and routes stay with their author.
	void ClearShared()
	{
		if (m_bReceivedRoute)
		{
			m_iLeg = -1;
			m_aRoute.Clear();
			m_bReceivedRoute = false;
		}
		for (int i = m_aPoints.Count() - 1; i >= 0; i--)
		{
			GRAY_MWPoint point = m_aPoints[i];
			if (!point.m_bReceived)
				continue;
			if (point == m_Destination)
				m_Destination = null;
			if (point == m_Selected)
			{
				m_Selected = null;
				Cancel();
			}
			m_aPoints.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Mark(vector position, int kind)
	{
		if (m_aPoints.Count() >= CAPACITY)
		{
			m_sNotice = "Point limit reached";
			return;
		}
		m_iNumber++;
		string code = "P";
		if (kind == 4)
			code = "X";
		m_Selected = new GRAY_MWPoint(code + m_iNumber.ToString(2), position, kind);
		m_aPoints.Insert(m_Selected);
		Enable(L_POINTS);
	}

	//------------------------------------------------------------------------------------------------
	void Touch(vector pixels, bool held)
	{
		vector pos = Ground(pixels);
		if (m_eTool != GRAY_EMWTool.PAN)
		{
			SCR_MapEntity carto = SCR_MapEntity.GetMapInstance();
			if (carto)
			{
				vector low = carto.Offset();
				vector high = low + carto.Size();
				if (pos[0] < low[0] || pos[0] > high[0] || pos[2] < low[2] || pos[2] > high[2])
				{
					m_sNotice = "Outside map";
					return;
				}
			}
		}
		switch (m_eTool)
		{
			case GRAY_EMWTool.RANGE:
			case GRAY_EMWTool.ROUTE:
			{
				if (m_aDraft.Count() >= MAX_LEGS)
				{
					m_sNotice = "Route limit reached";
					return;
				}
				m_aDraft.Insert(pos);
				if (m_eTool == GRAY_EMWTool.RANGE && m_aDraft.Count() == 2)
				{
					m_aMeasure.Copy(m_aDraft);
					Enable(L_RANGE);
					Cancel();
				}
				return;
			}
			case GRAY_EMWTool.MOVE:
			{
				if (m_Selected)
					m_Selected.m_vPosition = pos;
				Cancel();
				return;
			}
			case GRAY_EMWTool.PIN:
			{
				Mark(pos, m_iKind);
				Cancel();
				return;
			}
		}

		if (held)
			m_bToolbar = !m_bToolbar;
	}

	//------------------------------------------------------------------------------------------------
	// Negative is the live self marker. Placed points use their one-based list index.
	void Pick(int index)
	{
		if (index < 0 && m_bLocated)
		{
			m_eSheet = GRAY_EMWSheet.SELF;
			return;
		}
		if (!Visible(L_POINTS) || !m_aPoints.IsIndexValid(index - 1))
			return;
		m_Selected = m_aPoints[index - 1];
		m_bFollow = false;
		m_vCenter = m_Selected.m_vPosition;
		m_eSheet = GRAY_EMWSheet.RADIAL;
	}

	//------------------------------------------------------------------------------------------------
	void Choose(GRAY_EMWAction action, int value)
	{
		// Keep exposed tools live above a sheet. Re-selecting the active tab closes it.
		if ((action == GRAY_EMWAction.TOOLS && m_eSheet == GRAY_EMWSheet.TOOLS)
			|| (action == GRAY_EMWAction.PIN && m_eSheet == GRAY_EMWSheet.PINS)
			|| (action == GRAY_EMWAction.LAYERS && m_eSheet == GRAY_EMWSheet.LAYERS)
			|| (action == GRAY_EMWAction.OBJECTS && m_eSheet == GRAY_EMWSheet.OBJECTS))
		{
			m_eSheet = GRAY_EMWSheet.NONE;
			return;
		}
		switch (action)
		{
			case GRAY_EMWAction.CANCEL: Cancel(); break;
			case GRAY_EMWAction.TOOLS: m_eSheet = GRAY_EMWSheet.TOOLS; break;
			case GRAY_EMWAction.LAYERS: m_eSheet = GRAY_EMWSheet.LAYERS; break;
			case GRAY_EMWAction.OBJECTS:
				m_eSheet = GRAY_EMWSheet.OBJECTS;
				break;
			case GRAY_EMWAction.SELF: m_eSheet = GRAY_EMWSheet.SELF; break;
			case GRAY_EMWAction.DETAILS:
				m_eDetailParent = m_eSheet;
				m_eSheet = GRAY_EMWSheet.DETAIL;
				break;
			case GRAY_EMWAction.COMPASS:
				if (m_bLocated)
					m_bTrackUp = !m_bTrackUp;
				else
					m_sNotice = "Location off";
				break;
			case GRAY_EMWAction.CENTER: Recenter(); break;
			case GRAY_EMWAction.ZOOM: Zoom(value, Origin()); break;
			case GRAY_EMWAction.RANGE: Tool(GRAY_EMWTool.RANGE); break;
			case GRAY_EMWAction.ROUTE: Tool(GRAY_EMWTool.ROUTE); break;
			case GRAY_EMWAction.PIN: m_eSheet = GRAY_EMWSheet.PINS; break;
			case GRAY_EMWAction.KIND:
				m_iKind = value;
				Tool(GRAY_EMWTool.PIN);
				break;
			case GRAY_EMWAction.QUICK:
				Cancel();
				Mark(Ground(Origin()), 4);
				break;
			case GRAY_EMWAction.MOVE: Tool(GRAY_EMWTool.MOVE); break;
			case GRAY_EMWAction.REMOVE:
				m_eDeleteParent = m_eSheet;
				m_eSheet = GRAY_EMWSheet.REMOVE;
				break;
			case GRAY_EMWAction.CONFIRM:
				if (m_Selected == m_Destination)
					m_Destination = null;
				m_aPoints.RemoveItemOrdered(m_Selected);
				m_Selected = null;
				Cancel();
				break;
			case GRAY_EMWAction.LAYER:
				if (value >= L_RASTER && value <= L_TRACKS)
				{
					int flag = 1 << value;
					m_iLayers = m_iLayers ^ flag;
				}
				break;
			case GRAY_EMWAction.SELECT:
				if (!m_aPoints.IsIndexValid(value))
					break;
				m_eDetailParent = m_eSheet;
				m_Selected = m_aPoints[value];
				Enable(L_POINTS);
				m_bFollow = false;
				m_vCenter = m_Selected.m_vPosition;
				m_eSheet = GRAY_EMWSheet.DETAIL;
				break;
			case GRAY_EMWAction.UNDO:
				if (!m_aDraft.IsEmpty())
					m_aDraft.RemoveOrdered(m_aDraft.Count() - 1);
				break;
			case GRAY_EMWAction.FINISH:
				if (m_aDraft.Count() < 2)
					break;
				m_iLeg = -1;
				m_bReceivedRoute = false;
				m_aRoute.Copy(m_aDraft);
				Enable(L_ROUTE);
				Cancel();
				break;
			case GRAY_EMWAction.CLEAR:
				if (value == L_RANGE)
					m_aMeasure.Clear();
				else if (value == L_ROUTE)
				{
					m_iLeg = -1;
					m_bReceivedRoute = false;
					m_aRoute.Clear();
				}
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
		m_aPoints = source.m_aPoints;
		m_aMeasure = source.m_aMeasure;
	}
}

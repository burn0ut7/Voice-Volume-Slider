//! Controls are registered with their rendered bounds in the active display's logical units.
enum GRAY_EMWAction
{
	NONE, WAKE, UNLOCK, HOME, BACK, RECENTS, LAUNCH, DISMISS, SHADE,
	POWER, LEVEL, SOUND, LIGHT, GPS, TIMEOUT, NIGHT, DEVICE, CALLSIGN,
	EDIT_NOTE, ERASE_NOTE, TYPE, SPACE, BACKSPACE, SAVE, ABORT,
	MAP, TOOLS, RANGE, QUICK, PIN, ROUTE, LAYERS, OBJECTS, COMPASS, CENTER, ZOOM, SELF,
	MOVE, RENAME, NAVIGATE, REMOVE, CONFIRM, DETAILS, KIND, LAYER, SELECT,
	UNDO, FINISH, CLEAR, SCROLL, PAGE, TARGET, STOP, CANCEL, CLOCK, SECONDS, AWAKE, HEADING, GUIDES,
	DESKTOP, DRAWER, DESK_PAGE, APP_BUTTON, APP_TOUCH, MOUNT, ROTATE,
	HOUND, DESTINATION, TRACK, HISTORY, FOCUS, GRID_ENTRY, BASEMAP, PREFIX, MAP_TAB, BOOKMARK, SAVE_VIEW, GRID_LIST,
	BRIGHTNESS, EXIT_TAK, EDIT_TOOLS, TOOL_SLOT, TOOLBARS, DRAWINGS, DRAW_TYPE, SHAPE_LABEL, SHAPE_VISIBLE, CLEAR_SHAPE, POINTER, ELEVATION, TOGGLE_KIND, OPEN_KIND, CHANGE_KIND, SYMBOL, FIX_MODE, CENTER_POINT, MEASURE_POINT, ROUTE_DRAW,
	CASEVAC, CLEAR_CONTENT, CLEAR_LOCK, CLEAR_GROUP, CLEAR_PICK, ERASE_MAP, PACKAGES, PACK_ITEMS, QUICK_NAV, ROUTES, ROUTE_TYPE, ROUTE_POINT, ROUTE_EDIT, ROUTE_REMOVE, ROUTE_COLOR, ROUTE_WIDTH, ROUTE_NAME, ROUTE_REVERSE, ROUTE_REMARKS,
	DRAW_ITEM, DRAW_HIDE_ALL, DRAW_MOVE, DRAW_NAME, GEOFENCE, FENCE_MODE, LASSO, LASSO_SELECT, LASSO_FOCUS, LASSO_DELETE, LASSO_ALL, LASSO_DONE, PREFERENCES, MAP_CHOICE, SET_CHOICE, MAP_SCALE, MAP_RETICLE, ZOOM_KEYS, PREF_SEARCH,
	EDIT_VIEW, REMOVE_VIEW, DELETE_VIEW, RANGE_MODE, RANGE_END,
	TAK, CONTACT, TALK, GROUP_EDIT, MEMBER, ITEM, PRESET, ATTACH_POINT, TRAIL, ALERT_CONTACT, NEARBY, WAVE,
	NAV_BAR,
	MARK_MORE, MARK_FINE, MARK_GRID, MARK_LINE, MARK_PAIR, MARK_COMPASS, MARK_POLAR, MARK_BULL,
	RED_PLACE, RED_CLEAR, RED_NAV, POLAR_FIELD, POLAR_UNIT, POLAR_MODE, POLAR_KIND, POLAR_APPLY,
	RED_OPEN, POINT_ACTIONS, POINT_HEIGHT, POINT_REMARKS
}

enum GRAY_EMWApp
{
	HOME, TAK, COMPASS, NOTES, SETTINGS, RECENT, ABOUT, DRAWER, ADDON
}

enum GRAY_EMWEdit
{
	NONE, CALLSIGN, NOTE, POINT, APP, TAK, GRID, PREFIX, ROUTE_NAME, ROUTE_REMARKS, DRAW_NAME, PREF_SEARCH, BOOKMARK, POLAR, POINT_HEIGHT, POINT_REMARKS
}

enum GRAY_EMWTool
{
	PAN, RANGE, PIN, ROUTE, MOVE, RED_X, DRAW, POINTER, ELEVATION, CASEVAC, QUICK_NAV, LASSO, MOVE_DRAWING, MOVE_RED
}

enum GRAY_EMWSheet
{
	NONE, TOOLS, PINS, LAYERS, OBJECTS, RADIAL, DETAIL, REMOVE, SELF, HISTORY, HOUND, BRIGHTNESS, EXIT, FOLDERS, MARKERS, SYMBOL, ORIENTATION, TOOLBARS, DRAWINGS, CLEAR_CONTENT, ERASE_MAP, PACKAGES, PACK_ITEMS, ROUTES, ROUTE_TYPE, ROUTE_CARD, ROUTE_REMOVE, SHAPE_CARD, SHAPE_REMOVE, FENCES, SELECTION, DELETE_SELECTION, PREFERENCES, REMOVE_VIEW, SELF_RING, RED_RING, POLAR
}

enum GRAY_EMWBranch
{
	NONE, ADJUST, PAIR, PLACE, INFO
}

class GRAY_MWTarget
{
	GRAY_EMWAction m_eAction;
	int m_iValue;
	float m_fX;
	float m_fY;
	float m_fWidth;
	float m_fHeight;
	bool m_bRow;
	int m_iSector = -1;
	bool m_bOuter;
	float m_fBearing;
	bool m_bHub;
	GRAY_EMWBranch m_eExpand;
	bool m_bExpanded;
	GRAY_MWViewport m_View;
	vector m_vOffset;
	float m_fScale = 1;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWTarget(GRAY_EMWAction action, float x, float y, float w, float h, int value)
	{
		m_eAction = action;
		m_iValue = value;
		m_fX = x;
		m_fY = y;
		m_fWidth = w;
		m_fHeight = h;
	}

	//------------------------------------------------------------------------------------------------
	// Full-screen gestures, modal shields and background taps have no button rim.
	bool Bounds(out vector minimum, out vector maximum)
	{
		if (!Pixels(minimum, maximum))
			return false;
		vector a = m_View.Glass(minimum);
		vector b = m_View.Glass(maximum);
		minimum = Vector(Math.Min(a[0], b[0]), Math.Min(a[1], b[1]), 0);
		maximum = Vector(Math.Max(a[0], b[0]), Math.Max(a[1], b[1]), 0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Pixels(out vector minimum, out vector maximum)
	{
		if (!m_View || m_eAction == GRAY_EMWAction.NONE || m_eAction == GRAY_EMWAction.DESKTOP || (m_fWidth >= m_View.Width() && m_fHeight >= m_View.Height()) || (m_eAction == GRAY_EMWAction.MAP && !m_iValue))
			return false;

		float left = Math.Max(m_fX, 4);
		float right = Math.Min(m_fX + m_fWidth, m_View.Width() - 4);
		float top = Math.Max(m_fY, 4);
		float bottom = Math.Min(m_fY + m_fHeight, m_View.Height() - 4);
		if (left + 8 >= right || top + 8 >= bottom)
			return false;
		minimum = Vector(left, top, 0);
		maximum = Vector(right, bottom, 0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	vector Local(vector pos)
	{
		return (pos - m_vOffset) / m_fScale;
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the hover identity even when the map redraws and replaces the targets.
	int RingIndex()
	{
		if (m_bHub)
			return 1;
		if (m_eAction == GRAY_EMWAction.MARK_MORE)
			return -m_iValue;
		if (m_iSector >= 0)
			return m_iSector + 2;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Contains(vector pos)
	{
		if (m_bHub)
			return Local(pos).LengthSq() < 105 * 105;
		if (m_eAction == GRAY_EMWAction.MARK_MORE)
		{
			float radius = m_fWidth * 0.5;
			vector center = Vector(m_fX + radius, m_fY + radius, 0);
			return (pos - center).LengthSq() <= radius * radius;
		}
		if (m_iSector >= 0)
		{
			vector d = Local(pos);
			if (m_bOuter)
			{
				if (d.LengthSq() < 224 * 224 || d.LengthSq() > 330 * 330)
					return false;
				float delta = Math.AbsFloat(Math.Atan2(d[0], -d[1]) * Math.RAD2DEG - m_fBearing);
				return delta <= 12 || delta >= 348;
			}
			if (d.LengthSq() > 224 * 224 || d.LengthSq() < 105 * 105)
				return false;
			int sector = Math.Round(Math.Atan2(d[0], -d[1]) * Math.RAD2DEG / 45);
			sector = (sector + 8) % 8;
			return sector == m_iSector;
		}
		return pos[0] >= m_fX && pos[1] >= m_fY && pos[0] < m_fX + m_fWidth && pos[1] < m_fY + m_fHeight;
	}
}

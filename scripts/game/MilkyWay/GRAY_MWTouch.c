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
	TAK, CONTACT, TALK, GROUP_EDIT, MEMBER, ITEM, PRESET, ATTACH_POINT, TRAIL, ALERT_CONTACT, NEARBY, WAVE
}

enum GRAY_EMWApp
{
	HOME, TAK, COMPASS, NOTES, SETTINGS, RECENT, ABOUT, DRAWER, ADDON
}

enum GRAY_EMWEdit
{
	NONE, CALLSIGN, NOTE, POINT, APP, TAK
}

enum GRAY_EMWTool
{
	PAN, RANGE, PIN, ROUTE, MOVE
}

enum GRAY_EMWSheet
{
	NONE, TOOLS, PINS, LAYERS, OBJECTS, RADIAL, DETAIL, REMOVE, SELF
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
	bool m_bSector;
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
	bool Contains(vector pos)
	{
		if (m_eAction == GRAY_EMWAction.DETAILS && m_iValue == -1)
			return vector.DistanceSq(Local(pos), GRAY_MWMap.ORIGIN) < 105 * 105;
		if (m_bSector)
		{
			vector d = Local(pos) - GRAY_MWMap.ORIGIN;
			if (d.LengthSq() > 260 * 260 || d.LengthSq() < 105 * 105)
				return false;
			if (Math.AbsFloat(d[0]) > Math.AbsFloat(d[1]))
				return (d[0] < 0 && m_eAction == GRAY_EMWAction.MOVE) || (d[0] > 0 && m_eAction == GRAY_EMWAction.NAVIGATE);
			return (d[1] < 0 && m_eAction == GRAY_EMWAction.DETAILS) || (d[1] > 0 && m_eAction == GRAY_EMWAction.REMOVE);
		}
		return pos[0] >= m_fX && pos[1] >= m_fY && pos[0] < m_fX + m_fWidth && pos[1] < m_fY + m_fHeight;
	}
}

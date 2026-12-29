enum GRAY_EMWList
{
	NONE, SETTINGS, TOOLS, LAYERS, POINTS, NOTES, DRAWER, RECENT, APP, CONTACTS, CHATS, ROOMS, GROUPS, MEMBERS, MESSAGES, ATTACH, MULTI, TRAILS, ALERTS, NEARBY, RADIOS, BFT, GRID_TOOLS, HISTORY, HOUND, MARKERS, FAVORITES, DETAIL, PACKAGES, PACK_ITEMS, ROUTE_CARD, SHAPES, FENCES, SELECTION, PREFERENCES, COUNT
}

//! One active viewport. Save each list's position when opening an item or another app.
class GRAY_MWScroll
{
	GRAY_EMWList m_eList;
	float m_fTop;
	float m_fBottom;
	float m_fLimit;
	float m_fOffset;
	float m_fThumb;
	protected float m_aPositions[GRAY_EMWList.COUNT];
	protected float m_fStart;
	bool m_bDragging;
	protected bool m_bRail;

	//------------------------------------------------------------------------------------------------
	void Begin(GRAY_EMWList page, float top, float bottom, float end, float footer = 92)
	{
		m_eList = page;
		m_fTop = top;
		m_fBottom = bottom;
		m_fLimit = 0;
		if (end > bottom)
		{
			m_fBottom -= footer;
			m_fLimit = end - m_fBottom;
		}
		float height = m_fBottom - top;
		m_fThumb = Math.Max(84, height * height / (height + m_fLimit));
		Set(m_aPositions[page]);
	}

	//------------------------------------------------------------------------------------------------
	void Restore(GRAY_EMWList page, float offset)
	{
		m_aPositions[page] = offset;
	}

	//------------------------------------------------------------------------------------------------
	void Set(float value)
	{
		m_fOffset = Math.Clamp(value, 0, m_fLimit);
		m_aPositions[m_eList] = m_fOffset;
	}

	//------------------------------------------------------------------------------------------------
	float ThumbTop()
	{
		if (m_fLimit <= 0)
			return m_fTop;
		return m_fTop + (m_fBottom - m_fTop - m_fThumb) * m_fOffset / m_fLimit;
	}

	//------------------------------------------------------------------------------------------------
	void Press(float y, bool rail)
	{
		m_fStart = m_fOffset;
		m_bRail = rail;
		m_bDragging = rail;
		if (rail && (y < ThumbTop() || y > ThumbTop() + m_fThumb))
		{
			Set((y - m_fTop - m_fThumb / 2) * m_fLimit / (m_fBottom - m_fTop - m_fThumb));
			m_fStart = m_fOffset;
		}
	}

	//------------------------------------------------------------------------------------------------
	bool Drag(vector motion)
	{
		if (!m_bDragging && Math.AbsFloat(motion[1]) > 8 && Math.AbsFloat(motion[1]) > Math.AbsFloat(motion[0]))
			m_bDragging = true;
		if (!m_bDragging)
			return false;
		if (m_bRail)
			Set(m_fStart + motion[1] * m_fLimit / (m_fBottom - m_fTop - m_fThumb));
		else
			Set(m_fStart - motion[1]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Cancel()
	{
		if (m_bDragging)
			Set(m_fStart);
		m_bDragging = false;
	}
}

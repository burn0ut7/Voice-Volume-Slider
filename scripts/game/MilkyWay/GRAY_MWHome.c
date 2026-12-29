//! Only player edits are saved. An empty pair keeps the current default.
class GRAY_MWQuickReplies
{
	protected ref array<string> m_Labels = {"OK", "YES", "NO", "WAIT", "HERE", "READY", "ETA", "LATE", "SEEN", "COPY", "MORE", "HOLD", "ON", "OFF", "TEST", "CHECK", "ONE", "TWO", "THREE", "FOUR", "DAY", "NIGHT", "NOW", "LATER", "MAP", "POINT", "ROUTE", "GRID", "CLEAR", "BUSY", "BACK", "DONE"};
	protected ref array<string> m_Phrases = {"OK", "YES", "NO", "PLEASE WAIT", "I AM HERE", "READY", "WHAT IS YOUR ETA", "RUNNING LATE", "SEEN", "COPY", "SEND MORE INFO", "STAND BY", "ONLINE", "OFFLINE", "TEST MESSAGE", "RADIO CHECK", "ONE", "TWO", "THREE", "FOUR", "DAY", "NIGHT", "NOW", "LATER", "CHECK THE MAP", "POINT RECEIVED", "ROUTE RECEIVED", "SEND GRID", "CLEAR", "BUSY", "BACK", "DONE"};
	protected ref array<string> m_Custom = {};

	//------------------------------------------------------------------------------------------------
	string Label(int index)
	{
		if (m_Custom.IsIndexValid(index * 2) && !m_Custom[index * 2].IsEmpty())
			return m_Custom[index * 2];
		return m_Labels[index];
	}

	//------------------------------------------------------------------------------------------------
	string Phrase(int index)
	{
		int i = index * 2 + 1;
		if (m_Custom.IsIndexValid(i) && !m_Custom[i].IsEmpty())
			return m_Custom[i];
		return m_Phrases[index];
	}

	//------------------------------------------------------------------------------------------------
	void Read(JsonLoadContext file)
	{
		array<string> pairs = {};
		if (!file.ReadValue("quickReplies", pairs) || pairs.Count() > 64 || pairs.Count() % 2)
			return;
		for (int i; i < pairs.Count(); i += 2)
		{
			if (!GRAY_MWTak.ValidText(pairs[i], 6) || !GRAY_MWTak.ValidText(pairs[i + 1], GRAY_MWTak.MAX_TEXT))
				return;
		}
		m_Custom = pairs;
	}

	//------------------------------------------------------------------------------------------------
	void Write(JsonSaveContext file)
	{
		if (!m_Custom.IsEmpty())
			file.WriteValue("quickReplies", m_Custom);
	}

	//------------------------------------------------------------------------------------------------
	void Set(int index, string title, string phrase)
	{
		if (!m_Labels.IsIndexValid(index) || title.IsEmpty() || phrase.IsEmpty())
			return;
		if (m_Custom.Count() < index * 2 + 2)
			m_Custom.Resize(index * 2 + 2);
		m_Custom[index * 2] = title;
		m_Custom[index * 2 + 1] = phrase;
	}
}

//! Saved slots belong to a local player profile, never a server or a replicated item.
//! Slots 0..3 are the dock. A missing addon keeps its original cell between servers.
enum GRAY_EMWMount
{
	AUTO, FREELOOK, OFF
}

class GRAY_MWLayout
{
	int Mount;

	//------------------------------------------------------------------------------------------------
	string MountName()
	{
		if (Mount == GRAY_EMWMount.OFF)
			return "Off";
		if (Mount == GRAY_EMWMount.FREELOOK)
			return "Freelook";
		return "Look down";
	}

	static const int DOCK = 4;
	static const int PAGE = 12;
	static const int CAPACITY = 4100;
	ref GRAY_MWQuickReplies Quick = new GRAY_MWQuickReplies();
	protected static ref GRAY_MWLayout s_Layout;
	protected ref array<string> m_aSlots = {};
	protected bool m_bReadOnly;
	protected int m_iPages = 1;
	protected GRAY_MWAppCatalog m_Catalog;

	//------------------------------------------------------------------------------------------------
	static GRAY_MWLayout Get()
	{
		if (!s_Layout)
			s_Layout = new GRAY_MWLayout();
		return s_Layout;
	}

	//------------------------------------------------------------------------------------------------
	protected string ProfilePath()
	{
		return "$profile:VoiceSliderMilkyWay.json";
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_MWLayout()
	{
		m_Catalog = GRAY_MWAppCatalog.Get();
		if (!Read())
		{
			// Preserve unreadable files and layouts from a newer version.
			m_bReadOnly = true;
			GRAY_VoiceLog.Warn("phone.layout", "Cannot load Milky Way preferences. Layout changes are temporary.");
		}
		bool added;
		bool fresh = m_aSlots.IsEmpty();
		if (fresh)
		{
			for (int i; i < DOCK; i++)
				m_aSlots.Insert(m_Catalog.Info(GRAY_EMWApp.TAK + i).Id);
		}
		int empty = DOCK;
		for (int row; row < m_Catalog.Count(); row++)
		{
			string id = m_Catalog.Info(m_Catalog.At(row)).Id;
			if (m_aSlots.Contains(id))
				continue;
			// Never fill a deliberately empty dock slot with a newly installed app.
			while (empty < m_aSlots.Count() && !m_aSlots[empty].IsEmpty())
				empty++;
			if (empty >= CAPACITY)
				break;
			if (empty == m_aSlots.Count())
				m_aSlots.Insert(id);
			else
				m_aSlots[empty] = id;
			added = true;
		}
		Measure();
		if (added)
			Save();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Read()
	{
		string path = ProfilePath();
		if (!FileIO.FileExists(path))
			return true;

		JsonLoadContext file = new JsonLoadContext(false);
		int version;
		array<string> slots = {};
		if (!file.LoadFromFile(path) || !file.ReadValue("version", version) || version != 1 || !file.ReadValue("slots", slots) || slots.Count() > CAPACITY)
			return false;

		Quick.Read(file);
		int mount;
		if (file.ReadValue("chestMount", mount) && mount >= GRAY_EMWMount.AUTO && mount <= GRAY_EMWMount.OFF)
			Mount = mount;
		set<string> seen = new set<string>();
		foreach (int i, string id : slots)
		{
			if (id.IsEmpty())
				continue;
			if (!GRAY_MWAppCatalog.ValidId(id) || seen.Contains(id))
				slots[i] = "";
			else
				seen.Insert(id);
		}
		if (!seen.IsEmpty())
			m_aSlots = slots;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Save()
	{
		if (m_bReadOnly)
			return false;
		JsonSaveContext file = new JsonSaveContext();
		file.WriteValue("version", 1);
		file.WriteValue("slots", m_aSlots);
		Quick.Write(file);
		file.WriteValue("chestMount", Mount);
		if (file.SaveToFile(ProfilePath()))
			return true;
		GRAY_VoiceLog.Warn("phone.write", "Could not save Milky Way preferences.");
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Measure()
	{
		m_iPages = 1;
		for (int i = m_aSlots.Count() - 1; i >= DOCK; i--)
		{
			if (!At(i))
				continue;
			m_iPages = 1 + (i - DOCK) / PAGE;
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	int Pages()
	{
		return m_iPages;
	}

	//------------------------------------------------------------------------------------------------
	int Slot(int app)
	{
		GRAY_MWAppInfo info = m_Catalog.Info(app);
		if (!info)
			return -1;
		return m_aSlots.Find(info.Id);
	}

	//------------------------------------------------------------------------------------------------
	int At(int slot)
	{
		if (!m_aSlots.IsIndexValid(slot) || m_aSlots[slot].IsEmpty())
			return 0;
		return m_Catalog.Find(m_aSlots[slot]);
	}

	//------------------------------------------------------------------------------------------------
	bool Move(int app, int to)
	{
		int from = Slot(app);
		if (from < 0 || to < 0 || to >= CAPACITY)
			return false;
		if (to == from)
			return true;
		if (to >= m_aSlots.Count())
			m_aSlots.Resize(to + 1);
		// Even a missing provider keeps its saved place, unless the player
		// deliberately drops here. In that case it inherits the old slot.
		string other = m_aSlots[to];
		m_aSlots[to] = m_aSlots[from];
		m_aSlots[from] = other;
		Measure();
		return Save();
	}
}

//! Gesture state is local to each glass. Only a completed drop changes the profile.
class GRAY_MWHome
{
	static const float HOLD = 0.43;
	static const float EDGE = 0.38;
	GRAY_MWLayout Layout;
	int Page;
	int Moving;
	bool Wide;
	int From;
	int Target = -1;
	vector Finger;
	float Offset;
	bool FromDrawer;
	protected int m_iStart;
	protected vector m_vGrab;
	protected bool m_bPlaced;
	protected int m_iEdge;
	protected float m_fEdge;
	protected bool m_bSliding;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWHome()
	{
		Layout = GRAY_MWLayout.Get();
	}

	//------------------------------------------------------------------------------------------------
	static vector CenterOf(int slot, bool landscape = false)
	{
		int col = slot % 4;
		if (landscape)
		{
			if (slot < GRAY_MWLayout.DOCK)
				return Vector(1321, 127 + col * 158, 0);
			int line = ((slot - GRAY_MWLayout.DOCK) % GRAY_MWLayout.PAGE) / 4;
			return Vector(556 + col * 180, 159 + line * 188, 0);
		}
		float y = 1230;
		if (slot >= GRAY_MWLayout.DOCK)
		{
			int cell = slot - GRAY_MWLayout.DOCK;
			int row = (cell % GRAY_MWLayout.PAGE) / 4;
			y = 369 + row * 216;
		}
		return Vector(112 + col * 166, y, 0);
	}

	//------------------------------------------------------------------------------------------------
	int Over(vector pos)
	{
		if (Wide)
		{
			if (pos[1] < 68 || pos[1] >= 704)
				return -1;
			if (pos[0] >= 1214 && pos[0] < 1440)
				return Math.ClampInt(Math.Floor((pos[1] - 68) / 158), 0, 3);
			if (pos[0] < 466 || pos[0] >= 1186 || pos[1] >= 636)
				return -1;
			int column = Math.Floor((pos[0] - 466) / 180);
			int line = Math.Floor((pos[1] - 68) / 188);
			return GRAY_MWLayout.DOCK + Page * GRAY_MWLayout.PAGE + line * 4 + column;
		}
		if (pos[0] < 0 || pos[0] > 720)
			return -1;
		int col = Math.ClampInt(Math.Floor((pos[0] - 29) / 166), 0, 3);
		if (pos[1] >= 1128 && pos[1] < 1440)
			return col;
		if (pos[1] < 266 || pos[1] > 956)
			return -1;
		int row = Math.ClampInt(Math.Floor((pos[1] - 266) / 216), 0, 2);
		return GRAY_MWLayout.DOCK + Page * GRAY_MWLayout.PAGE + row * 4 + col;
	}

	//------------------------------------------------------------------------------------------------
	bool Start(int app, vector pos, bool drawer)
	{
		From = Layout.Slot(app);
		if (From < 0)
			return false;
		m_iStart = Page;
		Moving = app;
		FromDrawer = drawer;
		m_vGrab = pos;
		m_bPlaced = !drawer;
		if (drawer && From >= GRAY_MWLayout.DOCK)
			Page = (From - GRAY_MWLayout.DOCK) / GRAY_MWLayout.PAGE;
		Offset = 0;
		m_bSliding = false;
		Move(pos);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Move(vector pos)
	{
		if (Wide)
			Finger = Vector(Math.Clamp(pos[0], 0, 1560), Math.Clamp(pos[1], 0, 720), 0);
		else
			Finger = Vector(Math.Clamp(pos[0], 0, 720), Math.Clamp(pos[1], 0, 1560), 0);
		if (!m_bPlaced && vector.DistanceSq(Finger, m_vGrab) <= 1225)
		{
			Target = -1;
			return;
		}
		m_bPlaced = true;
		Target = Over(Finger);
		int side;
		if (Wide)
		{
			if (Finger[0] <= 90)
				side = -1;
			else if (Finger[0] >= 1440)
				side = 1;
		}
		else if (Finger[1] >= 240 && Finger[1] <= 1020)
		{
			if (Finger[0] <= 46)
				side = -1;
			else if (Finger[0] >= 674)
				side = 1;
		}
		if (side != m_iEdge)
			m_fEdge = 0;
		m_iEdge = side;
	}

	//------------------------------------------------------------------------------------------------
	bool Update(float dt)
	{
		if (Moving)
		{
			if (!m_iEdge)
				return false;
			m_fEdge += dt;
			if (m_fEdge < EDGE)
				return false;
			m_fEdge = 0;
			int next = Page + m_iEdge;
			// Only one empty trailing page exists while carrying an icon.
			if (next < 0 || next > Layout.Pages() || next * GRAY_MWLayout.PAGE + GRAY_MWLayout.DOCK >= GRAY_MWLayout.CAPACITY)
				return false;
			Page = next;
			Target = Over(Finger);
			return true;
		}
		if (m_bSliding || !Offset)
			return false;
		Offset *= Math.Pow(0.5, dt / 0.039);
		if (Math.AbsFloat(Offset) < 0.5)
			Offset = 0;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Swipe(float dx, bool release)
	{
		m_bSliding = !release;
		Offset = Math.Clamp(dx, -720, 720);
		if ((Page <= 0 && dx > 0) || (Page >= Layout.Pages() - 1 && dx < 0))
			Offset *= 0.16;
		if (!release)
			return;
		if (dx < -115 && Page < Layout.Pages() - 1)
		{
			Page++;
			Offset += 720;
		}
		else if (dx > 115 && Page > 0)
		{
			Page--;
			Offset -= 720;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Go(int page)
	{
		int next = Math.ClampInt(page, 0, Layout.Pages() - 1);
		Offset = Math.ClampInt(next - Page, -1, 1) * 720;
		Page = next;
		m_bSliding = false;
	}

	//------------------------------------------------------------------------------------------------
	void End(bool cancel)
	{
		if (Moving && cancel)
			Page = m_iStart;
		Page = Math.ClampInt(Page, 0, Layout.Pages() - 1);
		Moving = 0;
		Target = -1;
		m_iEdge = 0;
		m_fEdge = 0;
		FromDrawer = false;
		m_bSliding = false;
		Offset = 0;
	}
}

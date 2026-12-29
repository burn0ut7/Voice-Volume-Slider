//! Contact picking, track history and team alerts on the ATAK display.
class GRAY_MWTeamScreen : GRAY_MWChart
{
	protected GRAY_MWComms m_Talk;

	//------------------------------------------------------------------------------------------------
	protected void TakButton(int id, string title, float x, float y, float width, bool selected = false, int tint = WHITE)
	{
		Button(GRAY_EMWAction.TAK, title, x, y, width, id, selected, tint);
	}

	//------------------------------------------------------------------------------------------------
	protected void TakZone(int id, float x, float y, float w, float h)
	{
		Zone(GRAY_EMWAction.TAK, x, y, w, h, id);
	}

	//------------------------------------------------------------------------------------------------
	protected void Top(string title, bool pan = false)
	{
		Box(0, 0, 720, 210, PANEL);
		Stroke({70, 114, 48, 136, 70, 158}, 6, WHITE);
		TakZone(GRAY_EMWTakCommand.BACK, 0, 69, 114, 139);
		float width = 478;
		if (pan)
		{
			width = 383;
			Crosshair(554, 137, 31, BLUE);
			TakZone(GRAY_EMWTakCommand.PAN, 506, 76, 98, 126);
		}
		Label(title, 117, 138, 47, WHITE, true, 0, width);
		Bar(639, 119, 673, 153, 5, DIM);
		Bar(639, 153, 673, 119, 5, DIM);
		TakZone(GRAY_EMWTakCommand.EXIT, 607, 69, 113, 139);
		Box(0, 208, 720, 2, LINE);
	}

	//------------------------------------------------------------------------------------------------
	protected void Channel(string title, int room, float y, bool edit = false)
	{
		if (m_bList && !InList(y, 70))
			return;
		PeopleIcon(72, y, DIM);
		Label(title, 138, y, 40, WHITE, false, 0, 353);
		Badge(510, y, m_Talk.CountUnread(room));
		Box(133, y + 61, 510, 2, LINE);
		ChatIcon(615, y, CYAN);
		if (edit)
		{
			Zone(GRAY_EMWAction.GROUP_EDIT, 16, y - 57, 512, 115, room);
			Zone(GRAY_EMWAction.TALK, 536, y - 57, 129, 115, room);
			Bar(93, y + 20, 119, y - 6, 7, GOLD);
		}
		else
			Zone(GRAY_EMWAction.TALK, 16, y - 59, 649, 118, room);
	}

	//------------------------------------------------------------------------------------------------
	protected void Person(GRAY_MWContact contact, float y, bool select)
	{
		if (!InList(y, 68))
			return;
		int now = GRAY_MWTak.Now();
		int tint = WHITE;
		string detail;
		if (contact.Hidden)
			detail = "Hidden";
		else if (!contact.Online(now))
		{
			tint = GOLD;
			detail = "Offline";
		}
		else if (contact.Located(now) && m_OS.m_Map.m_bLocated)
			detail = GRAY_MWTak.TeamName(contact.Style & 15) + "    " + GRAY_MWMap.Distance(vector.DistanceXZ(m_OS.m_Map.m_vFix, contact.Position));
		else
			detail = GRAY_MWTak.TeamName(contact.Style & 15) + "    No position";
		Dot(71, y, 28, contact.Tint(now));
		if (contact.Star)
			Dot(71, y, 12, INK);
		Label(contact.Name, 130, y - 23, 39, tint, true, 0, 362);
		Label(detail, 130, y + 26, 31, DIM, false, 0, 391);
		if (select)
		{
			Toggle(605, y, m_Talk.Members.Contains(contact.Key));
			Zone(GRAY_EMWAction.MEMBER, 16, y - 63, 648, 126, contact.Key);
		}
		else
		{
			Badge(516, y, m_Talk.CountUnread(contact.Key));
			ChatIcon(614, y, BLUE);
			Zone(GRAY_EMWAction.CONTACT, 14, y - 64, 528, 128, contact.Key);
			Zone(GRAY_EMWAction.TALK, 543, y - 64, 122, 128, contact.Key);
		}
		Box(130, y + 65, 513, 2, LINE);
	}

	//------------------------------------------------------------------------------------------------
	protected void MultiSelect()
	{
		array<GRAY_MWContact> list = {};
		m_Talk.Contacts(list, false);
		float top = 329;
		float shift = BeginList(GRAY_EMWList.MULTI, top, top + 25 + list.Count() * 134, 1310);
		foreach (int i, GRAY_MWContact peer : list)
			Person(peer, top + 77 + 134 * i - shift, true);
		if (list.IsEmpty())
			Center("No matching contacts", 360, 708, 40, DIM);
		EndList();
		Box(0, 210, 720, 119, INK);
		Top("Select contacts");
		Label("SELECTED    " + m_Talk.Members.Count(), 44, 271, 33, CYAN, true);
		Column(0, 1310, 1458, 500, 678);
		Box(0, 1310, 720, 148, PANEL);
		TakButton(GRAY_EMWTakCommand.STAR_ALL, "Favorite", 24, 1337, 228, true);
		TakButton(GRAY_EMWTakCommand.HIDE_ALL, "Hide", 269, 1337, 197);
		TakButton(GRAY_EMWTakCommand.SHOW_ALL, "Show", 482, 1337, 213);
	}

	//------------------------------------------------------------------------------------------------
	protected void Nearby()
	{
		float shift = BeginList(GRAY_EMWList.NEARBY, 210, 246 + 142 * m_Talk.Nearby.Count());
		foreach (int i, int id : m_Talk.Nearby)
		{
			float y = 304 + i * 142 - shift;
			if (!InList(y))
				continue;
			string title = m_OS.m_sName;
			string detail = "Self marker";
			if (id == -1)
				Arrow(74, y, 0, 33, BLUE);
			else if (id < -1)
			{
				GRAY_MWContact peer = m_Talk.Peers.Get(-id - 1);
				if (!peer)
					continue;
				title = peer.Name;
				detail = GRAY_MWTak.TeamName(peer.Style & 15) + " team";
				Dot(74, y, 28, peer.Tint(GRAY_MWTak.Now()));
			}
			else
			{
				if (!m_OS.m_Map.m_aPoints.IsIndexValid(id - 1))
					continue;
				GRAY_MWPoint mark = m_OS.m_Map.m_aPoints[id - 1];
				title = mark.m_sName;
				detail = "Map point";
				PointIcon(74, y, mark.m_iKind, 28);
			}
			Label(title, 143, y - 22, 41, WHITE, true, 0, 461);
			Label(detail, 143, y + 29, 32, DIM);
			Stroke({616, y - 15, 631, y, 616, y + 15}, 5, DIM);
			Box(137, y + 69, 508, 2, LINE);
			Zone(GRAY_EMWAction.NEARBY, 12, y - 67, 660, 134, id);
		}
		EndList();
		Top("Map items");
	}

	//------------------------------------------------------------------------------------------------
	protected void AlertPage()
	{
		int now = GRAY_MWTak.Now();
		int count = m_Talk.Alerts(false);
		float top = 944;
		float shift = BeginList(GRAY_EMWList.ALERTS, top, top + 28 + count * 144);
		int i;
		foreach (int key, GRAY_MWContact peer : m_Talk.Peers)
		{
			int kind = peer.Alert(now);
			if (!kind)
				continue;
			float y = top + 82 + 144 * i++ - shift;
			if (!InList(y))
				continue;
			AlertIcon(73, y, RED);
			Label(peer.Name, 132, y - 25, 39, WHITE, true, 0, 384);
			Label(GRAY_MWTak.AlertName(kind), 132, y + 27, 33, GOLD, false, 0, 410);
			Crosshair(602, y, 31, BLUE);
			Zone(GRAY_EMWAction.CONTACT, 10, y - 68, 520, 136, key);
			Zone(GRAY_EMWAction.ALERT_CONTACT, 534, y - 68, 130, 136, key);
			Box(132, y + 69, 509, 2, LINE);
		}
		if (!count)
			Center("No incoming alerts", 360, 1150, 39, DIM);
		EndList();
		Column(0, 68, 948);
		Box(0, 210, 720, top - 210, INK);
		Top("Alert");
		string state = m_Talk.AlertState();
		int ink = DIM;
		if (state == "Broadcasting")
			ink = RED;
		else if (state != "Standby")
			ink = GOLD;
		AlertIcon(76, 303, ink);
		Label(state, 139, 305, 43, ink, true, 0, 550);
		Label("TYPE", 46, 436, 32, DIM, true);
		Label(GRAY_MWTak.AlertName(m_Talk.Kind), 592, 435, 40, WHITE, false, 1, 411);
		Stroke({626, 428, 640, 443, 654, 428}, 5, BLUE);
		TakZone(GRAY_EMWTakCommand.ALERT_KIND, 10, 374, 700, 118);
		Box(46, 493, 628, 2, LINE);
		Row(GRAY_EMWAction.TAK, "Arm alert", 562, GRAY_EMWTakCommand.ARM, "", m_Talk.Armed);
		Row(GRAY_EMWAction.TAK, "Broadcast location", 686, GRAY_EMWTakCommand.BROADCAST, "", m_Talk.Broadcast);
		Label("RECIPIENTS", 46, 806, 31, DIM, true);
		Label("Friendly devices", 648, 806, 34, WHITE, false, 1, 358);
		Label("INCOMING    " + count, 46, 897, 31, CYAN, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void TrackList()
	{
		GRAY_MWFieldLog history = m_Talk.Logbook;
		float shift = BeginList(GRAY_EMWList.TRAILS, 211, 239 + 151 * history.Trails.Count(), 1300);
		foreach (int i, GRAY_MWTrail path : history.Trails)
		{
			float y = 297 + 151 * i - shift;
			if (!InList(y, 76))
				continue;
			TrackIcon(73, y, path.Tint);
			Label(path.Name, 141, y - 27, 41, WHITE, true, 0, 366);
			Label(path.Start, 636, y - 26, 31, DIM, false, 1, 130);
			string detail = "Saved";
			if (path.Recording)
				detail = "Recording";
			Label(detail + "    " + GRAY_MWMap.Distance(path.Metres) + "    " + path.Points.Count() + " fixes", 141, y + 29, 32, DIM, false, 0, 505);
			Box(139, y + 73, 505, 2, LINE);
			Zone(GRAY_EMWAction.TRAIL, 11, y - 73, 650, 146, path.Key);
		}
		if (history.Trails.IsEmpty())
		{
			TrackIcon(360, 610, CYAN);
			Center("No tracks", 360, 528, 44, WHITE, true);
		}
		EndList();
		Top("Track history");
		Column(0, 1300, 1458, 435, 612);
		Box(0, 1300, 720, 158, PANEL);
		string label = "+   Record my track";
		if (history.Recording(0))
			label = "Active track";
		TakButton(GRAY_EMWTakCommand.SELF_TRAIL, label, 110, 1335, 500, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void TrackDetails()
	{
		GRAY_MWTrail path = m_Talk.Logbook.Selected;
		Top("Track details");
		if (!path)
			return;
		bool deleting = m_Talk.View == GRAY_EMWTakView.DELETE_TRAIL;
		if (deleting || m_Talk.View == GRAY_EMWTakView.USE_TRAIL)
		{
			string title = "Replace saved route?";
			if (deleting)
				title = "Delete track?";
			Column(0, 533, 830, 300, 589);
			Center(title, 360, 619, 48, WHITE, true, 640);
			Center(path.Name, 360, 711, 40, DIM, false, 567);
			Column(1, 663, 1256);
			TakButton(GRAY_EMWTakCommand.BACK, "Cancel", 46, 895, 300);
			if (deleting)
				TakButton(GRAY_EMWTakCommand.ERASE_TRAIL, "Delete", 371, 895, 301, false, RED);
			else
				TakButton(GRAY_EMWTakCommand.ROUTE_TRAIL, "Replace", 371, 895, 301, true);
			return;
		}
		TrackIcon(81, 309, path.Tint);
		Label(path.Name, 150, 308, 46, WHITE, true, 0, 512);
		string state = "Saved";
		if (path.Recording)
			state = "Recording";
		Label(state + "    " + path.Start, 47, 414, 35, CYAN);
		Label(GRAY_MWMap.Distance(path.Metres), 46, 553, 59, WHITE, true, 0, 323);
		Label(path.Points.Count().ToString() + " / " + GRAY_MWTrail.LIMIT + " fixes", 667, 553, 35, DIM, false, 1, 291);
		Label("LAST FIX", 47, 670, 31, DIM, true);
		Label(GRAY_MWMap.Grid(path.Points[path.Points.Count() - 1]), 669, 670, 39, WHITE, true, 1);
		Column(1, 748, 1431);
		Row(GRAY_EMWAction.TAK, "Show on map", 825, GRAY_EMWTakCommand.SHOW_TRAIL, "", path.Visible);
		Row(GRAY_EMWAction.TAK, "Pan to latest fix", 953, GRAY_EMWTakCommand.FIND_TRAIL);
		Row(GRAY_EMWAction.TAK, "Save as route", 1081, GRAY_EMWTakCommand.ROUTE_TRAIL);
		TakButton(GRAY_EMWTakCommand.DELETE_TRAIL, "Delete", 36, 1301, 246, false, RED);
		if (path.Recording)
			TakButton(GRAY_EMWTakCommand.END_TRAIL, "Stop recording", 304, 1301, 377, true);
	}
}

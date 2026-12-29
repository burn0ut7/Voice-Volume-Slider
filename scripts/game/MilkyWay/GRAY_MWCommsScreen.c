//! Portrait contact list and GeoChat controls. The OS still owns shade, keyboard,
//! navigation and focus. Commands use stable peer keys and server message IDs.
class GRAY_MWCommsScreen : GRAY_MWWaveScreen
{
	//------------------------------------------------------------------------------------------------
	protected void Contacts()
	{
		array<GRAY_MWContact> contacts = {};
		m_Talk.Contacts(contacts, false);
		bool filtering = m_Talk.Stars || m_Talk.UnreadOnly || m_Talk.OnMap || !m_Talk.Filter.IsEmpty();
		float top = 349;
		int prefix = 380;
		if (filtering)
			prefix = 0;
		float shift = BeginList(GRAY_EMWList.CONTACTS, top, top + prefix + 27 + contacts.Count() * 134, 1318);
		if (!filtering)
		{
			Channel("All Chat Rooms", GRAY_MWTak.ALL, 418 - shift);
			if (InList(543 - shift))
				Row(GRAY_EMWAction.TAK, "Teams & roles", 543 - shift, GRAY_EMWTakCommand.ROOMS);
			if (InList(668 - shift))
				Row(GRAY_EMWAction.TAK, "Groups", 668 - shift, GRAY_EMWTakCommand.GROUPS);
		}
		foreach (int i, GRAY_MWContact peer : contacts)
			Person(peer, top + prefix + 79 + 134 * i - shift, false);
		if (contacts.IsEmpty())
		{
			string empty = "No other contacts";
			if (filtering)
				empty = "No matching contacts";
			else if (!m_Talk.Self)
				empty = m_Talk.Status;
			float messageY = 897;
			if (m_View.Landscape())
				messageY = top + prefix + 70;
			Center(empty, 360, messageY, 40, DIM);
			TakButton(GRAY_EMWTakCommand.PROFILE, "My profile", 188, messageY + 91, 344);
		}
		EndList();
		Box(0, 210, 720, 139, INK);
		Top("Contacts");
		Box(530, 115, 43, 43, BLUE, 7);
		Stroke({539, 136, 548, 145, 565, 126}, 5, INK);
		TakZone(GRAY_EMWTakCommand.MULTI, 500, 80, 100, 115);
		TakButton(GRAY_EMWTakCommand.CHATS, "Chat", 22, 232, 131);
		Badge(151, 236, m_Talk.Unread);
		TakButton(GRAY_EMWTakCommand.STARRED, "Stars", 168, 232, 134, m_Talk.Stars);
		array<string> sorts = {"A-Z", "Status", "Unread", "Range"};
		TakButton(GRAY_EMWTakCommand.SORT, sorts[m_Talk.Sort], 319, 232, 162);
		string find = m_Talk.Filter;
		if (find.IsEmpty())
			find = "Search";
		TakButton(GRAY_EMWTakCommand.SEARCH, find, 498, 232, 199, !m_Talk.Filter.IsEmpty());
		Column(0, 1318, 1458, 522, 680);
		Box(0, 1318, 720, 140, PANEL);
		TakButton(GRAY_EMWTakCommand.UNREAD, "Unread", 23, 1343, 200, m_Talk.UnreadOnly);
		TakButton(GRAY_EMWTakCommand.VIEWPORT, "On map", 245, 1343, 205, m_Talk.OnMap);
		TakButton(GRAY_EMWTakCommand.SHOW_HIDDEN, "Hidden", 469, 1343, 225, m_Talk.ShowHidden);
	}

	//------------------------------------------------------------------------------------------------
	protected void ChatHistory()
	{
		array<GRAY_MWMessage> summaries = {};
		m_Talk.Recents(summaries);
		float shift = BeginList(GRAY_EMWList.CHATS, 349, 372 + summaries.Count() * 166);
		foreach (int i, GRAY_MWMessage last : summaries)
		{
			float y = 436 + i * 166 - shift;
			if (!InList(y, 83))
				continue;
			if (last.RoomId <= 0)
				PeopleIcon(66, y - 6, BLUE);
			else
			{
				GRAY_MWContact contact = m_Talk.Peers.Get(last.RoomId);
				int tint = DIM;
				if (contact)
					tint = contact.Tint(GRAY_MWTak.Now());
				Dot(66, y, 27, tint);
			}
			Badge(87, y - 31, m_Talk.CountUnread(last.RoomId));
			Label(m_Talk.Title(last.RoomId), 134, y - 33, 41, WHITE, true, 0, 336);
			Label(last.Time, 649, y - 32, 30, DIM, false, 1, 169);
			Label(last.Preview(), 134, y + 27, 35, DIM, false, 0, 511);
			Box(134, y + 81, 512, 2, LINE);
			Zone(GRAY_EMWAction.TALK, 10, y - 79, 655, 159, last.RoomId);
		}
		EndList();
		Box(0, 210, 720, 139, INK);
		Top("Messages");
		string query = m_Talk.Filter;
		if (query.IsEmpty())
			query = "Search";
		TakButton(GRAY_EMWTakCommand.SEARCH, query, 29, 233, 361, !m_Talk.Filter.IsEmpty());
		TakButton(GRAY_EMWTakCommand.CONTACTS, "+  Contacts", 411, 233, 280);
		if (summaries.IsEmpty())
		{
			Column(1, 422, 1092);
			ChatIcon(360, 618, DIM);
			Center("No messages", 360, 715, 44, DIM);
			TakButton(GRAY_EMWTakCommand.CONTACTS, "New message", 162, 803, 396, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Profile()
	{
		Column(0, 68, 797);
		Top("My profile");
		Dot(75, 307, 24, GRAY_MWTak.TeamTint(m_Talk.Team));
		Label(m_OS.m_sName, 130, 307, 44, WHITE, true, 0, 336);
		Label(m_Talk.Status, 672, 307, 32, CYAN, true, 1, 208);
		Row(GRAY_EMWAction.CALLSIGN, "Callsign", 463, 0, m_OS.m_sName);
		Row(GRAY_EMWAction.TAK, "Team", 590, GRAY_EMWTakCommand.TEAM, GRAY_MWTak.TeamName(m_Talk.Team));
		Row(GRAY_EMWAction.TAK, "Role", 717, GRAY_EMWTakCommand.ROLE, GRAY_MWTak.RoleName(m_Talk.Role));
		Column(1, 767, 1458);
		Row(GRAY_EMWAction.TAK, "TAK network", 844, GRAY_EMWTakCommand.CONNECT, "", m_Talk.Enabled);
		Row(GRAY_EMWAction.GPS, "Location", 971, 0, "", m_OS.m_bGPS);
		Row(GRAY_EMWAction.LAYER, "Blue Force Tracking", 1098, GRAY_MWMap.L_TRACKS, "", m_OS.m_Map.Visible(GRAY_MWMap.L_TRACKS));
		if (m_OS.m_Map.m_bLocated)
			Center(GRAY_MWMap.Grid(m_OS.m_Map.m_vFix), 360, 1260, 52, CYAN, true);
		TakButton(GRAY_EMWTakCommand.EXIT, "Map", 190, 1337, 340);
	}

	//------------------------------------------------------------------------------------------------
	protected void ContactDetails()
	{
		Column(0, 68, 897);
		Top("Contact");
		GRAY_MWContact peer = m_Talk.Peers.Get(m_Talk.Selected);
		if (!peer)
		{
			Center("Contact unavailable", 360, 710, 44, DIM);
			return;
		}
		int now = GRAY_MWTak.Now();
		Dot(360, 336, 64, peer.Tint(now));
		Arrow(360, 336, peer.Heading, 43, INK);
		Center(peer.Name, 360, 484, 51, WHITE, true, 616);
		Center(GRAY_MWTak.TeamName(peer.Style & 15) + "   /   " + GRAY_MWTak.RoleName((peer.Style >> 4) & 15), 360, 565, 37, DIM);
		if (peer.Located(now))
		{
			Center(GRAY_MWMap.Grid(peer.Position), 360, 685, 46, CYAN, true);
			string motion = GRAY_MWMap.Degrees(peer.Heading) + "    " + peer.Speed.ToString() + " km/h";
			if (m_OS.m_Map.m_bLocated)
				motion = GRAY_MWMap.Distance(vector.DistanceXZ(peer.Position, m_OS.m_Map.m_vFix)) + "    " + motion;
			Center(motion, 360, 759, 35, WHITE);
		}
		else
			Center("No position", 360, 694, 42, DIM);
		string when = "Last update";
		if (!peer.Online(now))
			when = "Offline";
		int seconds = (now - peer.Seen) / 1000;
		Center(when + "    " + seconds.ToString() + " s ago", 360, 850, 35, GOLD);
		Column(1, 856, 1450);
		Row(GRAY_EMWAction.TAK, "Favorite", 991, GRAY_EMWTakCommand.FAVORITE, "", peer.Star);
		Row(GRAY_EMWAction.TAK, "Hidden", 1118, GRAY_EMWTakCommand.FILTER, "", peer.Hidden);
		string mark = "Track";
		if (m_Talk.Logbook.Recording(peer.Key))
			mark = "Recording";
		TakButton(GRAY_EMWTakCommand.PAN, "Pan to", 24, 1291, 197);
		TakButton(GRAY_EMWTakCommand.PEER_TRAIL, mark, 236, 1291, 225);
		Button(GRAY_EMWAction.TALK, "GeoChat", 477, 1291, 217, peer.Key, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Rooms()
	{
		Top("Teams & roles");
		Channel("All Chat Rooms", GRAY_MWTak.ALL, 341);
		Channel("Squad", GRAY_MWTak.SQUAD, 490);
		int team = GRAY_MWTak.TEAM - m_Talk.Team;
		int role = GRAY_MWTak.ROLE - m_Talk.Role;
		Channel(m_Talk.Title(team), team, 639);
		Column(1, 678, 1248);
		if (m_Talk.Role)
			Channel(m_Talk.Title(role), role, 788);
		else
			Row(GRAY_EMWAction.TAK, "Role chat", 788, GRAY_EMWTakCommand.PROFILE, "Choose role");
		Row(GRAY_EMWAction.TAK, "Groups", 946, GRAY_EMWTakCommand.GROUPS);
		Row(GRAY_EMWAction.TAK, "My profile", 1085, GRAY_EMWTakCommand.PROFILE);
	}

	//------------------------------------------------------------------------------------------------
	protected void Groups()
	{
		float shift = BeginList(GRAY_EMWList.GROUPS, 210, 235 + m_Talk.Groups.Count() * 142, 1300);
		int row;
		foreach (int room, GRAY_MWTakGroup group : m_Talk.Groups)
		{
			string title = group.Name;
			if (group.Parent)
				title = "  /  " + title;
			Channel(title, room, 300 + row * 142 - shift, group.Owner == m_Talk.Self);
			row++;
		}
		if (!row)
			Center("No groups", 360, 652, 45, DIM);
		EndList();
		Top("Groups");
		Column(0, 1300, 1458, 459, 636);
		Box(0, 1300, 720, 158, INK);
		TakButton(GRAY_EMWTakCommand.CREATE, "+   New group", 143, 1335, 434, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void GroupForm()
	{
		array<GRAY_MWContact> contacts = {};
		m_Talk.Contacts(contacts, true);
		float shift = BeginList(GRAY_EMWList.MEMBERS, 556, 580 + contacts.Count() * 134, 1294);
		foreach (int i, GRAY_MWContact peer : contacts)
			Person(peer, 631 + i * 134 - shift, true);
		if (contacts.IsEmpty())
			Center("No other contacts", 360, 820, 39, DIM);
		EndList();
		Box(0, 210, 720, 346, INK);
		string heading = "New group";
		if (m_Talk.EditRoom)
			heading = "Edit group";
		Top(heading);
		Row(GRAY_EMWAction.TAK, "Name", 289, GRAY_EMWTakCommand.NAME_GROUP, m_Talk.GroupName);
		string parent = "None";
		if (m_Talk.Parent)
			parent = m_Talk.Title(m_Talk.Parent);
		Row(GRAY_EMWAction.TAK, "Parent", 416, GRAY_EMWTakCommand.PARENT, parent);
		Label("MEMBERS    " + m_Talk.Members.Count(), 46, 521, 32, DIM, true);
		Column(0, 1294, 1458, 514, 689);
		Box(0, 1294, 720, 164, INK);
		if (m_Talk.EditRoom)
			TakButton(GRAY_EMWTakCommand.DELETE_GROUP, "Delete", 36, 1330, 284, false, RED);
		else
			TakButton(GRAY_EMWTakCommand.BACK, "Cancel", 36, 1330, 284);
		string label = "Save";
		if (m_Talk.Saving)
			label = "Saving";
		TakButton(GRAY_EMWTakCommand.SAVE_GROUP, label, 348, 1330, 334, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Attachments()
	{
		GRAY_MWMap chart = m_OS.m_Map;
		float shift = BeginList(GRAY_EMWList.ATTACH, 210, 582 + chart.m_aPoints.Count() * 131);
		if (InList(302 - shift))
		{
			if (chart.m_bLocated && m_OS.m_bGPS)
				Row(GRAY_EMWAction.TAK, "My position", 302 - shift, GRAY_EMWTakCommand.MY_POSITION);
			else
				Row(GRAY_EMWAction.GPS, "Location", 302 - shift, 0, "", 0);
		}
		if (InList(439 - shift))
		{
			if (chart.m_aRoute.Count() > 1)
				Row(GRAY_EMWAction.TAK, "Route", 439 - shift, GRAY_EMWTakCommand.ROUTE, GRAY_MWMap.Distance(GRAY_MWMap.Length(chart.m_aRoute)));
			else
				Label("No saved route", 46, 439 - shift, 39, DIM);
		}
		foreach (int i, GRAY_MWPoint point : chart.m_aPoints)
		{
			float y = 595 + i * 131 - shift;
			if (!InList(y))
				continue;
			PointIcon(87, y, point.m_iKind, 26);
			Label(point.m_sName, 152, y - 21, 39, WHITE, true, 0, 488);
			Label(GRAY_MWMap.Grid(point.m_vPosition), 152, y + 27, 32, DIM);
			Zone(GRAY_EMWAction.ATTACH_POINT, 20, y - 63, 646, 126, i);
		}
		if (chart.m_aPoints.IsEmpty())
			Center("No saved points", 360, 744, 40, DIM);
		EndList();
		Top("Attach map item");
	}

	//------------------------------------------------------------------------------------------------
	protected void PackageDetails()
	{
		Column(0, 68, 916);
		Top("Map item");
		GRAY_MWMessage msg = m_Talk.Package;
		if (!msg || msg.Data.Count() < 3)
		{
			Center("Unavailable", 360, 635, 41, DIM);
			return;
		}
		bool route = msg.Data[0] == 5;
		if (route)
			ToolIcon(4, 360, 398);
		else
			PointIcon(360, 398, msg.Data[0], 42);
		Center(msg.Title, 360, 534, 52, WHITE, true, 600);
		Center(msg.Name + "    " + msg.Time, 360, 618, 36, DIM, false, 630);
		Center(GRAY_MWMap.Grid(m_Talk.PositionAt(1)), 360, 756, 50, CYAN, true);
		if (route)
		{
			int n = (msg.Data.Count() - 1) / 2;
			Center(n.ToString() + " route points", 360, 861, 36, DIM);
		}
		Column(1, 879, 1486);
		TakButton(GRAY_EMWTakCommand.LOCATE, "Pan to", 54, 1115, 612);
		TakButton(GRAY_EMWTakCommand.ADD_POINT, "Add to map", 54, 1260, 612, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Confirm(bool route)
	{
		string title = "Delete group?";
		string yes = "Delete";
		int command = GRAY_EMWTakCommand.CONFIRM_DELETE;
		if (route)
		{
			title = "Replace saved route?";
			yes = "Replace";
			command = GRAY_EMWTakCommand.REPLACE;
		}
		Top("Confirm");
		Column(0, 438, 811, 270, 609);
		Center(title, 360, 612, 48, WHITE, true, 637);
		if (!route)
			Center(m_Talk.GroupName, 360, 709, 41, DIM, false, 584);
		Column(1, 730, 1128);
		TakButton(GRAY_EMWTakCommand.BACK, "Cancel", 46, 895, 300);
		TakButton(command, yes, 371, 895, 301, false, RED);
	}

	//------------------------------------------------------------------------------------------------
	protected void WrapMessage(GRAY_MWMessage msg)
	{
		if (!msg.Lines.IsEmpty() || msg.Text.IsEmpty())
			return;
		string text = msg.Text;
		while (!text.IsEmpty())
		{
			int end = Math.Min(36, text.Length());
			while (end > 1 && Width(text.Substring(0, end)) * 37 > 580)
				end--;
			if (end < text.Length())
			{
				int space = text.Substring(0, end).LastIndexOf(" ");
				if (space > 3)
					end = space;
			}
			msg.Lines.Insert(text.Substring(0, end));
			if (end >= text.Length())
				break;
			text = text.Substring(end, text.Length() - end);
			text.TrimInPlace();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick(float x, float y, int status)
	{
		if (!status)
			return;
		int ink = WHITE;
		if (status == 2)
		{
			Dot(x, y, 18, WHITE);
			ink = INK;
		}
		else
			Dot(x, y, 17, WHITE, 3);
		Stroke({x-9, y, x-3, y+6, x+10, y-7}, 4, ink);
	}

	//------------------------------------------------------------------------------------------------
	protected void Message(GRAY_MWMessage msg, float y)
	{
		float align;
		float x = 41;
		string label = msg.Time + "  " + msg.Name;
		int tint = GOLD;
		if (msg.Mine)
		{
			align = 1;
			x = 642;
			tint = BLUE;
			label = msg.Time + "  Me";
			if (msg.RoomId > 0)
				Tick(x - Width(label, true) * 31 - 30, y, msg.Status);
			else if (msg.Recipients == 0)
				label = "Local   " + label;
		}
		Label(label, x, y, 31, tint, true, align, 582);
		foreach (string line : msg.Lines)
		{
			y += 47;
			Label(line, x, y, 37, WHITE, false, align, 597);
		}
		if (!msg.Data.IsEmpty())
		{
			y += 39;
			Box(40, y, 607, 87, BAR, 17);
			if (msg.Data[0] == 5)
				ToolIcon(4, 89, y + 43);
			else
				PointIcon(89, y + 43, msg.Data[0], 23);
			Label(msg.Title, 152, y + 44, 36, BLUE, true, 0, 419);
			Stroke({596, y + 30, 610, y + 44, 596, y + 58}, 4, BLUE);
			Zone(GRAY_EMWAction.ITEM, 40, y, 607, 87, msg.Seq);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Conversation()
	{
		int room = m_Talk.RoomId;
		float end = 266;
		array<float> offsets = {};
		array<GRAY_MWMessage> rows = {};
		foreach (GRAY_MWMessage msg : m_Talk.History)
		{
			if (msg.RoomId != room)
				continue;
			WrapMessage(msg);
			offsets.Insert(end);
			rows.Insert(msg);
			end += 94 + msg.Lines.Count() * 47;
			if (!msg.Data.IsEmpty())
				end += 119;
		}
		float bottom = 1190;
		if (m_Talk.Share != -1)
			bottom -= 100;
		float shift = BeginList(GRAY_EMWList.MESSAGES, 210, end - 27, bottom);
		foreach (int i, GRAY_MWMessage row : rows)
		{
			float y = offsets[i] - shift;
			if (y > m_OS.m_Scroll.m_fBottom + 25 || y + 180 + 47 * row.Lines.Count() < 210)
				continue;
			Message(row, y);
		}
		if (rows.IsEmpty())
		{
			string label = "No messages";
			if (!m_Talk.Self)
				label = m_Talk.Status;
			Center(label, 360, 625, 40, DIM);
		}
		EndList();
		Top(m_Talk.Title(room), room > 0);
		Column(0, bottom, 1458, 260, 680);
		Box(0, bottom, 720, 1458 - bottom, PANEL);
		if (m_Talk.Share != -1)
		{
			Label(m_Talk.Filename(), 39, bottom + 55, 38, BLUE, true, 0, 485);
			TakButton(GRAY_EMWTakCommand.ATTACH, "Remove", 492, bottom + 12, 205);
		}
		Box(19, 1206, 417, 97, BAR, 19);
		string draft = m_Talk.Drafts.Get(room);
		if (draft.IsEmpty())
			Label("Message", 41, 1254, 38, DIM);
		else
			Label(draft, 41, 1254, 37, WHITE, false, 0, 370);
		TakZone(GRAY_EMWTakCommand.WRITE, 10, 1197, 432, 113);
		int tint = WHITE;
		if (m_Talk.Share != -1)
			tint = CYAN;
		Stroke({475, 1255, 505, 1225, 518, 1228, 523, 1243, 488, 1280, 471, 1281, 463, 1266, 465, 1250, 504, 1213}, 6, tint);
		TakZone(GRAY_EMWTakCommand.ATTACH, 445, 1197, 102, 113);
		string send = "Send";
		if (m_Talk.Waiting)
			send = "...";
		TakButton(GRAY_EMWTakCommand.SEND, send, 552, 1210, 151, true);
		for (int k; k < 5; k++)
		{
			float left = 13 + k * 139;
			Box(left, 1329, 130, 100, 0xFF253442, 16);
			if (k == 4)
			{
				Center(m_Talk.BankName(), left+65, 1371, 28, CYAN, true, 123);
				for (int p; p < 8; p++)
				{
					int dot = DIM;
					if (p == m_Talk.Bank)
						dot = CYAN;
					Dot(left + 20 + 13 * p, 1407, 4, dot);
				}
				TakZone(GRAY_EMWTakCommand.BANK, left, 1322, 133, 114);
			}
			else
			{
				Center(m_Talk.LabelAt(k), left+65, 1378, 31, WHITE, true, 121);
				Zone(GRAY_EMWAction.PRESET, left, 1322, 133, 114, k);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Communications()
	{
		m_Talk = m_OS.m_Tak;
		Column();
		switch (m_Talk.View)
		{
			case GRAY_EMWTakView.CONTACTS: Contacts(); break;
			case GRAY_EMWTakView.CHATS: ChatHistory(); break;
			case GRAY_EMWTakView.ROOMS: Rooms(); break;
			case GRAY_EMWTakView.GROUPS: Groups(); break;
			case GRAY_EMWTakView.MEMBERS: GroupForm(); break;
			case GRAY_EMWTakView.GROUP_DELETE: Confirm(false); break;
			case GRAY_EMWTakView.CONTACT: ContactDetails(); break;
			case GRAY_EMWTakView.CHAT: Conversation(); break;
			case GRAY_EMWTakView.ATTACH: Attachments(); break;
			case GRAY_EMWTakView.PACKAGE: PackageDetails(); break;
			case GRAY_EMWTakView.PROFILE: Profile(); break;
			case GRAY_EMWTakView.REPLACE_ROUTE: Confirm(true); break;
			case GRAY_EMWTakView.MULTI: MultiSelect(); break;
			case GRAY_EMWTakView.NEARBY: Nearby(); break;
			case GRAY_EMWTakView.WAVE: RadioControls(); break;
			case GRAY_EMWTakView.BFT: BlueForce(); break;
			case GRAY_EMWTakView.ALERTS: AlertPage(); break;
			case GRAY_EMWTakView.TRAILS: TrackList(); break;
			case GRAY_EMWTakView.TRAIL:
			case GRAY_EMWTakView.DELETE_TRAIL:
			case GRAY_EMWTakView.USE_TRAIL: TrackDetails(); break;
		}
	}
}

//! Contact list and GeoChat map panes. The OS still owns shade, keyboard,
//! navigation and focus. Commands use stable peer keys and server message IDs.
class GRAY_MWCommsScreen : GRAY_MWWaveScreen
{
	//------------------------------------------------------------------------------------------------
	protected void FilterBox(int id, float x, float y, string label, bool checked, float width)
	{
		Box(x + 9, y - 17, 34, 34, RULE, 2);
		Box(x + 12, y - 14, 28, 28, HEADER);
		if (checked)
			Stroke({x + 13, y - 1, x + 24, y + 9, x + 47, y - 16}, 5, BLUE);
		Label(label, x + 55, y, 27, WHITE, false, 0, width - 58);
		TakZone(id, x, y - 40, width, 80);
	}

	//------------------------------------------------------------------------------------------------
	protected void Contacts()
	{
		array<GRAY_MWContact> contacts = {};
		m_Talk.Contacts(contacts, false);
		bool filtering = m_Talk.Stars || m_Talk.UnreadOnly || m_Talk.OnMap || !m_Talk.Filter.IsEmpty();
		float prefix = 233;
		if (filtering)
			prefix = 0;
		if (m_Talk.Stars)
			prefix = 102;
		float y = Rows(GRAY_EMWList.CONTACTS, m_fHead, prefix + contacts.Count() * 134, 82);
		if (!filtering)
		{
			Channel("All Chat Rooms", GRAY_MWTak.ALL, y + 64);
			if (InList(y + 179, 53))
			{
				PeopleIcon(72, y + 179, SAND);
				Label("Groups", 138, y + 179, 37);
				TakZone(GRAY_EMWTakCommand.GROUPS, 0, y + 127, 668, 105);
				Box(23, y + 231, 654, 2, 0xFF303030);
			}
		}
		if (m_Talk.Stars && InList(y + 51, 51))
		{
			for (int action; action < 2; action++)
			{
				float sx = 530 + 109 * action;
				int tintIcon = 0xFF60EB76;
				int pick = GRAY_EMWTakCommand.ADD_FAVORITES;
				if (action)
				{
					tintIcon = RED;
					pick = GRAY_EMWTakCommand.REMOVE_FAVORITES;
				}
				Dot(sx, y + 37, 13, WHITE);
				Box(sx - 22, y + 51, 44, 26, WHITE, 10);
				Bar(sx - 40, y + 60, sx - 8, y + 60, 7, tintIcon);
				if (!action)
					Bar(sx - 24, y + 44, sx - 24, y + 76, 7, tintIcon);
				TakZone(pick, sx - 60, y, 105, 102);
			}
		}
		if (filtering && contacts.IsEmpty())
		{
			string empty = "No matching contacts";
			if (m_Talk.Stars)
				empty = "No favorites in this view";
			Center(empty, 360, y + prefix + 67, 32, DIM);
		}
		foreach (int i, GRAY_MWContact peer : contacts)
			Person(peer, y + prefix + 67 + 134 * i, false);
		EndRows();
		string title = "Contacts";
		if (!m_Talk.Filter.IsEmpty())
			title = m_Talk.Filter;
		if (m_Talk.Stars)
			Heading("Favorites", 380, true);
		else
			Heading(title, 231);
		float mid = m_fHead * 0.5;
		if (!m_Talk.Stars)
		{
			Stroke({253, mid - 19, 291, mid - 19, 291, mid + 19, 253, mid + 19}, 3, SAND, true);
			Stroke({259, mid - 1, 269, mid + 9, 288, mid - 13}, 4, SAND);
			TakZone(GRAY_EMWTakCommand.MULTI, 232, 0, 81, m_fHead);
			array<float> star = {};
			for (int arm; arm < 10; arm++)
			{
				float a = arm * 36 * Math.DEG2RAD;
				float radius = 26;
				if ((arm & 1) != 0)
					radius = 12;
				star.Insert(356 + radius * Math.Sin(a));
				star.Insert(mid - radius * Math.Cos(a));
			}
			Stroke(star, 4, SAND, true);
			TakZone(GRAY_EMWTakCommand.STARRED, 315, 0, 86, m_fHead);
		}
		array<string> sorts = {"A-Z", "Status", "Unread", "Range"};
		Center(sorts[m_Talk.Sort], 457, mid, 29, SAND, true, 110);
		TakZone(GRAY_EMWTakCommand.SORT, 402, 0, 112, m_fHead);
		Dot(556, mid - 4, 16, SAND, 4);
		Bar(569, mid + 9, 581, mid + 21, 6, SAND);
		TakZone(GRAY_EMWTakCommand.SEARCH, 516, 0, 96, m_fHead);
		Box(0, m_fPaneEnd - 82, 720, 82, HEADER);
		FilterBox(GRAY_EMWTakCommand.UNREAD, 7, m_fPaneEnd - 41, "Unread Only", m_Talk.UnreadOnly, 239);
		FilterBox(GRAY_EMWTakCommand.VIEWPORT, 246, m_fPaneEnd - 41, "Show All", !m_Talk.OnMap, 203);
		FilterBox(GRAY_EMWTakCommand.SHOW_HIDDEN, 450, m_fPaneEnd - 41, "Hidden", m_Talk.ShowHidden, 174);
		ChatIcon(669, m_fPaneEnd - 41, WHITE);
		TakZone(GRAY_EMWTakCommand.CHATS, 627, m_fPaneEnd - 81, 93, 81);
	}

	//------------------------------------------------------------------------------------------------
	protected void ChatHistory()
	{
		array<GRAY_MWMessage> summaries = {};
		m_Talk.Recents(summaries);
		float start = Rows(GRAY_EMWList.CHATS, m_fHead + 91, summaries.Count() * 166);
		foreach (int i, GRAY_MWMessage last : summaries)
		{
			float y = start + 83 + i * 166;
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
		EndRows();
		Heading("Messages", 571, true);
		string query = m_Talk.Filter;
		if (query.IsEmpty())
			query = "Search";
		Box(0, m_fHead, 720, 92, DARK);
		Cell(GRAY_EMWAction.TAK, query, 0, m_fHead, 365, GRAY_EMWTakCommand.SEARCH, !m_Talk.Filter.IsEmpty());
		Cell(GRAY_EMWAction.TAK, "+  Contacts", 365, m_fHead, 355, GRAY_EMWTakCommand.CONTACTS);
		if (summaries.IsEmpty())
			Center("No messages", 360, m_fPaneEnd * 0.6, 34, DIM);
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
			string motion = m_OS.m_Home.Layout.Direction(peer.Heading, true) + "    " + m_OS.m_Home.Layout.Speed(peer.Speed);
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
		float start = Rows(GRAY_EMWList.GROUPS, m_fHead + 92, m_Talk.Groups.Count() * 142);
		int row;
		foreach (int room, GRAY_MWTakGroup group : m_Talk.Groups)
		{
			string title = group.Name;
			if (group.Parent)
				title = "  /  " + title;
			Channel(title, room, start + 71 + row * 142, group.Owner == m_Talk.Self);
			row++;
		}
		EndRows();
		Heading("Groups", 580, true);
		Box(0, m_fHead, 720, 92, DARK);
		Cell(GRAY_EMWAction.TAK, "Teams & roles", 0, m_fHead, 360, GRAY_EMWTakCommand.ROOMS);
		Cell(GRAY_EMWAction.TAK, "+  New Group", 360, m_fHead, 360, GRAY_EMWTakCommand.CREATE);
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
		if (!m_Talk.ValidPackage(msg))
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
			if (msg.RoomId > 0 && InList(y, 18))
				Tick(x - Width(label, true) * 31 - 30, y, msg.Status);
			else if (msg.Recipients == 0)
				label = "Local   " + label;
		}
		if (InList(y, 18))
			Label(label, x, y, 31, tint, true, align, 582);
		foreach (string line : msg.Lines)
		{
			y += 47;
			if (InList(y, 24))
				Label(line, x, y, 37, WHITE, false, align, 597);
		}
		if (!msg.Data.IsEmpty())
		{
			y += 39;
			if (!InList(y + 43, 44))
				return;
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
		float end = 47;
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
		float reserve = 168;
		if (m_Talk.Share != -1)
			reserve += 84;
		float start = Rows(GRAY_EMWList.MESSAGES, m_fHead, end - 19, reserve);
		foreach (int i, GRAY_MWMessage row : rows)
		{
			float y = start + offsets[i];
			if (y > m_OS.m_Scroll.m_fBottom + 25 || y + 180 + 47 * row.Lines.Count() < m_fHead)
				continue;
			Message(row, y);
		}
		EndRows();
		Heading(m_Talk.Title(room), 485, true);
		if (room > 0)
		{
			Crosshair(554, m_fHead * 0.5, 29, SAND);
			TakZone(GRAY_EMWTakCommand.PAN, 505, 0, 104, m_fHead);
		}
		float bottom = m_fPaneEnd - reserve;
		Box(0, bottom, 720, reserve, DARK);
		if (m_Talk.Share != -1)
		{
			Label(m_Talk.Filename(), 28, bottom + 42, 34, BLUE, true, 0, 453);
			Cell(GRAY_EMWAction.TAK, "Remove", 491, bottom, 227, GRAY_EMWTakCommand.ATTACH);
			bottom += 84;
		}
		string draft = m_Talk.Drafts.Get(room);
		if (draft.IsEmpty())
			Label("Message", 17, bottom + 41, 33, DIM);
		else
			Label(draft, 17, bottom + 41, 33, WHITE, false, 0, 453);
		Box(16, bottom + 73, 465, 3, CYAN);
		TakZone(GRAY_EMWTakCommand.WRITE, 0, bottom, 488, 83);
		float cy = bottom + 40;
		Stroke({521, cy + 8, 545, cy - 17, 555, cy - 14, 557, cy - 4, 529, cy + 23, 514, cy + 21, 509, cy + 9, 511, cy - 3, 540, cy - 30}, 5, SAND);
		TakZone(GRAY_EMWTakCommand.ATTACH, 489, bottom, 92, 83);
		string send = "SEND";
		if (m_Talk.Waiting)
			send = "...";
		Cell(GRAY_EMWAction.TAK, send, 583, bottom, 137, GRAY_EMWTakCommand.SEND);
		for (int k; k < 4; k++)
		{
			int tint = WHITE;
			if (m_OS.m_Home.Layout.Quick.Phrase(m_Talk.ReplySlot(k)).IsEmpty())
				tint = RULE;
			Box(k * 144 + 2, bottom + 87, 140, 78, 0xFF232323, 5);
			Center(m_Talk.LabelAt(k), k * 144 + 72, bottom + 126, 26, tint, true, 128);
			Zone(GRAY_EMWAction.PRESET, k * 144, bottom + 85, 144, 83, k);
		}
		Box(578, bottom + 87, 140, 78, 0xFF282828, 5);
		Center(m_Talk.BankName(), 648, bottom + 111, 28, SAND, true, 130);
		for (int bank; bank < 8; bank++)
		{
			int dot = RULE;
			if (bank == m_Talk.Bank)
				dot = WHITE;
			int column = bank % 4;
			int rowIndex = bank / 4;
			Box(621 + column * 15, bottom + 132 + rowIndex * 14, 10, 10, dot, 2);
		}
		TakZone(GRAY_EMWTakCommand.BANK, 576, bottom + 85, 144, 83);
	}

	//------------------------------------------------------------------------------------------------
	protected void Communications()
	{
		m_Talk = m_OS.m_Tak;
		Column();
		switch (m_Talk.View)
		{
			case GRAY_EMWTakView.ROOMS: Rooms(); break;
			case GRAY_EMWTakView.MEMBERS: GroupForm(); break;
			case GRAY_EMWTakView.GROUP_DELETE: Confirm(false); break;
			case GRAY_EMWTakView.CONTACT: ContactDetails(); break;
			case GRAY_EMWTakView.ATTACH: Attachments(); break;
			case GRAY_EMWTakView.PACKAGE: PackageDetails(); break;
			case GRAY_EMWTakView.PROFILE: Profile(); break;
			case GRAY_EMWTakView.REPLACE_ROUTE: Confirm(true); break;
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

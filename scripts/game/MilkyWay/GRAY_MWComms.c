//! Interaction state for the contact book, GeoChat, position reports and local map packages.
class GRAY_MWComms : GRAY_MWTeamTools
{
	string Prompt;
	int Bank;
	int EditRoom;
	int Parent;
	string GroupName;
	protected GRAY_EMWTakEdit m_Edit;
	protected int m_iQuick;
	protected string m_sLabel;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWComms(GRAY_MWSession session)
	{
		OS = session;
		Wave = new GRAY_MWWave(this);
	}

	//------------------------------------------------------------------------------------------------
	string BankName()
	{
		array<string> banks = {"DFLT1", "DFLT2", "ASLT1", "ASLT2", "RECON1", "RECON2", "JM1", "JM2"};
		return banks[Bank];
	}

	//------------------------------------------------------------------------------------------------
	int ReplySlot(int key)
	{
		array<int> slots = {0, 1, 2, 3, 6, 7, 4, 5};
		return slots[Bank] * 4 + key;
	}

	//------------------------------------------------------------------------------------------------
	string LabelAt(int key)
	{
		return OS.m_Home.Layout.Quick.Label(ReplySlot(key));
	}

	//------------------------------------------------------------------------------------------------
	override protected void ResetNavigation()
	{
		Map();
		EditRoom = 0;
		Members.Clear();
		GroupName = "";
		Parent = 0;
		if (OS.m_eEdit == GRAY_EMWEdit.TAK)
		{
			OS.m_eEdit = GRAY_EMWEdit.NONE;
			OS.m_sDraft = "";
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void GroupDone(bool deleted)
	{
		super.GroupDone(deleted);
		while (View == GRAY_EMWTakView.GROUP_DELETE || View == GRAY_EMWTakView.MEMBERS)
			Back();
	}

	//------------------------------------------------------------------------------------------------
	void Chat(int room)
	{
		if (room == Self && Self)
			return;
		RoomId = room;
		if (View == GRAY_EMWTakView.CONTACT)
			Back();
		Open(GRAY_EMWTakView.CHAT);
		OS.m_Scroll.Restore(GRAY_EMWList.MESSAGES, 1000000);
	}

	//------------------------------------------------------------------------------------------------
	string Title(int room)
	{
		if (!room)
			return "All Chat Rooms";
		if (room == GRAY_MWTak.SQUAD)
			return "Squad";
		if (room <= GRAY_MWTak.TEAM && room > GRAY_MWTak.TEAM - GRAY_MWTak.TEAMS)
			return GRAY_MWTak.TeamName(GRAY_MWTak.TEAM - room) + " team";
		if (room <= GRAY_MWTak.ROLE && room > GRAY_MWTak.ROLE - GRAY_MWTak.ROLES)
			return GRAY_MWTak.RoleName(GRAY_MWTak.ROLE - room);
		GRAY_MWContact contact = Peers.Get(room);
		if (contact)
			return contact.Name;
		GRAY_MWTakGroup group = Groups.Get(room);
		if (group)
			return group.Name;
		for (int i = History.Count() - 1; i >= 0; i--)
		{
			GRAY_MWMessage msg = History[i];
			if (msg.RoomId == room && room < 0 && msg.Data.IsEmpty() && !msg.Title.IsEmpty())
				return msg.Title;
			if (msg.Sender == room)
				return msg.Name;
		}
		if (room < 0)
			return "Former group";
		return "Offline contact";
	}

	//------------------------------------------------------------------------------------------------
	bool Matches(string text)
	{
		if (Filter.IsEmpty())
			return true;
		text.ToUpper();
		return text.Contains(Filter);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Before(GRAY_MWContact a, GRAY_MWContact b, int now)
	{
		if (Sort == 1 && a.Online(now) != b.Online(now))
			return a.Online(now);
		if (Sort == 2)
		{
			int first = CountUnread(a.Key);
			int second = CountUnread(b.Key);
			if (first != second)
				return first > second;
		}
		if (Sort == 3 && OS.m_Map.m_bLocated)
		{
			if (a.Located(now) != b.Located(now))
				return a.Located(now);
			if (a.Located(now))
				return vector.DistanceSq(a.Position, OS.m_Map.m_vFix) < vector.DistanceSq(b.Position, OS.m_Map.m_vFix);
		}
		return a.Name.Compare(b.Name, false) < 0;
	}

	//------------------------------------------------------------------------------------------------
	void Contacts(array<GRAY_MWContact> list, bool selection)
	{
		int now = GRAY_MWTak.Now();
		foreach (int key, GRAY_MWContact contact : Peers)
		{
			if (contact.Superseded || (selection && !contact.Online(now)))
				continue;
			if (!selection)
			{
				bool adding = View == GRAY_EMWTakView.MULTI && FavoriteMode == 1;
				if (adding && contact.Star)
					continue;
				if ((!ShowHidden && contact.Hidden) || (!adding && Stars && !contact.Star) || (UnreadOnly && !CountUnread(key)) || !Matches(contact.Name))
					continue;
				if (OnMap)
				{
					vector p = OS.m_Map.Project(contact.Position);
					if (!contact.Located(now) || p[0] < 0 || p[0] >= OS.m_Map.m_fRight || p[1] < OS.m_Orientation.View.Top() || p[1] >= OS.m_Map.m_fBottom)
						continue;
				}
			}
			int at = list.Count();
			while (at > 0 && Before(contact, list[at - 1], now))
				at--;
			list.InsertAt(contact, at);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Recents(array<GRAY_MWMessage> list)
	{
		set<int> seen = new set<int>();
		for (int i = History.Count() - 1; i >= 0; i--)
		{
			GRAY_MWMessage msg = History[i];
			if (seen.Contains(msg.RoomId))
				continue;
			if (!Filter.IsEmpty() && !Matches(msg.Name) && !Matches(msg.Preview()) && !Matches(Title(msg.RoomId)))
				continue;
			seen.Insert(msg.RoomId);
			list.Insert(msg);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Edit(GRAY_EMWTakEdit field, string prompt, string initial)
	{
		m_Edit = field;
		Prompt = prompt;
		OS.m_eEdit = GRAY_EMWEdit.TAK;
		OS.m_sDraft = initial;
	}

	//------------------------------------------------------------------------------------------------
	void RadioLabel(int field, string value)
	{
		array<string> prompts = {"Node name", "PTT A name", "PTT B name"};
		Edit(GRAY_EMWTakEdit.RADIO, prompts[field], value);
	}

	//------------------------------------------------------------------------------------------------
	int Limit()
	{
		if (m_Edit == GRAY_EMWTakEdit.RADIO)
			return 14;
		if (m_Edit == GRAY_EMWTakEdit.LABEL)
			return 8;
		if (m_Edit == GRAY_EMWTakEdit.GROUP)
			return 22;
		if (m_Edit == GRAY_EMWTakEdit.SEARCH)
			return 24;
		return GRAY_MWTak.MAX_TEXT;
	}

	//------------------------------------------------------------------------------------------------
	void Commit(string text)
	{
		switch (m_Edit)
		{
			case GRAY_EMWTakEdit.RADIO: Wave.SetName(text); break;
			case GRAY_EMWTakEdit.TEXT: Drafts.Set(RoomId, text); break;
			case GRAY_EMWTakEdit.SEARCH:
				Filter = text;
				Filter.ToUpper();
				OS.m_Scroll.Restore(GRAY_EMWList.CONTACTS, 0);
				OS.m_Scroll.Restore(GRAY_EMWList.CHATS, 0);
				break;
			case GRAY_EMWTakEdit.GROUP: GroupName = text; break;
			case GRAY_EMWTakEdit.LABEL:
				if (!text.IsEmpty())
				{
					m_sLabel = text;
					Edit(GRAY_EMWTakEdit.PRESET, "Quick message", OS.m_Home.Layout.Quick.Phrase(m_iQuick));
				}
				break;
			case GRAY_EMWTakEdit.PRESET:
				if (!text.IsEmpty())
				{
					OS.m_Home.Layout.Quick.Set(m_iQuick, m_sLabel, text);
					if (!OS.m_Home.Layout.Save())
						OS.Notify("Quick reply not saved");
				}
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void EditGroup(int room)
	{
		if (Saving)
			return;
		EditRoom = room;
		Parent = 0;
		GroupName = "";
		Members.Clear();
		if (room)
		{
			GRAY_MWTakGroup group = Groups.Get(room);
			if (!group || group.Owner != Self)
				return;
			Parent = group.Parent;
			GroupName = group.Name;
			Members.Copy(group.Members);
			Members.RemoveItemOrdered(Self);
		}
		OS.m_Scroll.Restore(GRAY_EMWList.MEMBERS, 0);
		Open(GRAY_EMWTakView.MEMBERS);
		if (!room)
			Edit(GRAY_EMWTakEdit.GROUP, "Group name", GroupName);
	}

	//------------------------------------------------------------------------------------------------
	protected void NextParent()
	{
		bool advance;
		foreach (int key, GRAY_MWTakGroup group : Groups)
		{
			if (key == EditRoom || group.Parent || group.Owner != Self)
				continue;
			if (advance || !Parent)
			{
				Parent = key;
				return;
			}
			advance = key == Parent;
		}
		Parent = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void SubmitGroup(bool remove)
	{
		if (Waiting || Saving || !Self)
		{
			OS.Notify(Status);
			return;
		}
		if (!remove && GroupName.IsEmpty())
		{
			Edit(GRAY_EMWTakEdit.GROUP, "Group name", "");
			return;
		}
		Saving = true;
		m_iDeadline = GRAY_MWTak.Now() + 6000;
		int op = GRAY_EMWRequest.SAVE_GROUP;
		if (remove)
			op = GRAY_EMWRequest.DELETE_GROUP;
		if (!Send(op, EditRoom, Parent, GroupName, "", Members))
		{
			Saving = false;
			OS.Notify("No connection");
		}
	}

	//------------------------------------------------------------------------------------------------
	void ChoosePackage(int index)
	{
		if (index < -3 || index >= OS.m_Map.m_aPoints.Count())
			return;
		m_iShareVersion++;
		Share = index;
		if (View == GRAY_EMWTakView.ATTACH)
			Back();
		else
			Open(GRAY_EMWTakView.CONTACTS);
	}

	//------------------------------------------------------------------------------------------------
	string Filename()
	{
		if (Share == -2)
			return OS.m_Map.m_Route.Name;
		if (Share == -3)
			return OS.m_sName;
		if (OS.m_Map.m_aPoints.IsIndexValid(Share))
			return OS.m_Map.m_aPoints[Share].m_sName;
		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected void SendDraft()
	{
		string text = Drafts.Get(RoomId);
		if (Share == -1)
		{
			Post(text);
			return;
		}
		GRAY_MWMap chart = OS.m_Map;
		vector pos;
		array<int> content = {};
		if (Share == -2 && chart.m_aRoute.Count() > 1)
		{
			content.Insert(5);
			foreach (vector point : chart.m_aRoute)
			{
				content.Insert(Math.Round(point[0]));
				content.Insert(Math.Round(point[2]));
			}
		}
		else
		{
			if (Share == -3 && OS.m_bGPS && chart.m_bLocated)
			{
				pos = chart.m_vFix;
				content.Insert(0);
			}
			else if (chart.m_aPoints.IsIndexValid(Share))
			{
				GRAY_MWPoint mark = chart.m_aPoints[Share];
				pos = mark.m_vPosition;
				content.Insert(mark.m_iKind);
			}
			else
			{
				Share = -1;
				OS.Notify("Item unavailable");
				return;
			}
			content.Insert(Math.Round(pos[0]));
			content.Insert(Math.Round(pos[2]));
		}
		Post(text, Filename(), content);
	}

	//------------------------------------------------------------------------------------------------
	vector PositionAt(int index)
	{
		if (!Package || index < 1 || index + 1 >= Package.Data.Count())
			return vector.Zero;
		float x = Package.Data[index];
		float z = Package.Data[index + 1];
		return Vector(x, GetGame().GetWorld().GetSurfaceY(x, z), z);
	}

	//------------------------------------------------------------------------------------------------
	bool ValidPackage(GRAY_MWMessage msg)
	{
		if (!msg || !msg.Data || msg.Data.Count() < 3)
			return false;
		int kind = msg.Data[0];
		if (kind < 0 || kind > 5)
			return false;
		int count = msg.Data.Count();
		if (kind == 5)
		{
			if (count < 5 || count > GRAY_MWMap.MAX_LEGS * 2 + 1 || count % 2 == 0)
				return false;
		}
		else if (count != 3)
			return false;
		for (int i = 1; i < count; i += 2)
		{
			if (!OS.m_Map.InBounds(Vector(msg.Data[i], 0, msg.Data[i + 1])))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Import(bool replace)
	{
		if (!ValidPackage(Package))
		{
			OS.Notify("Invalid map item");
			return;
		}
		GRAY_MWMap chart = OS.m_Map;
		vector pos = PositionAt(1);
		if (Package.Data[0] == 5)
		{
			if (!replace && !chart.m_aRoute.IsEmpty())
			{
				Open(GRAY_EMWTakView.REPLACE_ROUTE);
				return;
			}
			chart.ResetRoute(!Package.Mine);
			chart.m_Route.Name = Package.Title;
			for (int i = 1; i < Package.Data.Count() - 1; i += 2)
				chart.m_aRoute.Insert(PositionAt(i));
			chart.Enable(GRAY_MWMap.L_ROUTE);
		}
		else
		{
			if (chart.m_aPoints.Count() >= GRAY_MWMap.CAPACITY)
			{
				OS.Notify("Point limit reached");
				return;
			}
			chart.Mark(pos, Package.Data[0]);
			chart.m_Selected.m_sName = Package.Title;
			chart.m_Selected.m_bReceived = !Package.Mine;
			chart.Enable(GRAY_MWMap.L_POINTS);
		}
		Pan(pos);
		OS.Notify("Added to map");
	}

	//------------------------------------------------------------------------------------------------
	void Activate(int action, int value, float hold)
	{
		if (action == GRAY_EMWAction.CONTACT)
			Card(value);
		else if (action == GRAY_EMWAction.TALK)
			Chat(value);
		else if (action == GRAY_EMWAction.GROUP_EDIT)
			EditGroup(value);
		else if (action == GRAY_EMWAction.MEMBER)
		{
			if (Members.Contains(value))
				Members.RemoveItemOrdered(value);
			else if (View == GRAY_EMWTakView.MULTI || Members.Count() < GRAY_MWTak.MAX_MEMBERS - 1)
				Members.Insert(value);
			else
				OS.Notify("Group full");
		}
		else if (action == GRAY_EMWAction.ITEM)
		{
			foreach (GRAY_MWMessage msg : History)
			{
				if (msg.Seq != value || msg.Data.IsEmpty())
					continue;
				Package = msg;
				Open(GRAY_EMWTakView.PACKAGE);
				break;
			}
		}
		else if (action == GRAY_EMWAction.TRAIL)
		{
			foreach (GRAY_MWTrail path : Logbook.Trails)
			{
				if (path.Key != value)
					continue;
				Logbook.Selected = path;
				Open(GRAY_EMWTakView.TRAIL);
				break;
			}
		}
		else if (action == GRAY_EMWAction.ALERT_CONTACT)
			FindMember(value);
		else if (action == GRAY_EMWAction.NEARBY)
			Pick(value);
		else if (action == GRAY_EMWAction.ATTACH_POINT)
			ChoosePackage(value);
		else if (action == GRAY_EMWAction.PRESET)
		{
			if (value < 0 || value > 3)
				return;
			m_iQuick = ReplySlot(value);
			if (hold >= 0.52)
				Edit(GRAY_EMWTakEdit.LABEL, "Quick label", OS.m_Home.Layout.Quick.Label(m_iQuick));
			else
			{
				string phrase = OS.m_Home.Layout.Quick.Phrase(m_iQuick);
				if (!phrase.IsEmpty())
					Drafts.Set(RoomId, phrase);
			}
		}
		else if (action == GRAY_EMWAction.WAVE)
			Wave.Press(value);
		else if (action == GRAY_EMWAction.TAK)
			Command(value);
	}

	//------------------------------------------------------------------------------------------------
	protected void Command(GRAY_EMWTakCommand value)
	{
		GRAY_MWContact contact = Peers.Get(Selected);
		switch (value)
		{
			case GRAY_EMWTakCommand.RADIO: Wave.Show(); break;
			case GRAY_EMWTakCommand.BFT: Open(GRAY_EMWTakView.BFT); break;
			case GRAY_EMWTakCommand.SHOW_BFT: OS.m_Map.Choose(GRAY_EMWAction.LAYER, GRAY_MWMap.L_TRACKS); break;
			case GRAY_EMWTakCommand.CONTACTS: Open(GRAY_EMWTakView.CONTACTS); break;
			case GRAY_EMWTakCommand.CHATS: Open(GRAY_EMWTakView.CHATS); break;
			case GRAY_EMWTakCommand.PROFILE: Open(GRAY_EMWTakView.PROFILE); break;
			case GRAY_EMWTakCommand.ROOMS: Open(GRAY_EMWTakView.ROOMS); break;
			case GRAY_EMWTakCommand.GROUPS: Open(GRAY_EMWTakView.GROUPS); break;
			case GRAY_EMWTakCommand.SORT: Sort++; Sort = Sort % 4; break;
			case GRAY_EMWTakCommand.STARRED:
				Stars = !Stars;
				OS.m_Scroll.Restore(GRAY_EMWList.CONTACTS, 0);
				break;
			case GRAY_EMWTakCommand.SELECT_PEERS:
				if (View != GRAY_EMWTakView.MULTI)
					break;
				if (Members.IsEmpty())
				{
					array<GRAY_MWContact> visible = {};
					Contacts(visible, false);
					foreach (GRAY_MWContact selectedPeer : visible)
						Members.Insert(selectedPeer.Key);
				}
				else
					Members.Clear();
				break;
			case GRAY_EMWTakCommand.UNREAD: UnreadOnly = !UnreadOnly; break;
			case GRAY_EMWTakCommand.VIEWPORT: OnMap = !OnMap; break;
			case GRAY_EMWTakCommand.SHOW_HIDDEN: ShowHidden = !ShowHidden; break;
			case GRAY_EMWTakCommand.SEARCH: Edit(GRAY_EMWTakEdit.SEARCH, "Search", Filter); break;
			case GRAY_EMWTakCommand.PAN:
				if (View == GRAY_EMWTakView.CHAT)
					FindMember(RoomId);
				else
					FindMember(Selected);
				break;
			case GRAY_EMWTakCommand.FAVORITE:
				if (contact)
					contact.Star = !contact.Star;
				break;
			case GRAY_EMWTakCommand.FILTER:
				if (contact)
					contact.Hidden = !contact.Hidden;
				break;
			case GRAY_EMWTakCommand.TEAM: Team++; Team = Team % GRAY_MWTak.TEAMS; break;
			case GRAY_EMWTakCommand.ROLE: Role++; Role = Role % GRAY_MWTak.ROLES; break;
			case GRAY_EMWTakCommand.CONNECT:
				if (Enabled)
					Leave();
				else
					Start();
				Enabled = !Enabled;
				break;
			case GRAY_EMWTakCommand.WRITE: Edit(GRAY_EMWTakEdit.TEXT, "Message", Drafts.Get(RoomId)); break;
			case GRAY_EMWTakCommand.SEND: SendDraft(); break;
			case GRAY_EMWTakCommand.BANK: Bank++; Bank = Bank % 8; break;
			case GRAY_EMWTakCommand.ATTACH:
				if (Share != -1)
					Share = -1;
				else
					Open(GRAY_EMWTakView.ATTACH);
				break;
			case GRAY_EMWTakCommand.ROUTE: ChoosePackage(-2); break;
			case GRAY_EMWTakCommand.MY_POSITION: ChoosePackage(-3); break;
			case GRAY_EMWTakCommand.ADD_POINT: Import(false); break;
			case GRAY_EMWTakCommand.REPLACE: Import(true); break;
			case GRAY_EMWTakCommand.LOCATE:
				if (ValidPackage(Package))
					Pan(PositionAt(1));
				break;
			case GRAY_EMWTakCommand.CREATE: EditGroup(0); break;
			case GRAY_EMWTakCommand.SAVE_GROUP: SubmitGroup(false); break;
			case GRAY_EMWTakCommand.DELETE_GROUP: Open(GRAY_EMWTakView.GROUP_DELETE); break;
			case GRAY_EMWTakCommand.CONFIRM_DELETE: SubmitGroup(true); break;
			case GRAY_EMWTakCommand.NAME_GROUP: Edit(GRAY_EMWTakEdit.GROUP, "Group name", GroupName); break;
			case GRAY_EMWTakCommand.PARENT: NextParent(); break;
			case GRAY_EMWTakCommand.BACK: Back(); break;
			case GRAY_EMWTakCommand.EXIT: Map(); break;
			case GRAY_EMWTakCommand.NOTIFICATION:
				if (Notice)
				{
					OS.Launch(GRAY_EMWApp.TAK);
					Map();
					Chat(Notice.RoomId);
					Banner = 0;
				}
				break;
			case GRAY_EMWTakCommand.LATEST: OS.m_Scroll.Restore(GRAY_EMWList.MESSAGES, 1000000); break;
			case GRAY_EMWTakCommand.SHARE_POINT:
				if (OS.m_Map.m_Selected)
					ChoosePackage(OS.m_Map.m_aPoints.Find(OS.m_Map.m_Selected));
				break;
			case GRAY_EMWTakCommand.SHARE_ROUTE: ChoosePackage(-2); break;
			default: FieldAction(value);
		}
	}
}

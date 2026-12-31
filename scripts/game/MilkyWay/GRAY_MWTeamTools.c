enum GRAY_EMWTakCommand
{
	CONTACTS, CHATS, PROFILE, ROOMS, GROUPS, SORT, STARRED, UNREAD, VIEWPORT, SHOW_HIDDEN, SEARCH,
	PAN, FAVORITE, FILTER, TEAM, ROLE, CONNECT, WRITE, SEND, BANK, ATTACH, ROUTE, MY_POSITION,
	ADD_POINT, REPLACE, LOCATE, CREATE, EDIT_GROUP, SAVE_GROUP, DELETE_GROUP, CONFIRM_DELETE,
	NAME_GROUP, PARENT, BACK, EXIT, NOTIFICATION, LATEST, SCROLL_END, SHARE_POINT, SHARE_ROUTE,
	MULTI, STAR_ALL, HIDE_ALL, SHOW_ALL, ALERTS, ALERT_KIND, ARM, BROADCAST, TRAILS, SELF_TRAIL, PEER_TRAIL,
	SHOW_TRAIL, END_TRAIL, FIND_TRAIL, DELETE_TRAIL, ERASE_TRAIL, ROUTE_TRAIL, RADIO, BFT, SHOW_BFT, ADD_FAVORITES, REMOVE_FAVORITES, UNSTAR_ALL, SELECT_PEERS
}

//! ATAK navigation and local track/alert controls.
class GRAY_MWTeamTools : GRAY_MWInbox
{
	ref array<int> Members = {};
	protected ref array<int> m_Stack = {};
	ref array<int> Nearby = {};
	int FavoriteMode;

	//------------------------------------------------------------------------------------------------
	bool UsesMap()
	{
		return View == GRAY_EMWTakView.MAP || View == GRAY_EMWTakView.CONTACTS || View == GRAY_EMWTakView.MULTI || View == GRAY_EMWTakView.CHATS || View == GRAY_EMWTakView.CHAT || View == GRAY_EMWTakView.GROUPS || View == GRAY_EMWTakView.NEARBY;
	}

	//------------------------------------------------------------------------------------------------
	void Map()
	{
		if (View == GRAY_EMWTakView.MULTI)
			Members.Clear();
		FavoriteMode = 0;
		Stars = false;
		View = GRAY_EMWTakView.MAP;
		m_Stack.Clear();
		Filter = "";
		Share = -1;
		OS.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void Open(GRAY_EMWTakView view)
	{
		if (View == view)
			return;
		// The overlap picker belongs to the active measurement. Preserve
		// its first endpoint until the user chooses a row or backs out.
		if (View == GRAY_EMWTakView.MAP && !(view == GRAY_EMWTakView.NEARBY && OS.m_Map.CanLinkRange()))
			OS.m_Map.Cancel();
		if (m_Stack.Count() > 15)
			m_Stack.RemoveOrdered(1);
		m_Stack.Insert(View);
		View = view;
		OS.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	bool Back()
	{
		if (View == GRAY_EMWTakView.MAP)
			return false;
		if (View == GRAY_EMWTakView.CONTACTS && Stars)
		{
			Stars = false;
			OS.m_Scroll.Restore(GRAY_EMWList.CONTACTS, 0);
			return true;
		}
		if (View == GRAY_EMWTakView.MULTI)
		{
			FavoriteMode = 0;
			Members.Clear();
		}
		if (View == GRAY_EMWTakView.WAVE && Wave.Back())
			return true;
		if (View == GRAY_EMWTakView.CHAT)
			Share = -1;
		if (View == GRAY_EMWTakView.MEMBERS && Saving)
			Saving = false;
		if (View == GRAY_EMWTakView.GROUP_DELETE)
			Saving = false;
		if (View == GRAY_EMWTakView.CONTACTS || View == GRAY_EMWTakView.CHATS)
			Filter = "";
		if (m_Stack.IsEmpty())
			Map();
		else
		{
			int i = m_Stack.Count() - 1;
			View = m_Stack[i];
			m_Stack.Remove(i);
			if (!View)
				Share = -1;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Card(int key)
	{
		if (!Peers.Contains(key))
		{
			OS.Notify("Contact unavailable");
			return;
		}
		Selected = key;
		Open(GRAY_EMWTakView.CONTACT);
	}

	//------------------------------------------------------------------------------------------------
	protected void Pan(vector pos)
	{
		Map();
		GRAY_MWMap chart = OS.m_Map;
		chart.Cancel();
		chart.m_bFollow = false;
		chart.m_bToolbar = true;
		chart.m_vCenter = pos;
	}

	//------------------------------------------------------------------------------------------------
	protected void FindMember(int key)
	{
		GRAY_MWContact contact = Peers.Get(key);
		if (!contact || !contact.Located(GRAY_MWTak.Now()))
		{
			OS.Notify("No position");
			return;
		}
		contact.Hidden = false;
		OS.m_Map.Enable(GRAY_MWMap.L_TRACKS);
		Pan(contact.Position);
	}

	//------------------------------------------------------------------------------------------------
	void Pick(int index)
	{
		if (index < -1)
			Card(-index - 1);
		else
		{
			if (View == GRAY_EMWTakView.NEARBY)
				Map();
			if (index > 0 && OS.m_Map.CanLinkRange())
				OS.m_Map.LinkRange(index);
			else
				OS.m_Map.Pick(index);
		}
	}

	//------------------------------------------------------------------------------------------------
	void BeginMulti(int mode = 0)
	{
		FavoriteMode = mode;
		Members.Clear();
		OS.m_Scroll.Restore(GRAY_EMWList.MULTI, 0);
		Open(GRAY_EMWTakView.MULTI);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyMulti(GRAY_EMWTakCommand op)
	{
		if (Members.IsEmpty())
		{
			OS.Notify("Select contacts first");
			return;
		}
		foreach (int id : Members)
		{
			GRAY_MWContact member = Peers.Get(id);
			if (!member)
				continue;
			if (op == GRAY_EMWTakCommand.STAR_ALL || op == GRAY_EMWTakCommand.UNSTAR_ALL)
				member.Star = op == GRAY_EMWTakCommand.STAR_ALL;
			else
				member.Hidden = op == GRAY_EMWTakCommand.HIDE_ALL;
		}
		Members.Clear();
		Back();
	}

	//------------------------------------------------------------------------------------------------
	protected void NewTrail(bool remote)
	{
		int id;
		vector pos = OS.m_Map.m_vFix;
		string name = OS.m_sName;
		int color = GRAY_MWTak.TeamTint(Team);
		if (remote)
		{
			GRAY_MWContact peer = Peers.Get(Selected);
			int now = GRAY_MWTak.Now();
			if (!peer || !peer.Online(now) || !peer.Located(now))
			{
				OS.Notify("No live position");
				return;
			}
			pos = peer.Position;
			name = peer.Name;
			color = peer.Tint(now);
			id = peer.Key;
		}
		else if (!OS.m_bGPS || !OS.m_Map.m_bLocated)
		{
			OS.Notify("Location off");
			return;
		}
		GRAY_MWTrail active = Logbook.Recording(id);
		if (active)
			Logbook.Selected = active;
		else if (!Logbook.Start(id, name, OS.m_sTime, color, pos))
		{
			OS.Notify("Track limit reached");
			return;
		}
		if (remote)
			OS.m_Map.Enable(GRAY_MWMap.L_TRACKS);
		Open(GRAY_EMWTakView.TRAIL);
	}

	//------------------------------------------------------------------------------------------------
	protected void TrailAction(GRAY_EMWTakCommand command)
	{
		GRAY_MWTrail path = Logbook.Selected;
		if (!path)
			return;
		switch (command)
		{
			case GRAY_EMWTakCommand.SHOW_TRAIL:
				path.Visible = !path.Visible;
				if (path.Visible && path.Owner)
					OS.m_Map.Enable(GRAY_MWMap.L_TRACKS);
				break;
			case GRAY_EMWTakCommand.END_TRAIL: path.Recording = false; break;
			case GRAY_EMWTakCommand.FIND_TRAIL:
				path.Visible = true;
				if (path.Owner)
					OS.m_Map.Enable(GRAY_MWMap.L_TRACKS);
				Pan(path.Points[path.Points.Count() - 1]);
				break;
			case GRAY_EMWTakCommand.DELETE_TRAIL: Open(GRAY_EMWTakView.DELETE_TRAIL); break;
			case GRAY_EMWTakCommand.ERASE_TRAIL:
				Logbook.Selected = null;
				Logbook.Trails.RemoveItemOrdered(path);
				Back();
				Back();
				break;
			case GRAY_EMWTakCommand.ROUTE_TRAIL:
				if (path.Points.Count() < 2)
				{
					OS.Notify("Need two distinct fixes");
					break;
				}
				if (!OS.m_Map.m_aRoute.IsEmpty() && View != GRAY_EMWTakView.USE_TRAIL)
				{
					Open(GRAY_EMWTakView.USE_TRAIL);
					break;
				}
				OS.m_Map.ResetRoute(path.Owner != 0);
				path.Route(OS.m_Map.m_aRoute);
				OS.m_Map.Enable(GRAY_MWMap.L_ROUTE);
				Pan(path.Points[0]);
				OS.Notify("Route saved");
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void FieldAction(GRAY_EMWTakCommand command)
	{
		switch (command)
		{
			case GRAY_EMWTakCommand.ADD_FAVORITES: BeginMulti(1); break;
			case GRAY_EMWTakCommand.REMOVE_FAVORITES: BeginMulti(-1); break;
			case GRAY_EMWTakCommand.MULTI: BeginMulti(); break;
			case GRAY_EMWTakCommand.UNSTAR_ALL:
			case GRAY_EMWTakCommand.STAR_ALL:
			case GRAY_EMWTakCommand.HIDE_ALL:
			case GRAY_EMWTakCommand.SHOW_ALL: ApplyMulti(command); break;
			case GRAY_EMWTakCommand.ALERTS: Open(GRAY_EMWTakView.ALERTS); break;
			case GRAY_EMWTakCommand.ALERT_KIND:
				if (LocalAlert())
					OS.Notify("Cancel active alert first");
				else
				{
					Disarm();
					Kind = (Kind % GRAY_MWTak.ALERT_KINDS) + 1;
				}
				break;
			case GRAY_EMWTakCommand.ARM: SetAlert(true); break;
			case GRAY_EMWTakCommand.BROADCAST: SetAlert(false); break;
			case GRAY_EMWTakCommand.TRAILS: Open(GRAY_EMWTakView.TRAILS); break;
			case GRAY_EMWTakCommand.SELF_TRAIL: NewTrail(false); break;
			case GRAY_EMWTakCommand.PEER_TRAIL: NewTrail(true); break;
			default: TrailAction(command);
		}
	}
}

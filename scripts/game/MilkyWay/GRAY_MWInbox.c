//! Contact and message records are local to a single holder, item and mission.
class GRAY_MWContact
{
	int Key;
	string Name;
	int Style;
	vector Position;
	int Heading;
	int Speed;
	int Seen;
	int PacketNumber;
	int SourcePlayer;
	bool Departed;
	bool Superseded;
	bool Offline;
	bool Star;
	bool Hidden;

	//------------------------------------------------------------------------------------------------
	bool Online(int now)
	{
		return !Offline && now - Seen < GRAY_MWTak.STALE_MS;
	}

	//------------------------------------------------------------------------------------------------
	bool Located(int now)
	{
		return (Style & GRAY_MWTak.GPS) && now - Seen < GRAY_MWTak.HIDE_MS;
	}

	//------------------------------------------------------------------------------------------------
	int Alert(int now)
	{
		if (!Online(now) || !Located(now))
			return 0;
		return Style >> GRAY_MWTak.ALERT_SHIFT;
	}

	//------------------------------------------------------------------------------------------------
	int Tint(int now)
	{
		if (!Online(now))
			return GRAY_MWCanvas.DIM;
		return GRAY_MWTak.TeamTint(Style & 15);
	}
}

class GRAY_MWMessage
{
	int Seq;
	int RoomId;
	int Sender;
	int Status;
	int Recipients;
	string Name;
	string Text;
	string Time;
	string Title;
	bool Mine;
	bool Unread;
	ref array<int> Data = {};
	ref array<string> Lines = {};

	//------------------------------------------------------------------------------------------------
	string Preview()
	{
		if (!Text.IsEmpty())
			return Text;
		return Title;
	}
}

enum GRAY_EMWTakView
{
	MAP, CONTACTS, CHATS, ROOMS, GROUPS, MEMBERS, GROUP_DELETE, CONTACT, CHAT, ATTACH, PACKAGE, PROFILE, REPLACE_ROUTE,
	MULTI, ALERTS, TRAILS, TRAIL, DELETE_TRAIL, USE_TRAIL, NEARBY, WAVE, BFT
}

enum GRAY_EMWTakEdit
{
	TEXT, SEARCH, GROUP, LABEL, PRESET, RADIO
}

class GRAY_MWInbox
{
	static const int MAX_HISTORY = 240;
	GRAY_MWSession OS;
	ref GRAY_MWWave Wave;
	GRAY_EMWTakView View;
	int Self;
	int RoomId;
	int Share = -1;
	int Team;
	int Kind = 1;
	bool Armed;
	bool Broadcast;
	ref GRAY_MWFieldLog Logbook = new GRAY_MWFieldLog();
	protected int m_iNextFix;
	int Role;
	int Selected;
	int Sort;
	int Unread;
	bool Started;
	bool Enabled = true;
	bool Stars;
	bool UnreadOnly;
	bool OnMap;
	bool ShowHidden;
	bool Waiting;
	bool Saving;
	string Filter;
	string Status = "Offline";
	ref map<int, ref GRAY_MWContact> Peers = new map<int, ref GRAY_MWContact>();
	protected ref map<int, int> m_CurrentFix = new map<int, int>();
	ref map<int, ref GRAY_MWTakGroup> Groups = new map<int, ref GRAY_MWTakGroup>();
	ref array<ref GRAY_MWMessage> History = {};
	ref map<int, string> Drafts = new map<int, string>();
	GRAY_MWMessage Notice;
	GRAY_MWMessage Package;
	float Banner;
	protected int m_iHeartbeat;
	protected int m_iRequest;
	protected bool m_bAwaitProfile;
	protected int m_iAcceptedAlert;
	protected int m_iNonce;
	protected int m_iDeadline;
	protected int m_iLastClock;
	protected int m_iLastMessage;
	protected int m_iWaitingRoom;
	protected int m_iStyle = -1;
	protected string m_sAlias;
	protected int m_iShareVersion;
	protected int m_iSentVersion;
	protected Faction m_Side;

	//------------------------------------------------------------------------------------------------
	bool Send(int op, int room = 0, int tag = 0, string text = "", string title = "", array<int> data = null)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !OS || !OS.m_Apps.Device || pc.GetControlledEntity() != OS.m_Apps.Body)
			return false;
		return pc.GRAY_TakRequest(OS.m_Apps.Device, Self, op, room, tag, text, title, data);
	}

	//------------------------------------------------------------------------------------------------
	void Start()
	{
		if (!Started)
		{
			Started = true;
			m_iRequest = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Leave()
	{
		if (Self || m_bAwaitProfile)
			Send(GRAY_EMWRequest.LEAVE);
		Disconnected();
		Started = false;
		m_iStyle = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected void Disconnected()
	{
		Disarm();
		foreach (int id, GRAY_MWContact peer : Peers)
			Logbook.Stop(id);
		Self = 0;
		m_iAcceptedAlert = 0;
		m_bAwaitProfile = false;
		Waiting = false;
		Saving = false;
		Wave.Direct = 0;
		Wave.Reachable = 0;
		Wave.LastTopology = 0;
		Status = "Offline";
		Peers.Clear();
		m_CurrentFix.Clear();
		Groups.Clear();
		Notice = null;
		Banner = 0;
		OS.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Announce(int now, int style)
	{
		m_iRequest = now + 4500;
		m_sAlias = GRAY_MWTak.ShortName(OS.m_sName);
		m_iStyle = style;
		m_bAwaitProfile = true;
		if (!Self)
			Status = "Connecting";
		if (!Send(GRAY_EMWRequest.JOIN, 0, style, m_sAlias))
			Status = "Unavailable";
		OS.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void CheckSide(IEntity body)
	{
		SCR_ChimeraCharacter holder = SCR_ChimeraCharacter.Cast(body);
		if (!holder || !holder.GetFaction() || m_Side == holder.GetFaction())
			return;
		if (m_Side)
			ResetNetwork();
		m_Side = holder.GetFaction();
	}

	//------------------------------------------------------------------------------------------------
	void ResetNetwork()
	{
		Disconnected();
		History.Clear();
		Logbook.Clear();
		OS.m_Map.ClearShared();
		Drafts.Clear();
		Package = null;
		Unread = 0;
		Share = -1;
		RoomId = 0;
		Selected = 0;
		ResetNavigation();
		Refresh();
	}

	//------------------------------------------------------------------------------------------------
	protected void ResetNavigation()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void GroupDone(bool deleted)
	{
		Saving = false;
		if (deleted)
			OS.Notify("Group deleted");
		else
			OS.Notify("Group saved");
	}

	//------------------------------------------------------------------------------------------------
	void Refresh()
	{
		m_iRequest = 0;
		m_iStyle = -1;
	}

	//------------------------------------------------------------------------------------------------
	int LocalAlert()
	{
		if (!Enabled || !Armed || !Broadcast || !OS.m_bGPS)
			return 0;
		return Kind;
	}

	//------------------------------------------------------------------------------------------------
	// Keep the desired alert separate from the last server-confirmed profile.
	string AlertState()
	{
		if (Status == "Unavailable")
			return Status;
		if (!Self)
			return "Network offline";
		if (m_bAwaitProfile && (LocalAlert() || m_iAcceptedAlert))
		{
			if (LocalAlert())
				return "Sending...";
			return "Stopping...";
		}
		if (m_iAcceptedAlert)
			return "Broadcasting";
		if (!OS.m_bGPS)
			return "Location off";
		if (Armed || Broadcast)
			return "One switch enabled";
		return "Standby";
	}

	//------------------------------------------------------------------------------------------------
	int Alerts(bool includeSelf = true)
	{
		int count;
		if (includeSelf && m_iAcceptedAlert)
			count++;
		int now = GRAY_MWTak.Now();
		foreach (int key, GRAY_MWContact peer : Peers)
		{
			if (peer.Alert(now))
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	void Disarm()
	{
		Armed = false;
		Broadcast = false;
	}

	//------------------------------------------------------------------------------------------------
	void SetAlert(bool first)
	{
		if (LocalAlert())
			Disarm();
		else
		{
			if (!Self || !OS.m_bGPS || !OS.m_Map.m_bLocated)
			{
				OS.Notify("Connect and enable location");
				return;
			}
			if (first)
				Armed = !Armed;
			else
				Broadcast = !Broadcast;
		}
		PublishProfile();
	}

	//------------------------------------------------------------------------------------------------
	void PublishProfile()
	{
		if (!OS.m_bGPS)
		{
			Disarm();
			Logbook.Stop(0);
		}
		if (Self && Enabled && Started)
			Announce(GRAY_MWTak.Now(), GRAY_MWTak.Style(Team, Role, OS.m_bGPS, LocalAlert()));
	}

	//------------------------------------------------------------------------------------------------
	protected void Record(vector pos, int id)
	{
		GRAY_MWTrail path = Logbook.Recording(id);
		if (!path || !path.Add(pos))
			return;
		if (!path.Recording)
			OS.Notify("Track full");
		OS.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void SampleHolder(int now)
	{
		if (now < m_iNextFix || !OS.m_bGPS || !OS.m_Apps.Body)
			return;
		m_iNextFix = now + 1000;
		if (Logbook.Recording(0))
			Record(OS.m_Apps.Body.GetOrigin(), 0);
	}

	//------------------------------------------------------------------------------------------------
	void Update(float dt, bool raised)
	{
		if (Banner > 0)
		{
			Banner -= dt;
			if (Banner <= 0)
				OS.m_bRedraw = true;
		}
		int now = GRAY_MWTak.Now();
		Wave.Tick(now);
		if (!Started)
			return;
		CheckSide(OS.m_Apps.Body);
		SampleHolder(now);
		if (!Enabled)
			return;
		if (Self && now - m_iHeartbeat >= GRAY_MWTak.STALE_MS)
		{
			Disconnected();
			m_iRequest = 0;
		}
		int style = GRAY_MWTak.Style(Team, Role, OS.m_bGPS, LocalAlert());
		if (raised && (!Wave.Network || Wave.Live()) && (((!Self || m_bAwaitProfile) && now >= m_iRequest) || m_iStyle != style || m_sAlias != OS.m_sName))
			Announce(now, style);
		if ((Waiting || Saving) && now >= m_iDeadline)
		{
			Waiting = false;
			Saving = false;
			OS.Notify("No reply");
		}

		if (!raised || !OS.m_bScreen || OS.m_bLocked || OS.m_eApp != GRAY_EMWApp.TAK || OS.m_eEdit || OS.m_bShade)
			return;
		if (View == GRAY_EMWTakView.CHAT && OS.m_Scroll.m_eList == GRAY_EMWList.MESSAGES && AtBottom())
			MarkRead();
		if (now < m_iLastClock + 1000)
			return;
		m_iLastClock = now;
		if (View == GRAY_EMWTakView.CONTACT || View == GRAY_EMWTakView.CONTACTS || View == GRAY_EMWTakView.BFT || View == GRAY_EMWTakView.WAVE)
			OS.m_bRedraw = true;
		for (int i = Peers.Count() - 1; i >= 0; i--)
		{
			GRAY_MWContact contact = Peers.GetElement(i);
			if (!contact.Offline && !contact.Online(now))
			{
				contact.Offline = true;
				Logbook.Stop(contact.Key);
				OS.m_bRedraw = true;
			}
			if (!contact.Located(now) && (contact.Style & GRAY_MWTak.GPS))
			{
				contact.Style &= ~GRAY_MWTak.GPS;
				OS.m_bRedraw = true;
			}
			if (now - contact.Seen > 300000 && !contact.Star && !CountUnread(contact.Key) && Selected != contact.Key && RoomId != contact.Key)
			{
				if (m_CurrentFix.Get(contact.SourcePlayer) == contact.Key)
					m_CurrentFix.Remove(contact.SourcePlayer);
				Peers.Remove(contact.Key);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Retuning allocates a fresh session key. Replace only the marker for
	// that same player. Old chats and group permissions stay on their key.
	protected GRAY_MWContact ContactForFix(int id, int player)
	{
		int prior = m_CurrentFix.Get(player);
		if (player > 0 && prior > id)
			return null;

		GRAY_MWContact contact = Peers.Get(id);
		if (contact && (contact.SourcePlayer || contact.Departed || contact.Superseded))
			return contact;
		// A message can introduce a contact before its first position report.
		if (!contact)
		{
			contact = new GRAY_MWContact();
			contact.Key = id;
			Peers.Set(id, contact);
		}
		contact.SourcePlayer = player;
		if (player > 0)
		{
			GRAY_MWContact previous = Peers.Get(prior);
			if (previous)
			{
				previous.Superseded = true;
				previous.Offline = true;
				previous.Style &= ~GRAY_MWTak.GPS;
				Logbook.Stop(prior);
				contact.Hidden = previous.Hidden;
				contact.Star = previous.Star;
				previous.Star = false;
			}
			m_CurrentFix.Set(player, id);
		}
		OS.m_bRedraw = true;
		return contact;
	}

	//------------------------------------------------------------------------------------------------
	void Tracks(int member, int sequence, array<int> rows, array<string> names, int topology = 0)
	{
		if (!Self || Self != member || !Started || !Enabled || !rows || !names || rows.Count() != GRAY_MWTak.TRACK_SIZE * names.Count())
			return;
		int now = GRAY_MWTak.Now();
		m_iHeartbeat = now;
		if (sequence > Wave.LastTopology)
		{
			Wave.LastTopology = sequence;
			int neighbors = topology & 65535;
			int reachable = topology >> 16;
			if (neighbors != Wave.Direct || reachable != Wave.Reachable)
				OS.m_bRedraw = true;
			Wave.Direct = neighbors;
			Wave.Reachable = reachable;
		}
		foreach (int i, string name : names)
		{
			int p = i * GRAY_MWTak.TRACK_SIZE;
			int id = rows[p];
			if (id == Self)
				continue;
			if (id <= 0)
				continue;
			GRAY_MWContact contact = ContactForFix(id, rows[p+6]);
			if (!contact || contact.Departed || contact.Superseded || sequence <= contact.PacketNumber)
				continue;
			int style = rows[p+1];
			vector pos = Vector(rows[p+2] * 0.1, rows[p+3] * 0.1, rows[p+4] * 0.1);
			int detail = rows[p+5];
			if (OS.m_eApp == GRAY_EMWApp.TAK && (contact.Name != name || contact.Style != style || contact.Offline || contact.Position != pos || contact.Heading != (detail & 511) || contact.Speed != ((detail >> 9) & 1023)))
				OS.m_bRedraw = true;
			int alert = style >> GRAY_MWTak.ALERT_SHIFT;
			if (alert && alert != contact.Alert(now))
				OS.Notify("Alert  " + name);
			if (style & GRAY_MWTak.GPS)
				Record(pos, id);
			else
				Logbook.Stop(id);
			contact.Name = name;
			contact.PacketNumber = sequence;
			contact.Style = style;
			contact.Position = pos;
			contact.Heading = detail & 511;
			contact.Speed = (detail >> 9) & 1023;
			contact.Seen = now;
			contact.Offline = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	bool AtBottom()
	{
		return OS.m_Scroll.m_fOffset >= OS.m_Scroll.m_fLimit - 2;
	}

	//------------------------------------------------------------------------------------------------
	int CountUnread(int room)
	{
		if (!Unread)
			return 0;
		int count;
		foreach (GRAY_MWMessage message : History)
		{
			if (message.RoomId == room && message.Unread)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected void MarkRead()
	{
		if (!Unread)
			return;
		int last;
		foreach (GRAY_MWMessage message : History)
		{
			if (message.RoomId != RoomId || !message.Unread)
				continue;
			message.Unread = false;
			Unread--;
			last = message.Seq;
			if (Notice == message)
				Banner = 0;
		}
		if (!last)
			return;
		if (Notice && !Notice.Unread)
		{
			Notice = null;
			for (int i = History.Count() - 1; i >= 0; i--)
			{
				if (History[i].Unread)
				{
					Notice = History[i];
					break;
				}
			}
		}
		OS.m_bRedraw = true;
		if (RoomId > 0 && Self)
			Send(GRAY_EMWRequest.READ, RoomId, last);
	}

	//------------------------------------------------------------------------------------------------
	void Post(string text, string title = "", array<int> data = null)
	{
		if (!Self || Waiting || Saving)
		{
			OS.Notify(Status);
			return;
		}
		text.TrimInPlace();
		if (text.IsEmpty() && !data)
			return;
		m_iNonce++;
		Waiting = true;
		m_iWaitingRoom = RoomId;
		m_iSentVersion = m_iShareVersion;
		m_iDeadline = GRAY_MWTak.Now() + 6000;
		if (!Send(GRAY_EMWRequest.POST, RoomId, m_iNonce, text, title, data))
		{
			Waiting = false;
			OS.Notify("No connection");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Incoming(array<int> info, string header, string text, array<int> data)
	{
		if (!info || info.Count() != 6 || !data || info[0] <= m_iLastMessage)
			return;
		m_iLastMessage = info[0];
		array<string> parts = {};
		header.Split("\n", parts, false);
		if (parts.IsEmpty())
			return;
		GRAY_MWMessage message = new GRAY_MWMessage();
		message.Seq = info[0];
		message.RoomId = info[1];
		message.Sender = info[2];
		message.Name = parts[0];
		if (parts.Count() > 1)
			message.Title = parts[1];
		OS.SyncClock();
		message.Time = OS.m_sTime;
		message.Text = text;
		message.Data.Copy(data);
		message.Recipients = info[4];
		message.Mine = message.Sender == Self;
		if (message.Mine)
		{
			if (info[3] == m_iNonce && message.RoomId == m_iWaitingRoom)
			{
				Waiting = false;
				if (!data.IsEmpty() && m_iSentVersion == m_iShareVersion && RoomId == message.RoomId)
					Share = -1;
				if (Drafts.Get(message.RoomId) == text)
					Drafts.Remove(message.RoomId);
			}
			if (!message.Recipients)
				OS.Notify("No other recipients");
		}
		else
		{
			if (!Peers.Contains(message.Sender))
			{
				GRAY_MWContact sender = new GRAY_MWContact();
				sender.Key = message.Sender;
				sender.Name = message.Name;
				sender.Style = info[5] & ~GRAY_MWTak.GPS;
				sender.Seen = GRAY_MWTak.Now();
				Peers.Set(sender.Key, sender);
			}
			if (message.RoomId > 0)
				Send(GRAY_EMWRequest.DELIVERED, message.Sender, message.Seq);
			message.Unread = true;
			Unread++;
			Notice = message;
			Banner = 8;
		}
		History.Insert(message);
		if (History.Count() > MAX_HISTORY)
		{
			if (History[0].Unread)
				Unread--;
			History.RemoveOrdered(0);
		}
		if (View == GRAY_EMWTakView.CHAT && RoomId == message.RoomId && (message.Mine || AtBottom()))
			OS.m_Scroll.Restore(GRAY_EMWList.MESSAGES, 1000000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Receipt(int eventId, array<int> info)
	{
		if (!info || info.Count() != 2)
			return;
		int status = 1;
		if (eventId == GRAY_EMWReply.READ)
			status = 2;
		foreach (GRAY_MWMessage msg : History)
		{
			if (msg.Mine && msg.RoomId == info[0] && msg.Seq <= info[1])
				msg.Status = Math.Max(msg.Status, status);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Receive(int member, int eventId, array<int> info, string name, string text, array<int> data)
	{
		if (!Enabled || !Started)
			return;
		if (eventId == GRAY_EMWReply.ONLINE && member > 0)
		{
			if (Self && member != Self)
				Disconnected();
			Self = member;
			if (info && info.Count() == 1)
			{
				m_iAcceptedAlert = info[0] >> GRAY_MWTak.ALERT_SHIFT;
				if (info[0] == m_iStyle && name == m_sAlias)
					m_bAwaitProfile = false;
			}
			m_iHeartbeat = GRAY_MWTak.Now();
			Status = "Online";
		}
		else if (eventId == GRAY_EMWReply.ERROR && !member && !Self)
			Status = text;
		else if (!Self || member != Self)
			return;
		else if (eventId == GRAY_EMWReply.OFFLINE)
			Disconnected();
		else if (eventId == GRAY_EMWReply.ERROR)
		{
			Waiting = false;
			Saving = false;
			OS.Notify(text);
		}
		else if (eventId == GRAY_EMWReply.MESSAGE)
			Incoming(info, name, text, data);
		else if (eventId == GRAY_EMWReply.DELIVERED || eventId == GRAY_EMWReply.READ)
			Receipt(eventId, info);
		else if (eventId == GRAY_EMWReply.GROUP && info && info.Count() == 4 && data)
		{
			GRAY_MWTakGroup group = new GRAY_MWTakGroup();
			group.RoomId = info[0];
			group.Owner = info[1];
			group.Parent = info[2];
			group.Name = name;
			group.Members.Copy(data);
			Groups.Set(group.RoomId, group);
			if (Saving && group.Owner == Self && info[3])
				GroupDone(false);
		}
		else if (eventId == GRAY_EMWReply.REMOVED && info && !info.IsEmpty())
		{
			Groups.Remove(info[0]);
			if (Saving && View == GRAY_EMWTakView.GROUP_DELETE && info.Count() > 1 && info[1])
				GroupDone(true);
		}
		else if (eventId == GRAY_EMWReply.DEPARTED && info && !info.IsEmpty())
		{
			GRAY_MWContact contact = Peers.Get(info[0]);
			if (contact)
			{
				contact.Departed = true;
				contact.Offline = true;
				Logbook.Stop(contact.Key);
			}
		}
		OS.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	int OnlineCount()
	{
		int count;
		int now = GRAY_MWTak.Now();
		foreach (int key, GRAY_MWContact peer : Peers)
		{
			if (peer.Online(now))
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	int Fixes()
	{
		int count;
		int now = GRAY_MWTak.Now();
		foreach (int id, GRAY_MWContact peer : Peers)
		{
			if (peer.Online(now) && peer.Located(now) && !peer.Hidden)
				count++;
		}
		return count;
	}
}

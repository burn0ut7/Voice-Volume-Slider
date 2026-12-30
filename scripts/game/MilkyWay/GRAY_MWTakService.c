//! Lazy mission-owned service. No scan or timer until a player opens ATAK.
modded class SCR_BaseGameMode
{
	protected ref GRAY_MWTakService m_GRAYTakService;

	//------------------------------------------------------------------------------------------------
	GRAY_MWTakService GRAY_TakService()
	{
		if (!Replication.IsServer())
			return null;
		if (!m_GRAYTakService)
			m_GRAYTakService = new GRAY_MWTakService(this);
		return m_GRAYTakService;
	}
}

class GRAY_MWTakPeer
{
	int Key;
	int Style;
	string Name;
	RplId Device;
	SCR_PlayerController Controller;
	GRAY_MilkyWayComponent Phone;
	SCR_ChimeraCharacter Body;
	Faction Side;
	GRAY_MWLink Cable;
	int Net;
	int Section;
	int Direct;
	int Reachable;

	bool Reaches(GRAY_MWTakPeer peer)
	{
		if (!peer || Side != peer.Side || Net != peer.Net)
			return false;
		return !Net || (Section && Section == peer.Section);
	}
	ref map<int, int> Inbox = new map<int, int>();
	ref map<int, int> Delivered = new map<int, int>();
	ref map<int, int> Read = new map<int, int>();

	//------------------------------------------------------------------------------------------------
	bool Valid()
	{
		if (!Body || !Phone || !Controller || !Side || Body.IsDeleted() || Body != Controller.GetControlledEntity() || Body.GetFaction() != Side)
			return false;
		if (GetGame().GetPlayerManager().GetPlayerController(Controller.GetPlayerId()) != Controller)
			return false;
		CharacterControllerComponent cc = Body.GetCharacterController();
		if (!cc || cc.GetLifeState() != ECharacterLifeState.ALIVE || cc.IsUnconscious() || GRAY_SpectatorVoice.Active(Body))
			return false;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(Body.FindComponent(InventoryStorageManagerComponent));
		if (!inventory || !Phone.GetOwner() || !inventory.Contains(Phone.GetOwner()) || Phone.Cable(Controller) != Cable)
			return false;
		return !Net || (Cable && Cable.Network(inventory) == Net);
	}

	//------------------------------------------------------------------------------------------------
	void Reply(int eventId, array<int> info = null, string name = "", string text = "", array<int> data = null)
	{
		if (Controller)
			Controller.GRAY_TakReply(Device, Key, eventId, info, name, text, data);
	}

	//------------------------------------------------------------------------------------------------
	void Error(string why)
	{
		Reply(GRAY_EMWReply.ERROR, null, "", why);
	}
}

//! Membership keys are scoped to one connection, character, faction and phone.
//! An old player slot or dropped device cannot inherit that membership.
class GRAY_MWTakGroup
{
	int RoomId;
	int Owner;
	int Parent;
	string Name;
	ref array<int> Members = {};

	//------------------------------------------------------------------------------------------------
	void Describe(GRAY_MWTakPeer peer, int accepted)
	{
		peer.Reply(GRAY_EMWReply.GROUP, {RoomId, Owner, Parent, accepted}, Name, "", Members);
	}
}

class GRAY_MWTakBatch
{
	ref array<int> Data = {};
	ref array<string> Names = {};

	//------------------------------------------------------------------------------------------------
	void Add(GRAY_MWTakPeer peer)
	{
		vector pos;
		int details;
		if (peer.Style & GRAY_MWTak.GPS)
		{
			pos = peer.Body.GetOrigin();
			float angle = peer.Body.GetYawPitchRoll()[0];
			if (angle < 0)
				angle += 360;
			int speed;
			Physics motion = peer.Body.GetPhysics();
			if (motion)
				speed = Math.ClampInt(Math.Round(motion.GetVelocity().Length() * 3.6), 0, 999);
			int heading = Math.Round(angle);
			details = heading | (speed << 9);
		}
		Names.Insert(peer.Name);
		Data.Insert(peer.Key);
		Data.Insert(peer.Style);
		Data.Insert(Math.Round(pos[0] * 10));
		Data.Insert(Math.Round(pos[1] * 10));
		Data.Insert(Math.Round(pos[2] * 10));
		Data.Insert(details);
		Data.Insert(peer.Controller.GetPlayerId());
	}
}

//! A radio can forward traffic without taking part in an ATAK session.
//! Only verified phones on the same side share a roster or receive data.
class GRAY_MWCell
{
	ref array<GRAY_MWTakPeer> Members = {};

	void Include(GRAY_MWTakPeer peer)
	{
		Members.Insert(peer);
		peer.Section = Members[0].Key;
	}

	//------------------------------------------------------------------------------------------------
	void Broadcast(int sequence)
	{
		GRAY_MWTakBatch batch = new GRAY_MWTakBatch();
		foreach (int i, GRAY_MWTakPeer source : Members)
		{
			batch.Add(source);
			if (batch.Names.Count() < GRAY_MWTak.TRACK_COUNT && i + 1 < Members.Count())
				continue;
			foreach (GRAY_MWTakPeer target : Members)
			{
				int topology = Math.ClampInt(target.Direct, 0, 65535) | (Math.ClampInt(target.Reachable, 0, 32767) << 16);
				target.Controller.GRAY_TakTracks(target.Device, target.Key, sequence, batch.Data, batch.Names, topology);
			}
			if (i + 1 < Members.Count())
				batch = new GRAY_MWTakBatch();
		}
	}
}

class GRAY_MWTakService
{
	protected ref array<ref GRAY_MWCell> m_Cells = {};
	protected int m_iLastRoute = -1;
	protected int m_iMeshVersion = -1;
	protected SCR_BaseGameMode m_Mode;
	protected ref map<int, ref GRAY_MWTakPeer> m_Peers = new map<int, ref GRAY_MWTakPeer>();
	protected ref map<int, ref GRAY_MWTakGroup> m_Groups = new map<int, ref GRAY_MWTakGroup>();
	protected int m_iMember;
	protected int m_iMessage;
	protected int m_iRoom = GRAY_MWTak.GROUP;
	protected int m_iSequence;
	protected bool m_bTicking;
	protected bool m_bEnded;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWTakService(SCR_BaseGameMode mode)
	{
		m_Mode = mode;
		mode.GetOnGameModeEnd().Insert(ModeEnded);
		mode.GetOnGameEnd().Insert(Stop);
	}

	//------------------------------------------------------------------------------------------------
	protected void ModeEnded(SCR_GameModeEndData data)
	{
		Stop();
	}

	//------------------------------------------------------------------------------------------------
	protected void Stop()
	{
		m_bEnded = true;
		GetGame().GetCallqueue().Remove(Pulse);
		m_bTicking = false;
		m_Peers.Clear();
		m_Cells.Clear();
		m_Groups.Clear();
		if (m_Mode)
		{
			m_Mode.GetOnGameModeEnd().Remove(ModeEnded);
			m_Mode.GetOnGameEnd().Remove(Stop);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveGroup(int room, int requester = 0)
	{
		GRAY_MWTakGroup group = m_Groups.Get(room);
		if (!group)
			return;
		foreach (int key : group.Members)
		{
			GRAY_MWTakPeer recipient = m_Peers.Get(key);
			if (recipient && recipient.Valid())
				recipient.Reply(GRAY_EMWReply.REMOVED, {room, requester});
		}
		m_Groups.Remove(room);
		foreach (int id, GRAY_MWTakGroup sub : m_Groups)
		{
			if (sub.Parent == room)
			{
				sub.Parent = 0;
				Publish(sub);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Drop(GRAY_MWTakPeer peer)
	{
		if (!peer)
			return;
		int key = peer.Key;
		peer.Reply(GRAY_EMWReply.OFFLINE);
		m_Peers.Remove(key);
		m_iLastRoute = -1;
		for (int i = m_Groups.Count() - 1; i >= 0; i--)
		{
			GRAY_MWTakGroup group = m_Groups.GetElement(i);
			if (group.Owner == key)
				RemoveGroup(group.RoomId);
			else if (group.Members.Contains(key))
			{
				group.Members.RemoveItemOrdered(key);
				Publish(group);
			}
		}
		foreach (int id, GRAY_MWTakPeer other : m_Peers)
		{
			other.Inbox.Remove(key);
			other.Delivered.Remove(key);
			other.Read.Remove(key);
			if (peer.Reaches(other) && other.Valid())
				other.Reply(GRAY_EMWReply.DEPARTED, {key});
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Pulse()
	{
		if (!Replication.IsServer() || !m_Mode || GetGame().GetGameMode() != m_Mode)
		{
			Stop();
			return;
		}
		for (int i = m_Peers.Count() - 1; i >= 0; i--)
		{
			GRAY_MWTakPeer peer = m_Peers.GetElement(i);
			if (!peer.Valid())
				Drop(peer);
		}
		if (m_Peers.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Pulse);
			m_bTicking = false;
			return;
		}

		Plan();
		m_iSequence++;
		foreach (GRAY_MWCell cell : m_Cells)
			cell.Broadcast(m_iSequence);
	}

	//------------------------------------------------------------------------------------------------
	protected void Plan()
	{
		m_iLastRoute = GRAY_MWTak.Now();
		m_Cells.Clear();
		map<Faction, GRAY_MWCell> local = new map<Faction, GRAY_MWCell>();
		map<Faction, ref map<int, GRAY_MWCell>> linked;
		GRAY_MeshNetwork mesh;
		foreach (int key, GRAY_MWTakPeer peer : m_Peers)
		{
			peer.Section = 0;
			peer.Direct = 0;
			peer.Reachable = 0;
			if (!peer.Valid())
				continue;
			if (peer.Net)
			{
				if (!mesh)
				{
					mesh = m_Mode.GRAY_Mesh();
					if (!mesh)
						continue;
					mesh.Refresh(GetGame().GetWorld().GetWorldTime());
					m_iMeshVersion = mesh.Version;
					linked = new map<Faction, ref map<int, GRAY_MWCell>>();
				}
				GRAY_MeshNode node = peer.Cable.Transmitter.Node();
				// Give an isolated phone its own heartbeat and no recipients.
				int section = -peer.Key;
				if (node && node.Active && node.Section && node.Net == peer.Net)
				{
					section = node.Section;
					peer.Direct = node.Neighbors.Count();
					peer.Reachable = node.Reachable;
				}
				map<int, GRAY_MWCell> side = linked.Get(peer.Side);
				if (!side)
				{
					side = new map<int, GRAY_MWCell>();
					linked.Set(peer.Side, side);
				}
				GRAY_MWCell cell = side.Get(section);
				if (!cell)
				{
					cell = new GRAY_MWCell();
					m_Cells.Insert(cell);
					side.Set(section, cell);
				}
				cell.Include(peer);
				continue;
			}
			GRAY_MWCell common = local.Get(peer.Side);
			if (!common)
			{
				common = new GRAY_MWCell();
				m_Cells.Insert(common);
				local.Set(peer.Side, common);
			}
			common.Include(peer);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Detach(SCR_PlayerController pc, GRAY_MilkyWayComponent phone)
	{
		for (int i = m_Peers.Count() - 1; i >= 0; i--)
		{
			GRAY_MWTakPeer peer = m_Peers.GetElement(i);
			if (peer.Controller == pc && peer.Phone == phone)
			{
				Drop(peer);
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Join(SCR_PlayerController pc, GRAY_MilkyWayComponent phone, int style, string name)
	{
		InventoryStorageManagerComponent inventory = phone.HeldBy(pc);
		if (!inventory || !GRAY_MWTak.ValidStyle(style) || !GRAY_MWTak.ValidText(name, 16))
			return;
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(pc.GetControlledEntity());
		RplId device = GRAY_SpeakerReceiver.DeviceId(phone.GetOwner());
		if (!body || !body.GetFaction() || device == RplId.Invalid())
		{
			pc.GRAY_TakReply(device, 0, GRAY_EMWReply.ERROR, null, "", "No faction");
			return;
		}
		GRAY_MWTakPeer peer;
		for (int i = m_Peers.Count() - 1; i >= 0; i--)
		{
			GRAY_MWTakPeer previous = m_Peers.GetElement(i);
			if (previous.Controller != pc && previous.Phone != phone)
				continue;
			if (previous.Controller == pc && previous.Phone == phone && previous.Valid())
				peer = previous;
			else
				Drop(previous);
		}
		if (!peer)
		{
			GRAY_MWLink cable = phone.Cable(pc);
			int net;
			if (cable)
				net = cable.Network(inventory);
			if (net < 0)
			{
				pc.GRAY_TakReply(device, 0, GRAY_EMWReply.ERROR, null, "", "Radio offline");
				return;
			}
			peer = new GRAY_MWTakPeer();
			peer.Cable = cable;
			peer.Net = net;
			m_iLastRoute = -1;
			peer.Key = ++m_iMember;
			peer.Controller = pc;
			peer.Phone = phone;
			peer.Device = device;
			peer.Body = body;
			peer.Side = body.GetFaction();
			m_Peers.Set(peer.Key, peer);
		}
		peer.Style = style;
		peer.Name = GRAY_MWTak.ShortName(name);
		if (peer.Name.IsEmpty())
			peer.Name = "USER " + peer.Key.ToString();
		peer.Reply(GRAY_EMWReply.ONLINE, {style}, peer.Name);
		if (!m_bTicking)
		{
			m_bTicking = true;
			GetGame().GetCallqueue().CallLater(Pulse, 1800, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Request(SCR_PlayerController pc, GRAY_MilkyWayComponent phone, int member, int op, int room, int tag, string text, string title, array<int> data)
	{
		if (!Replication.IsServer() || !pc || !phone || m_bEnded || !m_Mode || GetGame().GetGameMode() != m_Mode)
			return;
		if (op == GRAY_EMWRequest.JOIN)
		{
			Join(pc, phone, tag, text);
			return;
		}

		// LEAVE can follow JOIN on the ordered channel before the owner's
		// membership key arrives. Match both authenticated controller and item.
		if (op == GRAY_EMWRequest.LEAVE && !member)
		{
			Detach(pc, phone);
			return;
		}
		GRAY_MWTakPeer peer = m_Peers.Get(member);
		if (!peer || peer.Phone != phone || peer.Controller != pc)
			return;
		if (op == GRAY_EMWRequest.LEAVE || !peer.Valid())
		{
			Drop(peer);
			return;
		}
		// Refresh a changed or moving mesh before routing a post. Bound the
		// graph cost during a burst of chat and delivery receipts.
		if (peer.Net)
		{
			GRAY_MeshNetwork mesh = m_Mode.GRAY_Mesh();
			if (!mesh || mesh.Changed(m_iMeshVersion) || m_iLastRoute < 0 || GRAY_MWTak.Now() - m_iLastRoute >= GRAY_MeshNetwork.INTERVAL)
				Plan();
		}
		if (op == GRAY_EMWRequest.DELIVERED || op == GRAY_EMWRequest.READ)
		{
			Receipt(peer, op, room, tag);
			return;
		}
		if (!phone.HeldBy(pc))
			return;
		if (op == GRAY_EMWRequest.POST)
			Post(peer, room, tag, text, title, data);
		else if (op == GRAY_EMWRequest.SAVE_GROUP)
			SaveGroup(peer, room, tag, text, data);
		else if (op == GRAY_EMWRequest.DELETE_GROUP)
		{
			GRAY_MWTakGroup group = m_Groups.Get(room);
			if (group && group.Owner == peer.Key)
				RemoveGroup(room, peer.Key);
			else
				peer.Error("Group unavailable");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Publish(GRAY_MWTakGroup group, int requester = 0)
	{
		foreach (int key : group.Members)
		{
			GRAY_MWTakPeer peer = m_Peers.Get(key);
			GRAY_MWTakPeer owner = m_Peers.Get(group.Owner);
			if (owner && owner.Reaches(peer) && peer.Valid())
				group.Describe(peer, requester);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SaveGroup(GRAY_MWTakPeer sender, int room, int parent, string title, array<int> requested)
	{
		title.TrimInPlace();
		if (title.IsEmpty() || !GRAY_MWTak.ValidText(title, 22) || requested.Count() >= GRAY_MWTak.MAX_MEMBERS)
		{
			sender.Error("Check group name or size");
			return;
		}
		GRAY_MWTakGroup group = m_Groups.Get(room);
		if (room && (!group || group.Owner != sender.Key))
		{
			sender.Error("Group unavailable");
			return;
		}
		if (parent)
		{
			GRAY_MWTakGroup parentGroup = m_Groups.Get(parent);
			if (!parentGroup || parentGroup.Owner != sender.Key || parentGroup.Parent || parent == room)
			{
				sender.Error("Invalid parent group");
				return;
			}
		}
		int count;
		foreach (int index, GRAY_MWTakGroup other : m_Groups)
		{
			if (other.Owner != sender.Key)
				continue;
			count++;
			if (room && parent && other.Parent == room)
			{
				sender.Error("Group has subgroups");
				return;
			}
			if (index != room && other.Name.Compare(title, false) == 0)
			{
				sender.Error("Name already used");
				return;
			}
		}
		if (!room && count >= GRAY_MWTak.MAX_GROUPS)
		{
			sender.Error("Group limit reached");
			return;
		}
		array<int> members = {sender.Key};
		foreach (int key : requested)
		{
			GRAY_MWTakPeer peer = m_Peers.Get(key);
			if (!sender.Reaches(peer) || !peer.Valid())
			{
				sender.Error("Contact unavailable");
				return;
			}
			if (!members.Contains(key))
				members.Insert(key);
		}
		if (!group)
		{
			group = new GRAY_MWTakGroup();
			group.RoomId = --m_iRoom;
			group.Owner = sender.Key;
			m_Groups.Set(group.RoomId, group);
		}
		else
		{
			foreach (int old : group.Members)
			{
				GRAY_MWTakPeer removed = m_Peers.Get(old);
				if (removed && !members.Contains(old) && removed.Valid())
					removed.Reply(GRAY_EMWReply.REMOVED, {room});
			}
		}
		group.Name = title;
		group.Parent = parent;
		group.Members = members;
		Publish(group, sender.Key);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Allowed(GRAY_MWTakPeer peer, int room)
	{
		if (room >= 0)
			return true;
		if (room == GRAY_MWTak.SQUAD)
		{
			SCR_GroupsManagerComponent groups = SCR_GroupsManagerComponent.GetInstance();
			return groups && groups.GetPlayerGroup(peer.Controller.GetPlayerId()) != null;
		}
		int role = (peer.Style >> 4) & 15;
		if (room == GRAY_MWTak.TEAM - (peer.Style & 15) || (role && room == GRAY_MWTak.ROLE - role))
			return true;

		GRAY_MWTakGroup group = m_Groups.Get(room);
		if (!group)
			return false;
		if (group.Members.Contains(peer.Key))
			return true;
		foreach (int id, GRAY_MWTakGroup child : m_Groups)
		{
			if (child.Parent == room && child.Members.Contains(peer.Key))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Addressed(GRAY_MWTakPeer sender, GRAY_MWTakPeer recipient, int room)
	{
		if (recipient == sender || !sender.Reaches(recipient))
			return false;
		if (room > 0 && room != recipient.Key)
			return false;
		if (room == GRAY_MWTak.SQUAD)
		{
			SCR_GroupsManagerComponent groups = SCR_GroupsManagerComponent.GetInstance();
			if (!groups || groups.GetPlayerGroup(sender.Controller.GetPlayerId()) != groups.GetPlayerGroup(recipient.Controller.GetPlayerId()))
				return false;
		}
		return Allowed(recipient, room) && recipient.Valid();
	}

	//------------------------------------------------------------------------------------------------
	protected bool PackageValid(string title, array<int> data)
	{
		if (data.IsEmpty())
			return true;
		if (data.Count() < 3 || data.Count() > 65 || title.IsEmpty() || !GRAY_MWTak.ValidText(title, 22))
			return false;
		int length = data.Count();
		int kind = data[0];
		if (kind < 0 || kind > 5 || (kind == 5 && length < 5) || (kind != 5 && length != 3) || length % 2 != 1)
			return false;
		vector low, high;
		GetGame().GetWorld().GetBoundBox(low, high);
		for (int i = 1; i < length; i += 2)
		{
			if (data[i] < low[0] || data[i] > high[0] || data[i+1] < low[2] || data[i+1] > high[2])
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Post(GRAY_MWTakPeer sender, int room, int tag, string text, string title, array<int> data)
	{
		text.TrimInPlace();
		if ((data.IsEmpty() && text.IsEmpty()) || !GRAY_MWTak.ValidText(text, GRAY_MWTak.MAX_TEXT) || !PackageValid(title, data))
		{
			sender.Error("Invalid message");
			return;
		}
		if (!Allowed(sender, room))
		{
			sender.Error("Room unavailable");
			return;
		}
		array<GRAY_MWTakPeer> targets = {};
		foreach (int key, GRAY_MWTakPeer peer : m_Peers)
		{
			if (Addressed(sender, peer, room))
				targets.Insert(peer);
		}
		if (room > 0 && targets.IsEmpty())
		{
			sender.Error("Contact offline");
			return;
		}
		int seq = ++m_iMessage;
		if (data.IsEmpty())
		{
			title = "";
			GRAY_MWTakGroup group = m_Groups.Get(room);
			if (group)
				title = group.Name;
		}
		string header = sender.Name + "\n" + title;
		// An echo means the server accepted the post, never that anyone has read it.
		sender.Reply(GRAY_EMWReply.MESSAGE, {seq, room, sender.Key, tag, targets.Count(), sender.Style}, header, text, data);
		foreach (GRAY_MWTakPeer target : targets)
		{
			int address = room;
			if (room > 0)
			{
				target.Inbox.Set(sender.Key, seq);
				address = sender.Key;
			}
			target.Reply(GRAY_EMWReply.MESSAGE, {seq, address, sender.Key, 0, 0, sender.Style}, header, text, data);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Receipts are cumulative only within the authenticated direct conversation.
	protected void Receipt(GRAY_MWTakPeer peer, int op, int room, int seq)
	{
		GRAY_MWTakPeer author = m_Peers.Get(room);
		if (seq <= 0 || seq > peer.Inbox.Get(room) || !peer.Reaches(author) || !author.Valid())
			return;
		if (op == GRAY_EMWRequest.READ)
		{
			if (seq <= peer.Read.Get(room))
				return;
			peer.Read.Set(room, seq);
			author.Reply(GRAY_EMWReply.READ, {peer.Key, seq});
		}
		else
		{
			if (seq <= peer.Delivered.Get(room))
				return;
			peer.Delivered.Set(room, seq);
			author.Reply(GRAY_EMWReply.DELIVERED, {peer.Key, seq});
		}
	}
}

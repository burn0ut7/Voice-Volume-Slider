//! Mission-local TAK transport. Only the owning player controller can make a
//! handset request. No world broadcast, profile identifiers or remote TAK endpoint.
enum GRAY_EMWRequest
{
	JOIN, LEAVE, POST, DELIVERED, READ, SAVE_GROUP, DELETE_GROUP
}

enum GRAY_EMWReply
{
	ONLINE, OFFLINE, ERROR, MESSAGE, DELIVERED, READ, GROUP, REMOVED, DEPARTED
}

class GRAY_MWTak
{
	static const int ALL = 0;
	static const int SQUAD = -1;
	static const int TEAM = -10;
	static const int ROLE = -100;
	static const int GROUP = -1000;
	static const int TRACK_COUNT = 14;
	static const int TRACK_SIZE = 7;
	static const int GPS = 256;
	static const int ALERT_SHIFT = 9;
	static const int ALERT_KINDS = 4;
	static const int TEAMS = 14;
	static const int ROLES = 8;
	static const int MAX_TEXT = 120;
	static const int MAX_MEMBERS = 32;
	static const int MAX_GROUPS = 16;
	static const int STALE_MS = 8000;
	static const int HIDE_MS = 45000;

	//------------------------------------------------------------------------------------------------
	static int Style(int team, int role, bool location, int alert = 0)
	{
		int flags = team | (role << 4);
		if (location)
			flags |= GPS | (alert << ALERT_SHIFT);
		return flags;
	}

	//------------------------------------------------------------------------------------------------
	static bool ValidStyle(int flags)
	{
		int alert = flags >> ALERT_SHIFT;
		if (alert < 0 || alert > ALERT_KINDS || (alert && !(flags & GPS)))
			return false;
		return (flags & 15) < TEAMS && ((flags >> 4) & 15) < ROLES;
	}

	//------------------------------------------------------------------------------------------------
	static string AlertName(int kind)
	{
		array<string> names = {"Off", "911 alert", "Ring the bell", "Geo fence breached", "In contact"};
		return names[Math.ClampInt(kind, 0, ALERT_KINDS)];
	}

	//------------------------------------------------------------------------------------------------
	static string TeamName(int team)
	{
		array<string> names = {"Cyan", "Blue", "Green", "Yellow", "Orange", "Red", "Purple", "White", "Magenta", "Maroon", "Dark blue", "Teal", "Dark green", "Brown"};
		return names[Math.ClampInt(team, 0, TEAMS - 1)];
	}

	//------------------------------------------------------------------------------------------------
	static int TeamTint(int team)
	{
		array<int> colors = {0xFF57E9F7, 0xFF549DFF, 0xFF68E37B, 0xFFF9E465, 0xFFFFA34F, 0xFFFF6858, 0xFFB58BFF, 0xFFFAFCFF, 0xFFE461CE, 0xFFC85664, 0xFF5174C7, 0xFF3ABDAC, 0xFF439C62, 0xFFC58C61};
		return colors[Math.ClampInt(team, 0, TEAMS - 1)];
	}

	//------------------------------------------------------------------------------------------------
	static string RoleName(int role)
	{
		array<string> roles = {"Team member", "Team lead", "HQ", "Medic", "RTO", "Forward observer", "K9", "Sniper"};
		return roles[Math.ClampInt(role, 0, ROLES - 1)];
	}

	//------------------------------------------------------------------------------------------------
	static bool ValidText(string text, int limit)
	{
		if (text.Length() > limit)
			return false;
		for (int i; i < text.Length(); i++)
		{
			int ch = text.ToAscii(i);
			if (ch >= 0 && ch < 32)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string ShortName(string name)
	{
		name.TrimInPlace();
		if (name.Length() > 16)
			name = name.Substring(0, 16);
		name.TrimInPlace();
		return name;
	}

	//------------------------------------------------------------------------------------------------
	static int Now()
	{
		return GetGame().GetWorld().GetWorldTime();
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_MilkyWayComponent Resolve(RplId id)
	{
		IEntity item = GRAY_SpeakerReceiver.Resolve(id);
		if (!item || item.IsDeleted())
			return null;
		return GRAY_MilkyWayComponent.Cast(item.FindComponent(GRAY_MilkyWayComponent));
	}
}

//! Generic entity RPCs accept at most eight payload arguments. Integer arrays
//! carry bounded metadata and map coordinates, never serialized script objects.
modded class SCR_PlayerController
{
	protected int m_iMWWindow;
	protected int m_iMWActions;
	protected int m_iMWReports;

	//------------------------------------------------------------------------------------------------
	bool GRAY_TakRequest(IEntity phone, int member, int op, int room = 0, int tag = 0, string text = "", string title = "", array<int> data = null)
	{
		if (this != GetGame().GetPlayerController())
			return false;
		RplId id = GRAY_SpeakerReceiver.DeviceId(phone);
		if (id == RplId.Invalid())
			return false;
		array<int> emptyData = {};
		if (!data)
			data = emptyData;
		if (Replication.IsServer())
			RpcAsk_GRAYTak(id, member, op, room, tag, text, title, data);
		else
			Rpc(RpcAsk_GRAYTak, id, member, op, room, tag, text, title, data);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYTak(RplId id, int member, int op, int room, int tag, string text, string title, array<int> data)
	{
		if (!Replication.IsServer() || !data || data.Count() > 66 || text.Length() > GRAY_MWTak.MAX_TEXT || title.Length() > 24)
			return;
		if (op < GRAY_EMWRequest.JOIN || op > GRAY_EMWRequest.DELETE_GROUP)
			return;
		int now = GRAY_MWTak.Now();
		if (now >= m_iMWWindow)
		{
			m_iMWWindow = now + 1000;
			m_iMWActions = 0;
			m_iMWReports = 0;
		}
		if (op == GRAY_EMWRequest.DELIVERED || op == GRAY_EMWRequest.READ)
		{
			if (++m_iMWReports > 64)
				return;
		}
		else if (op != GRAY_EMWRequest.LEAVE && ++m_iMWActions > 10)
			return;
		GRAY_MilkyWayComponent phone = GRAY_MWTak.Resolve(id);
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (phone && mode)
			mode.GRAY_TakService().Request(this, phone, member, op, room, tag, text, title, data);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_TakReply(RplId id, int member, int eventId, array<int> info = null, string name = "", string text = "", array<int> data = null)
	{
		if (!Replication.IsServer())
			return;
		array<int> emptyInfo = {};
		if (!info)
			info = emptyInfo;
		array<int> emptyData = {};
		if (!data)
			data = emptyData;
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYTak(id, member, eventId, info, name, text, data);
		else
			Rpc(RpcDo_GRAYTak, id, member, eventId, info, name, text, data);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYTak(RplId id, int member, int eventId, array<int> info, string name, string text, array<int> data)
	{
		if (this != GetGame().GetPlayerController())
			return;
		GRAY_MilkyWayComponent phone = GRAY_MWTak.Resolve(id);
		if (!phone)
			return;
		GRAY_MWComms client = phone.TakClient(GetControlledEntity());
		if (client)
			client.Receive(member, eventId, info, name, text, data);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_TakTracks(RplId id, int member, int sequence, array<int> rows, array<string> names, int topology)
	{
		if (!Replication.IsServer())
			return;
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYTakTracks(id, member, sequence, rows, names, topology);
		else
			Rpc(RpcDo_GRAYTakTracks, id, member, sequence, rows, names, topology);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYTakTracks(RplId id, int member, int sequence, array<int> rows, array<string> names, int topology)
	{
		if (this != GetGame().GetPlayerController())
			return;
		GRAY_MilkyWayComponent phone = GRAY_MWTak.Resolve(id);
		if (!phone)
			return;
		GRAY_MWComms client = phone.TakClient(GetControlledEntity());
		if (client)
			client.Tracks(member, sequence, rows, names, topology);
	}
}

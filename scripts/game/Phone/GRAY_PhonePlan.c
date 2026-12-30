//! Host policy is read once, when the first V60 is created. A missing file uses the defaults.
class GRAY_PhonePlan
{
	static const string FILE = "$profile:VoiceSliderPhones.json";
	// Host policy: 0 manual only, 1 faction, 2 server-wide.
	int AutoContacts = 1;
	int RingSeconds = 30;
	bool AllowLinks = true;
	ref array<ref GRAY_PhoneRow> Presets = {};
	static const int BUILTIN = 6;
	ref array<string> ToneNames = {"CLASSIC", "DOUBLE", "PULSE", "CHIRP", "PAGER", "TRILL"};
	ref array<string> ToneEvents = {"RING", "DOUBLE", "PULSE", "CHIRP", "PAGER", "TRILL"};
	ref array<string> ToneFiles = {};

	//------------------------------------------------------------------------------------------------
	void GRAY_PhonePlan()
	{
		if (!FileIO.FileExists(FILE))
		{
			JsonSaveContext defaults = new JsonSaveContext();
			defaults.WriteValue("AutoContacts", AutoContacts);
			defaults.WriteValue("RingSeconds", RingSeconds);
			defaults.WriteValue("AllowChargeLinks", AllowLinks);
			if (!defaults.SaveToFile(FILE))
				GRAY_VoiceLog.Warn("phone.settings-create", "Cannot create VoiceSliderPhones.json. Using defaults.");
			return;
		}
		JsonLoadContext json = new JsonLoadContext(false);
		if (!json.LoadFromFile(FILE))
		{
			GRAY_VoiceLog.Warn("phone.settings", "Invalid VoiceSliderPhones.json. Using defaults.");
			return;
		}
		int v;
		if (json.ReadValue("AutoContacts", v))
			AutoContacts = Math.ClampInt(v, 0, 2);
		else
		{
			// Respect existing hosts' effective default, including a manual-only cap.
			int maximum = 1;
			if (json.ReadValue("MaxDirectory", v))
				maximum = Math.ClampInt(v, 0, 2);
			if (json.ReadValue("DefaultDirectory", v))
				AutoContacts = v;
			AutoContacts = Math.ClampInt(AutoContacts, 0, maximum);
		}
		if (json.ReadValue("RingSeconds", v))
			RingSeconds = Math.ClampInt(v, 10, 90);
		bool allow;
		if (json.ReadValue("AllowChargeLinks", allow))
			AllowLinks = allow;

		array<string> contacts = {};
		if (json.ReadValue("Presets", contacts))
		{
			foreach (string entry : contacts)
			{
				array<string> fields = {};
				entry.Split("|", fields, false);
				if (fields.Count() != 2 || !GRAY_PhoneText.Number(fields[0]))
					continue;
				string label = GRAY_PhoneText.Clean(fields[1], GRAY_PhoneText.MAX_NAME);
				if (!label.IsEmpty())
					Presets.Insert(new GRAY_PhoneRow(fields[0], label, 1));
				if (Presets.Count() == 64)
					break;
			}
		}

		// Client requests are just an index into the host's packaged sound projects.
		array<string> extras = {};
		if (json.ReadValue("Ringtones", extras))
		{
			foreach (string entry : extras)
			{
				array<string> fields = {};
				entry.Split("|", fields, false);
				if (fields.Count() != 3 || fields[1].Length() > 200 || fields[2].Length() > 64)
					continue;
				string path = fields[1];
				if (!path.StartsWith("{") || !path.EndsWith(".acp") || path.Contains("..") || path.Contains(":"))
					continue;
				string name = GRAY_PhoneText.Clean(fields[0], GRAY_PhoneText.MAX_NAME);
				if (name.IsEmpty() || fields[2].IsEmpty())
					continue;
				ToneNames.Insert(name);
				ToneEvents.Insert(fields[2]);
				ToneFiles.Insert(path);
				if (ToneNames.Count() == 12)
					break;
			}
		}
	}
}

class GRAY_PhoneMessage
{
	int Id;
	string From;
	string Body;
	string Photo;
	ref GRAY_PhoneGroup Conversation;
	ref GRAY_PhoneAttachment Detail;
	string Time;
	bool Unread = true;
}

//! The exchange keeps the SIM, address book and messages on the server for this item's lifetime.
class GRAY_PhoneLine
{
	GRAY_V60Component Device;
	string Number;
	bool EasyText;
	bool LocalClock;
	bool Speaker;
	float NextSpeaker;
	bool Powered = true;
	int Style;
	int Tone;
	ref GRAY_PhoneTone Custom;
	int Missed;
	int Unread;
	int Serial;
	int State;
	bool Muted;
	GRAY_PhoneCall Call;
	ref GRAY_CellAttachment Cell;
	GRAY_PhoneLink Link;
	GRAY_PhoneAlarm Alarm;
	ref GRAY_PhoneGroups Groups = new GRAY_PhoneGroups();
	ref GRAY_PhoneFilm Film = new GRAY_PhoneFilm();
	ref array<ref GRAY_PhoneMessage> Inbox = {};
	ref array<ref GRAY_PhoneRow> Saved = {};
	ref array<ref GRAY_PhoneRow> Recent = {};
	float NextCall;
	float NextText;
	float NextLink;

	//------------------------------------------------------------------------------------------------
	SCR_ChimeraCharacter Carrier()
	{
		if (!Device)
			return null;
		IEntity item = Device.GetOwner();
		while (item)
		{
			SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(item);
			if (body)
				return body;
			InventoryItemComponent inv = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			if (!inv || !inv.GetParentSlot())
				return null;
			BaseInventoryStorageComponent storage = inv.GetParentSlot().GetStorage();
			if (!storage || storage.GetOwner() == item)
				return null;
			item = storage.GetOwner();
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	SCR_PlayerController Holder(bool inHand = false)
	{
		SCR_ChimeraCharacter body = Carrier();
		if (!body || !body.GetCharacterController() || body.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return null;
		PlayerManager players = GetGame().GetPlayerManager();
		int id = players.GetPlayerIdFromControlledEntity(body);
		if (id <= 0)
			return null;
		SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
		if (!pc || pc.GetControlledEntity() != body || (inHand && !Device.HeldBy(pc)))
			return null;
		return pc;
	}

	//------------------------------------------------------------------------------------------------
	vector Position()
	{
		SCR_ChimeraCharacter body = Carrier();
		if (body)
		{
			if (Device.GetMode() == EGadgetMode.IN_HAND && vector.DistanceSq(body.GetOrigin(), Device.GetOwner().GetOrigin()) < 6.25)
				return Device.ReceiverPosition();
			return body.GetOrigin() + "0 1.15 0";
		}
		return Device.GetOwner().GetOrigin();
	}

	//------------------------------------------------------------------------------------------------
	void Remember(string number, string kind)
	{
		if (Recent.Count() >= 20)
			Recent.RemoveOrdered(Recent.Count() - 1);
		Recent.InsertAt(new GRAY_PhoneRow(number, kind + " " + GRAY_PhoneText.Clock()), 0);
	}

	//------------------------------------------------------------------------------------------------
	int SavedIndex(string number)
	{
		foreach (int index, GRAY_PhoneRow entry : Saved)
		{
			if (entry.Number == number)
				return index;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	void Deliver(string sender, string body, string photo = "", GRAY_PhoneGroup conversation = null, GRAY_PhoneAttachment detail = null)
	{
		if (Inbox.Count() >= 30)
		{
			int tail = Inbox.Count() - 1;
			if (Inbox[tail].Unread)
				Unread--;
			Inbox.RemoveOrdered(tail);
		}
		GRAY_PhoneMessage message = new GRAY_PhoneMessage();
		message.From = sender;
		message.Body = body;
		message.Photo = photo;
		message.Conversation = conversation;
		message.Detail = detail;
		message.Time = GRAY_PhoneText.Clock();
		message.Id = ++Serial;
		Inbox.InsertAt(message, 0);
		Unread++;
	}
}

class GRAY_PhoneCall
{
	int Id;
	int Channel;
	// Each member has its own call token. Only the active room shares a bearer.
	int Bearer;
	bool ServiceLeg;
	GRAY_PhoneService Service;
	GRAY_MonitorReceiver Post;
	float ReconnectBy;
	GRAY_PhoneLine Caller;
	GRAY_PhoneLine Receiver;
	SCR_PlayerController CallerPC;
	SCR_PlayerController ReceiverPC;
	float Deadline;
	float NextRing;
	float Answered;
	ref set<int> Listeners = new set<int>();

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneLine Peer(GRAY_PhoneLine line)
	{
		if (line == Caller)
			return Receiver;
		return Caller;
	}
}

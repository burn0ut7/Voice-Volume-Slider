//! Resolve names on the authority from the current carrier. A copied directory never lives on a proxy.
class GRAY_PhoneBook
{
	protected GRAY_PhonePlan m_Plan;
	protected map<string, ref GRAY_PhoneLine> m_Lines;

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneBook(GRAY_PhonePlan plan, map<string, ref GRAY_PhoneLine> lines)
	{
		m_Plan = plan;
		m_Lines = lines;
	}

	//------------------------------------------------------------------------------------------------
	protected string AutoName(GRAY_PhoneLine viewer, GRAY_PhoneLine subject)
	{
		if (!subject || viewer == subject || !m_Plan.AutoContacts || !subject.Powered || subject.Link)
			return "";
		SCR_PlayerController other = subject.Holder();
		if (!other || other == viewer.Holder())
			return "";
		if (m_Plan.AutoContacts == 1)
		{
			SCR_ChimeraCharacter a = viewer.Carrier();
			SCR_ChimeraCharacter b = subject.Carrier();
			if (!a || !b || !a.GetFaction() || a.GetFaction() != b.GetFaction())
				return "";
		}
		return GRAY_PhoneText.Clean(GetGame().GetPlayerManager().GetPlayerName(other.GetPlayerId()), GRAY_PhoneText.MAX_NAME);
	}

	//------------------------------------------------------------------------------------------------
	string Name(GRAY_PhoneLine viewer, string number)
	{
		int index = viewer.SavedIndex(number);
		if (index >= 0)
			return viewer.Saved[index].Label;
		if (!m_Plan.AutoContacts)
			return "";
		foreach (GRAY_PhoneRow preset : m_Plan.Presets)
		{
			if (preset.Number == number)
				return preset.Label;
		}
		return AutoName(viewer, m_Lines.Get(number));
	}

	//------------------------------------------------------------------------------------------------
	protected void Directory(GRAY_PhoneLine line, notnull array<ref GRAY_PhoneRow> rows)
	{
		set<string> used = new set<string>();
		used.Insert(line.Number);
		foreach (GRAY_PhoneRow saved : line.Saved)
		{
			rows.Insert(saved);
			used.Insert(saved.Number);
		}
		if (!m_Plan.AutoContacts)
			return;
		foreach (GRAY_PhoneRow preset : m_Plan.Presets)
		{
			if (used.Contains(preset.Number))
				continue;
			rows.Insert(preset);
			used.Insert(preset.Number);
		}
		foreach (string number, GRAY_PhoneLine peer : m_Lines)
		{
			if (used.Contains(number))
				continue;
			string name = AutoName(line, peer);
			if (!name.IsEmpty())
				rows.Insert(new GRAY_PhoneRow(number, name, 2));
		}
	}

	//------------------------------------------------------------------------------------------------
	void Page(SCR_PlayerController pc, GRAY_PhoneLine line, int kind, int start)
	{
		array<ref GRAY_PhoneRow> rows = {};
		if (kind == GRAY_EPhoneRequest.BOOK)
			Directory(line, rows);
		else if (kind == GRAY_EPhoneRequest.HISTORY)
		{
			foreach (GRAY_PhoneRow recent : line.Recent)
				rows.Insert(recent);
			line.Missed = 0;
		}
		else
		{
			foreach (GRAY_PhoneMessage message : line.Inbox)
			{
				string label = Name(line, message.From);
				if (label.IsEmpty())
					label = GRAY_PhoneText.DisplayNumber(message.From);
				if (message.Conversation)
					label = "[" + message.Conversation.Name + "]";
				if (message.Unread)
					label = "*" + label;
				rows.Insert(new GRAY_PhoneRow(message.From, label, message.Id));
			}
		}
		start = Math.ClampInt(start, 0, Math.Max(0, rows.Count() - 1));
		start -= start % GRAY_PhoneText.PAGE_SIZE;
		int end = Math.Min(rows.Count(), start + GRAY_PhoneText.PAGE_SIZE);
		string page;
		for (int i = start; i < end; i++)
		{
			GRAY_PhoneRow row = rows[i];
			page += string.Format("%1|%2|%3;", row.Number, row.Label, row.Id);
		}
		pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.PAGE, kind, rows.Count(), start.ToString(), page);
	}

	//------------------------------------------------------------------------------------------------
	string Edit(GRAY_PhoneLine line, int action, string number, string label)
	{
		if (!GRAY_PhoneText.Number(number) || number == line.Number)
			return "INVALID NUMBER";
		int index = line.SavedIndex(number);
		if (action == GRAY_EPhoneRequest.REMOVE_CONTACT)
		{
			if (index < 0)
				return "AUTO CONTACT";
			line.Saved.RemoveOrdered(index);
			return "CONTACT DELETED";
		}
		label = GRAY_PhoneText.Clean(label, GRAY_PhoneText.MAX_NAME);
		label.TrimInPlace();
		if (label.IsEmpty())
			return "NAME REQUIRED";
		if (index >= 0)
			line.Saved[index].Label = label;
		else if (line.Saved.Count() < 100)
			line.Saved.Insert(new GRAY_PhoneRow(number, label));
		else
			return "PHONEBOOK FULL";
		return "CONTACT SAVED";
	}

	//------------------------------------------------------------------------------------------------
	bool Message(SCR_PlayerController pc, GRAY_PhoneLine line, int id, bool remove)
	{
		foreach (int i, GRAY_PhoneMessage message : line.Inbox)
		{
			if (message.Id != id)
				continue;
			if (message.Unread)
				line.Unread--;
			message.Unread = false;
			if (remove)
				line.Inbox.RemoveOrdered(i);
			else
			{
				string info = message.Time;
				if (message.Conversation)
					info += "|" + message.Conversation.Name;
				pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.MESSAGE, id, message.Photo.Length(), message.From, message.Body, info);
			}
			return true;
		}
		return false;
	}
}

//! A saved list belongs to one phone. Messages reference an immutable delivery
//! list so later contact edits cannot silently change who gets a reply-all.
class GRAY_PhoneGroup
{
	static const int MAX_PEOPLE = 8;
	static const int MAX_LISTS = 8;
	static const int MAX_LABEL = 14;
	int Id;
	string Name;
	ref array<string> Members = {};

	//------------------------------------------------------------------------------------------------
	bool Add(string owner, string number)
	{
		if (owner == number || !GRAY_PhoneText.Number(number) || Members.Contains(number) || Members.Count() >= MAX_PEOPLE)
			return false;
		Members.Insert(number);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	string Pack()
	{
		return Name + "|" + string.Join(",", Members, true);
	}

	//------------------------------------------------------------------------------------------------
	bool Parse(string owner, string data)
	{
		array<string> fields = {};
		data.Split("|", fields, false);
		if (fields.Count() != 2)
			return false;
		Name = GRAY_PhoneText.Clean(fields[0], MAX_LABEL);
		Name.TrimInPlace();
		if (Name.IsEmpty())
			return false;
		array<string> numbers = {};
		fields[1].Split(",", numbers, false);
		Members.Clear();
		foreach (string number : numbers)
		{
			if (!Add(owner, number))
				return false;
		}
		return Members.Count() >= 2;
	}
}

class GRAY_PhoneGroups
{
	protected int m_iSerial;
	protected ref array<ref GRAY_PhoneGroup> m_Lists = {};

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneGroup Find(int id)
	{
		foreach (GRAY_PhoneGroup group : m_Lists)
		{
			if (id == group.Id)
				return group;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	string Names()
	{
		string list;
		foreach (GRAY_PhoneGroup group : m_Lists)
			list += group.Id.ToString() + "|" + group.Name + ";";
		return list;
	}

	//------------------------------------------------------------------------------------------------
	string Save(string owner, int id, string data)
	{
		GRAY_PhoneGroup previous = Find(id);
		if (id && !previous)
			return "GROUP NOT FOUND";
		if (!previous && m_Lists.Count() >= GRAY_PhoneGroup.MAX_LISTS)
			return "GROUPS FULL";
		GRAY_PhoneGroup group = new GRAY_PhoneGroup();
		if (!group.Parse(owner, data))
			return "CHECK MEMBERS";
		foreach (GRAY_PhoneGroup other : m_Lists)
		{
			if (other != previous && other.Name == group.Name)
				return "NAME TAKEN";
		}
		if (previous)
		{
			group.Id = id;
			m_Lists[m_Lists.Find(previous)] = group;
		}
		else
		{
			group.Id = ++m_iSerial;
			m_Lists.Insert(group);
		}
		return "GROUP SAVED";
	}

	//------------------------------------------------------------------------------------------------
	string Remove(int id)
	{
		GRAY_PhoneGroup group = Find(id);
		if (!group)
			return "GROUP NOT FOUND";
		m_Lists.RemoveOrdered(m_Lists.Find(group));
		return "GROUP DELETED";
	}
}

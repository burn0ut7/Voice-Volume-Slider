//! Commands are requests by the current holder. A phone number always names an item.
enum GRAY_EPhoneRequest
{
	SYNC,
	CALL,
	ANSWER,
	END_CALL,
	SEND_SMS,
	BOOK,
	ADD_CONTACT,
	REMOVE_CONTACT,
	HISTORY,
	INBOX,
	READ_SMS,
	DELETE_SMS,
	STYLE,
	TONE,
	// Request 14 was the removed client directory override. Leave it unassigned.
	EASY_TEXT = 15,
	POWER,
	MUTE,
	SPEAKER,
	CLOCK,
	UPLOAD,
	PICTURE,
	ALBUM,
	ALARM,
	GROUPS,
	GROUP,
	SAVE_GROUP,
	REMOVE_GROUP,
	SEND_GROUP,
	REPLY_GROUP
}

enum GRAY_EPhoneReply
{
	STATUS,
	PAGE,
	MESSAGE,
	NOTICE,
	SETTINGS,
	PICTURE,
	SAVED,
	ALBUM,
	GROUPS,
	GROUP,
	GROUP_SENT,
	MOTOR
}

enum GRAY_EPhoneCall
{
	IDLE,
	DIALING,
	RINGING,
	CONNECTED
}

enum GRAY_EPhoneStyle
{
	LOUD,
	SOFT,
	VIBRATE,
	SILENT
}

enum GRAY_EPhoneKey
{
	ZERO,
	ONE,
	TWO,
	THREE,
	FOUR,
	FIVE,
	SIX,
	SEVEN,
	EIGHT,
	NINE,
	STAR,
	HASH,
	MENU,
	LEFT,
	RIGHT,
	END,
	SEND,
	POWER,
	SCROLL,
	FLIP,
	VOLUME,
	SMART,
	VOICE,
	LATCH
}

class GRAY_PhoneText
{
	static const string DIGITS = "0123456789";
	static const string PRINT = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,-?!:/*#+=()[]<>@%_^'&";
	static const string TAP[10] = {" 0", ".,?!1", "ABC2", "DEF3", "GHI4", "JKL5", "MNO6", "PQRS7", "TUV8", "WXYZ9"};
	static const int MAX_SMS = 160;
	static const int MAX_NUMBER = 12;
	static const int MAX_NAME = 16;
	static const int PAGE_SIZE = 6;

	//------------------------------------------------------------------------------------------------
	static string Clean(string value, int limit)
	{
		value.ToUpper();
		string result;
		for (int i; i < value.Length() && result.Length() < limit; i++)
		{
			string ch = value.Substring(i, 1);
			if (PRINT.Contains(ch))
				result += ch;
		}
		return result;
	}

	//------------------------------------------------------------------------------------------------
	static string Message(string text)
	{
		// A URL path, query or fragment can be case-sensitive. Never pass a
		// link through the upcasing used for the keypad and address book.
		string lower = text;
		lower.ToLower();
		if (!lower.Contains("https://") && !lower.Contains("http://"))
			return Clean(text, MAX_SMS);
		string allowed = PRINT + "abcdefghijklmnopqrstuvwxyz~;$";
		string clean;
		for (int i; i < text.Length() && clean.Length() < MAX_SMS; i++)
		{
			string ch = text.Substring(i, 1);
			if (allowed.Contains(ch))
				clean += ch;
		}
		return clean;
	}

	//------------------------------------------------------------------------------------------------
	static string Link(string text)
	{
		string lower = text;
		lower.ToLower();
		int start = lower.IndexOf("https://");
		int simple = lower.IndexOf("http://");
		if (simple >= 0 && (start < 0 || simple < start))
			start = simple;
		if (start < 0)
			return "";
		string link = text.Substring(start, text.Length() - start);
		int gap = link.IndexOf(" ");
		if (gap >= 0)
			link = link.Substring(0, gap);
		if (link.Length() <= 8 || link.Length() > MAX_SMS || Message(link) != link)
			return "";
		return link;
	}

	//------------------------------------------------------------------------------------------------
	static bool ImageLink(string text)
	{
		string url = Link(text);
		url.ToLower();
		if (!url.StartsWith("https://"))
			return false;
		int query = url.IndexOf("?");
		if (query >= 0)
			url = url.Substring(0, query);
		int fragment = url.IndexOf("#");
		if (fragment >= 0)
			url = url.Substring(0, fragment);
		return url.StartsWith("https://imgur.com/") || url.StartsWith("https://www.imgur.com/") || url.StartsWith("https://i.imgur.com/") || url.EndsWith(".png") || url.EndsWith(".jpg") || url.EndsWith(".jpeg") || url.EndsWith(".gif");
	}

	//------------------------------------------------------------------------------------------------
	static bool Number(string value)
	{
		if (value.IsEmpty() || value.Length() > MAX_NUMBER)
			return false;
		for (int i; i < value.Length(); i++)
		{
			if (!DIGITS.Contains(value.Substring(i, 1)))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string DisplayNumber(string value)
	{
		if (value.Length() == 7)
			return value.Substring(0, 3) + "-" + value.Substring(3, 4);
		return value;
	}

	//------------------------------------------------------------------------------------------------
	static string Clip(string value, int width)
	{
		if (value.Length() > width)
			return value.Substring(0, width);
		return value;
	}

	//------------------------------------------------------------------------------------------------
	static string Two(int v)
	{
		if (v < 10)
			return "0" + v.ToString();
		return v.ToString();
	}

	//------------------------------------------------------------------------------------------------
	static string Duration(int seconds)
	{
		return Two(seconds / 60) + ":" + Two(seconds % 60);
	}

	//------------------------------------------------------------------------------------------------
	static int MissionMinute()
	{
		ChimeraWorld world = GetGame().GetWorld();
		TimeAndWeatherManagerEntity weather = world.GetTimeAndWeatherManager();
		if (!weather)
			return -1;
		int minute = weather.GetTimeOfTheDay() * 60;
		return minute % 1440;
	}

	//------------------------------------------------------------------------------------------------
	static string Hour(int minute)
	{
		if (minute < 0 || minute >= 1440)
			return "--:--";
		return Two(minute / 60) + ":" + Two(minute % 60);
	}

	//------------------------------------------------------------------------------------------------
	static string Clock()
	{
		return Hour(MissionMinute());
	}
}

//! Multi-tap uses simulation time. Advancing the selection never consumes the next character.
class GRAY_PhoneEditor
{
	string Value;
	int Limit;
	bool Numeric;
	protected int m_iKey = -1;
	protected int m_iIndex;
	protected float m_fCommit;

	//------------------------------------------------------------------------------------------------
	void Begin(string value, int limit)
	{
		Limit = limit;
		Value = GRAY_PhoneText.Clip(value, limit);
		Numeric = false;
		Commit();
	}

	//------------------------------------------------------------------------------------------------
	void Commit()
	{
		m_iKey = -1;
		m_iIndex = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Pending(float now)
	{
		return m_iKey >= 0 && now < m_fCommit;
	}

	//------------------------------------------------------------------------------------------------
	void Backspace()
	{
		Commit();
		if (!Value.IsEmpty())
			Value = Value.Substring(0, Value.Length() - 1);
	}

	//------------------------------------------------------------------------------------------------
	void Tap(int key, float now)
	{
		if (key == GRAY_EPhoneKey.STAR)
		{
			Commit();
			Numeric = !Numeric;
			return;
		}
		if (key == GRAY_EPhoneKey.HASH || Numeric)
		{
			Commit();
			if (Value.Length() < Limit)
			{
				if (key == GRAY_EPhoneKey.HASH)
					Value += " ";
				else
					Value += key.ToString();
			}
			return;
		}
		if (key < 0 || key > 9)
			return;
		string letters = GRAY_PhoneText.TAP[key];
		if (m_iKey == key && Pending(now))
		{
			m_iIndex = (m_iIndex + 1) % letters.Length();
			Value = Value.Substring(0, Value.Length() - 1);
		}
		else
		{
			if (Value.Length() >= Limit)
				return;
			m_iIndex = 0;
			m_iKey = key;
		}
		Value += letters.Substring(m_iIndex, 1);
		m_fCommit = now + 850;
	}
}

//! One page of private display data. Only the player holding this item can request it.
class GRAY_PhoneRow
{
	string Number;
	string Label;
	int Id;

	void GRAY_PhoneRow(string number, string label, int id = 0)
	{
		Number = number;
		Label = label;
		Id = id;
	}
}

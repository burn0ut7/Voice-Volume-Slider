enum GRAY_EPhonePage
{
	HOME,
	MAIN,
	DIAL,
	BOOK,
	ENTRY,
	NEW_NUMBER,
	NEW_NAME,
	MESSAGES,
	INBOX,
	READ,
	COMPOSE,
	RECIPIENT,
	HISTORY,
	STYLES,
	PROFILE,
	TONES,
	SETTINGS,
	INPUT,
	CLOCK,
	DELETE_CONTACT,
	DELETE_SMS,
	CAMERA,
	STILL,
	MESSAGE_OPTIONS,
	EDIT_OPTIONS,
	ALBUM,
	DEVELOPING,
	GROUPS,
	GROUP_ACTIONS,
	GROUP_NAME,
	GROUP_EDIT,
	GROUP_NUMBER,
	GROUP_DELETE,
	GROUP_SEND,
	CAMERA_OPTIONS,
	IMPORT_REVIEW,
	IMPORT_WAIT,
	TONE_PREVIEW,
	ALARM,
	SET_ALARM,
	GAMES,
	PLAY_GAME
}

//! A held handset owns the menu. Only the rows painted on its exposed display reach nearby viewers.
class GRAY_PhoneMenu
{
	protected GRAY_V60Component m_Device;
	protected GRAY_PhoneLCD m_LCD;
	protected ref GRAY_PhoneArcade m_Arcade;
	protected ref GRAY_PhoneEditor m_Edit = new GRAY_PhoneEditor();
	protected ref GRAY_PhoneKeyboard m_Keyboard = new GRAY_PhoneKeyboard();
	protected ref array<string> m_Items = {};
	protected ref array<string> m_Tones = {};
	protected ref array<ref GRAY_PhoneRow> m_Rows = {};
	protected int m_iPage;
	protected int m_iCursor;
	protected int m_iFirst;
	protected int m_iOffset;
	protected int m_iTotal;
	protected int m_iReturn;
	protected int m_iReturnCursor;
	protected int m_iMessage;
	protected int m_iLine;
	protected int m_iStyle;
	protected int m_iTone;
	protected int m_iMissed;
	protected int m_iUnread;
	protected int m_iToken;
	protected int m_iState;
	protected bool m_bPowered = true;
	protected bool m_bEasy;
	protected bool m_bLocalTime;
	protected bool m_bMuted;
	protected bool m_bSpeaker;
	protected bool m_bLinked;
	protected bool m_bAllowLink;
	protected bool m_bReady;
	protected bool m_bWaiting;
	protected bool m_bOpen;
	protected float m_fNotice;
	protected float m_fLight;
	protected float m_fStarted;
	protected float m_fNextSync;
	protected float m_fNextFrame;
	protected float m_fNow;
	protected string m_sNotice;
	protected string m_sNumber;
	protected string m_sPeer;
	protected string m_sCaller;
	protected string m_sDial;
	protected string m_sTarget;
	protected string m_sName;
	protected string m_sBody;
	protected string m_sWhen;
	protected string m_sDraft;
	protected string m_sTitle;
	protected string m_sLeft;
	protected string m_sRight;
	protected string m_sA;
	protected string m_sB;
	protected string m_sC;
	protected int m_iSelect;
	protected int m_iPhoto;
	protected int m_iAttached;
	protected bool m_bFromAlbum;
	protected ref array<string> m_Album = {};
	protected ref GRAY_PhoneGroup m_Group;
	protected ref array<int> m_GroupIds = {};
	protected string m_sConversation;
	protected bool m_bGroupPicker;
	protected bool m_bAddMember;
	protected bool m_bGroupTarget;
	protected bool m_bReplyAll;
	protected int m_iAlarm = -1;
	protected bool m_bAlarm;
	protected string m_sAlarm;
	protected bool m_bHasTone;
	protected bool m_bImported;
	protected bool m_bSavingTone;
	protected int m_iMediaBack;
	protected int m_iMediaCursor;
	protected int m_iMediaMsg;
	protected ref GRAY_PhoneImport m_Import;
	protected AudioHandle m_Preview = AudioHandle.Invalid;
	protected static const string STYLES[4] = {"LOUD", "SOFT", "VIBRATE", "SILENT"};

	//------------------------------------------------------------------------------------------------
	protected void Ask(int action, int value = 0, string number = "", string text = "")
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && m_Device)
			pc.GRAY_UsePhone(m_Device, action, value, number, text);
	}

	//------------------------------------------------------------------------------------------------
	protected void Wake()
	{
		m_fNow = GetGame().GetWorld().GetWorldTime();
		m_fLight = m_fNow + 10000;
		m_fNextFrame = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Notify(string value)
	{
		m_sNotice = value;
		m_fNotice = m_fNow + 1650;
		m_fNextFrame = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected string Time()
	{
		if (!m_bLocalTime)
			return GRAY_PhoneText.Clock();
		int hour, minute, second;
		System.GetHourMinuteSecond(hour, minute, second);
		return GRAY_PhoneText.Two(hour) + ":" + GRAY_PhoneText.Two(minute);
	}

	//------------------------------------------------------------------------------------------------
	protected string DateLabel()
	{
		int year, month, day;
		if (m_bLocalTime)
			System.GetYearMonthDay(year, month, day);
		else
		{
			ChimeraWorld world = GetGame().GetWorld();
			TimeAndWeatherManagerEntity weather = world.GetTimeAndWeatherManager();
			if (!weather)
				return "";
			weather.GetDate(year, month, day);
		}
		return GRAY_PhoneText.Two(month) + "/" + GRAY_PhoneText.Two(day) + "/" + GRAY_PhoneText.Two(year % 100);
	}

	//------------------------------------------------------------------------------------------------
	protected string Caller()
	{
		if (!m_sCaller.IsEmpty())
			return m_sCaller;
		return GRAY_PhoneText.DisplayNumber(m_sPeer);
	}

	//------------------------------------------------------------------------------------------------
	protected string Cover(string time)
	{
		if (m_iState == GRAY_EPhoneCall.RINGING)
			return "> " + Caller();
		if (m_iState == GRAY_EPhoneCall.CONNECTED)
			return "CALL " + GRAY_PhoneText.Duration((m_fNow - m_fStarted) * 0.001);
		if (m_bAlarm)
			return "ALARM " + GRAY_PhoneText.Hour(m_iAlarm);
		if (m_bLinked)
			return "LINKED " + m_sNumber;
		if (m_iMissed)
			return m_iMissed.ToString() + " MISSED  " + time;
		if (m_iUnread)
			return m_iUnread.ToString() + " NEW MSG  " + time;
		if (m_fNow < m_fNotice && !m_sNotice.IsEmpty())
			return m_sNotice;
		if (m_iAlarm >= 0)
			return time + " AL " + GRAY_PhoneText.Hour(m_iAlarm);
		if (m_iStyle == GRAY_EPhoneStyle.VIBRATE)
			return "VIB  " + time;
		if (m_iStyle == GRAY_EPhoneStyle.SILENT)
			return "SILENT  " + time;
		return time;
	}

	//------------------------------------------------------------------------------------------------
	protected void Page(string title, string a, string b, string c, string left, string right, int selected = -1)
	{
		m_sTitle = title;
		m_sA = a;
		m_sB = b;
		m_sC = c;
		m_sLeft = left;
		m_sRight = right;
		m_iSelect = selected;
	}

	//------------------------------------------------------------------------------------------------
	protected void List(string title, string left = "BACK", string right = "SELECT")
	{
		if (m_bWaiting)
		{
			Page(title, "", "PLEASE WAIT", "", left, "");
			return;
		}
		if (m_Items.IsEmpty())
		{
			Page(title, "", "EMPTY", "", left, "");
			return;
		}
		m_iCursor = Math.ClampInt(m_iCursor, 0, m_Items.Count() - 1);
		m_iFirst = Math.ClampInt(m_iFirst, Math.Max(0, m_iCursor - 2), m_iCursor);
		m_iFirst = Math.Min(m_iFirst, Math.Max(0, m_Items.Count() - 3));
		string b, c;
		if (m_iFirst + 1 < m_Items.Count())
			b = m_Items[m_iFirst + 1];
		if (m_iFirst + 2 < m_Items.Count())
			c = m_Items[m_iFirst + 2];
		Page(title, m_Items[m_iFirst], b, c, left, right, m_iCursor - m_iFirst);
	}

	//------------------------------------------------------------------------------------------------
	protected string Chunk(string content, int pos)
	{
		if (pos >= content.Length())
			return "";
		return content.Substring(pos, Math.Min(18, content.Length() - pos));
	}

	//------------------------------------------------------------------------------------------------
	protected void Compose(string title)
	{
		string value = m_Edit.Value;
		int blink = m_fNow * 0.002;
		if (m_Edit.Pending(m_fNow) || blink % 2 == 0)
			value += "_";
		int pos = Math.Max(0, value.Length() - 36);
		string mode = "ABC";
		if (m_Edit.Numeric)
			mode = "123";
		if (m_Keyboard.Active())
			mode = "TYPE";
		else if (m_bEasy)
			mode = "MENU TYPE";
		string count = string.Format("%1 %2/%3", mode, m_Edit.Value.Length(), m_Edit.Limit);
		string left = "DELETE";
		if (m_Edit.Value.IsEmpty())
			left = "BACK";
		if (m_Keyboard.Active())
			Page(title, Chunk(value, pos), Chunk(value, pos + 18), count, "", "ENTER", -2);
		else
			Page(title, Chunk(value, pos), Chunk(value, pos + 18), count, left, "OK", -2);
	}

	//------------------------------------------------------------------------------------------------
	protected void CallScreen()
	{
		string number = GRAY_PhoneText.DisplayNumber(m_sPeer);
		if (m_iState == GRAY_EPhoneCall.CONNECTED)
		{
			string action = "MUTE";
			string status = "CONNECTED";
			if (m_bMuted)
			{
				action = "UNMUTE";
				status = "MUTED";
			}
			string output = "SPEAKER";
			string route = "RELEASE R TO EAR";
			if (m_bSpeaker)
			{
				output = "PRIVATE";
				route = "SPEAKER ON";
			}
			if (m_fNotice > m_fNow && !m_sNotice.IsEmpty())
				route = m_sNotice;
			Page(status, Caller(), GRAY_PhoneText.Duration((m_fNow - m_fStarted) * 0.001), route, action, output);
		}
		else if (m_iState == GRAY_EPhoneCall.RINGING)
			Page("INCOMING CALL", m_sCaller, number, STYLES[m_iStyle], "IGNORE", "ANSWER");
		else
			Page("CALLING", m_sCaller, number, "", "CANCEL", "END");
	}

	//------------------------------------------------------------------------------------------------
	protected void Content(string time)
	{
		if (m_iState != GRAY_EPhoneCall.IDLE)
		{
			CallScreen();
			return;
		}
		if (m_bAlarm)
		{
			Page("ALARM", "", GRAY_PhoneText.Hour(m_iAlarm), "MISSION TIME", "SNOOZE", "STOP");
			return;
		}
		if (m_fNow < m_fNotice && !m_sNotice.IsEmpty())
		{
			Page("MOTOVOLA", "", m_sNotice, "", "", "OK");
			return;
		}
		string aux;
		switch (m_iPage)
		{
			case GRAY_EPhonePage.HOME:
				aux = STYLES[m_iStyle];
				if (m_bLinked)
					aux = "LINKED";
				else if (m_iMissed)
					aux = m_iMissed.ToString() + " MISSED CALLS";
				else if (m_iUnread)
					aux = m_iUnread.ToString() + " NEW MSG";
				Page("MOTOVOLA", DateLabel(), GRAY_PhoneText.DisplayNumber(m_sNumber), aux, "BOOK", "MSGS");
				break;
			case GRAY_EPhonePage.ALARM:
				aux = "ALARM OFF";
				if (m_iAlarm >= 0)
					aux = "ALARM " + GRAY_PhoneText.Hour(m_iAlarm);
				List(aux);
				break;
			case GRAY_EPhonePage.SET_ALARM:
				string alarmDigits = m_sAlarm + "____";
				string when = alarmDigits.Substring(0, 2) + ":" + alarmDigits.Substring(2, 2);
				string erase = "BACK";
				if (!m_sAlarm.IsEmpty())
					erase = "DELETE";
				Page("SET ALARM", "MISSION TIME", when, "NOW " + GRAY_PhoneText.Clock(), erase, "SET");
				break;
			case GRAY_EPhonePage.CAMERA_OPTIONS:
				List("PICTURES");
				break;
			case GRAY_EPhonePage.IMPORT_REVIEW:
				aux = "LOAD IMAGE?";
				if (m_Import.Tone)
					aux = "LOAD RINGTONE?";
				string host = m_Import.Site;
				if (host.Length() > 32)
					host = host.Substring(0, 10) + "..." + host.Substring(host.Length() - 18, 18);
				Page(aux, Chunk(host, 0), Chunk(host, 18), "V60 IMPORTER", "CANCEL", "LOAD");
				break;
			case GRAY_EPhonePage.IMPORT_WAIT:
				Page("V60 IMPORTER", "", "LOADING...", "", "CANCEL", "");
				break;
			case GRAY_EPhonePage.TONE_PREVIEW:
				if (m_bSavingTone)
					Page("RING TONE", "", "SAVING...", "", "", "");
				else
					Page("CUSTOM TONE", "", "MENU REPLAY", "", "BACK", "USE");
				break;
			case GRAY_EPhonePage.CAMERA:
				Page("CAMERA", "", "", "", "ALBUM", "TAKE");
				break;
			case GRAY_EPhonePage.STILL:
				Page("PHOTO", "", "", "", "BACK", "SEND");
				break;
			case GRAY_EPhonePage.DEVELOPING:
				if (m_bImported)
					Page("PICTURES", "", "SAVING...", "", "CANCEL", "");
				else
					Page("CAMERA", "", "", "", "CANCEL", "SAVING");
				break;
			case GRAY_EPhonePage.ALBUM:
				List("PICTURES", "BACK", "VIEW");
				break;
			case GRAY_EPhonePage.MAIN:
				List("MAIN MENU", "EXIT");
				break;
			case GRAY_EPhonePage.GAMES:
				List("GAMES", "BACK", "SELECT");
				break;
			case GRAY_EPhonePage.PLAY_GAME:
				Page("", "", "", "", "", "");
				break;
			case GRAY_EPhonePage.DIAL:
				Page("ENTER NUMBER", "", GRAY_PhoneText.DisplayNumber(m_sDial), "", "DELETE", "STORE");
				break;
			case GRAY_EPhonePage.BOOK:
				List("PHONEBOOK", "BACK", "SELECT");
				break;
			case GRAY_EPhonePage.ENTRY:
				List(GRAY_PhoneText.DisplayNumber(m_sTarget));
				break;
			case GRAY_EPhonePage.NEW_NUMBER:
				Page("NEW CONTACT", "NUMBER", GRAY_PhoneText.DisplayNumber(m_sDial) + "_", "", "DELETE", "OK");
				break;
			case GRAY_EPhonePage.NEW_NAME:
				Compose("ENTER NAME");
				break;
			case GRAY_EPhonePage.MESSAGE_OPTIONS:
			case GRAY_EPhonePage.EDIT_OPTIONS:
				List("OPTIONS");
				break;
			case GRAY_EPhonePage.MESSAGES:
				List("MESSAGES");
				break;
			case GRAY_EPhonePage.INBOX:
				List("INBOX", "BACK", "READ");
				break;
			case GRAY_EPhonePage.GROUPS:
				List("TEXT GROUPS");
				break;
			case GRAY_EPhonePage.GROUP_ACTIONS:
				List(m_Group.Name);
				break;
			case GRAY_EPhonePage.GROUP_EDIT:
				List("MEMBERS " + m_Group.Members.Count().ToString() + "/8");
				break;
			case GRAY_EPhonePage.GROUP_NAME:
				Compose("GROUP NAME");
				break;
			case GRAY_EPhonePage.GROUP_NUMBER:
				Page("ADD NUMBER", "", GRAY_PhoneText.DisplayNumber(m_sDial) + "_", "MENU PHONEBOOK", "DELETE", "ADD");
				break;
			case GRAY_EPhonePage.GROUP_DELETE:
				Page("DELETE GROUP?", "", m_Group.Name, "", "NO", "YES");
				break;
			case GRAY_EPhonePage.GROUP_SEND:
				aux = "MESSAGE TO";
				if (m_iAttached)
					aux = "PICTURE TO";
				if (m_bReplyAll)
					Page("REPLY ALL", m_sConversation, "GROUP MESSAGE", "", "BACK", "SEND");
				else
					Page(aux, m_Group.Name, m_Group.Members.Count().ToString() + " MEMBERS", "", "BACK", "SEND");
				break;
			case GRAY_EPhonePage.COMPOSE:
				if (m_bReplyAll)
					Compose("REPLY ALL");
				else if (m_bGroupTarget && m_Group)
					Compose(m_Group.Name);
				else
					Compose("NEW MESSAGE");
				break;
			case GRAY_EPhonePage.RECIPIENT:
				aux = "SEND TO";
				if (m_iAttached > 0)
					aux = "PICTURE TO";
				Page(aux, GRAY_PhoneText.DisplayNumber(m_sDial) + "_", "MENU PHONEBOOK", "# TEXT GROUPS", "DELETE", "SEND");
				break;
			case GRAY_EPhonePage.READ:
				int pos = m_iLine * 18;
				aux = GRAY_PhoneText.DisplayNumber(m_sTarget) + " " + m_sWhen;
				if (!m_sConversation.IsEmpty())
					aux = GRAY_PhoneText.DisplayNumber(m_sTarget) + " [" + GRAY_PhoneText.Clip(m_sConversation, 7) + "]";
				string option = "REPLY";
				if (!m_sConversation.IsEmpty() || !GRAY_PhoneText.Link(m_sBody).IsEmpty())
					option = "OPTIONS";
				Page(aux, Chunk(m_sBody, pos), Chunk(m_sBody, pos + 18), Chunk(m_sBody, pos + 36), "BACK", option, -2);
				break;
			case GRAY_EPhonePage.HISTORY:
				List("RECENT CALLS", "BACK", "VIEW");
				break;
			case GRAY_EPhonePage.STYLES:
				List("RING STYLES");
				break;
			case GRAY_EPhonePage.PROFILE:
				List("ALERT");
				break;
			case GRAY_EPhonePage.TONES:
				List("RING TONE");
				break;
			case GRAY_EPhonePage.SETTINGS:
				List("SETTINGS");
				break;
			case GRAY_EPhonePage.INPUT:
				List("TEXT ENTRY");
				break;
			case GRAY_EPhonePage.CLOCK:
				List("CLOCK");
				break;
			case GRAY_EPhonePage.DELETE_CONTACT:
				Page("DELETE CONTACT?", m_sName, GRAY_PhoneText.DisplayNumber(m_sTarget), "", "NO", "YES");
				break;
			case GRAY_EPhonePage.DELETE_SMS:
				Page("DELETE MESSAGE?", GRAY_PhoneText.DisplayNumber(m_sTarget), m_sWhen, "", "NO", "YES");
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Paint()
	{
		if (!m_LCD)
			return;
		string time = Time();
		if (!m_bReady)
			Page("MOTOVOLA", "", "SEARCHING...", "", "", "");
		else
			Content(time);
		bool unobstructed = !m_bAlarm && m_bReady && m_bPowered && m_bOpen && m_iState == GRAY_EPhoneCall.IDLE && m_fNotice <= m_fNow;
		bool viewing = unobstructed && (m_iPage == GRAY_EPhonePage.STILL || m_iPage == GRAY_EPhonePage.READ) && m_iPhoto > 0;
		bool lit = m_bAlarm || m_fNow < m_fLight || m_iState == GRAY_EPhoneCall.RINGING || (unobstructed && m_iPage == GRAY_EPhonePage.CAMERA) || viewing;
		m_LCD.Viewfinder(unobstructed && (m_iPage == GRAY_EPhonePage.CAMERA || (m_iPage == GRAY_EPhonePage.DEVELOPING && !m_bImported)), m_iPage == GRAY_EPhonePage.DEVELOPING);
		if (viewing)
			m_LCD.Picture(m_iPhoto);
		else
			m_LCD.Picture(0);
		string game;
		if (unobstructed && m_iPage == GRAY_EPhonePage.PLAY_GAME && m_Arcade)
		{
			game = m_Arcade.Snapshot();
			lit = true;
		}
		m_LCD.Paint(m_sTitle, m_sA, m_sB, m_sC, m_iSelect, m_sLeft, m_sRight, Cover(time), time, lit, m_iUnread > 0, m_bPowered, game);
	}
}

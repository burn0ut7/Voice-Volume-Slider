enum GRAY_EJEMPage
{
	HOME,
	FREQUENCY,
	MODE,
	MAIN,
	PROGRAM,
	GLOBAL,
	DISPLAY,
	CHANNEL,
	BASIC,
	ADVANCED,
	GROUP,
	BANK,
	STATUS,
	MAINTENANCE,
	CLOCK,
	SELF_TEST,
	ELAPSED,
	OPTIONS,
	SCAN,
	PLAN,
	UNAVAILABLE
}

//! The JEM front panel edits drafts. Only ENT commits a field to the radio.
class GRAY_JEMConsole
{
	protected GRAY_PRC148Component m_Set;
	protected GRAY_RadioLCD m_LCD;
	protected BaseTransceiver m_Dial;
	protected Gray_VoiceSlider m_Mixer;
	protected SCR_VONController m_VON;
	// Observers can paint the owner's indicators, but never operate the receiver.
	protected bool m_bViewing;
	protected int m_iViewLevel = GRAY_TransceiverMix.NORMAL_LEVEL;
	protected int m_iViewAudio = -1;
	protected bool m_bViewMonitor;
	protected int m_iViewStatus;
	protected int m_iViewChannel = -1;

	protected GRAY_EJEMPage m_Page;
	protected GRAY_EJEMPage m_Return;
	protected int m_iReturnRow;
	protected int m_iRow;
	protected int m_iFirst;
	protected ref array<string> m_aLines = {};
	protected bool m_bEditing;
	protected int m_iDraft;
	protected string m_sDraft;
	protected int m_iDigit;
	protected int m_iChannel;
	protected int m_iLastSlot;
	protected int m_iGroup;
	protected int m_iPosition;
	protected int m_iMap;
	protected bool m_bAlt;
	protected bool m_bLocked;
	protected bool m_bLit;
	protected bool m_bSide;
	protected bool m_bPower;
	protected float m_fDark;
	protected int m_iLightTime = 20;
	protected int m_iTimeout;
	protected int m_iContrast = 3;
	protected int m_iBrightness = 3;
	protected float m_fLastDraw;
	protected float m_fLastUpdate;
	protected float m_fStandby;
	protected float m_fReceive;
	protected float m_fTransmit;
	protected float m_fPTT;
	protected float m_fNotice;
	protected float m_fSQL;
	protected float m_fBIT;
	protected bool m_bSQLHold;
	protected string m_sNotice;
	protected string m_sFeature;
	protected int m_iScan;
	protected int m_iPlan;
	protected int m_iScanPos;
	protected int m_iPrior;
	protected int m_iHomeKHz;
	protected int m_iScanKHz;
	protected int m_iScanChannel = -1;
	protected float m_fStep;
	protected bool m_bRevisit;
	protected int m_aPlan[8];
	protected static ref GRAY_JEMConsoleTables s_Tables;

	//------------------------------------------------------------------------------------------------
	protected static GRAY_JEMConsoleTables Tables()
	{
		if (!s_Tables)
			s_Tables = new GRAY_JEMConsoleTables();

		return s_Tables;
	}

	// Snapshot fields. Only the name draft has a textual representation on the wire.
	protected static const int PAGE = 0;
	protected static const int ROW = 1;
	protected static const int FIRST = 2;
	protected static const int FLAGS = 3;
	protected static const int DRAFT = 4;
	protected static const int DIGIT = 5;
	protected static const int NAME = 6;
	protected static const int CHANNEL = 7;
	protected static const int GROUP = 8;
	protected static const int POSITION = 9;
	protected static const int MAPPING = 10;
	protected static const int PLAN = 11;
	protected static const int LAMP = 12;
	protected static const int TIMEOUT = 13;
	protected static const int BRIGHTNESS = 14;
	protected static const int CONTRAST = 15;
	protected static const int AUDIO = 16;
	protected static const int FEATURE = 17;
	protected static const int NOTICE = 18;
	protected static const int STATUS = 19;
	protected static const int SCANNED = 20;
	protected static const int STANDBY = 21;
	protected static const int RECEIVED = 22;
	protected static const int SENT = 23;
	protected static const int LEVEL = 24;
	protected static const int MASKS = 25;
	protected static const int EDIT = 1;
	protected static const int LOCKED = 2;
	protected static const int LIT = 4;
	protected static const int SIDE = 8;
	protected static const int MONITOR = 16;
	protected static const int ALT = 32;
	protected static const int TESTING = 64;
	protected static const int VOLUME_NOTICE = 12;

	//------------------------------------------------------------------------------------------------
	void GRAY_JEMConsole(GRAY_PRC148Component radio)
	{
		m_Set = radio;
		for (int i; i < 8; i++)
			m_aPlan[i] = 65535;
	}

	//------------------------------------------------------------------------------------------------
	void Open(GRAY_RadioLCD lcd)
	{
		m_bViewing = false;
		m_LCD = lcd;
		m_Dial = m_Set.Dial();
		PlayerController pc = GetGame().GetPlayerController();
		if (pc)
		{
			m_Mixer = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
			m_VON = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		}
		m_iLastSlot = m_Set.Selected();
		m_bPower = Powered();
		m_fLastUpdate = Now();
		SetPage(GRAY_EJEMPage.HOME);
		Draw();
	}

	//------------------------------------------------------------------------------------------------
	void Observe(GRAY_RadioLCD lcd)
	{
		m_bViewing = true;
		m_LCD = lcd;
		m_Dial = m_Set.Dial();
		m_Mixer = null;
		m_VON = null;
		m_bPower = Powered();
		m_iScan = 0;
		m_fPTT = 0;
		m_fSQL = 0;
		m_bSQLHold = false;
		m_iViewAudio = -1;
		m_bViewMonitor = false;
		m_iViewStatus = 0;
		m_iViewChannel = -1;
		SetPage(GRAY_EJEMPage.HOME);
		Draw();
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (!m_bViewing)
		{
			CancelHold();
			StopScan();
		}
		m_bAlt = false;
		m_LCD = null;
		m_Dial = null;
		m_Mixer = null;
		m_VON = null;
	}

	//------------------------------------------------------------------------------------------------
	protected float Now()
	{
		return GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	protected int AudioPath()
	{
		if (m_bViewing)
			return m_iViewAudio;
		return m_Set.AudioPath();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Monitoring()
	{
		if (m_bViewing)
			return m_bViewMonitor;
		return m_Set.Monitor();
	}

	//------------------------------------------------------------------------------------------------
	protected int DisplayPower()
	{
		// LivePower can initialize the local hardware cache. A viewer only reads preset memory.
		if (m_bViewing)
			return m_Set.Power(m_Set.Channel());
		return m_Set.LivePower();
	}

	//------------------------------------------------------------------------------------------------
	protected int Activity()
	{
		if (m_bViewing)
			return m_iViewStatus;
		if (Transmitting())
			return 1;
		if (m_iScan)
			return 1 + m_iScan;
		if (Receiving())
			return 4;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	// Send the detent and notice ID. The viewer formats the LCD without touching the mixer.
	string Snapshot()
	{
		int bits, draft, digit, feature, notice, scanned;
		string name = "_";
		if (m_bEditing)
		{
			bits |= EDIT;
			draft = m_iDraft;
			digit = m_iDigit;
			if (EditingName())
				name = m_sDraft;
		}
		if (m_bLocked)
			bits |= LOCKED;
		if (m_bLit)
			bits |= LIT;
		if (m_bSide)
			bits |= SIDE;
		if (Monitoring())
			bits |= MONITOR;
		if (m_bAlt)
			bits |= ALT;
		float now = Now();
		if (m_Page == GRAY_EJEMPage.SELF_TEST && now < m_fBIT)
			bits |= TESTING;
		if (m_Page == GRAY_EJEMPage.UNAVAILABLE)
			feature = m_Return * 16 + m_iReturnRow;
		if (now < m_fNotice && !m_sNotice.IsEmpty())
		{
			for (int n = 1; n <= VOLUME_NOTICE; n++)
			{
				if (m_sNotice == Tables().NOTICES[n])
					notice = n;
			}
		}
		int status = Activity();
		if (status == 2 || status == 3)
		{
			scanned = m_iScanChannel + 1;
			if (m_bViewing)
				scanned = m_iViewChannel + 1;
		}
		array<int> values = {
			m_Page, m_iRow, m_iFirst, bits, draft, digit, 0, m_iChannel, m_iGroup, m_iPosition, m_iMap, m_iPlan,
			m_iLightTime, m_iTimeout, m_iBrightness, m_iContrast, AudioPath() + 1, feature, notice, status, scanned,
			Math.ClampInt(m_fStandby, 0, 999999), Math.ClampInt(m_fReceive, 0, 999999), Math.ClampInt(m_fTransmit, 0, 999999), Level()
		};
		string data;
		foreach (int index, int value : values)
		{
			if (index)
				data += "|";
			if (index == NAME)
				data += name;
			else
				data += value.ToString();
		}
		for (int planIndex; planIndex < 8; planIndex++)
			data += "|" + m_aPlan[planIndex].ToString();
		return data;
	}

	//------------------------------------------------------------------------------------------------
	// Encode the parent row instead of accepting arbitrary feature captions or return destinations.
	protected static bool ValidFeature(int page, int row)
	{
		switch (page)
		{
			case GRAY_EJEMPage.MODE:
				return row >= 1 && row <= 6;
			case GRAY_EJEMPage.MAIN:
				return row <= 1;
			case GRAY_EJEMPage.PROGRAM:
			case GRAY_EJEMPage.BASIC:
				return row == 2;
			case GRAY_EJEMPage.GLOBAL:
				return row == 2 || row == 3 || row == 5 || row == 7;
			case GRAY_EJEMPage.ADVANCED:
				return row <= 2;
			case GRAY_EJEMPage.STATUS:
				return row == 0 || row == 1 || row == 3;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool ValidDraft(array<int> v, string name)
	{
		int page = v[PAGE];
		int row = v[ROW];
		int draft = v[DRAFT];
		int digit = v[DIGIT];
		if (!(v[FLAGS] & EDIT))
			return !draft && !digit && name == "_";

		int length;
		if (page == GRAY_EJEMPage.CHANNEL && row == 1)
			length = 7;
		if (page == GRAY_EJEMPage.BANK && row == 0)
			length = 3;
		if (length)
		{
			if (draft || name.Length() != length || digit >= length)
				return false;
			for (int i; i < length; i++)
			{
				if (GRAY_PresetRadioComponent.CHARACTERS.IndexOf(name.Substring(i, 1)) < 0)
					return false;
			}
			return true;
		}
		if (name != "_")
			return false;
		if (page == GRAY_EJEMPage.BASIC)
			return row <= 1 && digit < 5 && draft >= 30000 && draft <= 512000 && draft % 25 == 0;
		if (digit)
			return false;
		switch (page)
		{
			case GRAY_EJEMPage.CHANNEL:
				return (row == 0 && draft < 256) || (row == 2 && draft < 5);
			case GRAY_EJEMPage.BANK:
				return (row == 1 && draft < 16) || (row == 2 && draft < 256);
			case GRAY_EJEMPage.MODE:
				return row == 0 && draft < 3;
			case GRAY_EJEMPage.DISPLAY:
				return draft >= 1 && draft <= 5;
			case GRAY_EJEMPage.GLOBAL:
				return (row == 0 && draft <= 120 && draft % 30 == 0) || (row == 1 && draft <= 40 && draft % 10 == 0);
			case GRAY_EJEMPage.ADVANCED:
				return row == 3 && draft < 8;
			case GRAY_EJEMPage.SCAN:
				return row == 2 && draft < 8;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Check the complete packet before applying even a single setting. Canonical decimal tokens
	// exclude signs, leading zeroes, whitespace and partially parsed numbers.
	protected static bool DecodeSnapshot(string data, array<int> v, out string name)
	{
		if (data.Length() < 65 || data.Length() > 240 || data.IndexOf("||") >= 0)
			return false;
		if (data.Substring(0, 1) == "|" || data.Substring(data.Length() - 1, 1) == "|")
			return false;
		array<string> fields = {};
		data.Split("|", fields, false);
		if (fields.Count() != MASKS + 8)
			return false;
		v.Resize(fields.Count());
		name = fields[NAME];
		foreach (int i, string token : fields)
		{
			if (i == NAME)
				continue;
			if (token.IsEmpty() || token.Length() > 6)
				return false;
			int number = token.ToInt();
			if (number < 0 || number.ToString() != token)
				return false;
			v[i] = number;
		}
		if (v[PAGE] > GRAY_EJEMPage.UNAVAILABLE)
			return false;
		int rows = Tables().ROWS[v[PAGE]];
		if (v[ROW] >= rows || v[FIRST] > Math.Max(0, rows - 4) || v[ROW] < v[FIRST] || v[ROW] >= v[FIRST] + 4)
			return false;
		if (v[FLAGS] > 127 || ((v[FLAGS] & TESTING) && v[PAGE] != GRAY_EJEMPage.SELF_TEST))
			return false;
		if (v[CHANNEL] >= 256 || v[GROUP] >= 16 || v[POSITION] >= 16 || v[MAPPING] >= 256 || v[PLAN] >= 8)
			return false;
		if (v[LAMP] > 40 || v[LAMP] % 10 || v[TIMEOUT] > 120 || v[TIMEOUT] % 30)
			return false;
		if (v[BRIGHTNESS] < 1 || v[BRIGHTNESS] > 5 || v[CONTRAST] < 1 || v[CONTRAST] > 5 || v[AUDIO] > 3)
			return false;
		if (v[LEVEL] > GRAY_ListenerSettings.MAX_DIAL_LEVEL)
			return false;
		if (v[NOTICE] > VOLUME_NOTICE || v[STATUS] > 4 || v[SCANNED] > 256 || ((v[STATUS] < 2 || v[STATUS] == 4) && v[SCANNED]))
			return false;
		if (v[PAGE] == GRAY_EJEMPage.UNAVAILABLE)
		{
			if (!ValidFeature(v[FEATURE] / 16, v[FEATURE] % 16))
				return false;
		}
		else if (v[FEATURE])
			return false;
		for (int mask = MASKS; mask < MASKS + 8; mask++)
		{
			if (!v[mask] || v[mask] > 65535)
				return false;
		}
		return ValidDraft(v, name);
	}

	//------------------------------------------------------------------------------------------------
	static bool ValidSnapshot(string data)
	{
		array<int> values = {};
		string name;
		return DecodeSnapshot(data, values, name);
	}

	//------------------------------------------------------------------------------------------------
	// Open and Observe choose the role. A packet cannot upgrade a passive console into an operator.
	bool Restore(string data, bool viewing)
	{
		array<int> v = {};
		string name;
		if (viewing != m_bViewing || !DecodeSnapshot(data, v, name))
			return false;
		float now = Now();
		m_Page = v[PAGE];
		m_iRow = v[ROW];
		m_iFirst = v[FIRST];
		m_bEditing = (v[FLAGS] & EDIT) != 0;
		m_bLocked = (v[FLAGS] & LOCKED) != 0;
		m_bLit = (v[FLAGS] & LIT) != 0;
		m_bSide = (v[FLAGS] & SIDE) != 0;
		m_bAlt = viewing && (v[FLAGS] & ALT) != 0;
		m_iDraft = v[DRAFT];
		m_iDigit = v[DIGIT];
		m_sDraft = string.Empty;
		if (name != "_")
			m_sDraft = name;
		m_iChannel = v[CHANNEL];
		m_iGroup = v[GROUP];
		m_iPosition = v[POSITION];
		m_iMap = v[MAPPING];
		m_iPlan = v[PLAN];
		m_iLightTime = v[LAMP];
		m_iTimeout = v[TIMEOUT];
		m_iBrightness = v[BRIGHTNESS];
		m_iContrast = v[CONTRAST];
		m_fStandby = v[STANDBY];
		m_fReceive = v[RECEIVED];
		m_fTransmit = v[SENT];
		for (int i; i < 8; i++)
			m_aPlan[i] = v[MASKS + i];

		// The owner can hand over the current edit, never an in-progress press, scan or transmission.
		m_iScan = 0;
		m_iScanChannel = -1;
		m_fPTT = 0;
		m_fSQL = 0;
		m_bSQLHold = false;
		m_iLastSlot = m_Set.Selected();
		m_bPower = Powered();
		m_fLastUpdate = now;
		m_fDark = now + m_iLightTime;
		m_fBIT = 0;
		if (v[FLAGS] & TESTING)
			m_fBIT = now + 1.2;
		m_sNotice = Tables().NOTICES[v[NOTICE]];
		if (viewing)
		{
			m_iViewLevel = v[LEVEL];
			m_Set.AnimateDials(m_Set.PanelSelector(), m_iViewLevel);
		}
		else if (v[NOTICE] == VOLUME_NOTICE)
			m_sNotice = string.Empty;
		m_fNotice = now + 1.4;
		m_iViewStatus = v[STATUS];
		m_iViewChannel = v[SCANNED] - 1;
		m_iViewAudio = v[AUDIO] - 1;
		m_bViewMonitor = (v[FLAGS] & MONITOR) != 0;
		if (!viewing)
		{
			m_Set.SetAudioPath(m_iViewAudio);
			if (m_Set.Monitor() != m_bViewMonitor)
				m_Set.ToggleMonitor();
		}
		if (m_Page == GRAY_EJEMPage.UNAVAILABLE)
		{
			m_Return = v[FEATURE] / 16;
			m_iReturnRow = v[FEATURE] % 16;
			m_sFeature = "CTCSS";
			if (m_Return != GRAY_EJEMPage.BASIC)
			{
				// Recover the local caption from the same menu that originally opened this page.
				m_Page = m_Return;
				BuildLines();
				if (m_aLines.IsIndexValid(m_iReturnRow))
					m_sFeature = m_aLines[m_iReturnRow];
				m_Page = GRAY_EJEMPage.UNAVAILABLE;
			}
		}
		if (m_LCD)
			Draw();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool WheelOpen()
	{
		return m_VON && m_VON.GRAY_RadioWheelOpen();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Powered()
	{
		return m_Dial && m_Dial.GetRadio() && m_Dial.GetRadio().IsPowered();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Transmitting()
	{
		return m_VON && m_Dial && m_VON.GRAY_KeyedSet() == m_Dial;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Receiving()
	{
		return m_Mixer && m_Dial && m_Mixer.GRAY_Receiving(m_Dial);
	}

	//------------------------------------------------------------------------------------------------
	protected int Level()
	{
		if (m_bViewing)
			return m_iViewLevel;
		if (!m_Mixer || !m_Dial)
			return 10;
		return m_Mixer.RadioLevel(m_Dial);
	}

	//------------------------------------------------------------------------------------------------
	protected int Wrap(int value, int count)
	{
		return (value + count) % count;
	}

	//------------------------------------------------------------------------------------------------
	protected string MHz(int khz)
	{
		int whole = khz / 1000;
		return whole.ToString(3) + "." + (khz % 1000).ToString(3);
	}

	//------------------------------------------------------------------------------------------------
	protected string Watts(int mw)
	{
		if (mw < 1000)
			return "0." + (mw / 100).ToString() + "W";
		return (mw / 1000).ToString() + "W";
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPage(GRAY_EJEMPage page, int row = 0)
	{
		m_Page = page;
		m_iRow = row;
		m_iFirst = Math.Max(0, row - 3);
		m_bEditing = false;
		m_sNotice = string.Empty;
		m_bAlt = false;
		if (page == GRAY_EJEMPage.GROUP || page == GRAY_EJEMPage.BANK)
		{
			m_iGroup = m_Set.Selected() / 16;
			m_iPosition = m_Set.Selected() % 16;
			m_iMap = m_Set.Mapped(m_Set.Selected());
		}
		if (page == GRAY_EJEMPage.CHANNEL)
			m_iChannel = m_Set.Channel();
		if (page == GRAY_EJEMPage.SELF_TEST)
			m_fBIT = Now() + 1.2;
	}

	//------------------------------------------------------------------------------------------------
	protected void Unavailable(string feature)
	{
		m_Return = m_Page;
		m_iReturnRow = m_iRow;
		m_sFeature = feature;
		SetPage(GRAY_EJEMPage.UNAVAILABLE);
	}

	//------------------------------------------------------------------------------------------------
	int TransmitTimeout()
	{
		if (m_bViewing)
			return 0;
		return m_iTimeout;
	}

	//------------------------------------------------------------------------------------------------
	void Notify(string message)
	{
		if (m_bViewing)
			return;
		m_sNotice = message;
		m_fNotice = Now() + 1.4;
	}

	//------------------------------------------------------------------------------------------------
	protected void Light()
	{
		m_bLit = !m_bLit;
		m_fDark = Now() + m_iLightTime;
	}

	//------------------------------------------------------------------------------------------------
	protected void Back()
	{
		if (m_bEditing)
		{
			m_bEditing = false;
			m_sNotice = string.Empty;
			return;
		}

		switch (m_Page)
		{
			case GRAY_EJEMPage.UNAVAILABLE:
				m_Page = m_Return;
				m_iRow = m_iReturnRow;
				m_iFirst = Math.Max(0, m_iRow - 3);
				break;
			case GRAY_EJEMPage.STATUS:
				SetPage(GRAY_EJEMPage.MAIN, 3);
				break;
			case GRAY_EJEMPage.MAINTENANCE:
				SetPage(GRAY_EJEMPage.MAIN, 4);
				break;
			case GRAY_EJEMPage.PROGRAM:
				SetPage(GRAY_EJEMPage.MAIN, 2);
				break;
			case GRAY_EJEMPage.DISPLAY:
				SetPage(GRAY_EJEMPage.GLOBAL, 6);
				break;
			case GRAY_EJEMPage.GLOBAL:
				SetPage(GRAY_EJEMPage.PROGRAM);
				break;
			case GRAY_EJEMPage.BANK:
				SetPage(GRAY_EJEMPage.PROGRAM, 3);
				break;
			case GRAY_EJEMPage.CHANNEL:
				SetPage(GRAY_EJEMPage.PROGRAM, 1);
				break;
			case GRAY_EJEMPage.BASIC:
				m_Page = GRAY_EJEMPage.CHANNEL;
				m_iRow = 3;
				break;
			case GRAY_EJEMPage.ADVANCED:
				SetPage(GRAY_EJEMPage.BASIC, 3);
				break;
			case GRAY_EJEMPage.CLOCK:
				SetPage(GRAY_EJEMPage.STATUS, 2);
				break;
			case GRAY_EJEMPage.SELF_TEST:
			case GRAY_EJEMPage.ELAPSED:
			case GRAY_EJEMPage.OPTIONS:
				SetPage(GRAY_EJEMPage.MAINTENANCE, m_Page - GRAY_EJEMPage.SELF_TEST);
				break;
			case GRAY_EJEMPage.PLAN:
				SetPage(GRAY_EJEMPage.SCAN, 3);
				break;
			case GRAY_EJEMPage.HOME:
				StopScan();
				break;
			default:
				SetPage(GRAY_EJEMPage.HOME);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int PowerIndex()
	{
		for (int i; i < 5; i++)
		{
			if (Tables().POWERS[i] == m_Set.Power(m_iChannel))
				return i;
		}
		return 4;
	}

	//------------------------------------------------------------------------------------------------
	protected bool EditingName()
	{
		return (m_Page == GRAY_EJEMPage.CHANNEL && m_iRow == 1) || (m_Page == GRAY_EJEMPage.BANK && m_iRow == 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginEdit(int value, string name = "")
	{
		m_bEditing = true;
		m_iDraft = value;
		m_sDraft = name;
		m_iDigit = 0;
		if (m_Page == GRAY_EJEMPage.BASIC)
			m_iDigit = 4;
	}

	//------------------------------------------------------------------------------------------------
	protected void Adjust(int step, bool alt)
	{
		if (EditingName())
		{
			if (alt)
			{
				m_iDigit = Wrap(m_iDigit + step, m_sDraft.Length());
				return;
			}
			string letters = GRAY_PresetRadioComponent.CHARACTERS;
			int i = letters.IndexOf(m_sDraft.Substring(m_iDigit, 1));
			string next = letters.Substring(Wrap(i + step, letters.Length()), 1);
			m_sDraft = m_sDraft.Substring(0, m_iDigit) + next + m_sDraft.Substring(m_iDigit + 1, m_sDraft.Length() - m_iDigit - 1);
			return;
		}
		switch (m_Page)
		{
			case GRAY_EJEMPage.CHANNEL:
				if (m_iRow == 0)
					m_iDraft = Wrap(m_iDraft + step, 256);
				else
					m_iDraft = Wrap(m_iDraft + step, 5);
				break;
			case GRAY_EJEMPage.BASIC:
				if (alt)
					m_iDigit = Wrap(m_iDigit + step, 5);
				else
					m_iDraft = Math.ClampInt(m_iDraft + step * Tables().DECADE[m_iDigit], m_Dial.GetMinFrequency(), m_Dial.GetMaxFrequency());
				break;
			case GRAY_EJEMPage.ADVANCED:
			case GRAY_EJEMPage.SCAN:
				m_iDraft = Wrap(m_iDraft + step, 8);
				break;
			case GRAY_EJEMPage.MODE:
				m_iDraft = Wrap(m_iDraft + step, 3);
				break;
			case GRAY_EJEMPage.DISPLAY:
				m_iDraft = Math.ClampInt(m_iDraft + step, 1, 5);
				break;
			case GRAY_EJEMPage.GLOBAL:
				if (m_iRow == 0)
					m_iDraft = Wrap(m_iDraft / 30 + step, 5) * 30;
				else
					m_iDraft = Wrap(m_iDraft / 10 + step, 5) * 10;
				break;
			case GRAY_EJEMPage.BANK:
				if (m_iRow == 1)
					m_iDraft = Wrap(m_iDraft + step, 16);
				else
					m_iDraft = Wrap(m_iDraft + step, 256);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Confirm()
	{
		if (EditingName() && !m_Set.NameValid(m_sDraft, m_sDraft.Length()))
		{
			Notify("INVALID NAME");
			return;
		}
		m_bEditing = false;
		switch (m_Page)
		{
			case GRAY_EJEMPage.MODE:
				m_Set.SetAudioPath(m_iDraft);
				m_bSide = m_iDraft == 2;
				break;
			case GRAY_EJEMPage.BANK:
				if (m_iRow == 0)
					m_Set.Rename(m_iGroup, m_sDraft);
				else if (m_iRow == 1)
				{
					m_iGroup = m_iDraft;
					m_iMap = m_Set.Mapped(m_iGroup * 16 + m_iPosition);
				}
				else
				{
					m_iMap = m_iDraft;
					m_Set.Assign(m_iGroup * 16 + m_iPosition, m_iMap);
				}
				break;
			case GRAY_EJEMPage.CHANNEL:
				if (m_iRow == 0)
					m_iChannel = m_iDraft;
				else if (m_iRow == 1)
					m_Set.SetChannelName(m_iChannel, m_sDraft);
				else
					m_Set.SetChannelPower(m_iChannel, Tables().POWERS[m_iDraft]);
				break;
			case GRAY_EJEMPage.BASIC:
				m_Set.SetChannelFrequency(m_iChannel, m_iDraft);
				break;
			case GRAY_EJEMPage.ADVANCED:
				m_Set.SetChannelSquelch(m_iChannel, m_iDraft);
				break;
			case GRAY_EJEMPage.DISPLAY:
				if (m_iRow == 0)
					m_iBrightness = m_iDraft;
				else
					m_iContrast = m_iDraft;
				break;
			case GRAY_EJEMPage.GLOBAL:
				if (m_iRow == 0)
					m_iTimeout = m_iDraft;
				else
				{
					m_iLightTime = m_iDraft;
					m_fDark = Now() + m_iLightTime;
				}
				break;
			case GRAY_EJEMPage.SCAN:
				m_iPlan = m_iDraft;
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Enter()
	{
		if (m_bEditing)
		{
			Confirm();
			return;
		}
		int n = m_iRow;
		switch (m_Page)
		{
			case GRAY_EJEMPage.HOME:
				SetPage(GRAY_EJEMPage.FREQUENCY);
				break;
			case GRAY_EJEMPage.GROUP:
				m_Set.Select(m_Set.Available(m_iGroup, m_iPosition));
				SetPage(GRAY_EJEMPage.HOME);
				break;
			case GRAY_EJEMPage.MAIN:
				if (n == 2)
					SetPage(GRAY_EJEMPage.PROGRAM);
				else if (n == 3)
					SetPage(GRAY_EJEMPage.STATUS);
				else if (n == 4)
					SetPage(GRAY_EJEMPage.MAINTENANCE);
				else
					Unavailable(m_aLines[n]);
				break;
			case GRAY_EJEMPage.PROGRAM:
				if (n == 0)
					SetPage(GRAY_EJEMPage.GLOBAL);
				else if (n == 1)
					SetPage(GRAY_EJEMPage.CHANNEL);
				else if (n == 3)
					SetPage(GRAY_EJEMPage.BANK);
				else
					Unavailable("EMERGENCY");
				break;
			case GRAY_EJEMPage.DISPLAY:
				if (n == 0)
					BeginEdit(m_iBrightness);
				else
					BeginEdit(m_iContrast);
				break;
			case GRAY_EJEMPage.GLOBAL:
				if (n == 6)
					SetPage(GRAY_EJEMPage.DISPLAY);
				else if (n == 0)
					BeginEdit(m_iTimeout);
				else if (n == 1)
					BeginEdit(m_iLightTime);
				else if (n == 4)
				{
					m_bSide = !m_bSide;
					if (!m_bSide && m_Set.AudioPath() == GRAY_ERadioOutput.HEADSET)
						m_Set.SetAudioPath(GRAY_ERadioOutput.RADIO);
				}
				else
					Unavailable(m_aLines[n]);
				break;
			case GRAY_EJEMPage.BANK:
				if (n == 0)
					BeginEdit(0, m_Set.GroupName(m_iGroup));
				else if (n == 1)
					BeginEdit(m_iGroup);
				else if (n == 2)
					BeginEdit(Math.Max(0, m_iMap));
				else
				{
					int slot = m_iGroup * 16 + m_iPosition;
					if (m_Set.Assignment(slot) < 0)
						m_Set.Assign(slot, Math.Max(0, m_iMap));
					else
						m_Set.Assign(slot, -1);
				}
				break;
			case GRAY_EJEMPage.CHANNEL:
				if (n == 0)
					BeginEdit(m_iChannel);
				else if (n == 1)
					BeginEdit(0, m_Set.ChannelName(m_iChannel));
				else if (n == 2)
					BeginEdit(PowerIndex());
				else
					SetPage(GRAY_EJEMPage.BASIC);
				break;
			case GRAY_EJEMPage.BASIC:
				if (n < 2)
					BeginEdit(m_Set.Frequency(m_iChannel));
				else if (n == 3)
					SetPage(GRAY_EJEMPage.ADVANCED);
				else
					Unavailable("CTCSS");
				break;
			case GRAY_EJEMPage.ADVANCED:
				if (n == 3)
					BeginEdit(m_Set.ChannelSquelch(m_iChannel));
				else
					Unavailable(m_aLines[n]);
				break;
			case GRAY_EJEMPage.MODE:
				if (n == 0)
					BeginEdit(Math.Max(m_Set.AudioPath(), 0));
				else
					Unavailable(m_aLines[n]);
				break;
			case GRAY_EJEMPage.STATUS:
				if (n == 2)
					SetPage(GRAY_EJEMPage.CLOCK);
				else
					Unavailable(m_aLines[n]);
				break;
			case GRAY_EJEMPage.MAINTENANCE:
				SetPage(GRAY_EJEMPage.SELF_TEST + n);
				break;
			case GRAY_EJEMPage.SCAN:
				if (n < 2)
					ToggleScan(n + 1);
				else if (n == 2)
					BeginEdit(m_iPlan);
				else
					SetPage(GRAY_EJEMPage.PLAN, m_Set.Selected() % 16);
				break;
			case GRAY_EJEMPage.PLAN:
				if (m_aPlan[m_iPlan] == (1 << n))
					Notify("KEEP ONE CHANNEL");
				else
					m_aPlan[m_iPlan] = m_aPlan[m_iPlan] ^ (1 << n);
				break;
			default:
				Back();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Arrow(int step, bool alt)
	{
		if (m_bEditing)
		{
			Adjust(step, alt);
			return;
		}
		if (m_Page == GRAY_EJEMPage.GROUP)
		{
			m_iGroup = Wrap(m_iGroup + step, 16);
			return;
		}
		if (m_Page == GRAY_EJEMPage.HOME || m_Page == GRAY_EJEMPage.FREQUENCY)
		{
			if (alt)
				SwitchChannel(step);
			else
				Volume(step);
			return;
		}
		if (m_aLines.Count() > 0 && Selectable())
			m_iRow = Wrap(m_iRow - step, m_aLines.Count());
	}

	//------------------------------------------------------------------------------------------------
	protected void SwitchChannel(int step)
	{
		if (m_Page == GRAY_EJEMPage.BANK)
		{
			m_bEditing = false;
			m_iPosition = Wrap(m_iPosition + step, 16);
			m_iMap = m_Set.Mapped(m_iGroup * 16 + m_iPosition);
			return;
		}

		StopScan();
		if (ProgrammingChannel())
			m_bEditing = false;
		else
			SetPage(GRAY_EJEMPage.HOME);
		m_Set.Step(step);
	}

	//------------------------------------------------------------------------------------------------
	protected bool ProgrammingChannel()
	{
		return m_Page == GRAY_EJEMPage.CHANNEL || m_Page == GRAY_EJEMPage.BASIC || m_Page == GRAY_EJEMPage.ADVANCED;
	}

	//------------------------------------------------------------------------------------------------
	protected void Volume(int step)
	{
		if (!Powered())
		{
			if (step < 0)
				return;
			m_Set.RadioToggle();
			SetPage(GRAY_EJEMPage.HOME);
			if (Level() > 0)
				return;
		}
		else if (step < 0 && (Level() == 0 || !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME)))
		{
			CancelHold();
			StopScan();
			m_bLit = false;
			m_Set.RadioToggle();
			SetPage(GRAY_EJEMPage.HOME);
			return;
		}
		if (m_Mixer)
			m_Mixer.AdjustFrequency(m_Dial, step, false, false);
		Notify(Tables().NOTICES[VOLUME_NOTICE]);
	}

	//------------------------------------------------------------------------------------------------
	int ScannedChannel(int khz)
	{
		if (m_iScan && khz == m_iScanKHz)
			return m_iScanChannel;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// Applies to the side key, native PTT and numbered transmitter shortcuts.
	bool PrepareTransmit()
	{
		if (!m_iScan)
			return true;
		if (!Powered())
			return false;
		if (m_Dial.GetFrequency() != m_iScanKHz)
		{
			m_iScan = 0;
			return true;
		}
		if (Transmitting())
			return m_Dial.GetFrequency() == m_iHomeKHz;
		StopScan();
		return m_Dial.GetFrequency() == m_iHomeKHz;
	}

	//------------------------------------------------------------------------------------------------
	protected void StopScan()
	{
		if (!m_iScan)
			return;
		if (m_Dial && m_Dial.GetRadio() && m_Dial.GetFrequency() == m_iScanKHz && !Transmitting())
			m_Dial.SetFrequency(m_iHomeKHz);
		m_iScan = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void ToggleScan(int mode)
	{
		SetPage(GRAY_EJEMPage.HOME);
		if (m_iScan || Transmitting())
		{
			StopScan();
			return;
		}
		m_iScan = mode;
		m_iHomeKHz = m_Dial.GetFrequency();
		m_iScanKHz = m_iHomeKHz;
		m_iScanChannel = m_Set.LiveChannel(m_iHomeKHz);
		m_iScanPos = m_Set.Selected() % 16;
		m_iPrior = m_iScanPos;
		m_bRevisit = false;
		m_fStep = Now() + 0.9;
	}

	//------------------------------------------------------------------------------------------------
	protected void Scan(float now)
	{
		if (Transmitting() || Receiving())
		{
			m_fStep = now + 2;
			return;
		}
		if (now < m_fStep)
			return;
		// An external tune supersedes the plan. Do not overwrite it on exit.
		if (m_Dial.GetFrequency() != m_iScanKHz)
		{
			m_iScan = 0;
			return;
		}
		int position = m_iPrior;
		if (!m_bRevisit)
		{
			int bank = m_Set.Selected() - m_Set.Selected() % 16;
			int i;
			for (i = 1; i <= 16; i++)
			{
				position = (m_iScanPos + i) % 16;
				if ((m_aPlan[m_iPlan] & (1 << position)) && m_Set.Assignment(bank + position) >= 0)
					break;
			}
			if (i > 16)
			{
				StopScan();
				Notify("EMPTY PLAN");
				return;
			}
			m_iScanPos = position;
		}
		m_bRevisit = m_iScan == 2 && !m_bRevisit;
		int slot = (m_Set.Selected() / 16) * 16 + position;
		m_iScanChannel = m_Set.Assignment(slot);
		m_iScanKHz = m_Set.Frequency(m_iScanChannel);
		if (m_iScanKHz != m_Dial.GetFrequency())
			m_Dial.SetFrequency(m_iScanKHz);
		m_fStep = now + 0.9;
	}

	//------------------------------------------------------------------------------------------------
	protected void CancelHold()
	{
		if (m_fPTT > 0 && m_VON)
			m_VON.GRAY_PanelPTT(m_Dial, false);
		m_fPTT = 0;
		m_fSQL = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Key(int id)
	{
		if (id == GRAY_E148Key.ALT)
		{
			m_bAlt = !m_bAlt;
			return;
		}
		bool alt = m_bAlt;
		m_bAlt = false;
		if (id == GRAY_E148Key.ESC && alt)
		{
			m_bLocked = !m_bLocked;
			if (m_bLocked)
				Notify("KEYPAD LOCKED");
			else
				Notify("UNLOCKED");
			return;
		}
		if (m_bLocked && id <= GRAY_E148Key.ALT)
		{
			Notify("ALT ESC UNLOCK");
			return;
		}
		switch (id)
		{
			case GRAY_E148Key.MODE:
				StopScan();
				if (alt)
					SetPage(GRAY_EJEMPage.MAIN);
				else
					SetPage(GRAY_EJEMPage.MODE);
				break;
			case GRAY_E148Key.GROUP:
				if (alt && m_iScan)
				{
					StopScan();
					break;
				}
				StopScan();
				if (alt)
					SetPage(GRAY_EJEMPage.SCAN);
				else
					SetPage(GRAY_EJEMPage.GROUP);
				break;
			case GRAY_E148Key.ESC:
				Back();
				break;
			case GRAY_E148Key.DOWN:
				Arrow(-1, alt);
				break;
			case GRAY_E148Key.UP:
				Arrow(1, alt);
				break;
			case GRAY_E148Key.ENTER:
				if (alt)
					Light();
				else
					Enter();
				break;
			case GRAY_E148Key.F1:
				Light();
				break;
			case GRAY_E148Key.F2:
				ToggleScan(1);
				break;
			case GRAY_E148Key.PTT:
				if (m_VON)
				{
					m_VON.GRAY_PanelPTT(m_Dial, true);
					m_fPTT = Now();
				}
				break;
			case GRAY_E148Key.SQUELCH:
				m_fSQL = Now();
				m_bSQLHold = false;
				break;
			case GRAY_E148Key.LOCK:
				Notify("NO KEY MATERIAL");
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Input(int id, GRAY_EPanelEvent phase, int delta)
	{
		if (m_bViewing)
			return;
		if (phase == GRAY_EPanelEvent.TURN)
			m_bAlt = false;
		if (phase == GRAY_EPanelEvent.TURN && id == GRAY_E148Key.VOLUME)
			Volume(delta);
		else if (!Powered())
			return;
		else if (phase == GRAY_EPanelEvent.TURN)
		{
			if (id == GRAY_E148Key.SELECTOR)
				SwitchChannel(delta);
		}
		else if (phase == GRAY_EPanelEvent.PRESS)
			Key(id);
		else if (id == GRAY_E148Key.PTT)
			CancelHold();
		else if (id == GRAY_E148Key.SQUELCH)
		{
			if (phase == GRAY_EPanelEvent.RELEASE && !m_bSQLHold)
				m_Set.ToggleMonitor();
			m_fSQL = 0;
		}
		if (m_bLit)
			m_fDark = Now() + m_iLightTime;
		Draw();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Selectable()
	{
		switch (m_Page)
		{
			case GRAY_EJEMPage.HOME:
			case GRAY_EJEMPage.FREQUENCY:
			case GRAY_EJEMPage.GROUP:
			case GRAY_EJEMPage.CLOCK:
			case GRAY_EJEMPage.SELF_TEST:
			case GRAY_EJEMPage.ELAPSED:
			case GRAY_EJEMPage.OPTIONS:
			case GRAY_EJEMPage.UNAVAILABLE:
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected string Clock(int seconds)
	{
		int hours = seconds / 3600;
		int minutes = (seconds / 60) % 60;
		return hours.ToString(2) + ":" + minutes.ToString(2) + ":" + (seconds % 60).ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	protected string TimeLimit(int seconds)
	{
		if (!seconds)
			return " INF";
		return seconds.ToString(3) + "S";
	}

	//------------------------------------------------------------------------------------------------
	protected int Value(int row, int saved)
	{
		if (m_bEditing && m_iRow == row)
			return m_iDraft;
		return saved;
	}

	//------------------------------------------------------------------------------------------------
	protected void Four(string a, string b, string c = "", string d = "")
	{
		m_aLines.Insert(a);
		m_aLines.Insert(b);
		m_aLines.Insert(c);
		m_aLines.Insert(d);
	}

	//------------------------------------------------------------------------------------------------
	protected void Home()
	{
		int slot = m_Set.Selected();
		int khz = m_Dial.GetFrequency();
		string label = m_Set.LiveLabel(khz);
		if (m_bViewing && m_iViewChannel >= 0)
			label = m_Set.ChannelName(m_iViewChannel);
		string alert;
		int activity = Activity();
		if (activity == 1)
			alert = "TX  " + Watts(DisplayPower());
		else if (activity == 2)
			alert = "SCAN";
		else if (activity == 3)
			alert = "PRI SCAN";
		else if (activity == 4)
			alert = "RX";
		if (m_Set.AntennaMotion() < 0)
			alert = "ANTENNA OUT";
		else if (m_Set.AntennaMotion() > 0)
			alert = "ANTENNA IN";
		else if (!m_Set.HasAntenna())
			alert = "NO ANTENNA";

		Four(m_Set.GroupName(slot / 16), label, alert, "PT     FM");
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildLines()
	{
		m_aLines.Clear();
		string name;
		int khz;
		switch (m_Page)
		{
			case GRAY_EJEMPage.HOME:
				Home();
				break;
			case GRAY_EJEMPage.FREQUENCY:
				khz = m_Dial.GetFrequency();
				Four("RX=" + MHz(khz) + "00", "TX=" + MHz(khz) + "00", "R=OFF  T=OFF", "FM  25K   PT");
				break;
			case GRAY_EJEMPage.MODE:
			{
				string path = "INTERNAL";
				int selected = Value(0, AudioPath());
				if (selected == GRAY_ERadioOutput.HANDSET)
					path = "TOP";
				if (selected == GRAY_ERadioOutput.HEADSET)
					path = "SIDE";
				Four("AUDIO " + path, "BEACON  OFF", "TRAFFIC VOICE", "CLONING OFF");
				m_aLines.Insert("TX SA   OFF");
				m_aLines.Insert("RX SA   OFF");
				m_aLines.Insert("SW UPDTE OFF");
				break;
			}
			case GRAY_EJEMPage.MAIN:
				Four("ZEROIZE", "KEY FILL", "PROGRAM", "STATUS");
				m_aLines.Insert("MAINTENANCE");
				break;
			case GRAY_EJEMPage.PROGRAM:
				Four("GLOBAL", "CHANNEL", "EMERGENCY", "GROUP");
				break;
			case GRAY_EJEMPage.DISPLAY:
				m_aLines.Insert("BRIGHTNESS " + Value(0, m_iBrightness).ToString());
				m_aLines.Insert("CONTRAST   " + Value(1, m_iContrast).ToString());
				break;
			case GRAY_EJEMPage.GLOBAL:
				Four("TX TIMEOUT " + TimeLimit(Value(0, m_iTimeout)), "BL TIMEOUT " + TimeLimit(Value(1, m_iLightTime)), "SET CLOCK", "MIC LEVEL");
				if (m_bSide)
					m_aLines.Insert("SIDE CONN  ON");
				else
					m_aLines.Insert("SIDE CONN  OFF");
				m_aLines.Insert("TONE VOLUME");
				m_aLines.Insert("SET DISPLAY");
				m_aLines.Insert("CHANGE PC PW");
				break;
			case GRAY_EJEMPage.CHANNEL:
				name = m_Set.ChannelName(m_iChannel);
				if (m_bEditing && m_iRow == 1)
					name = m_sDraft;
				Four("CH = " + (Value(0, m_iChannel) + 1).ToString(3) + "  PLAIN", "NAME " + name, "POWER " + Watts(Tables().POWERS[Value(2, PowerIndex())]), "MODE  BASIC    >");
				break;
			case GRAY_EJEMPage.BASIC:
				khz = m_Set.Frequency(m_iChannel);
				if (m_bEditing)
					khz = m_iDraft;
				Four("RX=" + MHz(khz) + "00", "TX=" + MHz(khz) + "00", "R=OFF  T=OFF", "FM  25K  PT    >");
				break;
			case GRAY_EJEMPage.ADVANCED:
				Four("RPTR    NONE", "FADE    OFF", "PHASE   OFF", "SQLCH   " + Value(3, m_Set.ChannelSquelch(m_iChannel)).ToString());
				break;
			case GRAY_EJEMPage.BANK:
			{
				name = m_Set.GroupName(m_iGroup);
				if (m_bEditing && !m_iRow)
					name = m_sDraft;
				string state = "ENABLED";
				if (m_Set.Assignment(m_iGroup * 16 + m_iPosition) < 0)
					state = "DISABLED";
				Four("NAME " + name, "GR = " + (1 + Value(1, m_iGroup)).ToString(2) + " SW = " + (1 + m_iPosition).ToString(2),
					"CH = " + (Value(2, Math.Max(0, m_iMap)) + 1).ToString(3), state);
				break;
			}
			case GRAY_EJEMPage.GROUP:
				Four("  GROUP SELECT", "  GR = " + (1 + m_iGroup).ToString(2), "  " + m_Set.GroupName(m_iGroup), "  ENT TO SET");
				break;
			case GRAY_EJEMPage.STATUS:
				Four("GPS TX", "GPS RX", "CLOCK", "KEY DATABASE");
				break;
			case GRAY_EJEMPage.MAINTENANCE:
				m_aLines.Insert("BIT");
				m_aLines.Insert("ELAPSED TIME");
				m_aLines.Insert("OPTIONS");
				break;
			case GRAY_EJEMPage.CLOCK:
			{
				ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
				TimeAndWeatherManagerEntity time = world.GetTimeAndWeatherManager();
				if (!time)
				{
					Four("CLOCK", "NO TIME SOURCE");
					break;
				}
				int h, m, s, year, month, day;
				time.GetHoursMinutesSeconds(h, m, s);
				time.GetDate(year, month, day);
				int days[12] = {0,31,59,90,120,151,181,212,243,273,304,334};
				int julian = day + days[Math.ClampInt(month - 1, 0, 11)];
				if (month > 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
					julian++;
				Four("     CLOCK", "    " + Clock(3600 * h + 60 * m + s), " JULIAN DAY " + julian.ToString(3), "   LOCAL TIME");
				break;
			}
			case GRAY_EJEMPage.SELF_TEST:
				if (Now() < m_fBIT)
					Four(" PERFORMING", "    TESTS...");
				else
				{
					string antenna = "ANT   OPEN";
					if (m_Set.HasAntenna())
						antenna = "ANT   CONNECTED";
					string tuning = "DIAL   INVALID";
					if (GRAY_FrequencyEntry.OnDial(m_Dial.GetFrequency(), m_Dial.GetMinFrequency(), m_Dial.GetMaxFrequency(), m_Dial.GetFrequencyResolution()))
						tuning = "DIAL   ON GRID";
					Four(tuning, "PWR    " + Watts(DisplayPower()), antenna, "  ESC TO EXIT");
				}
				break;
			case GRAY_EJEMPage.ELAPSED:
				Four("IN HAND TIME", "TX  " + Clock(m_fTransmit), "RX  " + Clock(m_fReceive), "SBY " + Clock(m_fStandby));
				break;
			case GRAY_EJEMPage.OPTIONS:
				Four("AN/PRC-148 JEM", "BASIC  FM 25K", "16 GRP 256 CH", "VOICE   PLAIN");
				break;
			case GRAY_EJEMPage.SCAN:
				Four("SCAN", "PRI", "SPLAN    SP" + Value(2, m_iPlan).ToString(), "CONFIG");
				break;
			case GRAY_EJEMPage.PLAN:
				for (int i; i < 16; i++)
				{
					string entry = "SP" + m_iPlan.ToString() + " SW " + (i + 1).ToString(2);
					if (m_aPlan[m_iPlan] & (1 << i))
						entry += " ON";
					else
						entry += " OFF";
					m_aLines.Insert(entry);
				}
				break;
			case GRAY_EJEMPage.UNAVAILABLE:
				Four(m_sFeature, "NOT AVAILABLE", "IN THIS SET", "ESC TO RETURN");
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw()
	{
		if (!m_LCD)
			return;
		m_fLastDraw = Now();
		if (!Powered())
		{
			m_LCD.Show("", "", "", "", false);
			return;
		}
		if (!m_bViewing && m_iLastSlot != m_Set.Selected())
		{
			m_iLastSlot = m_Set.Selected();
			if (ProgrammingChannel())
			{
				m_bEditing = false;
				m_iChannel = m_Set.Channel();
			}
		}
		if (!m_bViewing)
		{
			int knob = m_Set.Selected() % 16;
			if (m_Page == GRAY_EJEMPage.BANK)
				knob = m_iPosition;
			m_Set.AnimateDials(knob, Level());
		}

		BuildLines();
		if (m_iRow < m_iFirst)
			m_iFirst = m_iRow;
		if (m_iRow > m_iFirst + 3)
			m_iFirst = m_iRow - 3;
		string lines[4];
		for (int i; i < 4; i++)
		{
			if (m_aLines.IsIndexValid(m_iFirst + i))
				lines[i] = m_aLines[m_iFirst + i];
		}
		int selected = -1;
		int start = 0;
		int count = 16;
		if (Selectable())
			selected = m_iRow - m_iFirst;
		if (m_Page == GRAY_EJEMPage.GROUP)
			selected = 1;
		if (m_bEditing)
		{
			if (EditingName())
			{
				start = 5 + m_iDigit;
				count = 1;
			}
			else if (m_Page == GRAY_EJEMPage.BASIC)
			{
				start = 3 + m_iDigit;
				if (m_iDigit >= 3)
					start++;
				count = 1;
				if (m_iDigit == 4)
					count = 2;
			}
			else
			{
				start = lines[selected].LastIndexOf(" ") + 1;
				count = lines[selected].Length() - start;
				if (m_Page == GRAY_EJEMPage.CHANNEL && m_iRow == 0)
				{
					start = 5;
					count = 3;
				}
				if (m_Page == GRAY_EJEMPage.BANK && m_iRow == 1)
				{
					start = 5;
					count = 2;
				}
			}
		}

		if (m_bAlt)
			lines[3] = "       [ALT]";
		else if (m_fNotice > m_fLastDraw && !m_sNotice.IsEmpty())
		{
			lines[3] = m_sNotice;
			if (m_sNotice == Tables().NOTICES[VOLUME_NOTICE])
				lines[3] = lines[3] + " " + (Level() * 10).ToString() + "%";
		}
		if (m_Page == GRAY_EJEMPage.HOME)
		{
			int flags;
			if (m_bLocked)
				flags |= 1;
			if (AudioPath() == GRAY_ERadioOutput.HEADSET || AudioPath() == GRAY_ERadioOutput.HANDSET)
				flags |= 2;
			if (m_bSide)
				flags |= 4;
			if (Monitoring())
				flags |= 8;
			m_LCD.JEM(lines[0], lines[1], lines[2], lines[3], flags, m_bLit, m_iBrightness, m_iContrast);
			return;
		}
		bool preview = m_Page == GRAY_EJEMPage.DISPLAY;
		int contrast = m_iContrast;
		int brightness = m_iBrightness;
		if (preview)
		{
			brightness = Value(0, brightness);
			contrast = Value(1, contrast);
		}
		m_LCD.Show(lines[0], lines[1], lines[2], lines[3], m_bLit || preview, selected, start, count, !m_bEditing, brightness, contrast, m_iFirst > 0, m_aLines.Count() > m_iFirst + 4);
	}

	//------------------------------------------------------------------------------------------------
	void Tick(bool inspecting)
	{
		float now = Now();
		if (m_bViewing)
		{
			if (now - m_fLastDraw >= 0.12)
				Draw();
			return;
		}
		if (now - m_fLastUpdate < 0.1)
			return;
		float dt = now - m_fLastUpdate;
		m_fLastUpdate = now;
		bool power = Powered();
		if (power != m_bPower)
		{
			m_bPower = power;
			StopScan();
			CancelHold();
			m_bLit = false;
			SetPage(GRAY_EJEMPage.HOME);
			m_Set.AnimateDials(m_Set.Selected() % 16, Level());
			Draw();
		}
		if (!power)
			return;
		if (!inspecting)
		{
			CancelHold();
			StopScan();
			m_bAlt = false;
		}
		if (Transmitting())
			m_fTransmit += dt;
		else if (Receiving())
			m_fReceive += dt;
		else
			m_fStandby += dt;

		if (m_iScan)
			Scan(now);
		if (m_bLit && m_iLightTime && now >= m_fDark)
			m_bLit = false;
		if (m_fSQL && now >= m_fSQL + 1.3)
		{
			m_bSQLHold = true;
			m_fSQL = 0;
			StopScan();
			m_iChannel = m_Set.Channel();
			SetPage(GRAY_EJEMPage.ADVANCED, 3);
			BeginEdit(m_Set.ChannelSquelch(m_iChannel));
		}
		if (now - m_fLastDraw >= 0.12)
			Draw();
	}
}

//! Build the shared lookup tables once outside the Game module static initializer.
class GRAY_JEMConsoleTables
{
	int POWERS[5] = {100, 500, 1000, 3000, 5000};
	int DECADE[5] = {100000, 10000, 1000, 100, 25};
	// Number of cursor positions in GRAY_EJEMPage order. Readouts have one resting position.
	int ROWS[21] = {1, 1, 7, 5, 4, 8, 2, 4, 4, 4, 1, 4, 4, 3, 1, 1, 1, 1, 4, 16, 1};
	string NOTICES[13] = {
		"", "INVALID NAME", "KEEP ONE CHANNEL", "EMPTY PLAN", "KEYPAD LOCKED", "UNLOCKED",
		"ALT ESC UNLOCK", "NO KEY MATERIAL", "TX TIMEOUT", "NO POUCH SPACE", "NO SPARE WHIP", "NOT CHANGED", "VOLUME"
	};
}

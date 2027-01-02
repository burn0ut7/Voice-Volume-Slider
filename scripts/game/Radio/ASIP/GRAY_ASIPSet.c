//! RT-1523E/F. TM 11-5820-890-10-8 §§5.3, 5.4c–d, 5.7b. One set of memories
//! per radio. A single radio in a truck can have several operators at once.
enum GRAY_EASIPFunction
{
	STBY,
	TST,
	LD,
	SQ_ON,
	SQ_OFF,
	RXMT,
	REM,
	Z,
	OFF
}

enum GRAY_EASIPKey
{
	LOAD,
	CMSC,
	RCU,
	SYNC,
	DATA,
	GPS,
	SA,
	CHG,
	CID,
	LOUT,
	FREQ,
	OFST,
	TIME,
	MENU,
	STO,
	BATT,
	SELECTOR,
	BEND,
	SOCKET,
	BREAKER,
	LOCAL,
	CHANNEL,
	POWER,
	DOCK,
	LIFT,
	LS_POWER,
	LS_VOLUME,
	HANDSET_PTT,
	LEVEL
}

enum GRAY_EASIPPage
{
	BLANK,
	VOL,
	CHAN,
	PWR,
	MODE,
	CMSC,
	FREQ,
	ENTRY,
	OFST,
	LIGHT,
	DATE,
	HOURS,
	SECONDS,
	DAY_ENTRY,
	CLOCK_ENTRY,
	BATT,
	MARK,
	DATA,
	RCU,
	SA,
	CID,
	NOTICE
}

class GRAY_ASIPSet
{
	static const int MIN_KHZ = 30000;
	static const int MAX_KHZ = 87975;
	static const int STEP_KHZ = 25;
	static const int OFFSET_KHZ = 5;
	static const int EMPTY = 1 << 21;
	static const int MODE_SHIFT = 22;
	static const int SECURITY_SHIFT = 24;
	static const int STORE_EDGE = 1 << 26;
	static const int LIFTED = 1 << 27;
	static const float PULL_METRES = 0.0023;
	static const int DISPLAY_MS = 7000;
	static const int ERASE_MS = 5000;
	static const int CUE = 7;
	static const int EXTERNAL_CONTROL = 2;
	static const int MAN = 0;
	static const int MEMORIES = 8;
	static const int DAY_SECONDS = 86400;
	static const int SYNC_PERIOD = 8640000; // Two decimal digits of day number.
	static const int UNSYNCED = -1;

	// The short-range MX-12275 is a power supply. PA requires the separate AM-7238.
	protected static ref GRAY_ASIPSetTables s_Tables;

	//------------------------------------------------------------------------------------------------
	protected static GRAY_ASIPSetTables Tables()
	{
		if (!s_Tables)
			s_Tables = new GRAY_ASIPSetTables();

		return s_Tables;
	}

	protected int m_aFrequency[8];
	protected int m_aOffset[8];
	protected int m_iChannel = 1;
	protected int m_iOutput;
	protected int m_iMode;
	protected int m_iSecurity;
	protected int m_iRole;
	protected bool m_bStore;
	protected int m_iData;
	protected int m_iLevel = 5;
	protected int m_iLight;
	protected int m_iClockShift;
	protected int m_iFunction = GRAY_EASIPFunction.SQ_ON;
	protected int m_iPage;
	protected string m_sDigits;
	protected string m_sNotice;
	protected float m_fExpiry;
	protected bool m_bMounted;
	protected bool m_bAmplifier;
	protected bool m_bBreaker = true;
	protected bool m_bRemote;
	protected bool m_bSpeakerOn;
	protected bool m_bBent;
	protected bool m_bLifted;
	protected float m_fEraseAt;
	protected ref GRAY_ASIPFuel m_Fuel;

	// issued: a mission-ready SC/PT set. A cleared instrument instead boots into
	// the operator manual's FH/CT defaults, with no usable fill or derived keys.
	void Issue(int carrier, int mw, bool on, array<int> presets = null)
	{
		if (Valid(carrier))
			m_aFrequency[1] = carrier;
		if (presets)
		{
			for (int i; i < Math.Min(MEMORIES, presets.Count()); i++)
			{
				if (Valid(presets[i]))
					m_aFrequency[i] = presets[i];
			}
		}
		for (int p; p <= 2; p++)
		{
			if (Tables().OUTPUT_MW[p] == mw)
				m_iOutput = p;
		}
		if (!on)
			m_iFunction = GRAY_EASIPFunction.STBY;
	}

	static bool Valid(int khz)
	{
		return khz >= MIN_KHZ && khz <= MAX_KHZ && (khz % STEP_KHZ) == 0;
	}

	static int DialStep(int khz)
	{
		return Math.ClampInt(Math.Round(khz * 1.0 / STEP_KHZ) * STEP_KHZ, MIN_KHZ, MAX_KHZ);
	}

	// The manual, six numbered channels and cue have separate base channels and offsets.
	int Frequency()
	{
		if (!m_aFrequency[m_iChannel])
			return 0;
		return m_aFrequency[m_iChannel] + Tables().SHIFTS[m_aOffset[m_iChannel]];
	}

	int Milliwatts()
	{
		return Tables().OUTPUT_MW[m_iOutput];
	}

	bool Whisper()
	{
		return m_iLevel == 0;
	}

	int Channel()
	{
		return m_iChannel;
	}

	int Function()
	{
		return m_iFunction;
	}

	bool Bent()
	{
		return m_bBent;
	}

	bool Mounted()
	{
		return m_bMounted;
	}

	int Page()
	{
		return m_iPage;
	}

	int ClockShift()
	{
		return m_iClockShift;
	}

	float Expiry()
	{
		if (m_fEraseAt)
			return m_fEraseAt;
		return m_fExpiry;
	}

	void Install(bool rack, bool amplifier, float now)
	{
		Expire(now);
		bool restored = !Feed();
		m_bMounted = rack;
		m_bAmplifier = rack && amplifier;
		m_bBreaker = true;
		m_bRemote = false;
		m_bSpeakerOn = false;
		if (!m_bAmplifier && m_iOutput == 3)
			m_iOutput = 2;
		Blank();
		if (restored && m_iFunction == GRAY_EASIPFunction.Z)
		{
			SelectorTimer(now);
			Status();
			Wake(now);
		}
	}

	// The SARM LCL/RMT switch selects the source of switched power. It is
	// independent of the receiver's REM position and its RCU connector.
	bool Feed()
	{
		return m_bBreaker && (!m_bRemote || m_bSpeakerOn);
	}

	bool SpeakerOn()
	{
		return m_bMounted && m_bSpeakerOn;
	}

	bool Energized()
	{
		return Feed() && m_iFunction > GRAY_EASIPFunction.STBY && m_iFunction < GRAY_EASIPFunction.OFF;
	}

	bool InService()
	{
		if (!Energized() || m_iRole || m_iData || m_iMode || m_iSecurity || !Frequency())
			return false;
		return m_iFunction == GRAY_EASIPFunction.SQ_ON || m_iFunction == GRAY_EASIPFunction.SQ_OFF;
	}

	// One compact control word for all views. Power in mW and resolved kHz already
	// travel on the normal device paths. There is no list of memories on the wire.
	int Controls()
	{
		int flags = m_iFunction | (m_iChannel << 4) | (m_iLevel << 7) | (m_iLight << 11) | (m_iOutput << 14);
		if (m_bBent)
			flags |= 1 << 16;
		if (m_bMounted)
			flags |= 1 << 17;
		if (m_bBreaker)
			flags |= 1 << 18;
		if (m_bRemote)
			flags |= 1 << 19;
		if (!Frequency())
			flags |= EMPTY;
		flags |= (m_iMode << MODE_SHIFT) | (m_iSecurity << SECURITY_SHIFT);
		if (m_bStore)
			flags |= STORE_EDGE;
		if (m_bLifted)
			flags |= LIFTED;
		return flags;
	}

	//------------------------------------------------------------------------------------------------
	static string PowerName(int control)
	{
		return Tables().POWER[(control >> 14) & 3];
	}

	//------------------------------------------------------------------------------------------------
	static string ModeName(int control)
	{
		int mode = (control >> MODE_SHIFT) & 3;
		return Tables().MODES[Math.ClampInt(mode, 0, 2)];
	}

	//------------------------------------------------------------------------------------------------
	static string SecurityName(int control)
	{
		return Tables().SECURITY[(control >> SECURITY_SHIFT) & 3];
	}

	static string ChannelName(int channel)
	{
		if (channel == CUE)
			return "Q";
		if (channel == MAN)
			return "M";
		return channel.ToString();
	}

	protected void Blank()
	{
		m_iPage = GRAY_EASIPPage.BLANK;
		m_sDigits = "";
		m_fExpiry = 0;
	}

	protected void Notice(string label)
	{
		m_iPage = GRAY_EASIPPage.NOTICE;
		m_sNotice = label;
	}

	// A powered idle glass shows the current function without restarting a
	// timed entry, acknowledging a key or keeping the backlight energized.
	string RestingLabel()
	{
		if (!Energized())
			return "";
		if (m_iFunction == GRAY_EASIPFunction.REM)
			return "NO RCU";
		if (m_iFunction == GRAY_EASIPFunction.RXMT)
			return "NO CBL";
		if (m_iFunction == GRAY_EASIPFunction.TST)
			return "GOOD";
		if (m_iFunction == GRAY_EASIPFunction.Z)
		{
			if (m_fEraseAt)
				return "ZERO";
			return "GOOD";
		}
		if (m_iRole)
			return Tables().ROLES[m_iRole];
		if (m_iMode || m_iSecurity)
			return "NO FIL";
		if (m_iData)
			return "DATA";
		if (!Frequency())
			return "NOCALL";
		return Tables().FN[m_iFunction];
	}

	protected void Status()
	{
		if (!Energized())
			Blank();
		else if (m_iFunction == GRAY_EASIPFunction.TST)
			Notice("888888");
		else
			Notice(RestingLabel());
	}

	// The function switch has a separate hold time. Closing the display, docking
	// and a quick trip through Z must not erase the RT or restart a pending OFF.
	void Expire(float now)
	{
		if (m_fEraseAt && now >= m_fEraseAt)
		{
			m_fEraseAt = 0;
			for (int i; i < MEMORIES; i++)
			{
				m_aFrequency[i] = 0;
				m_aOffset[i] = 0;
			}
			m_iMode = 1;
			m_iSecurity = 1;
			m_iRole = 0;
			m_iLevel = 5;
			m_iChannel = 1;
			m_iOutput = 0;
			m_iData = 0;
			m_iLight = 0;
			if (m_iFunction == GRAY_EASIPFunction.OFF)
			{
				m_iClockShift = UNSYNCED;
				// Only the remaining-life estimate is lost. The physical cell
				// is not replaced. The operator can re-enter its last reading.
				if (m_Fuel)
					m_Fuel.Mark(GRAY_ASIPFuel.BARS);
				Blank();
				return;
			}
			Notice("GOOD");
			m_fExpiry = now + DISPLAY_MS;
			return;
		}
		if (!m_fExpiry || now < m_fExpiry)
			return;
		if (m_iFunction == GRAY_EASIPFunction.TST && m_sNotice == "888888")
		{
			Notice("GOOD");
			m_fExpiry = now + DISPLAY_MS;
			return;
		}
		Blank();
	}

	protected void Wake(float now)
	{
		m_fExpiry = now + DISPLAY_MS;
		if (!Energized())
			Blank();
		else if (m_iFunction == GRAY_EASIPFunction.TST)
			m_fExpiry = now + 1000;
	}

	protected void SelectorTimer(float now)
	{
		m_fEraseAt = 0;
		if (m_iFunction == GRAY_EASIPFunction.OFF || (m_iFunction == GRAY_EASIPFunction.Z && Feed()))
			m_fEraseAt = now + ERASE_MS;
	}

	void NativePower(bool on, float now)
	{
		Expire(now);
		m_fEraseAt = 0;
		if (on)
		{
			m_iFunction = GRAY_EASIPFunction.SQ_ON;
		}
		else
			m_iFunction = GRAY_EASIPFunction.STBY;
		Status();
		Wake(now);
	}

	bool NativeTune(int khz, float now)
	{
		if (!Energized() || m_iMode || m_iSecurity || m_iRole || m_iData || (m_iFunction != GRAY_EASIPFunction.LD && !InService()))
			return false;
		if (khz < MIN_KHZ || khz > MAX_KHZ)
			return false;
		m_aFrequency[m_iChannel] = DialStep(khz);
		m_aOffset[m_iChannel] = 0;
		m_iPage = GRAY_EASIPPage.FREQ;
		Wake(now);
		return true;
	}

	protected void CyclePower(int step)
	{
		int steps = 3;
		if (m_bAmplifier)
			steps = 4;
		m_iOutput = (m_iOutput + step + steps) % steps;
		m_iPage = GRAY_EASIPPage.PWR;
	}

	protected void CycleOffset()
	{
		for (int i; i < 5; i++)
		{
			m_aOffset[m_iChannel] = (m_aOffset[m_iChannel] + 1) % 5;
			if (Frequency() >= MIN_KHZ && Frequency() <= MAX_KHZ)
				return;
		}
	}

	protected void Menu()
	{
		if (m_iPage == GRAY_EASIPPage.FREQ && m_iFunction == GRAY_EASIPFunction.LD && !m_iMode && !m_iSecurity)
		{
			m_iPage = GRAY_EASIPPage.ENTRY;
			m_sDigits = "";
		}
		else if (m_iPage >= GRAY_EASIPPage.VOL && m_iPage < GRAY_EASIPPage.CMSC)
			m_iPage++;
		else
			m_iPage = GRAY_EASIPPage.VOL;
	}

	protected void Change()
	{
		switch (m_iPage)
		{
			case GRAY_EASIPPage.PWR:
				CyclePower(1);
				return;
			case GRAY_EASIPPage.MODE:
				// Enhanced modes require a hopset. This voice set has no fill device.
				m_iMode = (m_iMode + 1) % 3;
				return;
			case GRAY_EASIPPage.CMSC:
				m_iSecurity = (m_iSecurity + 1) % 4;
				return;
			case GRAY_EASIPPage.FREQ:
				if (m_iFunction != GRAY_EASIPFunction.SQ_ON)
					return;
				m_iPage = GRAY_EASIPPage.LIGHT;
				m_iLight = (m_iLight + 1) % 5;
				return;
			case GRAY_EASIPPage.LIGHT:
				m_iLight = (m_iLight + 1) % 5;
				return;
			case GRAY_EASIPPage.OFST:
				CycleOffset();
				return;
			case GRAY_EASIPPage.DATA:
				m_iData = (m_iData + 1) % 14;
				return;
			case GRAY_EASIPPage.RCU:
				// TM 5-14. This set has no external controller or local data cable.
				// Keep the front RCU selector reachable so the operator can return to RT.
				m_iRole = (m_iRole + 1) % 4;
				return;
			case GRAY_EASIPPage.SA:
				// A set without a CID cannot enable position reporting.
				m_iPage = GRAY_EASIPPage.CID;
				return;
		}
	}

	// TM 11-5820-890-10-8 Figure 4-11. Two digits of Julian day or
	// four digits of time. STO sets the seconds to zero on the latter.
	protected void ClockKey(int key)
	{
		bool date = m_iPage == GRAY_EASIPPage.DAY_ENTRY;
		int length = 4;
		if (date)
			length = 2;
		if (key <= 9)
		{
			if (m_sDigits.Length() < length)
				m_sDigits += key.ToString();
			return;
		}
		if (key == GRAY_EASIPKey.MENU)
		{
			m_sDigits = "";
			return;
		}
		if (key == GRAY_EASIPKey.TIME)
		{
			m_iPage = GRAY_EASIPPage.DATE;
			return;
		}
		if (key != GRAY_EASIPKey.STO)
			return;
		int stamp = ScenarioSeconds();
		if (m_sDigits.Length() != length || stamp < 0)
		{
			Notice("ERROR");
			return;
		}
		int current;
		if (m_iClockShift != UNSYNCED)
			current = (stamp + m_iClockShift) % SYNC_PERIOD;
		int desired;
		if (date)
		{
			desired = m_sDigits.ToInt() * DAY_SECONDS + (current % DAY_SECONDS);
			m_iPage = GRAY_EASIPPage.DATE;
		}
		else
		{
			int hour = m_sDigits.Substring(0, 2).ToInt();
			int minute = m_sDigits.Substring(2, 2).ToInt();
			if (hour > 23 || minute > 59)
			{
				Notice("ERROR");
				return;
			}
			desired = current - (current % DAY_SECONDS) + hour * 3600 + minute * 60;
			m_iPage = GRAY_EASIPPage.HOURS;
		}
		m_iClockShift = (SYNC_PERIOD + desired - stamp) % SYNC_PERIOD;
		m_sDigits = "";
		m_bStore = !m_bStore;
	}

	protected void Key(int key)
	{
		if (m_iPage == GRAY_EASIPPage.DAY_ENTRY || m_iPage == GRAY_EASIPPage.CLOCK_ENTRY)
		{
			ClockKey(key);
			return;
		}
		if (key == GRAY_EASIPKey.MENU && m_iFunction == GRAY_EASIPFunction.LD && (m_iPage == GRAY_EASIPPage.DATE || m_iPage == GRAY_EASIPPage.HOURS))
		{
			if (m_iPage == GRAY_EASIPPage.DATE)
				m_iPage = GRAY_EASIPPage.DAY_ENTRY;
			else
				m_iPage = GRAY_EASIPPage.CLOCK_ENTRY;
			m_sDigits = "";
			return;
		}
		if (m_iPage == GRAY_EASIPPage.BATT && m_iFunction == GRAY_EASIPFunction.LD && m_Fuel && !m_bMounted && key == GRAY_EASIPKey.MENU)
		{
			m_iPage = GRAY_EASIPPage.MARK;
			m_sDigits = "";
			return;
		}
		if (m_iPage == GRAY_EASIPPage.MARK)
		{
			if (key <= GRAY_ASIPFuel.BARS)
				m_sDigits = key.ToString();
			else if (key == GRAY_EASIPKey.STO && !m_sDigits.IsEmpty())
			{
				m_Fuel.Mark(m_sDigits.ToInt());
				m_bStore = !m_bStore;
				m_iPage = GRAY_EASIPPage.BATT;
			}
			else if (key == GRAY_EASIPKey.MENU)
				m_sDigits = "";
			else if (key == GRAY_EASIPKey.BATT)
				m_iPage = GRAY_EASIPPage.BATT;
			else
				Notice("ERROR");
			return;
		}
		if (m_iPage == GRAY_EASIPPage.ENTRY)
		{
			if (key == GRAY_EASIPKey.STO)
			{
				int wanted = m_sDigits.ToInt();
				if (m_sDigits.Length() == 5 && Valid(wanted))
				{
					m_aFrequency[m_iChannel] = wanted;
					m_aOffset[m_iChannel] = 0;
					m_bStore = !m_bStore;
					m_iPage = GRAY_EASIPPage.FREQ;
				}
				else
					Notice("ERROR");
			}
			else if (key == GRAY_EASIPKey.MENU)
				m_sDigits = "";
			else if (key <= 9 && m_sDigits.Length() < 5)
				m_sDigits += key.ToString();
			else if (key == GRAY_EASIPKey.FREQ)
				m_iPage = GRAY_EASIPPage.FREQ;
			return;
		}
		if (key == GRAY_EASIPKey.MENU && m_iPage == GRAY_EASIPPage.CID && m_iFunction == GRAY_EASIPFunction.LD)
		{
			Notice("NO CID");
			return;
		}
		if (key == GRAY_EASIPKey.MENU)
		{
			Menu();
			return;
		}
		if (key <= 9 && m_iPage == GRAY_EASIPPage.VOL)
		{
			m_iLevel = key;
			return;
		}
		if (key <= 9 && m_iPage == GRAY_EASIPPage.CHAN)
		{
			if (key <= CUE)
				m_iChannel = key;
			else
				Notice("ERROR");
			return;
		}
		switch (key)
		{
			case GRAY_EASIPKey.FREQ:
				if (m_iMode)
					Notice("NO FIL");
				else
					m_iPage = GRAY_EASIPPage.FREQ;
				return;
			case GRAY_EASIPKey.OFST:
				if (!m_iMode && m_iPage == GRAY_EASIPPage.FREQ && m_iFunction == GRAY_EASIPFunction.SQ_ON && Frequency())
					m_iPage = GRAY_EASIPPage.OFST;
				else
					Notice("NO ERF");
				return;
			case GRAY_EASIPKey.CHG:
				Change();
				return;
			case GRAY_EASIPKey.TIME:
				if (m_iPage == GRAY_EASIPPage.DATE || m_iPage == GRAY_EASIPPage.HOURS)
					m_iPage++;
				else
					m_iPage = GRAY_EASIPPage.DATE;
				return;
			case GRAY_EASIPKey.BATT:
				m_iPage = GRAY_EASIPPage.BATT;
				return;
			case GRAY_EASIPKey.DATA:
				m_iPage = GRAY_EASIPPage.DATA;
				return;
			case GRAY_EASIPKey.CMSC:
				Notice("NO KEY");
				return;
			case GRAY_EASIPKey.RCU:
				m_iPage = GRAY_EASIPPage.RCU;
				return;
			case GRAY_EASIPKey.GPS:
				Notice("NO GPS");
				return;
			case GRAY_EASIPKey.SA:
				m_iPage = GRAY_EASIPPage.SA;
				return;
			case GRAY_EASIPKey.CID:
				m_iPage = GRAY_EASIPPage.CID;
				return;
			case GRAY_EASIPKey.LOAD:
			case GRAY_EASIPKey.SYNC:
			case GRAY_EASIPKey.LOUT:
				Notice("NO FIL");
				return;
			case GRAY_EASIPKey.STO:
				Notice("ERROR");
				return;
		}
	}

	// The wheel and faceplate both act on the same switch and the same VFO.
	bool Press(int key, int step, float now)
	{
		if (key < 0 || (key > GRAY_EASIPKey.POWER && key != GRAY_EASIPKey.LS_POWER && key != GRAY_EASIPKey.LEVEL) || step < -1 || step > 1)
			return false;
		Expire(now);
		if (key == GRAY_EASIPKey.BEND)
		{
			if (m_bMounted)
				return false;
			m_bBent = !m_bBent;
			return true;
		}
		if (key == GRAY_EASIPKey.BREAKER || key == GRAY_EASIPKey.LOCAL || key == GRAY_EASIPKey.LS_POWER)
		{
			if (!m_bMounted || step)
				return false;
			bool powered = Feed();
			if (key == GRAY_EASIPKey.BREAKER)
				m_bBreaker = !m_bBreaker;
			else if (key == GRAY_EASIPKey.LOCAL)
				m_bRemote = !m_bRemote;
			else
				m_bSpeakerOn = !m_bSpeakerOn;
			if (powered == Feed())
				return true;
			if (m_iFunction == GRAY_EASIPFunction.Z)
				SelectorTimer(now);
			Status();
		}
		else if (key == GRAY_EASIPKey.SELECTOR)
		{
			int position = m_iFunction + step;
			if (!step || position > GRAY_EASIPFunction.OFF || position < GRAY_EASIPFunction.STBY)
				return false;
			m_iFunction = position;
			SelectorTimer(now);
			Status();
		}
		else if (!Energized() || m_iFunction == GRAY_EASIPFunction.TST || m_iFunction == GRAY_EASIPFunction.Z)
			return false;
		else if (m_iFunction == GRAY_EASIPFunction.REM || m_iFunction == GRAY_EASIPFunction.RXMT)
			Status();
		// External control locks the local panel. RCU and its CHG option
		// remain accessible after timeout so the operator can recover.
		else if (m_iRole == EXTERNAL_CONTROL && key != GRAY_EASIPKey.RCU && !(key == GRAY_EASIPKey.CHG && m_iPage == GRAY_EASIPPage.RCU))
			Status();
		else if (key == GRAY_EASIPKey.LEVEL && step)
		{
			// Zero selects WHSP, which changes mic sensitivity. Leave that
			// deliberate choice to the actual keypad.
			if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME) || (step < 0 && !m_iLevel))
				return false;
			m_iLevel = Math.ClampInt(m_iLevel + step, 1, 9);
			m_iPage = GRAY_EASIPPage.VOL;
		}
		else if (key == GRAY_EASIPKey.CHANNEL && step)
		{
			m_iChannel = (m_iChannel + step + MEMORIES) % MEMORIES;
			m_iPage = GRAY_EASIPPage.CHAN;
		}
		else if (key == GRAY_EASIPKey.POWER && step)
			CyclePower(step);
		else if (key <= GRAY_EASIPKey.BATT)
			Key(key);
		else
			return false;
		Wake(now);
		return true;
	}

	// The mission clock is the shared reference. Adjusting an individual set
	// changes only its offset. Peers render the running clock locally.
	static int ScenarioSeconds()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity clock = world.GetTimeAndWeatherManager();
		if (!clock)
			return UNSYNCED;
		int h, m, s;
		clock.GetHoursMinutesSeconds(h, m, s);
		int year, month, day;
		clock.GetDate(year, month, day);
		int days[12] = {0,31,59,90,120,151,181,212,243,273,304,334};
		int ordinal = day + days[Math.ClampInt(month - 1, 0, 11)];
		if (month > 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
			ordinal++;
		return ((ordinal % 100) * DAY_SECONDS + h * 3600 + m * 60 + s) % SYNC_PERIOD;
	}

	static string Time(int page, int shift)
	{
		int stamp = ScenarioSeconds();
		if (stamp < 0)
			return "NO CLK";
		int sync;
		if (shift != UNSYNCED)
			sync = (stamp + shift) % SYNC_PERIOD;
		int day = sync / DAY_SECONDS;
		if (page == GRAY_EASIPPage.DATE)
			return day.ToString(2);
		int hour = (sync / 3600) % 24;
		int minute = (sync / 60) % 60;
		int second = sync % 60;
		if (page == GRAY_EASIPPage.HOURS)
			return hour.ToString(2) + " " + minute.ToString(2);
		return minute.ToString(2) + " " + second.ToString(2);
	}

	string Display()
	{
		switch (m_iPage)
		{
			case GRAY_EASIPPage.VOL:
				if (!m_iLevel)
					return "WHSP";
				return "VOL " + m_iLevel.ToString();
			case GRAY_EASIPPage.CHAN:
				return "CHAN " + ChannelName(m_iChannel);
			case GRAY_EASIPPage.PWR:
				return "PWR " + Tables().POWER[m_iOutput];
			case GRAY_EASIPPage.MODE:
				return "MODE " + Tables().MODES[m_iMode];
			case GRAY_EASIPPage.CMSC:
				return "CMSC " + Tables().SECURITY[m_iSecurity];
			case GRAY_EASIPPage.FREQ:
				if (!Frequency())
					return "00000";
				return Frequency().ToString(5);
			case GRAY_EASIPPage.ENTRY:
				if (m_sDigits.Length() == 5)
					return m_sDigits;
				return m_sDigits + "_____".Substring(m_sDigits.Length(), 5 - m_sDigits.Length());
			case GRAY_EASIPPage.OFST:
				int offset = Tables().SHIFTS[m_aOffset[m_iChannel]];
				if (offset > 0)
					return "+" + offset.ToString(2);
				if (offset < 0)
					return "-" + Math.AbsInt(offset).ToString(2);
				return "00";
			case GRAY_EASIPPage.LIGHT:
				if (!m_iLight)
					return "LT OFF";
				return "LT " + m_iLight.ToString();
			case GRAY_EASIPPage.DATE:
			case GRAY_EASIPPage.HOURS:
			case GRAY_EASIPPage.SECONDS:
				return Time(m_iPage, m_iClockShift);
			case GRAY_EASIPPage.DAY_ENTRY:
				return m_sDigits + "__".Substring(m_sDigits.Length(), 2 - m_sDigits.Length());
			case GRAY_EASIPPage.CLOCK_ENTRY:
				string clockDigits = m_sDigits + "____".Substring(m_sDigits.Length(), 4 - m_sDigits.Length());
				return clockDigits.Substring(0, 2) + " " + clockDigits.Substring(2, 2);
			case GRAY_EASIPPage.BATT:
				if (m_bMounted)
					return "VEH";
				if (m_Fuel)
					return "BATT " + m_Fuel.Remaining().ToString();
				return "BATT";
			case GRAY_EASIPPage.MARK:
				if (m_sDigits.IsEmpty())
					return "BATT _";
				return "BATT " + m_sDigits;
			case GRAY_EASIPPage.DATA:
				return Tables().DATA[m_iData];
			case GRAY_EASIPPage.RCU:
				return Tables().ROLES[m_iRole];
			case GRAY_EASIPPage.SA:
				return "SA OFF";
			case GRAY_EASIPPage.CID:
				return "NO CID";
			case GRAY_EASIPPage.NOTICE:
				return m_sNotice;
		}
		return "";
	}
}

//! Build the shared lookup tables once outside the Game module static initializer.
class GRAY_ASIPSetTables
{
	int OUTPUT_MW[4] = {1, 100, 5000, 50000};
	string POWER[4] = {"LO", "M", "HI", "PA"};
	string MODES[3] = {"SC", "FH", "FHM"};
	string SECURITY[4] = {"PT", "CT", "TD", "RV"};
	string ROLES[4] = {"RT", "RCU", "EXT", "LDE"};
	int SHIFTS[5] = {0, 5, 10, -10, -5};
	string DATA[14] = {"OFF", "600", "1200", "2400", "4800", "16000", "1200N", "2400N", "4800N", "9600N", "AD1", "TF", "PCKT", "RS232"};
	string FN[9] = {"STBY", "TST", "LD", "SQ ON", "SQ OFF", "RXMT", "REM", "ZERO", "OFF"};
}

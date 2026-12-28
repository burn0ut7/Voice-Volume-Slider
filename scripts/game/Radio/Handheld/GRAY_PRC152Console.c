enum GRAY_E152Page
{
	HOME, DETAIL, LIGHT, MODE, OPTIONS, PROGRAM, SETTINGS, SYSTEM, WAVEFORM, VULOS, SCAN_LIST,
	RADIO_OPTIONS, VULOS_OPTIONS
}

enum GRAY_E152Field
{
	NONE, RECALL, NUMBER, FREQUENCY, NAME, POWER, SQL, BRIGHTNESS, CONTRAST, TIMER, RX_ONLY, AUDIO, TUNE
}

enum GRAY_E152Notice
{
	NONE, POUCH, SPARE, REJECTED, TIMEOUT, INVALID, GRID, FRONT, BLOCKED, UNSUPPORTED,
	LOCKED, UNLOCKED, INVALID_NAME, EMPTY_SCAN, MONITOR_ON, MONITOR_OFF, BUSY, NO_GPS
}

//! The operating unit owns drafts and the external display. The shared transceiver
//! remains the sole live frequency. A nearby copy only renders validated page state.
class GRAY_PRC152Console
{
	protected GRAY_PRC152Component m_Set;
	protected GRAY_PRC152LCD m_LCD;
	protected BaseTransceiver m_Dial;
	protected Gray_VoiceSlider m_Mixer;
	protected SCR_VONController m_VON;
	protected bool m_bViewing;
	protected int m_iPage;
	protected int m_iRow;
	protected int m_iField;
	protected int m_iChoice;
	protected string m_sText;
	protected int m_iCursor;
	protected int m_iProgram;
	protected bool m_bLocked;
	protected bool m_bLit;
	protected int m_iBrightness = 3;
	protected int m_iContrast = 3;
	protected int m_iTimeout;
	protected int m_iNotice;
	protected float m_fNotice;
	protected float m_fVolume;
	protected int m_iViewLevel;
	protected static const int SHOW_VOLUME = 32;
	protected static const int SHOW_METER = 64;
	protected float m_fMeterUntil;
	protected float m_fNext;
	protected int m_iLastKey = -1;
	protected int m_iTap;
	protected float m_fTap;
	protected bool m_bPTT;
	protected int m_iLastPosition;
	protected int m_iLastCipher;
	protected bool m_bScanning;
	protected bool m_bExternalTune;
	protected int m_iHomeKHz;
	protected int m_iDwellKHz;
	protected int m_iDwell = -1;
	protected float m_fDwell;
	protected int m_iViewStatus;
	protected int m_iViewChannel = -1;
	protected int m_iViewHomeKHz;
	protected int m_iViewAudio;
	protected bool m_bViewMonitor;
	protected ref array<string> m_aRows = {};

	// Row bounds are checked before restoring a page or indexing a list. The scan
	// editor draws a three-entry window of the 99 memories without building 99 rows.
	// HOME uses its row for the four operating screens, including during a hand-off.
	protected static const int ROWS[13] = {4, 1, 3, 4, 4, 3, 3, 3, 4, 7, 99, 2, 2};
	protected static const int POWERS[3] = {250, 2000, 5000};
	protected static const string LETTERS[10] = {" 0-", "ABC1", "DEF2", "GHI3", "JKL4", "MNO5", "PQR6", "STU7", "VWX8", "YZ9"};
	protected static const string NOTICES[18] = {
		"", "NO POUCH SPACE", "NO SPARE ANTENNA", "NOT CHANGED", "TX TIMEOUT",
		"ENTER 01-99", "CHECK FREQ AND STEP", "TURN SELECTOR TO F", "TRANSMIT INHIBITED",
		"NOT AVAILABLE", "LOCKED - CLR TO UNLOCK", "KEYPAD UNLOCKED", "NAME REQUIRED",
		"KEEP ONE SCAN PRESET", "MONITOR ON", "MONITOR OFF", "RADIO BUSY", "NO SPARE GPS ANTENNA"
	};

	//------------------------------------------------------------------------------------------------
	void GRAY_PRC152Console(GRAY_PRC152Component radio)
	{
		m_Set = radio;
	}

	//------------------------------------------------------------------------------------------------
	protected float Now()
	{
		return GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	void Open(GRAY_PRC152LCD lcd, bool viewing)
	{
		m_LCD = lcd;
		m_bViewing = viewing;
		m_Dial = m_Set.Dial();
		m_Mixer = null;
		m_VON = null;
		if (!viewing)
		{
			PlayerController holder = GetGame().GetPlayerController();
			if (holder)
			{
				m_Mixer = Gray_VoiceSlider.Cast(holder.FindComponent(Gray_VoiceSlider));
				m_VON = SCR_VONController.Cast(holder.FindComponent(SCR_VONController));
			}
		}
		m_iLastPosition = m_Set.FunctionPosition();
		m_iLastCipher = m_Set.CipherPosition();
		m_iProgram = m_Set.Channel();
		m_fVolume = 0;
		m_fMeterUntil = 0;
		m_bExternalTune = false;
		m_fNext = 0;
		Page(GRAY_E152Page.HOME);
		Draw();
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (!m_bViewing)
		{
			ReleasePTT();
			StopScan();
		}
		m_LCD = null;
		m_Dial = null;
		m_Mixer = null;
		m_VON = null;
	}

	//------------------------------------------------------------------------------------------------
	bool WheelOpen()
	{
		return m_VON && m_VON.GRAY_RadioWheelOpen();
	}

	//------------------------------------------------------------------------------------------------
	int TransmitTimeout()
	{
		return m_iTimeout;
	}

	//------------------------------------------------------------------------------------------------
	bool Programming()
	{
		// OPT adjusts the active preset while the receiver stays online.
		return m_LCD && !m_bViewing && m_iPage >= GRAY_E152Page.PROGRAM && m_iPage <= GRAY_E152Page.SCAN_LIST;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Keyed()
	{
		return m_VON && m_Dial && m_VON.GRAY_KeyedSet() == m_Dial;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Receiving()
	{
		return m_Mixer && m_Dial && m_Mixer.GRAY_Receiving(m_Dial);
	}

	//------------------------------------------------------------------------------------------------
	protected int Status()
	{
		if (m_bViewing)
			return m_iViewStatus;
		if (Keyed())
			return 1;
		if (Receiving())
			return 2;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected int Audio()
	{
		if (m_bViewing)
			return m_iViewAudio;
		return m_Set.AudioPath();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Monitor()
	{
		if (m_bViewing)
			return m_bViewMonitor;
		return m_Set.Monitor();
	}

	//------------------------------------------------------------------------------------------------
	void Notify(int message)
	{
		m_iNotice = message;
		m_fNotice = Now() + 1.4;
		m_fVolume = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void EndEdit()
	{
		m_iField = GRAY_E152Field.NONE;
		m_iChoice = 0;
		m_iCursor = 0;
		m_sText = string.Empty;
		m_iLastKey = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected void Page(int page, int row = 0)
	{
		EndEdit();
		m_iPage = page;
		m_iRow = row;
		m_iNotice = 0;
		m_fVolume = 0;
	}


	//------------------------------------------------------------------------------------------------
	protected int DisplayLevel()
	{
		if (m_bViewing)
			return m_iViewLevel;
		if (m_Mixer && m_Dial)
			return m_Mixer.RadioLevel(m_Dial);
		return GRAY_TransceiverMix.NORMAL_LEVEL;
	}

	//------------------------------------------------------------------------------------------------
	// Publish a display reading only while the footer or meter is visible.
	string Snapshot()
	{
		int flags = m_Set.CipherPosition() << 3;
		int notice;
		if (m_bLit)
			flags |= 1;
		if (m_bLocked)
			flags |= 2;
		if (Monitor())
			flags |= 4;
		float now = Now();
		if (now < m_fNotice)
			notice = m_iNotice;
		if (now < m_fVolume)
			flags |= SHOW_VOLUME;
		if (now < m_fMeterUntil)
			flags |= SHOW_METER;
		int level;
		if (flags & (SHOW_VOLUME | SHOW_METER))
			level = DisplayLevel();
		string draft = m_sText;
		if (draft.IsEmpty())
			draft = "_";
		string data = string.Format("%1|%2|%3|%4|%5|%6|%7|%8", m_iPage, m_iRow, m_iField, m_iProgram, m_iChoice, m_iCursor, flags, draft);
		data += string.Format("|%1|%2|%3|%4|%5|%6|%7", m_iBrightness, m_iContrast, m_iTimeout, Status(), m_iDwell + 1, notice, Audio() + 1);
		data += "|" + level.ToString();
		// A manual home tune can differ from both the saved memory and current scan dwell.
		if (m_bScanning)
			data += "|" + m_iHomeKHz.ToString();
		return data;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Decode(string data, array<int> values, out string draft)
	{
		if (data.Length() < 31 || data.Length() > 88 || data.IndexOf("||") >= 0)
			return false;
		if (data.Substring(0, 1) == "|" || data.Substring(data.Length() - 1, 1) == "|")
			return false;
		array<string> fields = {};
		data.Split("|", fields, false);
		if (fields.Count() != 16 && fields.Count() != 17)
			return false;
		values.Resize(17);
		foreach (int index, string token : fields)
		{
			if (index == 7)
				continue;
			if (token.IsEmpty() || token.Length() > 6 || (index != 16 && token.Length() > 3))
				return false;
			int n = token.ToInt();
			if (n < 0 || n.ToString() != token)
				return false;
			values[index] = n;
		}
		if (fields.Count() == 17 && !GRAY_FrequencyEntry.OnDial(values[16], 30000, 512000, 25))
			return false;
		int page = values[0];
		int field = values[2];
		if (page > GRAY_E152Page.VULOS_OPTIONS || values[1] >= ROWS[page] || field > GRAY_E152Field.TUNE)
			return false;
		if (values[3] >= GRAY_PRC152Component.COUNT || values[4] > 7 || values[5] > 6 || (values[6] & ~(SHOW_VOLUME | SHOW_METER)) > 23)
			return false;
		if (values[15] > GRAY_ListenerSettings.MAX_DIAL_LEVEL || (values[15] && !(values[6] & (SHOW_VOLUME | SHOW_METER))))
			return false;
		if (values[8] < 1 || values[8] > 5 || values[9] < 1 || values[9] > 5 || values[10] > 120 || values[10] % 30)
			return false;
		if (values[11] > 2 || values[12] > 99 || values[13] > GRAY_E152Notice.NO_GPS || values[14] > 3)
			return false;

		// A hand-off may preserve an unfinished edit, but only on its actual menu row.
		if (field == GRAY_E152Field.TUNE)
		{
			if (page > GRAY_E152Page.DETAIL)
				return false;
		}
		else if (field && field != FieldAt(page, values[1]))
			return false;
		if (values[4] >= ChoiceCount(field) || (field != GRAY_E152Field.NAME && values[5]))
			return false;
		if ((values[6] & 2) && (page != GRAY_E152Page.HOME || field))
			return false;
		draft = fields[7];
		if (draft == "_")
			draft = string.Empty;
		int length = draft.Length();
		if (field == GRAY_E152Field.NAME)
		{
			if (length != 7)
				return false;
			for (int i; i < length; i++)
			{
				if (GRAY_PresetRadioComponent.CHARACTERS.IndexOf(draft.Substring(i, 1)) < 0)
					return false;
			}
			return true;
		}
		if (Numeric(field))
		{
			if (length > 6 || ((field == GRAY_E152Field.RECALL || field == GRAY_E152Field.NUMBER) && length > 2))
				return false;
			return !length || draft.ToInt().ToString(length) == draft;
		}
		return length == 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool ValidSnapshot(string data)
	{
		array<int> values = {};
		string draft;
		return Decode(data, values, draft);
	}

	//------------------------------------------------------------------------------------------------
	void Restore(string data, bool viewing)
	{
		array<int> values = {};
		string draft;
		if (viewing != m_bViewing || !m_LCD || !Decode(data, values, draft))
			return;
		m_iPage = values[0];
		m_iRow = values[1];
		m_iField = values[2];
		m_iProgram = values[3];
		m_iChoice = values[4];
		m_iCursor = values[5];
		m_bLit = (values[6] & 1) != 0;
		m_bLocked = (values[6] & 2) != 0;
		m_bViewMonitor = (values[6] & 4) != 0;
		m_sText = draft;
		m_iBrightness = values[8];
		m_iContrast = values[9];
		m_iTimeout = values[10];
		m_iViewStatus = values[11];
		m_iViewChannel = values[12] - 1;
		m_iViewHomeKHz = values[16];
		m_iNotice = values[13];
		m_iViewAudio = values[14] - 1;
		m_fNotice = Now() + 1.4;
		m_iLastKey = -1;
		if (viewing)
		{
			m_Set.ViewCipher((values[6] >> 3) & 3);
			m_iViewLevel = values[15];
			m_fVolume = 0;
			m_fMeterUntil = 0;
			if (values[6] & SHOW_VOLUME)
				m_fVolume = m_fNotice;
			if (values[6] & SHOW_METER)
				m_fMeterUntil = Now() + 4;
		}
		else
		{
			m_Set.SetAudioPath(m_iViewAudio);
			if (m_Set.Monitor() != m_bViewMonitor)
				m_Set.ToggleMonitor();
		}
		Draw();
	}

	//------------------------------------------------------------------------------------------------
	protected static int ChoiceCount(int field)
	{
		switch (field)
		{
			case GRAY_E152Field.POWER:
			case GRAY_E152Field.AUDIO:
				return 3;
			case GRAY_E152Field.SQL:
				return 8;
			case GRAY_E152Field.BRIGHTNESS:
			case GRAY_E152Field.CONTRAST:
			case GRAY_E152Field.TIMER:
				return 5;
			case GRAY_E152Field.RX_ONLY:
				return 2;
		}
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void Begin(int field, int choice = 0)
	{
		EndEdit();
		m_iField = field;
		m_iChoice = choice;
		if (field == GRAY_E152Field.NAME)
			m_sText = m_Set.ChannelName(m_iProgram);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Numeric(int field)
	{
		return field == GRAY_E152Field.RECALL || field == GRAY_E152Field.NUMBER || field == GRAY_E152Field.FREQUENCY || field == GRAY_E152Field.TUNE;
	}

	//------------------------------------------------------------------------------------------------
	protected void EnterDigit(int digit)
	{
		if (m_iField == GRAY_E152Field.NAME)
		{
			float now = Now();
			if (digit == m_iLastKey && now < m_fTap)
				m_iTap++;
			else
			{
				if (m_iLastKey >= 0)
					m_iCursor = (m_iCursor + 1) % 7;
				m_iTap = 0;
			}
			string keys = LETTERS[digit];
			string letter = keys.Substring(m_iTap % keys.Length(), 1);
			m_sText = m_sText.Substring(0, m_iCursor) + letter + m_sText.Substring(m_iCursor + 1, 6 - m_iCursor);
			m_iLastKey = digit;
			m_fTap = now + 0.8;
			return;
		}
		int limit = 2;
		if (m_iField == GRAY_E152Field.FREQUENCY || m_iField == GRAY_E152Field.TUNE)
			limit = 6;
		if (m_sText.Length() == limit)
			m_sText = string.Empty;
		m_sText += digit.ToString();
	}


	//------------------------------------------------------------------------------------------------
	protected void Confirm()
	{
		int channel = m_iProgram;
		switch (m_iField)
		{
			case GRAY_E152Field.RECALL:
			case GRAY_E152Field.NUMBER:
			{
				if (!m_sText.IsEmpty())
					channel = m_sText.ToInt() - 1;
				if (channel < 0 || channel >= GRAY_PRC152Component.COUNT)
				{
					Notify(GRAY_E152Notice.INVALID);
					return;
				}
				if (m_iField == GRAY_E152Field.RECALL)
				{
					m_Set.Select(channel);
					Page(GRAY_E152Page.HOME, m_iRow);
				}
				else
				{
					m_iProgram = channel;
					Page(GRAY_E152Page.WAVEFORM);
				}
				return;
			}
			case GRAY_E152Field.TUNE:
			case GRAY_E152Field.FREQUENCY:
			{
				if (m_sText.IsEmpty())
					break;
				int khz = GRAY_FrequencyEntry.Kilohertz(m_sText, m_Dial.GetMinFrequency(), m_Dial.GetMaxFrequency(), m_Dial.GetFrequencyResolution());
				if (!khz)
				{
					Notify(GRAY_E152Notice.GRID);
					return;
				}
				if (m_iField == GRAY_E152Field.TUNE)
				{
					if (Keyed())
					{
						Notify(GRAY_E152Notice.BUSY);
						return;
					}
					m_Set.Operate(GRAY_PRC152Component.TUNE, channel, khz);
					Page(GRAY_E152Page.HOME, m_iRow);
					return;
				}
				m_Set.SetChannelFrequency(channel, khz);
				break;
			}
			case GRAY_E152Field.NAME:
				if (!m_Set.NameValid(m_sText, 7))
				{
					Notify(GRAY_E152Notice.INVALID_NAME);
					return;
				}
				m_Set.SetChannelName(channel, m_sText);
				break;
			case GRAY_E152Field.POWER:
				m_Set.SetChannelPower(channel, POWERS[m_iChoice]);
				break;
			case GRAY_E152Field.SQL:
				m_Set.SetChannelSquelch(channel, m_iChoice);
				break;
			case GRAY_E152Field.RX_ONLY:
				m_Set.Operate(GRAY_PRC152Component.RX_ONLY, channel, m_iChoice);
				break;
			case GRAY_E152Field.BRIGHTNESS:
				m_iBrightness = m_iChoice + 1;
				break;
			case GRAY_E152Field.CONTRAST:
				m_iContrast = m_iChoice + 1;
				break;
			case GRAY_E152Field.TIMER:
				m_iTimeout = m_iChoice * 30;
				break;
			case GRAY_E152Field.AUDIO:
				m_Set.SetAudioPath(m_iChoice);
				break;
		}
		EndEdit();
	}

	//------------------------------------------------------------------------------------------------
	protected void ToggleScanEntry()
	{
		if (!m_Set.InScan(m_iRow))
		{
			m_Set.Operate(GRAY_PRC152Component.SCAN_MEMBER, m_iRow, 1);
			return;
		}
		for (int i; i < GRAY_PRC152Component.COUNT; i++)
		{
			if (i != m_iRow && m_Set.InScan(i))
			{
				m_Set.Operate(GRAY_PRC152Component.SCAN_MEMBER, m_iRow, 0);
				return;
			}
		}
		Notify(GRAY_E152Notice.EMPTY_SCAN);
	}

	//------------------------------------------------------------------------------------------------
	protected static int FieldAt(int page, int row)
	{
		switch (page)
		{
			case GRAY_E152Page.HOME:
				return GRAY_E152Field.RECALL;
			case GRAY_E152Page.LIGHT:
			case GRAY_E152Page.SETTINGS:
				if (row == 1)
					return GRAY_E152Field.BRIGHTNESS;
				if (row == 2)
					return GRAY_E152Field.CONTRAST;
				if (page == GRAY_E152Page.SETTINGS)
					return GRAY_E152Field.TIMER;
				break;
			case GRAY_E152Page.RADIO_OPTIONS:
				if (!row)
					return GRAY_E152Field.AUDIO;
				break;
			case GRAY_E152Page.VULOS_OPTIONS:
				if (row == 1)
					return GRAY_E152Field.SQL;
				break;
			case GRAY_E152Page.SYSTEM:
				if (!row)
					return GRAY_E152Field.NUMBER;
				break;
			case GRAY_E152Page.VULOS:
				if (!row)
					return GRAY_E152Field.NAME;
				if (row == 1)
					return GRAY_E152Field.FREQUENCY;
				if (row == 2)
					return GRAY_E152Field.RX_ONLY;
				if (row == 5)
					return GRAY_E152Field.POWER;
				if (row == 6)
					return GRAY_E152Field.SQL;
				break;
		}
		return GRAY_E152Field.NONE;
	}

	//------------------------------------------------------------------------------------------------
	protected int CurrentChoice(int field)
	{
		switch (field)
		{
			case GRAY_E152Field.POWER:
				for (int i; i < 3; i++)
				{
					if (POWERS[i] == m_Set.Power(m_iProgram))
						return i;
				}
				break;
			case GRAY_E152Field.RX_ONLY:
				if (m_Set.ReceiveOnly(m_iProgram))
					return 1;
				break;
			case GRAY_E152Field.SQL:
				return m_Set.ChannelSquelch(m_iProgram);
			case GRAY_E152Field.BRIGHTNESS:
				return m_iBrightness - 1;
			case GRAY_E152Field.CONTRAST:
				return m_iContrast - 1;
			case GRAY_E152Field.TIMER:
				return m_iTimeout / 30;
			case GRAY_E152Field.AUDIO:
				return Math.ClampInt(Audio(), 0, 2);
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Enter()
	{
		if (m_iPage == GRAY_E152Page.VULOS_OPTIONS && (m_Set.FunctionPosition() != GRAY_PRC152Component.FRONT || m_iProgram != m_Set.Channel()))
		{
			// A delayed recall or hand-off must not save an override to a different preset.
			Page(GRAY_E152Page.OPTIONS, 2);
			Notify(GRAY_E152Notice.REJECTED);
			return;
		}
		if (m_iField)
		{
			Confirm();
			return;
		}
		int row = m_iRow;
		int field = FieldAt(m_iPage, row);
		if (field)
		{
			if (field == GRAY_E152Field.RECALL && m_Set.FunctionPosition() != GRAY_PRC152Component.FRONT)
			{
				Page(GRAY_E152Page.DETAIL);
				return;
			}
			if (field == GRAY_E152Field.RECALL || field == GRAY_E152Field.NUMBER)
				m_iProgram = m_Set.Channel();
			Begin(field, CurrentChoice(field));
			return;
		}
		switch (m_iPage)
		{
			case GRAY_E152Page.DETAIL:
				Page(GRAY_E152Page.HOME);
				break;
			case GRAY_E152Page.LIGHT:
				m_bLit = !m_bLit;
				break;
			case GRAY_E152Page.MODE:
				if (!row)
					Page(GRAY_E152Page.HOME);
				else
					Notify(GRAY_E152Notice.UNSUPPORTED);
				break;
			case GRAY_E152Page.OPTIONS:
				if (!row)
				{
					m_bLocked = true;
					Page(GRAY_E152Page.HOME);
					Notify(GRAY_E152Notice.LOCKED);
				}
				else if (row == 1)
					Page(GRAY_E152Page.RADIO_OPTIONS);
				else if (row == 2)
				{
					if (m_Set.FunctionPosition() != GRAY_PRC152Component.FRONT)
					{
						Notify(GRAY_E152Notice.FRONT);
						return;
					}
					m_iProgram = m_Set.Channel();
					Page(GRAY_E152Page.VULOS_OPTIONS);
				}
				else
					Page(GRAY_E152Page.DETAIL);
				break;
			case GRAY_E152Page.RADIO_OPTIONS:
				ToggleMonitor();
				break;
			case GRAY_E152Page.VULOS_OPTIONS:
				Notify(GRAY_E152Notice.UNSUPPORTED);
				break;
			case GRAY_E152Page.PROGRAM:
				if (row == 0)
					Page(GRAY_E152Page.SETTINGS);
				else if (row == 1)
					Page(GRAY_E152Page.SYSTEM);
				else
					Notify(GRAY_E152Notice.UNSUPPORTED);
				break;
			case GRAY_E152Page.SYSTEM:
				if (row == 2)
					Page(GRAY_E152Page.SCAN_LIST, m_Set.Channel());
				else
					Notify(GRAY_E152Notice.UNSUPPORTED);
				break;
			case GRAY_E152Page.WAVEFORM:
				if (!row)
					Page(GRAY_E152Page.VULOS);
				else
					Notify(GRAY_E152Notice.UNSUPPORTED);
				break;
			case GRAY_E152Page.VULOS:
				Notify(GRAY_E152Notice.UNSUPPORTED);
				break;
			case GRAY_E152Page.SCAN_LIST:
				ToggleScanEntry();
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Back()
	{
		if (m_iField)
		{
			EndEdit();
			return;
		}
		switch (m_iPage)
		{
			case GRAY_E152Page.RADIO_OPTIONS:
				Page(GRAY_E152Page.OPTIONS, 1);
				break;
			case GRAY_E152Page.VULOS_OPTIONS:
				Page(GRAY_E152Page.OPTIONS, 2);
				break;
			case GRAY_E152Page.SYSTEM:
				Page(GRAY_E152Page.PROGRAM, 1);
				break;
			case GRAY_E152Page.SETTINGS:
				Page(GRAY_E152Page.PROGRAM);
				break;
			case GRAY_E152Page.WAVEFORM:
				Page(GRAY_E152Page.SYSTEM);
				break;
			case GRAY_E152Page.VULOS:
				Page(GRAY_E152Page.WAVEFORM);
				break;
			case GRAY_E152Page.SCAN_LIST:
				Page(GRAY_E152Page.SYSTEM, 2);
				break;
			default:
				Page(GRAY_E152Page.HOME);
		}
	}


	//------------------------------------------------------------------------------------------------
	protected void ToggleMonitor()
	{
		m_Set.ToggleMonitor();
		if (Monitor())
			Notify(GRAY_E152Notice.MONITOR_ON);
		else
			Notify(GRAY_E152Notice.MONITOR_OFF);
	}

	//------------------------------------------------------------------------------------------------
	protected void ChangePreset(int step)
	{
		if (m_Set.FunctionPosition() != GRAY_PRC152Component.FRONT)
		{
			Notify(GRAY_E152Notice.FRONT);
			return;
		}
		if (m_iField == GRAY_E152Field.NUMBER || m_iField == GRAY_E152Field.RECALL)
		{
			int n = m_iProgram;
			if (!m_sText.IsEmpty() && m_sText.ToInt() > 0)
				n = m_sText.ToInt() - 1;
			n = (n + 99 + step) % 99;
			m_sText = (n + 1).ToString(2);
			return;
		}
		if (Programming() || Keyed())
		{
			Notify(GRAY_E152Notice.BUSY);
			return;
		}
		if (m_iPage != GRAY_E152Page.HOME)
			Page(GRAY_E152Page.HOME);
		else
			EndEdit();
		m_Set.Step(step);
	}

	//------------------------------------------------------------------------------------------------
	protected void Move(int direction)
	{
		if (m_iField == GRAY_E152Field.NAME)
		{
			m_iCursor = (m_iCursor + 7 + direction) % 7;
			m_iLastKey = -1;
		}
		else if (Numeric(m_iField))
		{
			if (direction < 0 && !m_sText.IsEmpty())
				m_sText = m_sText.Substring(0, m_sText.Length() - 1);
		}
		else if (m_iField)
		{
			int count = ChoiceCount(m_iField);
			m_iChoice = (m_iChoice + count + direction) % count;
		}
		else if (m_iPage <= GRAY_E152Page.DETAIL)
		{
			if (m_iPage == GRAY_E152Page.HOME)
				Page(GRAY_E152Page.DETAIL);
			else
				Page(GRAY_E152Page.HOME);
		}
		else
			m_iRow = (m_iRow + ROWS[m_iPage] + direction) % ROWS[m_iPage];
	}

	//------------------------------------------------------------------------------------------------
	// Left/right pages the list. On the FP home screen it opens a temporary override.
	protected void Horizontal(int direction)
	{
		if (!m_iField && m_iPage <= GRAY_E152Page.DETAIL && m_Set.FunctionPosition() == GRAY_PRC152Component.FRONT)
		{
			m_iProgram = m_Set.Channel();
			Begin(GRAY_E152Field.TUNE);
			return;
		}
		if (!m_iField && m_iPage > GRAY_E152Page.DETAIL && ROWS[m_iPage] > 3)
			m_iRow = Math.ClampInt(m_iRow + direction * 3, 0, ROWS[m_iPage] - 1);
		else
			Move(direction);
	}

	//------------------------------------------------------------------------------------------------
	protected void Key(int id)
	{
		if (id == GRAY_E152Key.ENTER)
			Enter();
		else if (id == GRAY_E152Key.CLEAR)
			Back();
		else if (id == GRAY_E152Key.LEFT)
			Horizontal(-1);
		else if (id == GRAY_E152Key.RIGHT)
			Horizontal(1);
		else if (id == GRAY_E152Key.MONITOR)
			ToggleMonitor();
		else if (id == GRAY_E152Key.LIGHT)
			m_bLit = !m_bLit;
		else if (id >= GRAY_E152Key.ZERO && id <= GRAY_E152Key.NINE)
		{
			if (m_iField == GRAY_E152Field.NAME || Numeric(m_iField))
				EnterDigit(id);
			else if (id == GRAY_E152Key.SIX)
			{
				if (m_iField)
					Move(1);
				else
					Move(-1);
			}
			else if (id == GRAY_E152Key.NINE)
			{
				if (m_iField)
					Move(-1);
				else
					Move(1);
			}
			else if (!m_iField && m_iPage <= GRAY_E152Page.DETAIL)
			{
				switch (id)
				{
					case GRAY_E152Key.ZERO:
						if (m_iPage == GRAY_E152Page.HOME)
							m_iRow = (m_iRow + 1) % ROWS[GRAY_E152Page.HOME];
						else
							Page(GRAY_E152Page.HOME);
						break;
					case GRAY_E152Key.TWO:
						Page(GRAY_E152Page.LIGHT);
						break;
					case GRAY_E152Key.THREE:
						Page(GRAY_E152Page.MODE);
						break;
					case GRAY_E152Key.SEVEN:
						Page(GRAY_E152Page.OPTIONS);
						break;
					case GRAY_E152Key.EIGHT:
						if (m_Set.FunctionPosition() != GRAY_PRC152Component.FRONT)
							Notify(GRAY_E152Notice.FRONT);
						else if (Keyed())
							Notify(GRAY_E152Notice.BUSY);
						else
							Page(GRAY_E152Page.PROGRAM);
						break;
					default:
						Notify(GRAY_E152Notice.UNSUPPORTED);
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ReleasePTT()
	{
		if (m_bPTT && m_VON && m_Dial)
			m_VON.GRAY_PanelPTT(m_Dial, false);
		m_bPTT = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ChangeSwitch(int key, int step)
	{
		if (Keyed())
		{
			Notify(GRAY_E152Notice.BUSY);
			return;
		}
		StopScan();
		Page(GRAY_E152Page.HOME);
		if (key == GRAY_E152Key.SELECTOR)
			m_Set.Operate(GRAY_PRC152Component.FUNCTION_STEP, step);
		else
			m_Set.Operate(GRAY_PRC152Component.CIPHER_STEP, step);
		SyncSwitches();
	}

	//------------------------------------------------------------------------------------------------
	void Input(int id, GRAY_EPanelEvent phase, int delta)
	{
		if (m_bViewing || !m_Dial)
			return;
		if (phase == GRAY_EPanelEvent.RELEASE || phase == GRAY_EPanelEvent.CANCEL)
		{
			if (id == GRAY_E152Key.PTT)
				ReleasePTT();
			return;
		}
		if (phase != GRAY_EPanelEvent.PRESS && phase != GRAY_EPanelEvent.TURN)
			return;
		m_iNotice = 0;
		m_fVolume = 0;
		if (id == GRAY_E152Key.VOL_PLUS || id == GRAY_E152Key.PRE_PLUS)
			delta = 1;
		else if (id == GRAY_E152Key.VOL_MINUS || id == GRAY_E152Key.PRE_MINUS)
			delta = -1;
		if (id == GRAY_E152Key.SELECTOR || id == GRAY_E152Key.CIPHER)
		{
			if (delta)
				ChangeSwitch(id, delta);
		}
		else if (!m_Set.FunctionPosition())
			return;
		else if (id == GRAY_E152Key.VOLUME || id == GRAY_E152Key.VOL_PLUS || id == GRAY_E152Key.VOL_MINUS)
		{
			if (delta && m_Mixer)
			{
				m_Mixer.AdjustFrequency(m_Dial, delta, false, false);
				m_fVolume = Now() + 1.4;
				m_fMeterUntil = Now() + 4;
			}
		}
		else if (m_Set.CipherPosition() || m_Set.FunctionPosition() == GRAY_PRC152Component.ZEROIZE)
			return;
		else if (id == GRAY_E152Key.PTT && phase == GRAY_EPanelEvent.PRESS)
		{
			if (m_VON && !m_bPTT && m_Set.PrepareTransmit())
			{
				m_VON.GRAY_PanelPTT(m_Dial, true);
				m_bPTT = true;
			}
			else if (!m_bPTT)
				Notify(GRAY_E152Notice.BLOCKED);
		}
		else if (m_bLocked)
		{
			if (id == GRAY_E152Key.CLEAR)
			{
				m_bLocked = false;
				Notify(GRAY_E152Notice.UNLOCKED);
			}
			else
				Notify(GRAY_E152Notice.LOCKED);
		}
		else if (id == GRAY_E152Key.PRESET || id == GRAY_E152Key.PRE_PLUS || id == GRAY_E152Key.PRE_MINUS)
		{
			if (delta)
				ChangePreset(delta);
		}
		else if (phase == GRAY_EPanelEvent.PRESS)
			Key(id);
		Draw();
	}


	//------------------------------------------------------------------------------------------------
	int ScannedChannel(int khz)
	{
		if (m_bScanning && khz == m_iDwellKHz)
			return m_iDwell;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// The radio has one real receiver. Never transmit on a temporary scan frequency.
	bool PrepareTransmit()
	{
		if (m_bViewing || Programming())
			return false;
		if (!m_bScanning)
			return true;
		if (!m_Dial || !m_Dial.GetRadio())
			return false;
		if (m_Dial.GetFrequency() != m_iDwellKHz)
		{
			StopScan();
			return true;
		}
		if (!Keyed())
			StopScan();
		return m_Dial.GetFrequency() == m_iHomeKHz;
	}

	//------------------------------------------------------------------------------------------------
	protected void StopScan()
	{
		if (!m_bScanning)
			return;
		if (m_Dial && m_Dial.GetRadio())
		{
			if (m_Dial.GetFrequency() != m_iDwellKHz)
				m_bExternalTune = true;
			else if (!Keyed() && m_iHomeKHz != m_iDwellKHz)
				m_Dial.SetFrequency(m_iHomeKHz);
		}
		m_iDwell = -1;
		m_bScanning = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Scan(float now)
	{
		if (Keyed() || m_bPTT)
		{
			m_fDwell = now + 2;
			return;
		}
		if (!m_bScanning)
		{
			if (m_bExternalTune)
				return;
			m_iHomeKHz = m_Dial.GetFrequency();
			m_iDwellKHz = m_iHomeKHz;
			m_iDwell = m_Set.LiveChannel(m_iHomeKHz);
			m_bScanning = true;
			m_fDwell = now + 0.9;
		}
		if (m_Dial.GetFrequency() != m_iDwellKHz)
		{
			StopScan();
			return;
		}
		if (Receiving())
			m_fDwell = now + 2;
		if (now < m_fDwell)
			return;
		m_fDwell = now + 0.9;
		for (int i; i < GRAY_PRC152Component.COUNT; i++)
		{
			m_iDwell = (m_iDwell + 1) % GRAY_PRC152Component.COUNT;
			if (!m_Set.InScan(m_iDwell))
				continue;
			m_iDwellKHz = m_Set.Frequency(m_iDwell);
			if (m_Dial.GetFrequency() != m_iDwellKHz)
				m_Dial.SetFrequency(m_iDwellKHz);
			return;
		}
		StopScan();
	}

	//------------------------------------------------------------------------------------------------
	protected void SyncSwitches()
	{
		int position = m_Set.FunctionPosition();
		int cipher = m_Set.CipherPosition();
		if (m_iLastPosition == position && m_iLastCipher == cipher)
			return;
		ReleasePTT();
		StopScan();
		m_bExternalTune = false;
		m_iLastPosition = position;
		m_iLastCipher = cipher;
		if (!position)
		{
			m_bLit = false;
			m_fMeterUntil = 0;
		}
		Page(GRAY_E152Page.HOME);
	}

	//------------------------------------------------------------------------------------------------
	void Tick(bool inspecting)
	{
		if (m_bViewing || !m_LCD || !m_Dial)
			return;
		if (!inspecting)
		{
			ReleasePTT();
			StopScan();
		}
		float now = Now();
		if (now < m_fNext)
			return;
		m_fNext = now + 0.12;
		SyncSwitches();
		if (inspecting && m_iLastPosition == GRAY_PRC152Component.SCAN && !m_iLastCipher)
			Scan(now);
		Draw();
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
		if (mw == 250)
			return "0.25W";
		if (mw == 2000)
			return "2W";
		if (mw == 5000)
			return "5W";
		return mw.ToString() + "MW";
	}

	//------------------------------------------------------------------------------------------------
	protected string OnOff(bool active)
	{
		if (active)
			return "ON";
		return "OFF";
	}

	//------------------------------------------------------------------------------------------------
	protected string Path(int audio)
	{
		switch (audio)
		{
			case GRAY_ERadioOutput.RADIO:
				return "RADIO";
			case GRAY_ERadioOutput.HANDSET:
				return "HANDSET";
			case GRAY_ERadioOutput.HEADSET:
				return "HEADSET";
		}
		return "AUTO";
	}

	//------------------------------------------------------------------------------------------------
	protected string Timer(int seconds)
	{
		if (!seconds)
			return "OFF";
		return seconds.ToString() + " SEC";
	}

	//------------------------------------------------------------------------------------------------
	protected string Footer(string line)
	{
		float now = Now();
		if (now < m_fVolume)
			return "VOLUME  " + (DisplayLevel() * 10).ToString() + "%";
		if (m_iNotice && now < m_fNotice)
			return NOTICES[m_iNotice];
		return line;
	}

	//------------------------------------------------------------------------------------------------
	// A selector or key change can arrive without a redundant menu snapshot.
	void RefreshView()
	{
		if (m_bViewing)
			Draw();
	}

	//------------------------------------------------------------------------------------------------
	protected string OperatingMHz(int khz)
	{
		int whole = khz / 1000;
		return whole.ToString() + "." + (khz % 1000).ToString(3) + "0";
	}

	//------------------------------------------------------------------------------------------------
	protected string EquipmentStatus(string line)
	{
		if (m_iNotice && Now() < m_fNotice)
			return NOTICES[m_iNotice];
		if (m_bLocked)
			return "LOCKED - CLR TO UNLOCK";
		if (m_Set.AntennaMotion())
			return "ANTENNA IN MOTION";
		if (m_Set.GPSMotion())
			return "GPS ANTENNA IN MOTION";
		if (!m_Set.HasAntenna())
			return "ANTENNA REMOVED";
		return line;
	}

	//------------------------------------------------------------------------------------------------
	protected void RadioStatus(int memory, int khz, int channel)
	{
		int power = m_Set.Power(memory);
		if (!m_bViewing)
			power = m_Set.LivePower();
		if (channel < 0)
			channel = memory;
		string first = "PRESET " + (memory + 1).ToString(2) + "  " + m_Set.ChannelName(memory);
		string second = "MEM " + OperatingMHz(m_Set.Frequency(memory)) + "  " + Watts(power);
		string third = "NOW " + OperatingMHz(khz) + "  SQL " + m_Set.ChannelSquelch(channel).ToString();
		string fourth = "GPS ANT " + OnOff(m_Set.GPS() != null);
		if (m_Set.PanelSelector() == GRAY_PRC152Component.FRONT)
			fourth += "   < > TUNE";
		else
			fourth += "  MON " + OnOff(Monitor());
		m_LCD.Show(first, second, third, Footer(EquipmentStatus(fourth)), m_bLit, -1, 0, 24, false, m_iBrightness, m_iContrast);
	}

	//------------------------------------------------------------------------------------------------
	protected void Home()
	{
		int khz = m_Dial.GetFrequency();
		int channel = m_Set.LiveChannel(khz);
		if (m_bViewing && m_iViewChannel >= 0 && m_Set.Frequency(m_iViewChannel) == khz)
			channel = m_iViewChannel;
		int memory = m_Set.Channel();
		if (m_iPage == GRAY_E152Page.DETAIL)
		{
			RadioStatus(memory, khz, channel);
			return;
		}

		// Reserve columns 5-10 for the battery or the holder's four-second volume meter.
		int activity = Status();
		string first = "R ";
		if (activity == 1)
			first = "T ";
		int meter = -1;
		if (Now() < m_fMeterUntil)
		{
			first += "VOL";
			meter = Math.ClampInt(DisplayLevel() * 100 / GRAY_ListenerSettings.MAX_DIAL_LEVEL, 0, 100);
		}
		else
			first += "BAT";
		if (Monitor())
			first += "      VULOS MON  PT";
		else
			first += "      VULOS NOI  PT";

		string second, third, fourth;
		switch (m_iRow)
		{
			case 0:
			case 3:
				if (channel >= 0)
					second = (channel + 1).ToString(2) + " - " + m_Set.ChannelName(channel);
				else
					second = (memory + 1).ToString(2) + " - MANUAL";
				if (m_Set.PanelSelector() == GRAY_PRC152Component.SCAN)
					second += "  S";
				if (m_iRow == 3)
					break;
				// CHAN is reserved for SATCOM. KEY is unused in plain voice.
				third = "LOS   VOC   FM  ---   --";
				fourth = "TYPE  TRF  MOD CHAN  KEY";
				break;
			case 1:
			{
				int tx = khz;
				if (m_bViewing && m_iViewHomeKHz > 0)
					tx = m_iViewHomeKHz;
				else if (m_bScanning)
					tx = m_iHomeKHz;
				second = "R: " + OperatingMHz(khz);
				third = "T: " + OperatingMHz(tx);
				if (m_Set.ReceiveOnly(memory))
					third = "T: RX ONLY";
				third = (third + "                  ").Substring(0, 17) + "---";
				fourth = "  FREQUENCY      CHAN";
				break;
			}
			case 2:
				second = "25K       FM    VOICE";
				third = "--- ----  CLR   --   ---";
				fourth = "OPT DATA VOICE INTLV FEC";
				break;
		}
		m_LCD.Harris(first, second, third, EquipmentStatus(fourth), m_bLit, m_iBrightness, m_iContrast, meter, activity, m_iRow + 1);
	}


	//------------------------------------------------------------------------------------------------
	protected void DrawField()
	{
		string title = "PGM - " + (m_iProgram + 1).ToString(2) + " - VULOS";
		string prompt;
		string value = m_sText;
		int start = 2;
		int count;
		int light = m_iBrightness;
		int contrast = m_iContrast;
		bool lit = m_bLit;
		switch (m_iField)
		{
			case GRAY_E152Field.NUMBER:
			case GRAY_E152Field.RECALL:
				title = "PGM - SYS PRESETS - CFG";
				if (m_iField == GRAY_E152Field.RECALL)
					title = "FRONT PANEL";
				prompt = "PRESET NUMBER  01-99";
				if (value.IsEmpty())
					value = (m_iProgram + 1).ToString(2);
				count = value.Length();
				if (count == 2 && value.ToInt() > 0)
					value += " - " + m_Set.ChannelName(value.ToInt() - 1);
				break;
			case GRAY_E152Field.NAME:
				prompt = "PRESET NAME";
				start += m_iCursor;
				count = 1;
				break;
			case GRAY_E152Field.TUNE:
			case GRAY_E152Field.FREQUENCY:
				prompt = "RX / TX FREQUENCY";
				if (m_iField == GRAY_E152Field.TUNE)
					title = "TEMPORARY OVERRIDE";
				if (value.IsEmpty())
				{
					if (m_iField == GRAY_E152Field.TUNE)
						value = MHz(m_Dial.GetFrequency());
					else
						value = MHz(m_Set.Frequency(m_iProgram));
				}
				else
					value = GRAY_FrequencyEntry.Display(value, m_Dial.GetMaxFrequency());
				value += " MHZ";
				break;
			case GRAY_E152Field.POWER:
				prompt = "TRANSMIT POWER";
				value = Watts(POWERS[m_iChoice]);
				break;
			case GRAY_E152Field.RX_ONLY:
				prompt = "RECEIVE ONLY";
				value = OnOff(m_iChoice == 1);
				break;
			case GRAY_E152Field.SQL:
				if (m_iPage == GRAY_E152Page.VULOS_OPTIONS)
					title = "OPT - " + (m_iProgram + 1).ToString(2) + " - VULOS";
				prompt = "SQUELCH LEVEL";
				value = m_iChoice.ToString();
				break;
			case GRAY_E152Field.BRIGHTNESS:
				title = "DISPLAY";
				prompt = "BRIGHTNESS";
				light = m_iChoice + 1;
				lit = true;
				value = light.ToString() + "/5";
				break;
			case GRAY_E152Field.CONTRAST:
				title = "DISPLAY";
				prompt = "CONTRAST";
				contrast = m_iChoice + 1;
				value = contrast.ToString() + "/5";
				break;
			case GRAY_E152Field.TIMER:
				title = "PGM - RADIO CONFIG";
				prompt = "TX TIMEOUT";
				value = Timer(m_iChoice * 30);
				break;
			case GRAY_E152Field.AUDIO:
				title = "OPT - RADIO OPTIONS";
				prompt = "AUDIO OUTPUT";
				value = Path(m_iChoice);
				break;
		}
		if (!count)
			count = value.Length();
		m_LCD.Show(title, prompt, "  " + value, Footer("ENT ACCEPT    CLR BACK"), lit, 2, start, count, false, light, contrast);
	}

	//------------------------------------------------------------------------------------------------
	protected string MenuRows()
	{
		m_aRows.Clear();
		switch (m_iPage)
		{
			case GRAY_E152Page.LIGHT:
				m_aRows.Insert("BACKLIGHT    " + OnOff(m_bLit));
				m_aRows.Insert("BRIGHTNESS   " + m_iBrightness.ToString());
				m_aRows.Insert("CONTRAST     " + m_iContrast.ToString());
				return "LIGHT";
			case GRAY_E152Page.MODE:
				m_aRows.Insert("NORMAL");
				m_aRows.Insert("BEACON          N/A");
				m_aRows.Insert("CLONE           N/A");
				m_aRows.Insert("OTAR            N/A");
				return "MODE";
			case GRAY_E152Page.OPTIONS:
				m_aRows.Insert("LOCK KEYPAD");
				m_aRows.Insert("RADIO OPTIONS");
				m_aRows.Insert("VULOS CONFIG");
				m_aRows.Insert("RADIO STATUS");
				return "OPT";
			case GRAY_E152Page.RADIO_OPTIONS:
				m_aRows.Insert("AUDIO       " + Path(Audio()));
				m_aRows.Insert("MONITOR     " + OnOff(Monitor()));
				return "OPT - RADIO OPTIONS";
			case GRAY_E152Page.VULOS_OPTIONS:
				m_aRows.Insert("COMSEC      PT     N/A");
				m_aRows.Insert("SQUELCH     " + m_Set.ChannelSquelch(m_iProgram).ToString());
				return "OPT - VULOS CONFIG";
			case GRAY_E152Page.PROGRAM:
				m_aRows.Insert("RADIO CONFIG");
				m_aRows.Insert("SYSTEM PRESETS");
				m_aRows.Insert("HAVEQUICK II CONFIG N/A");
				return "PGM";
			case GRAY_E152Page.SETTINGS:
				m_aRows.Insert("TX TIMEOUT  " + Timer(m_iTimeout));
				m_aRows.Insert("BRIGHTNESS  " + m_iBrightness.ToString());
				m_aRows.Insert("CONTRAST    " + m_iContrast.ToString());
				return "PGM - RADIO CONFIG";
			case GRAY_E152Page.SYSTEM:
				m_aRows.Insert("SYSTEM PRESET CONFIG");
				m_aRows.Insert("RESET SYSTEM PRESET N/A");
				m_aRows.Insert("SYSTEM SCAN CONFIG");
				return "PGM - SYS PRESETS";
			case GRAY_E152Page.WAVEFORM:
				m_aRows.Insert("VULOS");
				m_aRows.Insert("SATCOM          N/A");
				m_aRows.Insert("SINCGARS        N/A");
				m_aRows.Insert("HAVEQUICK II    N/A");
				return "PGM - " + (m_iProgram + 1).ToString(2) + " - WAVEFORM";
			case GRAY_E152Page.VULOS:
				m_aRows.Insert("GENERAL CONFIG  " + m_Set.ChannelName(m_iProgram));
				m_aRows.Insert("FREQUENCY   " + MHz(m_Set.Frequency(m_iProgram)));
				m_aRows.Insert("RX ONLY     " + OnOff(m_Set.ReceiveOnly(m_iProgram)));
				m_aRows.Insert("COMSEC      PT");
				m_aRows.Insert("TRAFFIC     VOICE");
				m_aRows.Insert("TX POWER    " + Watts(m_Set.Power(m_iProgram)));
				m_aRows.Insert("SQUELCH     " + m_Set.ChannelSquelch(m_iProgram).ToString());
				return "PGM - " + (m_iProgram + 1).ToString(2) + " - VULOS";
		}
		return "PGM - SYS SCAN CONFIG";
	}

	//------------------------------------------------------------------------------------------------
	protected string MenuLine(int row)
	{
		if (m_iPage != GRAY_E152Page.SCAN_LIST)
		{
			if (m_aRows.IsIndexValid(row))
				return " " + m_aRows[row];
			return string.Empty;
		}
		string mark = "[ ]";
		if (m_Set.InScan(row))
			mark = "[X]";
		return " " + mark + " " + (row + 1).ToString(2) + "  " + m_Set.ChannelName(row);
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw()
	{
		if (!m_LCD || !m_Dial)
			return;
		int position = m_Set.PanelSelector();
		int cipher = m_Set.CipherPosition();
		if (!position)
			m_LCD.Show("", "", "", "", false);
		else if (position == GRAY_PRC152Component.ZEROIZE)
			m_LCD.Show("ZEROIZE", "NOT AVAILABLE", "PRESETS UNCHANGED", "RETURN TO 1-5 / S / F", m_bLit);
		else if (cipher)
		{
			string title = "LD   LOAD";
			if (cipher == 2)
				title = "CT   CIPHER TEXT";
			m_LCD.Show(title, "NOT AVAILABLE", "TRANSMIT INHIBITED", "RETURN TO PT", m_bLit);
		}
		else if (m_iField)
			DrawField();
		else if (m_iPage <= GRAY_E152Page.DETAIL)
			Home();
		else
		{
			string heading = MenuRows();
			int first = Math.ClampInt(m_iRow - 1, 0, Math.Max(0, ROWS[m_iPage] - 3));
			if (m_iPage == GRAY_E152Page.OPTIONS && m_iRow < 3)
				first = 0;
			m_LCD.Show(Footer(heading), MenuLine(first), MenuLine(first + 1), MenuLine(first + 2), m_bLit, m_iRow - first + 1, 0, 24, true, m_iBrightness, m_iContrast, first > 0, first + 3 < ROWS[m_iPage]);
		}
	}
}

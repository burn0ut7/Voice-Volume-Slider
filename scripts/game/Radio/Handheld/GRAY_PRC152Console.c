enum GRAY_E152Page
{
	HOME, DETAIL, LIGHT, MODE, OPTIONS, PROGRAM, SETTINGS, SYSTEM, WAVEFORM, VULOS, SCAN_LIST,
	RADIO_OPTIONS, VULOS_OPTIONS
}

enum GRAY_E152Field
{
	NONE, RECALL, NUMBER, FREQUENCY, NAME, POWER, SQL, BRIGHTNESS, CONTRAST, TIMER, RX_ONLY, AUDIO, TUNE,
	PREVIEW, DESCRIPTION, PRESET_TYPE, TX_SOURCE, TX_CONFIRM, TRAFFIC, VOICE_MODE, MODULATION, USER_POWER, CRYPTO_MODE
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
	protected float m_fRecallAt;
	protected int m_iRecallChannel;
	protected int m_iRecallKHz;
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

	protected static ref GRAY_PRC152ConsoleTables s_Tables;

	//------------------------------------------------------------------------------------------------
	protected static GRAY_PRC152ConsoleTables Tables()
	{
		if (!s_Tables)
			s_Tables = new GRAY_PRC152ConsoleTables();

		return s_Tables;
	}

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
		m_fRecallAt = 0;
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
		if (page > GRAY_E152Page.VULOS_OPTIONS || values[1] >= Tables().ROWS[page] || field > GRAY_E152Field.CRYPTO_MODE)
			return false;
		if (values[3] >= GRAY_PRC152Component.COUNT || values[5] >= GRAY_PRC152Component.NAME_LENGTH || (values[6] & ~(SHOW_VOLUME | SHOW_METER)) > 23)
			return false;
		if (values[15] > GRAY_ListenerSettings.MAX_DIAL_LEVEL || (values[15] && !(values[6] & (SHOW_VOLUME | SHOW_METER))))
			return false;
		if (values[8] < 1 || values[8] > 5 || values[9] < 1 || values[9] > 5 || values[10] > 120 || values[10] % 30)
			return false;
		if (values[11] > 2 || values[12] > 99 || values[13] > GRAY_E152Notice.NO_GPS || values[14] > 3)
			return false;

		// A hand-off may preserve an unfinished edit, but only on its actual menu row.
		if (!FieldAllowed(page, values[1], field))
			return false;
		if (values[4] >= ChoiceCount(field) || (!EditingText(field) && values[5]))
			return false;
		if ((values[6] & 2) && (page != GRAY_E152Page.HOME || field))
			return false;
		draft = fields[7];
		if (draft == "_")
			draft = string.Empty;
		int length = draft.Length();
		if (EditingText(field) || field == GRAY_E152Field.PRESET_TYPE)
		{
			if (length != GRAY_PRC152Component.NAME_LENGTH)
				return false;
			for (int i; i < length; i++)
			{
				if (GRAY_PRC152Component.KEYPAD_CHARACTERS.IndexOf(draft.Substring(i, 1)) < 0)
					return false;
			}
			return field != GRAY_E152Field.PRESET_TYPE || !draft.Trim().IsEmpty();
		}
		if (field == GRAY_E152Field.RX_ONLY || field == GRAY_E152Field.TX_SOURCE || field == GRAY_E152Field.TX_CONFIRM)
		{
			return length == 6 && draft.ToInt().ToString(6) == draft && GRAY_FrequencyEntry.OnDial(draft.ToInt(), 30000, 512000, 25);
		}
		if (Numeric(field))
		{
			if (length > 7 || ((field == GRAY_E152Field.RECALL || field == GRAY_E152Field.NUMBER) && length > 2))
				return false;
			return !length || draft.ToInt().ToString(length) == draft;
		}
		return length == 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool EditingText(int field)
	{
		return field == GRAY_E152Field.NAME || field == GRAY_E152Field.DESCRIPTION;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool FieldAllowed(int page, int row, int field)
	{
		if (!field || field == FieldAt(page, row))
			return true;
		switch (field)
		{
			case GRAY_E152Field.TUNE:
				return page == GRAY_E152Page.HOME || page == GRAY_E152Page.DETAIL;
			case GRAY_E152Field.PREVIEW:
				return page == GRAY_E152Page.HOME;
			case GRAY_E152Field.DESCRIPTION:
				return page == GRAY_E152Page.SYSTEM && row == 0;
			case GRAY_E152Field.PRESET_TYPE:
				return page == GRAY_E152Page.VULOS && row == 0;
			case GRAY_E152Field.RX_ONLY:
			case GRAY_E152Field.TX_SOURCE:
			case GRAY_E152Field.TX_CONFIRM:
				return page == GRAY_E152Page.VULOS && row == 1;
			case GRAY_E152Field.VOICE_MODE:
			case GRAY_E152Field.MODULATION:
				return page == GRAY_E152Page.VULOS && row == 3;
			case GRAY_E152Field.USER_POWER:
				return page == GRAY_E152Page.VULOS && row == 4;
		}
		return false;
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
		// Only the operator who pressed PRE may start a timed retune.
		if (!viewing && m_iField == GRAY_E152Field.PREVIEW)
			EndEdit();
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
				return 4;
			case GRAY_E152Field.USER_POWER:
				return GRAY_PRC152Component.POWER_LEVELS;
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
		else if (field == GRAY_E152Field.DESCRIPTION)
			m_sText = m_Set.Description(m_iProgram);
		if (EditingText(field))
		{
			while (m_sText.Length() < GRAY_PRC152Component.NAME_LENGTH)
				m_sText += " ";
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Numeric(int field)
	{
		return field == GRAY_E152Field.RECALL || field == GRAY_E152Field.NUMBER || field == GRAY_E152Field.FREQUENCY || field == GRAY_E152Field.TUNE;
	}

	//------------------------------------------------------------------------------------------------
	protected void EnterDigit(int digit)
	{
		if (EditingText(m_iField))
		{
			float now = Now();
			if (digit == m_iLastKey && now < m_fTap)
				m_iTap++;
			else
			{
				if (m_iLastKey >= 0)
					m_iCursor = (m_iCursor + 1) % GRAY_PRC152Component.NAME_LENGTH;
				m_iTap = 0;
			}
			string keys = Tables().LETTERS[digit];
			string letter = keys.Substring(m_iTap % keys.Length(), 1);
			m_sText = m_sText.Substring(0, m_iCursor) + letter + m_sText.Substring(m_iCursor + 1, GRAY_PRC152Component.NAME_LENGTH - 1 - m_iCursor);
			m_iLastKey = digit;
			m_fTap = now + 0.8;
			return;
		}
		int limit = 2;
		if (m_iField == GRAY_E152Field.FREQUENCY || m_iField == GRAY_E152Field.TUNE)
			limit = 7;
		if (m_sText.Length() == limit)
			m_sText = string.Empty;
		m_sText += digit.ToString();
	}


	//------------------------------------------------------------------------------------------------
	// The display has four decimals but Reforger tunes in integer kHz.
	// Accept the legacy six-digit entry and the manual's trailing zero.
	protected int EnteredFrequency()
	{
		string digits = m_sText;
		if (digits.Length() == 7)
		{
			if (!digits.EndsWith("0"))
				return 0;
			digits = digits.Substring(0, 6);
		}
		return GRAY_FrequencyEntry.Kilohertz(digits, m_Dial.GetMinFrequency(), m_Dial.GetMaxFrequency(), m_Dial.GetFrequencyResolution());
	}

	//------------------------------------------------------------------------------------------------
	protected void Confirm()
	{
		int channel = m_iProgram;
		switch (m_iField)
		{
			case GRAY_E152Field.PREVIEW:
				CommitPreview();
				return;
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
					if (Keyed() || m_bPTT)
					{
						Notify(GRAY_E152Notice.BUSY);
						return;
					}
					m_Set.Select(channel);
					Page(GRAY_E152Page.HOME, m_iRow);
				}
				else
				{
					m_iProgram = channel;
					Begin(GRAY_E152Field.DESCRIPTION);
				}
				return;
			}
			case GRAY_E152Field.DESCRIPTION:
				if (m_sText.Trim() != m_Set.Description(channel))
					m_Set.SetDescription(channel, m_sText);
				Page(GRAY_E152Page.WAVEFORM);
				return;
			case GRAY_E152Field.TUNE:
			case GRAY_E152Field.FREQUENCY:
			{
				if (m_sText.IsEmpty() && m_iField == GRAY_E152Field.TUNE)
					break;
				int khz = m_Set.Frequency(channel);
				if (!m_sText.IsEmpty())
					khz = EnteredFrequency();
				if (!khz)
				{
					Notify(GRAY_E152Notice.GRID);
					return;
				}
				if (m_iField == GRAY_E152Field.TUNE)
				{
					if (Keyed() || m_bPTT)
					{
						Notify(GRAY_E152Notice.BUSY);
						return;
					}
					m_Set.Operate(GRAY_PRC152Component.TUNE, channel, khz);
					Page(GRAY_E152Page.HOME, m_iRow);
					return;
				}
				Begin(GRAY_E152Field.RX_ONLY, CurrentChoice(GRAY_E152Field.RX_ONLY));
				m_sText = khz.ToString(6);
				return;
			}
			case GRAY_E152Field.RX_ONLY:
				if (!m_iChoice)
				{
					m_iField = GRAY_E152Field.TX_SOURCE;
					return;
				}
				m_Set.Operate(GRAY_PRC152Component.LISTEN_ONLY, channel, m_sText.ToInt());
				break;
			case GRAY_E152Field.TX_SOURCE:
				m_iField = GRAY_E152Field.TX_CONFIRM;
				return;
			case GRAY_E152Field.TX_CONFIRM:
				m_Set.Operate(GRAY_PRC152Component.SIMPLEX, channel, m_sText.ToInt());
				break;
			case GRAY_E152Field.NAME:
				if (!m_Set.NameValid(m_sText, GRAY_PRC152Component.NAME_LENGTH))
				{
					Notify(GRAY_E152Notice.INVALID_NAME);
					return;
				}
				m_iField = GRAY_E152Field.PRESET_TYPE;
				m_iCursor = 0;
				m_iLastKey = -1;
				return;
			case GRAY_E152Field.PRESET_TYPE:
				m_Set.SetChannelName(channel, m_sText);
				break;
			case GRAY_E152Field.TRAFFIC:
				Begin(GRAY_E152Field.VOICE_MODE);
				return;
			case GRAY_E152Field.VOICE_MODE:
				Begin(GRAY_E152Field.MODULATION);
				return;
			case GRAY_E152Field.POWER:
				if (m_iChoice == 3)
				{
					Begin(GRAY_E152Field.USER_POWER, GRAY_PRC152Component.Attenuation(m_Set.Power(channel)));
					return;
				}
				m_Set.SetChannelPower(channel, Tables().POWERS[m_iChoice]);
				break;
			case GRAY_E152Field.USER_POWER:
				m_Set.SetChannelPower(channel, GRAY_PRC152Component.UserPower(m_iChoice));
				break;
			case GRAY_E152Field.SQL:
				m_Set.SetChannelSquelch(channel, m_iChoice);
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
				if (!row)
					return GRAY_E152Field.CRYPTO_MODE;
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
					return GRAY_E152Field.CRYPTO_MODE;
				if (row == 3)
					return GRAY_E152Field.TRAFFIC;
				if (row == 4)
					return GRAY_E152Field.POWER;
				if (row == 5)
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
					if (Tables().POWERS[i] == m_Set.Power(m_iProgram))
						return i;
				}
				return 3;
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
			if (field == GRAY_E152Field.RECALL)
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
			case GRAY_E152Page.PROGRAM:
				if (row == 0)
					Page(GRAY_E152Page.SETTINGS);
				else if (row == 1)
				{
					m_iProgram = m_Set.Channel();
					Page(GRAY_E152Page.SYSTEM);
				}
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
				Page(GRAY_E152Page.SYSTEM);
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
			switch (m_iField)
			{
				case GRAY_E152Field.DESCRIPTION:
					Begin(GRAY_E152Field.NUMBER);
					break;
				case GRAY_E152Field.PRESET_TYPE:
					m_iField = GRAY_E152Field.NAME;
					break;
				case GRAY_E152Field.RX_ONLY:
					m_iField = GRAY_E152Field.FREQUENCY;
					m_iChoice = 0;
					break;
				case GRAY_E152Field.TX_SOURCE:
					m_iField = GRAY_E152Field.RX_ONLY;
					break;
				case GRAY_E152Field.TX_CONFIRM:
					m_iField = GRAY_E152Field.TX_SOURCE;
					break;
				case GRAY_E152Field.USER_POWER:
					Begin(GRAY_E152Field.POWER, 3);
					break;
				case GRAY_E152Field.VOICE_MODE:
					Begin(GRAY_E152Field.TRAFFIC);
					break;
				case GRAY_E152Field.MODULATION:
					Begin(GRAY_E152Field.VOICE_MODE);
					break;
				default:
					EndEdit();
			}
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
	protected bool CanRecall()
	{
		return !m_bViewing && m_Dial && m_Dial.GetRadio() && !Keyed() && !m_bPTT && !WheelOpen()
			&& m_Set.FunctionPosition() == GRAY_PRC152Component.FRONT && !m_Set.CipherPosition()
			&& m_Set.Channel() == m_iRecallChannel && m_Dial.GetFrequency() == m_iRecallKHz;
	}

	//------------------------------------------------------------------------------------------------
	protected void CommitPreview()
	{
		if (CanRecall())
			m_Set.Select(m_iProgram);
		else
			Notify(GRAY_E152Notice.REJECTED);
		EndEdit();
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
		if (Programming() || Keyed() || m_bPTT)
		{
			Notify(GRAY_E152Notice.BUSY);
			return;
		}
		if (m_iPage != GRAY_E152Page.HOME)
			Page(GRAY_E152Page.HOME);
		if (m_iField != GRAY_E152Field.PREVIEW || !CanRecall())
		{
			Begin(GRAY_E152Field.PREVIEW);
			m_iRecallChannel = m_Set.Channel();
			m_iRecallKHz = m_Dial.GetFrequency();
			m_iProgram = m_iRecallChannel;
		}
		m_iProgram = (m_iProgram + GRAY_PRC152Component.COUNT + step) % GRAY_PRC152Component.COUNT;
		m_fRecallAt = Now() + 4;
	}

	//------------------------------------------------------------------------------------------------
	protected void Move(int direction)
	{
		if (EditingText(m_iField))
		{
			m_iCursor = (m_iCursor + GRAY_PRC152Component.NAME_LENGTH + direction) % GRAY_PRC152Component.NAME_LENGTH;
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
			m_iRow = (m_iRow + Tables().ROWS[m_iPage] + direction) % Tables().ROWS[m_iPage];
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
		if (!m_iField && m_iPage > GRAY_E152Page.DETAIL && m_iPage != GRAY_E152Page.WAVEFORM && Tables().ROWS[m_iPage] > 3)
			m_iRow = Math.ClampInt(m_iRow + direction * 3, 0, Tables().ROWS[m_iPage] - 1);
		else
			Move(direction);
	}

	//------------------------------------------------------------------------------------------------
	protected void Key(int id)
	{
		if (m_iField == GRAY_E152Field.PREVIEW && id != GRAY_E152Key.ENTER && id != GRAY_E152Key.CLEAR)
		{
			if (id == GRAY_E152Key.ZERO)
			{
				m_iRow = (m_iRow + 1) % Tables().ROWS[GRAY_E152Page.HOME];
				return;
			}
			EndEdit();
		}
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
			if (EditingText(m_iField) || Numeric(m_iField))
				EnterDigit(id);
			else if (id == GRAY_E152Key.EIGHT && Programming() && !m_iField)
				Page(GRAY_E152Page.HOME);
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
							m_iRow = (m_iRow + 1) % Tables().ROWS[GRAY_E152Page.HOME];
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
			if (m_iField == GRAY_E152Field.PREVIEW)
				EndEdit();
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
		// A bound radio PTT can be pressed and released between display ticks.
		if (m_iField == GRAY_E152Field.PREVIEW)
			EndEdit();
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
			if (m_iField == GRAY_E152Field.PREVIEW)
				EndEdit();
			ReleasePTT();
			StopScan();
		}
		float now = Now();
		if (now < m_fNext)
			return;
		m_fNext = now + 0.12;
		SyncSwitches();
		if (m_iField == GRAY_E152Field.PREVIEW)
		{
			if (!CanRecall())
				EndEdit();
			else if (now >= m_fRecallAt)
				CommitPreview();
		}
		if (inspecting && m_iLastPosition == GRAY_PRC152Component.SCAN && !m_iLastCipher)
			Scan(now);
		Draw();
	}

	//------------------------------------------------------------------------------------------------
	protected string MHz(int khz)
	{
		int whole = khz / 1000;
		return whole.ToString(3) + "." + (khz % 1000).ToString(3) + "0";
	}

	//------------------------------------------------------------------------------------------------
	protected string PowerLevel(int mw)
	{
		switch (mw)
		{
			case 250:
				return "LOW";
			case 2000:
				return "MEDIUM";
			case 5000:
				return "HIGH";
		}
		return "USER";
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
		int whole = mw / 1000;
		return whole.ToString() + "." + (mw % 1000).ToString(3) + "W";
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
			return Tables().NOTICES[m_iNotice];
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
			return Tables().NOTICES[m_iNotice];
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
	protected string StatusStrip(int activity, out int meter)
	{
		string first = "R ";
		if (activity == 1)
			first = "T ";
		meter = -1;
		if (Now() < m_fMeterUntil)
		{
			first += "VOL";
			meter = Math.ClampInt(DisplayLevel() * 100 / GRAY_ListenerSettings.MAX_DIAL_LEVEL, 0, 100);
		}
		else
			first += "BAT";
		if (Monitor())
			return first + "      VULOS MON  PT";
		return first + "      VULOS NOI  PT";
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

		bool preview = m_iField == GRAY_E152Field.PREVIEW;
		if (preview)
		{
			channel = m_iProgram;
			memory = m_iProgram;
			khz = m_Set.Frequency(memory);
		}
		int meter;
		int activity = Status();
		string first = StatusStrip(activity, meter);
		string second, third, fourth;
		switch (m_iRow)
		{
			case 0:
			case 3:
				if (channel >= 0)
					second = (channel + 1).ToString(2) + " - " + m_Set.ChannelName(channel).Trim();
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
		if (preview && (m_iRow == 1 || m_iRow == 2))
		{
			if (m_iRow == 2)
				second = "25K   FM   VOICE";
			second = (second + "                 ").Substring(0, 17) + "PRE" + (memory + 1).ToString(2);
		}
		m_LCD.Harris(first, second, third, EquipmentStatus(fourth), m_bLit, m_iBrightness, m_iContrast, meter, activity, m_iRow + 1, preview);
	}


	//------------------------------------------------------------------------------------------------
	protected void DrawField()
	{
		string title = "PGM - " + (m_iProgram + 1).ToString(2) + " - VULOS";
		string prompt;
		string footer = "ENT CONTINUE   CLR BACK";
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
				prompt = "SYSTEM PRESET NUMBER";
				footer = "01-99   PRE +/- SCROLL";
				if (value.IsEmpty())
					value = (m_iProgram + 1).ToString(2);
				count = value.Length();
				if (count == 2 && value.ToInt() > 0)
					value += " - " + m_Set.ChannelName(value.ToInt() - 1);
				break;
			case GRAY_E152Field.DESCRIPTION:
			case GRAY_E152Field.NAME:
				prompt = "PRESET NAME";
				if (m_iField == GRAY_E152Field.DESCRIPTION)
				{
					title = "PGM - SYS PRESETS - " + (m_iProgram + 1).ToString(2);
					prompt = "PRESET DESCRIPTION";
				}
				start += m_iCursor;
				count = 1;
				break;
			case GRAY_E152Field.PRESET_TYPE:
				prompt = "PRESET TYPE";
				value = "LOS";
				break;
			case GRAY_E152Field.TUNE:
			case GRAY_E152Field.FREQUENCY:
				title += " - FREQ";
				prompt = "RX FREQUENCY";
				footer = "030-512 MHZ   25 KHZ";
				if (m_iField == GRAY_E152Field.TUNE)
				{
					title = "TEMPORARY OVERRIDE";
					prompt = "RX / TX FREQUENCY";
				}
				if (value.IsEmpty())
				{
					if (m_iField == GRAY_E152Field.TUNE)
						value = MHz(m_Dial.GetFrequency());
					else
						value = MHz(m_Set.Frequency(m_iProgram));
				}
				else
				{
					value = GRAY_FrequencyEntry.Display(value, m_Dial.GetMaxFrequency());
					if (m_sText.Length() == 6)
						value += "0";
				}
				count = value.Length();
				value += " MHZ";
				break;
			case GRAY_E152Field.POWER:
				title += " - PWR";
				prompt = "TX POWER LEVEL";
				if (m_iChoice == 3)
					value = "USER";
				else
					value = PowerLevel(Tables().POWERS[m_iChoice]) + "  " + Watts(Tables().POWERS[m_iChoice]);
				break;
			case GRAY_E152Field.USER_POWER:
				title += " - PWR";
				prompt = "USER TX POWER LEVEL";
				value = m_iChoice.ToString(2) + " DB DOWN  " + Watts(GRAY_PRC152Component.UserPower(m_iChoice));
				count = 2;
				break;
			case GRAY_E152Field.RX_ONLY:
				title += " - FREQ";
				prompt = "RECEIVE ONLY";
				value = "NO";
				if (m_iChoice)
					value = "YES";
				break;
			case GRAY_E152Field.TX_SOURCE:
			case GRAY_E152Field.TX_CONFIRM:
				title += " - FREQ";
				prompt = "TX FREQUENCY";
				value = "USE RX FREQ";
				if (m_iField == GRAY_E152Field.TX_CONFIRM)
				{
					value = MHz(m_sText.ToInt()) + " MHZ";
					footer = "ENT SAVE       CLR BACK";
				}
				break;
			case GRAY_E152Field.CRYPTO_MODE:
				if (m_iPage == GRAY_E152Page.VULOS_OPTIONS)
					title = "OPT - VULOS - COMSEC";
				prompt = "CRYPTO MODE";
				value = "NONE   PT";
				break;
			case GRAY_E152Field.TRAFFIC:
				prompt = "TRAFFIC MODE";
				value = "VOICE";
				break;
			case GRAY_E152Field.VOICE_MODE:
				prompt = "VOICE MODE";
				value = "CLR";
				break;
			case GRAY_E152Field.MODULATION:
				prompt = "MODULATION TYPE";
				value = "FM";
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
		m_LCD.Panel(title, " " + prompt, "  " + value, Footer(footer), lit, light, contrast, 2, start, count);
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
				m_aRows.Insert("COMSEC      PT");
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
			case GRAY_E152Page.VULOS:
				m_aRows.Insert("GENERAL CONFIG");
				m_aRows.Insert("FREQUENCY   " + MHz(m_Set.Frequency(m_iProgram)));
				m_aRows.Insert("COMSEC      PT");
				m_aRows.Insert("TRAFFIC     VOICE");
				m_aRows.Insert("TX POWER    " + PowerLevel(m_Set.Power(m_iProgram)));
				m_aRows.Insert("SQUELCH     " + m_Set.ChannelSquelch(m_iProgram).ToString());
				m_aRows.Insert("EXIT");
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
		return " " + mark + " " + (row + 1).ToString(2) + "  " + m_Set.ChannelName(row).Trim();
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
		else if (m_iField == GRAY_E152Field.PREVIEW)
			Home();
		else if (m_iField)
			DrawField();
		else if (m_iPage <= GRAY_E152Page.DETAIL)
			Home();
		else if (m_iPage == GRAY_E152Page.WAVEFORM)
		{
			string wave = Tables().WAVEFORMS[m_iRow];
			if (m_iRow)
				wave += "  N/A";
			m_LCD.Panel("PGM - SYS PRESETS - " + (m_iProgram + 1).ToString(2), " PRESET WAVEFORM", "  " + wave, Footer("6/9 SCROLL  ENT CONTINUE"),
				m_bLit, m_iBrightness, m_iContrast, 2, 2, Tables().WAVEFORMS[m_iRow].Length());
		}
		else
		{
			string heading = Footer(MenuRows());
			int meter = -2;
			if ((m_iPage == GRAY_E152Page.OPTIONS || m_iPage == GRAY_E152Page.RADIO_OPTIONS || m_iPage == GRAY_E152Page.VULOS_OPTIONS)
				&& (!m_iNotice || Now() >= m_fNotice))
				heading = StatusStrip(Status(), meter);
			int first = Math.ClampInt(m_iRow - 1, 0, Math.Max(0, Tables().ROWS[m_iPage] - 3));
			if (m_iPage == GRAY_E152Page.OPTIONS && m_iRow < 3)
				first = 0;
			m_LCD.Panel(heading, MenuLine(first), MenuLine(first + 1), MenuLine(first + 2), m_bLit, m_iBrightness, m_iContrast,
				m_iRow - first + 1, 1, -1, meter, first > 0, first + 3 < Tables().ROWS[m_iPage]);
		}
	}
}

//! Build the shared lookup tables once outside the Game module static initializer.
class GRAY_PRC152ConsoleTables
{
	// Row bounds are checked before restoring a page or indexing a list. The scan
	// editor draws a three-entry window of the 99 memories without building 99 rows.
	// HOME uses its row for the four operating screens, including during a hand-off.
	int ROWS[13] = {4, 1, 3, 4, 4, 3, 3, 3, 4, 7, 99, 2, 2};
	int POWERS[3] = {250, 2000, 5000};
	string WAVEFORMS[4] = {"VULOS", "SINCGARS", "HAVEQUICK II", "HPW"};
	string LETTERS[10] = {" 0-", "ABC1", "DEF2", "GHI3", "JKL4", "MNO5", "PQR6", "STU7", "VWX8", "YZ?9"};
	string NOTICES[18] = {
		"", "NO POUCH SPACE", "NO SPARE ANTENNA", "NOT CHANGED", "TX TIMEOUT",
		"ENTER 01-99", "CHECK FREQ AND STEP", "TURN SELECTOR TO F", "TRANSMIT INHIBITED",
		"NOT AVAILABLE", "LOCKED - CLR TO UNLOCK", "KEYPAD UNLOCKED", "NAME REQUIRED",
		"KEEP ONE SCAN PRESET", "MONITOR ON", "MONITOR OFF", "RADIO BUSY", "NO SPARE GPS ANTENNA"
	};
}

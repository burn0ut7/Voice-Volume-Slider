//! The normal net screen and frequency screen are two views of the
//! same live net. A star marks unsaved operating overrides.
class GRAY_FalconMachine : GRAY_FalconProgram
{
	protected ref GRAY_FalconFrame m_Frame = new GRAY_FalconFrame();

	//------------------------------------------------------------------------------------------------
	override int ClockShift()
	{
		int contrast = m_iContrast;
		if (m_iPage == GRAY_EFalconPage.CONTRAST)
			contrast = m_iChoice;
		int flags = m_Frame.Cursor | (contrast << 13);
		if (m_fVolumeUntil && (m_iPage == GRAY_EFalconPage.HOME || m_iPage == GRAY_EFalconPage.OVERRIDE))
			flags |= 1 << 16;
		if (m_iPage == GRAY_EFalconPage.INTENSITY)
			flags |= m_iChoice << 17;
		return flags;
	}

	//------------------------------------------------------------------------------------------------
	protected string Header()
	{
		string indicator = "R";
		if (m_fCarrierUntil)
			indicator = "T";
		string meter = "BAT";
		if (Mounted())
			meter = "VAU";
		if (m_fVolumeUntil)
			meter = "VOL";
		string mode = "NORM";
		if (m_bScan)
			mode = "SCAN";
		return indicator + " " + meter + "        " + mode + "     PT";
	}

	//------------------------------------------------------------------------------------------------
	protected void Operation()
	{
		string star = " ";
		if (m_bChanged)
			star = "*";
		string title = m_iChannel.ToString(2) + star + m_Operating.Label;
		if (m_bScan && !m_bManual && !m_fFirstSignal)
		{
			m_Frame.Lines(Header(), "       SCANNING", title, "PRESS CLR FOR MANUAL");
			return;
		}
		if (m_bScan && m_bManual)
			title += " MANUAL";
		if (m_bSecond || m_Operating.ReceiveOnly || m_Operating.Transmit10Hz != m_Operating.Receive10Hz)
		{
			string transmit = "T " + GRAY_FalconNet.MHz(m_Operating.Transmit10Hz);
			if (m_Operating.ReceiveOnly)
				transmit = "  RECEIVE ONLY";
			m_Frame.Lines(Header(), title, "R " + GRAY_FalconNet.MHz(m_Operating.Receive10Hz), transmit);
		}
		else
		{
			string mode = "FM";
			if (m_Operating.AM)
				mode = "AM";
			string sql = GRAY_FalconNet.SQLName(m_Operating.Squelch);
			m_Frame.Lines(Header(), title, "LOS  VOC OFF  " + mode + "   " + sql, "TYPE ADF DATA MODE SQL");
		}
		if (!Frequency())
			m_Frame.Lines(Header(), title, "NET NOT PROGRAMMED", "TX INHIBIT");
		if (m_iPage != GRAY_EFalconPage.OVERRIDE)
			return;
		if (!m_iChoice)
			m_Frame.Select(1, 0, 2);
		else if (m_iChoice == 1)
		{
			m_Frame.Third = "R " + GRAY_FalconNet.MHz(m_Operating.Receive10Hz);
			m_Frame.Select(2, 2, 9);
		}
		else
		{
			m_Frame.Third = "ANALOG SQUELCH   " + GRAY_FalconNet.SQLName(m_Operating.Squelch);
			m_Frame.Select(2, 17, 5);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GridScreen()
	{
		string top = "PGM                   PT";
		if (m_iPage == GRAY_EFalconPage.EDIT)
			top = m_iProgram.ToString(2) + " " + Target().Label + "  PGM";
		else if (m_iPage == GRAY_EFalconPage.OPTIONS)
			top = "OPT                   PT";
		else if (m_iPage == GRAY_EFalconPage.SCAN)
			top = "PGM - SCAN            PT";
		m_Frame.Lines(top, "", "", "USE < > TO SELECT ITEM");
		string line;
		int row = 1;
		foreach (int i, string token : m_aItems)
		{
			if ((m_aItems.Count() == 6 && i == 3) || line.Length() + token.Length() + 1 > 24)
			{
				m_Frame.Second = line;
				line = string.Empty;
				row = 2;
			}
			if (!line.IsEmpty())
				line += " ";
			if (m_iChoice == i)
				m_Frame.Select(row, line.Length(), token.Length());
			line += token;
		}
		if (row == 2)
			m_Frame.Third = line;
		else
			m_Frame.Second = line;
	}

	//------------------------------------------------------------------------------------------------
	protected string Prompt()
	{
		switch (m_iPage)
		{
			case GRAY_EFalconPage.MODE:
				return "OPERATING MODE";
			case GRAY_EFalconPage.LIGHT:
				return "BACKLIGHT";
			case GRAY_EFalconPage.INTENSITY:
				return "BACKLIGHT INTENSITY";
			case GRAY_EFalconPage.CONTRAST:
				return "DISPLAY CONTRAST";
			case GRAY_EFalconPage.ZERO:
				return "ZERO BLACK DATA?";
			case GRAY_EFalconPage.ACTIVE:
				return "ACTIVATE IN LIST?";
			case GRAY_EFalconPage.TYPE:
				return "NET TYPE";
			case GRAY_EFalconPage.LISTEN:
				return "RECEIVE ONLY?";
			case GRAY_EFalconPage.NAME:
				return "CHANGE NET NAME";
			case GRAY_EFalconPage.MODULATION:
				return "MODULATION";
			case GRAY_EFalconPage.PORT:
				return "DATA/VOICE";
			case GRAY_EFalconPage.DEVIATION:
				return "FM DEVIATION";
			case GRAY_EFalconPage.SYNC:
				return "SYNC/ASYNC SELECT";
			case GRAY_EFalconPage.RATE:
				return "BAUD RATE";
			case GRAY_EFalconPage.DIGITAL:
				return "DIGITAL SQUELCH";
			case GRAY_EFalconPage.SQL:
				return "ANALOG SQUELCH";
			case GRAY_EFalconPage.NOISE:
				return "NOISE SQUELCH LEVEL";
			case GRAY_EFalconPage.POWER:
				return "TX POWER LEVEL";
			case GRAY_EFalconPage.ALWAYS_LIT:
				return "CONST. LIGHT OPTION";
			case GRAY_EFalconPage.SCAN_NET:
				return "SELECT SCAN NET";
			case GRAY_EFalconPage.SCAN_INCLUDE:
				return "INCLUDE IN SCAN?";
			case GRAY_EFalconPage.SCAN_TX:
				return "PRIORITY TX SCAN NET";
			case GRAY_EFalconPage.SCAN_RX_ENABLE:
				return "ENABLE PRIORITY RX?";
			case GRAY_EFalconPage.SCAN_RX:
				return "PRIORITY RX SCAN NET";
			case GRAY_EFalconPage.HANG:
				return "HANG TIME IN SECONDS";
			case GRAY_EFalconPage.HOLD_ENABLE:
				return "ENABLE HOLD TIME?";
			case GRAY_EFalconPage.HOLD:
				return "HOLD TIME IN SECONDS";
			case GRAY_EFalconPage.SAVE:
				return "SAVE NET CHANGES?";
		}
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected void Editor()
	{
		int cursor = m_iCursor;
		string label = "PGM                   PT";
		if (m_bOverride)
			label = "OPT                   PT";
		else if (m_iPage >= GRAY_EFalconPage.ACTIVE && m_iPage <= GRAY_EFalconPage.POWER)
			label = m_iProgram.ToString(2) + " " + Target().Label + "  PGM";
		else if (m_iPage <= GRAY_EFalconPage.ZERO)
			label = "KDU                   PT";
		if (m_iPage == GRAY_EFalconPage.NET || m_iPage == GRAY_EFalconPage.SCAN_NET)
		{
			string prompt = "SELECT NET TO MODIFY";
			if (m_bOverride)
				prompt = "SELECT NET";
			else if (m_iPage == GRAY_EFalconPage.SCAN_NET)
				prompt = Prompt();
			m_Frame.Field(label, prompt, m_sDigits + " [" + m_aNets[m_sDigits.ToInt()].Label + "]");
			if (cursor < 0)
				m_Frame.Select(2, 0, 2);
			else
				m_Frame.Select(2, Math.Min(cursor, 1), 1);
			return;
		}
		if (m_iPage == GRAY_EFalconPage.RX || m_iPage == GRAY_EFalconPage.TX)
		{
			string action = "RECEIVE FREQUENCY";
			if (m_iPage == GRAY_EFalconPage.TX)
				action = "TRANSMIT FREQUENCY";
			if (cursor >= 3)
				cursor++;
			m_Frame.Field(label, action, m_sDigits.Substring(0, 3) + "." + m_sDigits.Substring(3, 5), Math.Min(cursor, 8));
			m_Frame.Fourth = "MHZ";
			return;
		}
		string value;
		if (!m_aItems.IsEmpty())
			value = m_aItems[m_iChoice];
		else if (m_iPage == GRAY_EFalconPage.NAME || Numeric())
			value = m_sDigits;
		else if (m_iPage == GRAY_EFalconPage.POWER)
			value = GRAY_FalconNet.Watts(m_iChoice);
		else if (m_iPage == GRAY_EFalconPage.SCAN_TX || m_iPage == GRAY_EFalconPage.SCAN_RX)
			value = m_aScan[m_iChoice].ToString(2) + " " + m_aNets[m_aScan[m_iChoice]].Label;
		else
			value = m_iChoice.ToString();
		m_Frame.Field(label, Prompt(), value, cursor);
	}

	//------------------------------------------------------------------------------------------------
	override string Display()
	{
		if (!Energized())
			return string.Empty;
		if (m_iFunction != GRAY_EFalconSwitch.PT)
		{
			switch (m_iFunction)
			{
				case GRAY_EFalconSwitch.Z_ALL:
					m_Frame.Lines("", "    ZEROIZE PASSED", "     RESET RADIO");
					break;
				case GRAY_EFalconSwitch.LD:
					m_Frame.Lines("LOAD                  LD", "NO FILL DEVICE");
					break;
				case GRAY_EFalconSwitch.RV:
					m_Frame.Lines("RECEIVE VARIABLE      RV", "NO KEY");
					break;
				case GRAY_EFalconSwitch.TD:
					m_Frame.Lines("TIME DELAY            TD", "NO KEY", "TX INHIBIT");
					break;
				default:
					m_Frame.Lines("CIPHER TEXT           CT", "NO KEY", "TX INHIBIT");
					break;
			}
		}
		else if (m_iPage == GRAY_EFalconPage.BOOT || m_iPage == GRAY_EFalconPage.TEST)
			m_Frame.Lines("     AN/PRC-117F", "       RT-1796", "      SELF TEST", "     PLEASE WAIT");
		else if (m_iPage == GRAY_EFalconPage.STATUS)
			m_Frame.Lines("RADIO STATUS", "SELF TEST PASSED", "RT-1796   KDU OK", "ENT");
		else if (m_iPage == GRAY_EFalconPage.HOME || m_iPage == GRAY_EFalconPage.OVERRIDE)
			Operation();
		else if (m_iPage == GRAY_EFalconPage.INFO)
			m_Frame.Lines("AN/PRC-117F", m_sNotice, "", "CLR");
		else if (Grid())
			GridScreen();
		else
			Editor();
		return m_Frame.Encode();
	}
}

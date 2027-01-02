//! Harris Falcon II student guide, LOS fixed-frequency and scan sections.
//! PGM edits a stored net. Operating overrides affect a working copy until SAVE.
class GRAY_FalconProgram : GRAY_FalconReceiver
{
	protected int m_iChoice;
	protected int m_iCursor = -1;
	protected int m_iLastDigit = -1;
	protected int m_iTap;
	protected int m_iBack;
	protected int m_iBackChoice;
	protected int m_iRX;
	protected int m_iTX;
	protected bool m_bActiveDraft;
	protected ref array<string> m_aItems = {};
	protected int m_iScanEdit;

	//------------------------------------------------------------------------------------------------
	protected GRAY_FalconNet Target()
	{
		if (m_bOverride)
			return m_Operating;
		return m_aNets[m_iProgram];
	}

	//------------------------------------------------------------------------------------------------
	protected void Saved()
	{
		if (m_bOverride)
			m_bChanged = true;
		else if (m_iProgram == m_iChannel)
			Recall(m_iProgram);
	}

	//------------------------------------------------------------------------------------------------
	protected void Choices(string values)
	{
		values.Split("|", m_aItems, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void PageAt(int page, int choice = 0)
	{
		m_iPage = page;
		m_iChoice = choice;
		m_iCursor = -1;
		m_iLastDigit = -1;
		m_sDigits = string.Empty;
		m_aItems.Clear();
		switch (page)
		{
			case GRAY_EFalconPage.PGM:
				Choices("NORM|DAMA|SCAN|PORTS|SECUR|CFIG");
				break;
			case GRAY_EFalconPage.NORM:
				Choices("NET|GENERAL|EXCLBAND");
				break;
			case GRAY_EFalconPage.EDIT:
				Choices("FREQ|COMSEC|DATA/VOC|SQ|PWR|NAME");
				break;
			case GRAY_EFalconPage.OPTIONS:
				Choices("COMSEC|RETRANS|TIME|GPS|SAVE|POWER");
				break;
			case GRAY_EFalconPage.MODE:
				Choices("NORMAL|SCAN|TEST|CLONE|BEACON");
				break;
			case GRAY_EFalconPage.LIGHT:
				if (Mounted() || m_bContinuous)
					Choices("OFF|MOMENTARY|ON");
				else
					Choices("OFF|MOMENTARY");
				break;
			case GRAY_EFalconPage.CONFIG:
				Choices("GENERAL|PORTS");
				break;
			case GRAY_EFalconPage.GENERAL:
				Choices("RADIO STATUS|TIME|GPS");
				break;
			case GRAY_EFalconPage.ACTIVE:
			case GRAY_EFalconPage.ZERO:
			case GRAY_EFalconPage.LISTEN:
			case GRAY_EFalconPage.SCAN_INCLUDE:
			case GRAY_EFalconPage.SCAN_RX_ENABLE:
			case GRAY_EFalconPage.HOLD_ENABLE:
			case GRAY_EFalconPage.SAVE:
				Choices("NO|YES");
				break;
			case GRAY_EFalconPage.ALWAYS_LIT:
			case GRAY_EFalconPage.DIGITAL:
				Choices("OFF|ON");
				break;
			case GRAY_EFalconPage.TYPE:
				Choices("LOS FIXED FREQUENCY|SINCGARS FH|HAVEQUICK|DEDICATED SATCOM|DAMA SATCOM");
				break;
			case GRAY_EFalconPage.MODULATION:
				if (Target().HighBand())
					Choices("FM|AM");
				else
					Choices("FM");
				break;
			case GRAY_EFalconPage.PORT:
				Choices("AUTO ON ADF PORT|AUTO ON DATA PORT");
				break;
			case GRAY_EFalconPage.DEVIATION:
				Choices("8.0 KHZ|6.5 KHZ|5.0 KHZ");
				break;
			case GRAY_EFalconPage.SYNC:
				Choices("SYNC|ASYNC");
				break;
			case GRAY_EFalconPage.RATE:
				Choices("16 K|4800|2400|1200|600 TF");
				break;
			case GRAY_EFalconPage.SQL:
				Choices("TONE|NOISE|OFF");
				break;
			case GRAY_EFalconPage.SCAN:
				Choices("LIST|PRIORITY|CONFIG");
				break;
			case GRAY_EFalconPage.NET:
				m_sDigits = m_iProgram.ToString(2);
				break;
			case GRAY_EFalconPage.SCAN_NET:
				m_sDigits = m_iScanEdit.ToString(2);
				break;
			case GRAY_EFalconPage.NAME:
				m_sDigits = Target().Label;
				break;
			case GRAY_EFalconPage.RX:
				m_iRX = Target().Receive10Hz;
				m_sDigits = m_iRX.ToString(8);
				break;
			case GRAY_EFalconPage.TX:
				m_sDigits = m_iTX.ToString(8);
				break;
			case GRAY_EFalconPage.HANG:
				m_sDigits = m_iHang.ToString(2);
				break;
			case GRAY_EFalconPage.HOLD:
				m_sDigits = m_iHold.ToString(2);
				break;
		}
		if (!m_aItems.IsEmpty())
			m_iChoice = Math.ClampInt(m_iChoice, 0, m_aItems.Count() - 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Information(string message)
	{
		m_iBack = m_iPage;
		m_iBackChoice = m_iChoice;
		m_iPage = GRAY_EFalconPage.INFO;
		m_sNotice = message;
	}

	//------------------------------------------------------------------------------------------------
	protected void Finished(int choice)
	{
		Saved();
		if (m_bOverride)
			Home();
		else
			PageAt(GRAY_EFalconPage.EDIT, choice);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReturnPage()
	{
		switch (m_iPage)
		{
			case GRAY_EFalconPage.INFO:
				m_iPage = m_iBack;
				m_iChoice = m_iBackChoice;
				m_sNotice = string.Empty;
				return;
			case GRAY_EFalconPage.NORM:
				PageAt(GRAY_EFalconPage.PGM);
				return;
			case GRAY_EFalconPage.NET:
			case GRAY_EFalconPage.GENERAL:
				PageAt(GRAY_EFalconPage.NORM);
				return;
			case GRAY_EFalconPage.ACTIVE:
				PageAt(GRAY_EFalconPage.NET);
				return;
			case GRAY_EFalconPage.TYPE:
				PageAt(GRAY_EFalconPage.ACTIVE, m_bActiveDraft);
				return;
			case GRAY_EFalconPage.EDIT:
				PageAt(GRAY_EFalconPage.NORM);
				return;
			case GRAY_EFalconPage.RX:
			case GRAY_EFalconPage.TX:
			case GRAY_EFalconPage.LISTEN:
			case GRAY_EFalconPage.NAME:
			case GRAY_EFalconPage.SQL:
			case GRAY_EFalconPage.NOISE:
			case GRAY_EFalconPage.POWER:
			case GRAY_EFalconPage.DIGITAL:
			case GRAY_EFalconPage.MODULATION:
			case GRAY_EFalconPage.PORT:
			case GRAY_EFalconPage.DEVIATION:
			case GRAY_EFalconPage.SYNC:
			case GRAY_EFalconPage.RATE:
				if (m_bOverride)
					Home();
				else
					PageAt(GRAY_EFalconPage.EDIT);
				return;
			case GRAY_EFalconPage.CONFIG:
				PageAt(GRAY_EFalconPage.PGM, 5);
				return;
			case GRAY_EFalconPage.ALWAYS_LIT:
				PageAt(GRAY_EFalconPage.CONFIG);
				return;
			case GRAY_EFalconPage.SCAN:
				PageAt(GRAY_EFalconPage.PGM, 2);
				return;
			case GRAY_EFalconPage.SCAN_INCLUDE:
				PageAt(GRAY_EFalconPage.SCAN_NET);
				return;
			case GRAY_EFalconPage.SCAN_NET:
			case GRAY_EFalconPage.SCAN_TX:
			case GRAY_EFalconPage.SCAN_RX_ENABLE:
			case GRAY_EFalconPage.SCAN_RX:
			case GRAY_EFalconPage.HANG:
			case GRAY_EFalconPage.HOLD_ENABLE:
			case GRAY_EFalconPage.HOLD:
				PageAt(GRAY_EFalconPage.SCAN);
				return;
			case GRAY_EFalconPage.INTENSITY:
			case GRAY_EFalconPage.CONTRAST:
				PageAt(GRAY_EFalconPage.LIGHT, m_iLampMode);
				return;
		}
		Home();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Grid()
	{
		return m_iPage == GRAY_EFalconPage.PGM || m_iPage == GRAY_EFalconPage.NORM || m_iPage == GRAY_EFalconPage.EDIT
			|| m_iPage == GRAY_EFalconPage.OPTIONS || m_iPage == GRAY_EFalconPage.SCAN || m_iPage == GRAY_EFalconPage.GENERAL
			|| m_iPage == GRAY_EFalconPage.CONFIG;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Numeric()
	{
		return m_iPage == GRAY_EFalconPage.NET || m_iPage == GRAY_EFalconPage.RX || m_iPage == GRAY_EFalconPage.TX
			|| m_iPage == GRAY_EFalconPage.SCAN_NET || m_iPage == GRAY_EFalconPage.HANG || m_iPage == GRAY_EFalconPage.HOLD;
	}

	//------------------------------------------------------------------------------------------------
	protected void EnterDigit(int digit)
	{
		if (m_iCursor < 0)
		{
			m_iCursor = 0;
			if (m_sDigits.Length() == 8)
				m_sDigits = "00000000";
			else
				m_sDigits = "00";
		}
		int n = m_sDigits.Length();
		if (m_iCursor >= n)
			return;
		m_sDigits = m_sDigits.Substring(0, m_iCursor) + digit.ToString() + m_sDigits.Substring(m_iCursor + 1, n - m_iCursor - 1);
		m_iCursor++;
	}

	//------------------------------------------------------------------------------------------------
	protected void Letter(int digit)
	{
		if (m_iCursor < 0)
		{
			m_sDigits = string.Empty;
			m_iCursor = 0;
		}
		if (m_iLastDigit >= 0 && digit != m_iLastDigit)
			m_iCursor = Math.Min(m_iCursor + 1, 11);
		string chars = GRAY_PackTables.Get().ALPHABET[digit];
		if (m_iLastDigit == digit)
			m_iTap = (m_iTap + 1) % chars.Length();
		else
			m_iTap = 0;
		m_iLastDigit = digit;
		string suffix;
		if (m_iCursor + 1 < m_sDigits.Length())
			suffix = m_sDigits.Substring(m_iCursor + 1, m_sDigits.Length() - m_iCursor - 1);
		m_sDigits = m_sDigits.Substring(0, m_iCursor) + chars.Substring(m_iTap, 1) + suffix;
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveChoice(int step)
	{
		if (m_iPage == GRAY_EFalconPage.POWER)
		{
			m_iChoice = GRAY_FalconNet.PowerStep(m_iChoice, step, Target().Limit(m_bAmplifier), m_bAmplifier);
			return;
		}
		if (m_iPage == GRAY_EFalconPage.SCAN_TX || m_iPage == GRAY_EFalconPage.SCAN_RX)
		{
			int count = m_aScan.Count();
			if (count)
				m_iChoice = (m_iChoice + step + count) % count;
			return;
		}
		if (m_iPage == GRAY_EFalconPage.NOISE || m_iPage == GRAY_EFalconPage.INTENSITY || m_iPage == GRAY_EFalconPage.CONTRAST)
		{
			m_iChoice = Math.ClampInt(m_iChoice + step, 1, 5);
			return;
		}
		if (m_iPage == GRAY_EFalconPage.OVERRIDE)
		{
			m_iChoice = (m_iChoice + step + 3) % 3;
			return;
		}
		if (!m_aItems.IsEmpty())
			m_iChoice = (m_iChoice + step + m_aItems.Count()) % m_aItems.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected void DirectPower(int step)
	{
		int power = Milliwatts();
		bool rack = m_bAmplifier;
		if (power == m_Operating.Limit(rack) && step > 0)
			power = 0;
		else
			power = GRAY_FalconNet.PowerStep(power, step, m_Operating.Limit(rack), rack);
		if (rack)
			m_Operating.Amplified = Math.Max(5000, power);
		else
			m_Operating.Power = Math.Max(1000, power);
		m_bChanged = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void ConfirmNet()
	{
		GRAY_FalconNet net = Target();
		switch (m_iPage)
		{
			case GRAY_EFalconPage.NET:
				m_iProgram = m_sDigits.ToInt();
				PageAt(GRAY_EFalconPage.ACTIVE, Target().Active);
				return;
			case GRAY_EFalconPage.ACTIVE:
				m_bActiveDraft = m_iChoice != 0;
				PageAt(GRAY_EFalconPage.TYPE);
				return;
			case GRAY_EFalconPage.TYPE:
				if (m_iChoice != 0)
				{
					Information("MODE NOT AVAILABLE");
					return;
				}
				net.Active = m_bActiveDraft;
				if (!m_bActiveDraft)
					ScanMember(m_iProgram, false);
				PageAt(GRAY_EFalconPage.EDIT);
				return;
			case GRAY_EFalconPage.EDIT:
				switch (m_iChoice)
				{
					case 0:
						PageAt(GRAY_EFalconPage.RX);
						return;
					case 1:
						Information("CRYPTO MODE   NONE");
						return;
					case 2:
						if (net.HighBand())
							PageAt(GRAY_EFalconPage.MODULATION, net.AM);
						else
							PageAt(GRAY_EFalconPage.PORT, net.Port);
						return;
					case 3:
						PageAt(GRAY_EFalconPage.DIGITAL);
						return;
					case 4:
						PageAt(GRAY_EFalconPage.POWER, net.Output(m_bAmplifier));
						return;
					case 5:
						PageAt(GRAY_EFalconPage.NAME);
						return;
				}
				return;
			case GRAY_EFalconPage.RX:
			case GRAY_EFalconPage.TX:
				int entered = m_sDigits.ToInt();
				if (!GRAY_FalconNet.Valid(entered / 100))
				{
					m_iCursor = -1;
					Information("INVALID FREQUENCY");
					return;
				}
				if (m_iPage == GRAY_EFalconPage.RX)
				{
					m_iRX = entered;
					m_iTX = m_iRX;
					if (net.Receive10Hz == m_iRX && net.Transmit10Hz)
						m_iTX = net.Transmit10Hz;
					PageAt(GRAY_EFalconPage.TX);
					return;
				}
				m_iTX = entered;
				PageAt(GRAY_EFalconPage.LISTEN, net.ReceiveOnly);
				return;
			case GRAY_EFalconPage.LISTEN:
				net.Tune(m_iRX, m_iTX, m_iChoice != 0);
				Finished(0);
				return;
			case GRAY_EFalconPage.NAME:
				for (int i; i < NETS; i++)
				{
					if (m_sDigits.IsEmpty() || (i != m_iProgram && m_aNets[i].Label == m_sDigits))
					{
						Information("INVALID NET NAME");
						m_iCursor = -1;
						return;
					}
				}
				net.Label = m_sDigits;
				Finished(5);
				return;
			case GRAY_EFalconPage.POWER:
				if (m_bAmplifier)
					net.Amplified = m_iChoice;
				else
					net.Power = m_iChoice;
				Finished(4);
				return;
			case GRAY_EFalconPage.MODULATION:
				net.AM = m_iChoice == 1 && net.HighBand();
				if (net.AM)
					net.Squelch = GRAY_EFalconSQL.NOISE;
				Saved();
				PageAt(GRAY_EFalconPage.PORT, net.Port);
				return;
			case GRAY_EFalconPage.PORT:
				net.Port = m_iChoice;
				Saved();
				if (net.AM)
					PageAt(GRAY_EFalconPage.SYNC, net.Async);
				else
					PageAt(GRAY_EFalconPage.DEVIATION, net.Deviation);
				return;
			case GRAY_EFalconPage.DEVIATION:
				net.Deviation = m_iChoice;
				Saved();
				PageAt(GRAY_EFalconPage.SYNC, net.Async);
				return;
			case GRAY_EFalconPage.SYNC:
				net.Async = m_iChoice == 1;
				Saved();
				PageAt(GRAY_EFalconPage.RATE, net.Rate);
				return;
			case GRAY_EFalconPage.RATE:
				net.Rate = m_iChoice;
				Finished(2);
				return;
			case GRAY_EFalconPage.DIGITAL:
				if (m_iChoice)
					Information("DIGITAL UNAVAILABLE");
				else
					PageAt(GRAY_EFalconPage.SQL, net.Squelch);
				return;
			case GRAY_EFalconPage.SQL:
				if (m_iChoice == GRAY_EFalconSQL.TONE && net.AM)
				{
					Information("FM ONLY");
					return;
				}
				if (m_iChoice == GRAY_EFalconSQL.NOISE)
				{
					PageAt(GRAY_EFalconPage.NOISE, net.Noise);
					return;
				}
				net.Squelch = m_iChoice;
				Finished(3);
				return;
			case GRAY_EFalconPage.NOISE:
				net.Squelch = GRAY_EFalconSQL.NOISE;
				net.Noise = m_iChoice;
				Finished(3);
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ConfirmScan()
	{
		switch (m_iPage)
		{
			case GRAY_EFalconPage.SCAN:
				if (!m_iChoice)
				{
					m_iScanEdit = m_iChannel;
					PageAt(GRAY_EFalconPage.SCAN_NET);
				}
				else if (m_iChoice == 1)
				{
					if (m_aScan.IsEmpty())
						Information("SCAN LIST EMPTY");
					else
						PageAt(GRAY_EFalconPage.SCAN_TX, m_aScan.Find(m_iPriorityTX));
				}
				else
					PageAt(GRAY_EFalconPage.HANG);
				return;
			case GRAY_EFalconPage.SCAN_NET:
				m_iScanEdit = m_sDigits.ToInt();
				PageAt(GRAY_EFalconPage.SCAN_INCLUDE, m_aScan.Contains(m_iScanEdit));
				return;
			case GRAY_EFalconPage.SCAN_INCLUDE:
				if (!ScanMember(m_iScanEdit, m_iChoice == 1))
				{
					if (m_aScan.Count() >= MAX_SCAN)
						Information("SCAN LIST FULL");
					else
						Information("NET NOT ACTIVE");
					return;
				}
				m_iScanEdit = (m_iScanEdit + 1) % NETS;
				PageAt(GRAY_EFalconPage.SCAN_NET);
				return;
			case GRAY_EFalconPage.SCAN_TX:
				m_iPriorityTX = m_aScan[m_iChoice];
				m_bSelectedTX = true;
				PageAt(GRAY_EFalconPage.SCAN_RX_ENABLE, m_bPriority);
				return;
			case GRAY_EFalconPage.SCAN_RX_ENABLE:
				m_bPriority = m_iChoice != 0;
				if (m_bPriority)
					PageAt(GRAY_EFalconPage.SCAN_RX, m_aScan.Find(m_iPriorityRX));
				else
					PageAt(GRAY_EFalconPage.SCAN, 1);
				return;
			case GRAY_EFalconPage.SCAN_RX:
				m_iPriorityRX = m_aScan[m_iChoice];
				PageAt(GRAY_EFalconPage.SCAN, 1);
				return;
			case GRAY_EFalconPage.HANG:
				m_iHang = Math.ClampInt(m_sDigits.ToInt(), 1, 99);
				PageAt(GRAY_EFalconPage.HOLD_ENABLE, m_bHold);
				return;
			case GRAY_EFalconPage.HOLD_ENABLE:
				m_bHold = m_iChoice != 0;
				if (m_bHold)
					PageAt(GRAY_EFalconPage.HOLD);
				else
					PageAt(GRAY_EFalconPage.SCAN, 2);
				return;
			case GRAY_EFalconPage.HOLD:
				m_iHold = Math.ClampInt(m_sDigits.ToInt(), 1, 99);
				PageAt(GRAY_EFalconPage.SCAN, 2);
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Confirm(float now)
	{
		switch (m_iPage)
		{
			case GRAY_EFalconPage.OVERRIDE:
				if (m_iChoice == 0)
				{
					PageAt(GRAY_EFalconPage.NET);
				}
				else if (m_iChoice == 1)
					PageAt(GRAY_EFalconPage.RX);
				else
					PageAt(GRAY_EFalconPage.SQL, m_Operating.Squelch);
				return;
			case GRAY_EFalconPage.MODE:
				if (m_iChoice == 0)
				{
					StopScan();
					Home();
				}
				else if (m_iChoice == 1)
				{
					if (!StartScan(now))
						Information("SCAN LIST EMPTY");
				}
				else if (m_iChoice == 2)
				{
					StopScan();
					PageAt(GRAY_EFalconPage.TEST);
					m_fExpiry = now + 1400;
				}
				else
					Information("MODE NOT AVAILABLE");
				return;
			case GRAY_EFalconPage.LIGHT:
				m_iLampMode = m_iChoice;
				Light(now);
				PageAt(GRAY_EFalconPage.INTENSITY, m_iIntensity);
				return;
			case GRAY_EFalconPage.INTENSITY:
				m_iIntensity = m_iChoice;
				Light(now);
				PageAt(GRAY_EFalconPage.CONTRAST, m_iContrast);
				return;
			case GRAY_EFalconPage.CONTRAST:
				m_iContrast = m_iChoice;
				Home();
				return;
			case GRAY_EFalconPage.ZERO:
				if (m_iChoice)
					ClearProgramming();
				Home();
				return;
			case GRAY_EFalconPage.PGM:
				if (m_iChoice == 0)
					PageAt(GRAY_EFalconPage.NORM);
				else if (m_iChoice == 2)
					PageAt(GRAY_EFalconPage.SCAN);
				else if (m_iChoice == 5)
					PageAt(GRAY_EFalconPage.CONFIG);
				else
					Information("NOT AVAILABLE");
				return;
			case GRAY_EFalconPage.CONFIG:
				if (m_iChoice == 0)
					PageAt(GRAY_EFalconPage.ALWAYS_LIT, m_bContinuous);
				else
					Information("NO DEVICE CONNECTED");
				return;
			case GRAY_EFalconPage.ALWAYS_LIT:
				m_bContinuous = m_iChoice == 1;
				if (!m_bContinuous && !Mounted() && m_iLampMode == 2)
					m_iLampMode = 1;
				Light(now);
				PageAt(GRAY_EFalconPage.CONFIG);
				return;
			case GRAY_EFalconPage.NORM:
				if (m_iChoice == 0)
					PageAt(GRAY_EFalconPage.NET);
				else if (m_iChoice == 1)
					PageAt(GRAY_EFalconPage.GENERAL);
				else
					Information("NO EXCLUSION BANDS");
				return;
			case GRAY_EFalconPage.GENERAL:
				if (!m_iChoice)
					PageAt(GRAY_EFalconPage.STATUS);
				else if (m_iChoice == 1)
					Information(GRAY_ASIPSet.Time(GRAY_EASIPPage.HOURS, 0));
				else
					Information("NO GPS CONNECTED");
				return;
			case GRAY_EFalconPage.OPTIONS:
				switch (m_iChoice)
				{
					case 0:
						Information("CRYPTO MODE   NONE");
						return;
					case 1:
						Information("NO RETRANS CABLE");
						return;
					case 2:
						Information(GRAY_ASIPSet.Time(GRAY_EASIPPage.HOURS, 0));
						return;
					case 3:
						Information("NO GPS CONNECTED");
						return;
					case 4:
						PageAt(GRAY_EFalconPage.SAVE);
						return;
					case 5:
						m_bOverride = true;
						PageAt(GRAY_EFalconPage.POWER, Milliwatts());
						return;
				}
				return;
			case GRAY_EFalconPage.SAVE:
				if (m_iChoice)
				{
					m_aNets[m_iChannel].CopyFrom(m_Operating);
					m_bChanged = false;
				}
				Home();
				return;
			case GRAY_EFalconPage.NET:
				if (m_bOverride)
				{
					int number = m_sDigits.ToInt();
					if (!m_aNets[number].Receive10Hz)
					{
						Information("NET NOT PROGRAMMED");
						return;
					}
					Recall(number);
					Home();
					return;
				}
				ConfirmNet();
				return;
			case GRAY_EFalconPage.INFO:
				ReturnPage();
				return;
			case GRAY_EFalconPage.STATUS:
				Home();
				return;
		}
		if (m_iPage >= GRAY_EFalconPage.SCAN && m_iPage <= GRAY_EFalconPage.HOLD)
			ConfirmScan();
		else
			ConfirmNet();
	}

	//------------------------------------------------------------------------------------------------
	protected bool OperatingKey(int key, float now)
	{
		m_iProgram = m_iChannel;
		switch (key)
		{
			case GRAY_EFalconKey.PAGE:
				m_bSecond = !m_bSecond;
				return true;
			case GRAY_EFalconKey.LIGHT:
				PageAt(GRAY_EFalconPage.LIGHT, m_iLampMode);
				return true;
			case GRAY_EFalconKey.MODE:
				PageAt(GRAY_EFalconPage.MODE, m_bScan);
				return true;
			case GRAY_EFalconKey.CLR:
				if (!m_bScan)
					return false;
				m_bManual = !m_bManual;
				m_iScanIndex = m_aScan.Find(m_iChannel);
				m_fFirstSignal = 0;
				m_fScanDue = 0;
				if (!m_bManual)
					m_fScanDue = now + SCAN_MS;
				return true;
		}
		if (m_bScan)
			return false;
		switch (key)
		{
			case GRAY_EFalconKey.SQ:
				m_bOverride = true;
				PageAt(GRAY_EFalconPage.SQL, m_Operating.Squelch);
				return true;
			case GRAY_EFalconKey.ZERO:
				PageAt(GRAY_EFalconPage.ZERO);
				return true;
			case GRAY_EFalconKey.OPT:
				PageAt(GRAY_EFalconPage.OPTIONS);
				return true;
			case GRAY_EFalconKey.PGM:
				PageAt(GRAY_EFalconPage.PGM);
				return true;
			case GRAY_EFalconKey.RIGHT:
			case GRAY_EFalconKey.LEFT:
			case GRAY_EFalconKey.ENT:
				m_bOverride = true;
				if (key == GRAY_EFalconKey.ENT)
					PageAt(GRAY_EFalconPage.NET);
				else if (m_bSecond)
					PageAt(GRAY_EFalconPage.OVERRIDE, 1);
				else
					PageAt(GRAY_EFalconPage.OVERRIDE);
				return true;
		}
		// CALL has no function in a normal LOS FM net.
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool MenuKey(int key, float now)
	{
		if (key == GRAY_EFalconKey.CLR)
		{
			ReturnPage();
			return true;
		}
		if (key == GRAY_EFalconKey.ENT)
		{
			Confirm(now);
			return true;
		}
		if (m_iPage == GRAY_EFalconPage.INFO || m_iPage == GRAY_EFalconPage.STATUS)
			return false;
		if (key >= 0 && key <= 9 && (Numeric() || m_iPage == GRAY_EFalconPage.NAME))
		{
			if (Numeric())
				EnterDigit(key);
			else
				Letter(key);
			return true;
		}
		int step = 1;
		if (key == GRAY_EFalconKey.LEFT || key == GRAY_EFalconKey.DOWN)
			step = -1;
		else if (key != GRAY_EFalconKey.RIGHT && key != GRAY_EFalconKey.UP)
			return false;
		if (Numeric() || m_iPage == GRAY_EFalconPage.NAME)
		{
			int last = m_sDigits.Length() - 1;
			if (m_iPage == GRAY_EFalconPage.NAME)
				last = Math.Min(11, m_sDigits.Length());
			m_iCursor = Math.ClampInt(m_iCursor + step, 0, last);
			m_iLastDigit = -1;
		}
		else
			MoveChoice(step);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool Press(int key, int step, float now)
	{
		if (key < 0 || step < -1 || step > 1)
			return false;
		Expire(now);
		if (key == GRAY_EASIPKey.BEND)
			return super.Press(key, step, now);
		if (key == GRAY_EASIPKey.BREAKER)
		{
			if (!super.Press(key, step, now))
				return false;
			StopScan();
			Home();
			Light(now);
			if (Energized() && m_iFunction == GRAY_EFalconSwitch.PT)
			{
				m_iPage = GRAY_EFalconPage.BOOT;
				m_fExpiry = now + 1800;
			}
			return true;
		}
		if (key == GRAY_EASIPKey.SELECTOR)
		{
			int next = m_iFunction + step;
			if (!step || next < 0 || next > GRAY_EFalconSwitch.CLR)
				return false;
			SwitchTo(next, now);
			return true;
		}
		if (!Energized() || m_iPage == GRAY_EFalconPage.BOOT || m_iPage == GRAY_EFalconPage.TEST)
			return false;
		if (m_iFunction != GRAY_EFalconSwitch.PT)
			return false;
		if (key == GRAY_EFalconKey.LOUDER || key == GRAY_EFalconKey.SOFTER || key == GRAY_EASIPKey.LEVEL)
		{
			if (key == GRAY_EFalconKey.LOUDER)
				step = 1;
			else if (key == GRAY_EFalconKey.SOFTER)
				step = -1;
			if (!AdjustVolume(step))
				return false;
			m_fVolumeUntil = now + 3500;
			Light(now);
			return true;
		}
		if (m_fCarrierUntil)
			return false;
		if (key == GRAY_EASIPKey.CHANNEL || key == GRAY_EPackKey.PRE_UP || key == GRAY_EPackKey.PRE_DOWN)
		{
			if (key == GRAY_EPackKey.PRE_UP)
				step = 1;
			else if (key == GRAY_EPackKey.PRE_DOWN)
				step = -1;
			if (!step)
				return false;
			Light(now);
			if (m_iPage != GRAY_EFalconPage.HOME)
			{
				Home();
				return true;
			}
			if (!m_bScan)
				return StepPreset(step);
			if (!m_bManual)
				return false;
			ScanStep(step, now);
			return true;
		}
		if (key == GRAY_EASIPKey.POWER && step && !m_bScan)
		{
			DirectPower(step);
			Home();
			Light(now);
			return true;
		}
		if (step || key > GRAY_EFalconKey.ENT)
			return false;
		bool changed;
		if (m_iPage == GRAY_EFalconPage.HOME)
			changed = OperatingKey(key, now);
		else
			changed = MenuKey(key, now);
		if (changed)
			Light(now);
		return changed;
	}
}

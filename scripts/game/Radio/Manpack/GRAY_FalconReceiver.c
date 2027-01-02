//! RT-1796. The front panel, wheel, installed station and nearby mirror
//! all address this one receiver. The KDU never tunes a parallel radio.
class GRAY_FalconReceiver : GRAY_PackReceiver
{
	static const int NETS = 100;
	static const int MAX_SCAN = 10;
	static const int AUTO_SCAN = 1 << 30;
	static const int SCAN_MS = 450;
	protected ref array<ref GRAY_FalconNet> m_aNets = {};
	protected ref GRAY_FalconNet m_Operating = new GRAY_FalconNet();
	protected ref array<int> m_aScan = {};
	protected int m_iProgram;
	protected bool m_bSecond;
	protected bool m_bOverride;
	protected bool m_bChanged;
	protected float m_fVolumeUntil;
	protected float m_fLampUntil;
	protected int m_iLampMode = 1;
	protected int m_iIntensity = 3;
	protected int m_iContrast = 3;
	protected bool m_bContinuous;
	protected bool m_bScan;
	protected bool m_bManual;
	protected bool m_bPriority;
	protected bool m_bVisitPriority;
	protected int m_iScanHome;
	protected int m_iScanIndex;
	protected int m_iPriorityRX;
	protected int m_iPriorityTX;
	protected bool m_bSelectedTX;
	protected int m_iHang = 3;
	protected bool m_bHold;
	protected int m_iHold = 99;
	protected float m_fScanDue;
	protected float m_fFirstSignal;

	//------------------------------------------------------------------------------------------------
	override void Issue(int carrier, int mw, bool on, array<int> presets = null)
	{
		if (presets && presets.IsEmpty())
			presets = null;
		m_aNets.Clear();
		m_aScan.Clear();
		m_iFunction = GRAY_EFalconSwitch.OFF;
		if (on)
			m_iFunction = GRAY_EFalconSwitch.PT;
		for (int i; i < NETS; i++)
		{
			int khz;
			if (presets && i < presets.Count())
				khz = presets[i];
			else if (!presets && i < 10 && GRAY_FalconNet.Valid(carrier))
				khz = carrier + i * 200;
			if (!GRAY_FalconNet.Valid(khz))
				khz = 0;
			GRAY_FalconNet net = new GRAY_FalconNet(i, khz);
			if (presets)
				net.Active = khz > 0;
			if (mw > 0)
				net.Power = GRAY_FalconNet.PowerStep(mw, 0, 20000, false);
			m_aNets.Insert(net);
		}
		if (m_aNets[0].Active)
			Recall(0);
		else if (!StepPreset(1))
			Recall(0);
		m_iPage = GRAY_EFalconPage.HOME;
	}

	//------------------------------------------------------------------------------------------------
	protected void Recall(int number)
	{
		m_iChannel = number;
		m_Operating.CopyFrom(m_aNets[number]);
		m_bChanged = false;
		m_bOverride = false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool StepPreset(int step)
	{
		if (m_fCarrierUntil || !step)
			return false;
		for (int i = 1; i <= NETS; i++)
		{
			int n = (m_iChannel + step * i + NETS) % NETS;
			if (m_aNets[n].Active && m_aNets[n].Receive10Hz)
			{
				Recall(n);
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearProgramming()
	{
		StopScan();
		for (int i; i < NETS; i++)
			m_aNets[i] = new GRAY_FalconNet(i);
		m_aScan.Clear();
		m_bPriority = false;
		m_iPriorityTX = 0;
		m_bSelectedTX = false;
		m_iPriorityRX = 0;
		Recall(0);
	}

	//------------------------------------------------------------------------------------------------
	//! A scan that has not stopped on a call keys the selected TX priority.
	//! When stopped or stepping manually, answer on the displayed net.
	protected bool PriorityCall()
	{
		return m_bScan && !m_bManual && !m_fFirstSignal;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_FalconNet CallNet()
	{
		if (PriorityCall())
			return m_aNets[m_iPriorityTX];
		return m_Operating;
	}

	//------------------------------------------------------------------------------------------------
	//! Only publish a changeover target if the native dial needs one.
	int Changeover()
	{
		GRAY_FalconNet net = CallNet();
		if (!InService() || net.ReceiveOnly || !net.Transmit10Hz)
			return 0;
		if (PriorityCall() || net.Transmit10Hz != net.Receive10Hz)
			return net.TransmitKHz();
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	override void Transmission(float now, float until)
	{
		if (until && !m_fCarrierUntil && PriorityCall())
		{
			Recall(m_iPriorityTX);
			m_fFirstSignal = now;
		}
		if (m_bScan && !m_bManual && m_fCarrierUntil && !until)
			m_fScanDue = now + m_iHang * 1000;
		super.Transmission(now, until);
	}

	//------------------------------------------------------------------------------------------------
	override int Frequency()
	{
		if (m_fCarrierUntil)
			return m_Operating.TransmitKHz();
		return m_Operating.ReceiveKHz();
	}

	//------------------------------------------------------------------------------------------------
	override int Milliwatts()
	{
		return m_Operating.Output(m_bAmplifier);
	}

	//------------------------------------------------------------------------------------------------
	override bool Energized()
	{
		return Feed() && m_iFunction > GRAY_EFalconSwitch.OFF && m_iFunction < GRAY_EFalconSwitch.CLR;
	}

	//------------------------------------------------------------------------------------------------
	override bool InService()
	{
		return Energized() && m_iFunction == GRAY_EFalconSwitch.PT && m_iPage != GRAY_EFalconPage.BOOT
			&& m_iPage != GRAY_EFalconPage.TEST && Frequency() != 0;
	}

	//------------------------------------------------------------------------------------------------
	override int Circuit(bool supplied)
	{
		return super.Circuit(supplied) | (m_Operating.Noise << 16);
	}

	//------------------------------------------------------------------------------------------------
	override int Controls()
	{
		int word = super.Controls() | (m_iChannel << 21);
		if (!Frequency())
			word |= 1 << 14;
		if (m_Operating.Squelch == GRAY_EFalconSQL.OFF)
			word |= MONITOR;
		if (m_Operating.Squelch != GRAY_EFalconSQL.TONE)
			word |= NO_TONE;
		if (m_Operating.AM)
			word |= AM;
		if (m_bScan && !m_bManual)
			word |= AUTO_SCAN;
		// One native dial. Do not key a split net on its receive frequency.
		GRAY_FalconNet target = CallNet();
		if (!InService() || target.ReceiveOnly || !target.Transmit10Hz)
			word |= INHIBIT;
		return word;
	}

	//------------------------------------------------------------------------------------------------
	override void Install(bool rack, bool amplifier, float now)
	{
		super.Install(rack, amplifier, now);
		if (!rack && !m_bContinuous && m_iLampMode == 2)
			m_iLampMode = 1;
		Light(now);
	}

	//------------------------------------------------------------------------------------------------
	protected void Light(float now)
	{
		m_fLampUntil = 0;
		m_iLight = 0;
		if (!Energized() || !m_iLampMode)
			return;
		m_iLight = m_iIntensity;
		if (m_iLampMode == 1)
			m_fLampUntil = now + 10000;
	}

	//------------------------------------------------------------------------------------------------
	protected void Home()
	{
		m_iPage = GRAY_EFalconPage.HOME;
		m_bOverride = false;
		m_sDigits = string.Empty;
		m_sNotice = string.Empty;
		m_fExpiry = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void SwitchTo(int position, float now)
	{
		bool wasOff = !Energized();
		m_fCarrierUntil = 0;
		StopScan();
		Home();
		m_iFunction = position;
		m_fVolumeUntil = 0;
		if (position == GRAY_EFalconSwitch.CLR)
			ClearProgramming();
		else if (position == GRAY_EFalconSwitch.OFF)
			Recall(m_iChannel);
		else if (wasOff && position <= GRAY_EFalconSwitch.TD)
		{
			m_iPage = GRAY_EFalconPage.BOOT;
			m_fExpiry = now + 1800;
		}
		Light(now);
	}

	//------------------------------------------------------------------------------------------------
	override void NativePower(bool on, float now)
	{
		if (on)
			SwitchTo(GRAY_EFalconSwitch.PT, now);
		else
			SwitchTo(GRAY_EFalconSwitch.OFF, now);
	}

	//------------------------------------------------------------------------------------------------
	override bool NativeTune(int khz, float now)
	{
		Expire(now);
		if (!InService() || m_fCarrierUntil || !GRAY_FalconNet.Valid(khz) || m_bScan)
			return false;
		// An operating-screen override is volatile until OPT > SAVE.
		m_Operating.Tune(khz * 100, khz * 100, m_Operating.ReceiveOnly);
		m_bChanged = true;
		Home();
		m_bSecond = true;
		Light(now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool ScanMember(int number, bool include)
	{
		int index = m_aScan.Find(number);
		if (include)
		{
			if (!m_aNets[number].Receive10Hz || !m_aNets[number].Active)
				return false;
			if (index < 0)
			{
				if (m_aScan.Count() == MAX_SCAN)
					return false;
				m_aScan.Insert(number);
				m_aScan.Sort();
			}
		}
		else if (index >= 0)
			m_aScan.RemoveOrdered(index);
		if (!m_aScan.Contains(m_iPriorityTX))
			m_bSelectedTX = false;
		if (!m_aScan.IsEmpty())
		{
			if (!m_bSelectedTX)
				m_iPriorityTX = m_aScan[0];
			if (!m_aScan.Contains(m_iPriorityRX))
				m_iPriorityRX = m_aScan[0];
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool StartScan(float now)
	{
		if (m_aScan.IsEmpty() || m_fCarrierUntil)
			return false;
		if (!m_bScan)
			m_iScanHome = m_iChannel;
		m_bScan = true;
		m_bManual = false;
		m_bVisitPriority = m_bPriority;
		m_iScanIndex = -1;
		Home();
		ScanStep(1, now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void StopScan()
	{
		if (!m_bScan)
			return;
		m_bScan = false;
		m_bManual = false;
		m_fScanDue = 0;
		m_fFirstSignal = 0;
		Recall(m_iScanHome);
	}

	//------------------------------------------------------------------------------------------------
	protected void ScanStep(int step, float now)
	{
		if (m_aScan.IsEmpty())
		{
			StopScan();
			return;
		}
		int target = m_iPriorityRX;
		int count = m_aScan.Count();
		if (m_bManual || !m_bVisitPriority)
		{
			m_iScanIndex = (m_iScanIndex + step + count) % count;
			if (m_bPriority && !m_bManual && count > 1 && m_aScan[m_iScanIndex] == m_iPriorityRX)
				m_iScanIndex = (m_iScanIndex + step + count) % count;
			target = m_aScan[m_iScanIndex];
		}
		m_bVisitPriority = m_bPriority && !m_bVisitPriority;
		Recall(target);
		m_fFirstSignal = 0;
		m_fScanDue = 0;
		if (!m_bManual)
			m_fScanDue = now + SCAN_MS;
	}

	//! A local listener reports only an already audible, current dwell.
	//! No frequencies, privileges or new dial are accepted from the client.
	bool Heard(int net, float now)
	{
		if (!m_bScan || m_bManual || m_fCarrierUntil || net != m_iChannel || !InService() || now >= m_fScanDue)
			return false;
		if (!m_fFirstSignal)
			m_fFirstSignal = now;
		m_fScanDue = now + m_iHang * 1000;
		if (m_bHold)
			m_fScanDue = Math.Min(m_fScanDue, m_fFirstSignal + m_iHold * 1000);
		Commit();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override float Expiry()
	{
		return Earlier(Earlier(super.Expiry(), m_fLampUntil), Earlier(m_fVolumeUntil, m_fScanDue));
	}

	//------------------------------------------------------------------------------------------------
	override void Expire(float now)
	{
		super.Expire(now);
		if (m_fVolumeUntil && now >= m_fVolumeUntil)
			m_fVolumeUntil = 0;
		if (m_fLampUntil && now >= m_fLampUntil)
		{
			m_fLampUntil = 0;
			m_iLight = 0;
		}
		if (m_fExpiry && now >= m_fExpiry)
		{
			m_fExpiry = 0;
			if (m_iPage == GRAY_EFalconPage.TEST)
				m_iPage = GRAY_EFalconPage.STATUS;
			else
				Home();
		}
		if (m_fScanDue && now >= m_fScanDue)
		{
			if (m_fCarrierUntil)
				m_fScanDue = m_fCarrierUntil + m_iHang * 1000;
			else
				ScanStep(1, now);
		}
	}
}

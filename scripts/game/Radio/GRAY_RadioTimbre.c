// Single presets for the receiver comparison and signal lab. The live filter
// belongs to the normal radio FX bus and must have just one owner at a time.
class GRAY_RadioTimbre
{
	static const int STOCK = 3;
	static const ResourceName AIR = "{7DF903C43659F103}sounds/VON/GRAY_LocalVariables_VON.conf";
	protected int m_iCurrent = STOCK;
	protected int m_iMode;
	protected int m_iTake;
	protected float m_fFirst;
	protected float m_fLast;
	protected bool m_bReceiving;
	protected bool m_bFailed;

	//------------------------------------------------------------------------------------------------
	static string Name(int profile)
	{
		string labels[6] = {"Lab", "Field FM", "Patrol", "Stock EQ", "Classic", "Modern"};
		return labels[profile];
	}

	//------------------------------------------------------------------------------------------------
	// Use the same order for single-phrase comparisons and live calls.
	static int Order(int step)
	{
		return (STOCK + step) % 4;
	}

	//------------------------------------------------------------------------------------------------
	static bool Write(string name, float value, ResourceName vars, GRAY_RadioSignalMeter meter)
	{
		bool ok = AudioSystem.SetVariableByName(name, value, vars);
		if (meter)
			meter.Record(ok);
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	static bool Apply(int profile, bool air, GRAY_RadioSignalMeter meter = null)
	{
		float hp[6] = {750, 350, 500, 1200, 625, 375};
		float lp[6] = {4000, 3200, 3350, 3600, 2950, 3700};
		float hq[6] = {0.97, 0.75, 0.95, 2, 1, 0.79};
		float lq[6] = {2, 0.8, 1.2, 1.8, 1.1, 0.85};
		// Two measured phrases. These trims only balance the local AI bank.
		float gain[6] = {0.224, 0.213, 0.196, 0.192, 0.215, 0.205};
		ResourceName vars = "{B774882597167831}sounds/VON/GRAY_SampleLevel.conf";
		string prefix = "GRAY_Demo";
		if (air)
		{
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp"))
				return false;
			vars = AIR;
			prefix = "GRAY_Air";
		}
		else if (!Write("GRAY_DemoTrim", gain[profile], vars, meter))
			return false;

		bool ok = Write(prefix + "HP", hp[profile], vars, meter);
		ok = Write(prefix + "LP", lp[profile], vars, meter) && ok;
		ok = Write(prefix + "HPQ", hq[profile], vars, meter) && ok;
		return Write(prefix + "LPQ", lq[profile], vars, meter) && ok;
	}

	//------------------------------------------------------------------------------------------------
#ifdef ENABLE_DIAG
	void Observe(float now)
	{
		if (m_iMode != 2)
			return;
		if (!m_bReceiving)
		{
			m_bReceiving = true;
			m_fFirst = now;
			PrintFormat("ToneCall begin p=%1 take=%2", m_iCurrent, m_iTake + 1);
		}
		m_fLast = now;
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		if (m_iCurrent != STOCK || m_bFailed)
		{
			m_bFailed = !Apply(STOCK, true);
			if (!m_bFailed)
				m_iCurrent = STOCK;
		}
		m_bReceiving = false;
		m_iMode = 0;
		m_iTake = 0;
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_LIVE_EQ, 0);
	}

	//------------------------------------------------------------------------------------------------
	void Update(bool active, int profile, float now)
	{
		int mode = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_LIVE_EQ);
		if (!active || !mode)
		{
			if (mode || m_iMode || m_bFailed)
				Reset();
			return;
		}
		if (mode != m_iMode)
		{
			m_iTake = 0;
			m_bReceiving = false;
			m_iMode = mode;
		}
		if (mode == 2)
		{
			if (m_bReceiving && now - m_fLast >= 1000)
			{
				m_bReceiving = false;
				int duration = Math.Round(m_fLast - m_fFirst);
				PrintFormat("ToneCall end p=%1 take=%2 duration=%3", m_iCurrent, m_iTake + 1, duration);
				if (duration >= 300)
					m_iTake++;
				if (m_iTake >= 4)
				{
					Reset();
					return;
				}
			}
			profile = Order(m_iTake);
		}
		if (profile == m_iCurrent && !m_bFailed)
			return;
		if (Apply(profile, true))
		{
			m_iCurrent = profile;
			m_bFailed = false;
			return;
		}
		m_bFailed = true;
		Reset();
		GRAY_VoiceLog.Warn("receiver.eq", "Live radio EQ unavailable");
	}

	//------------------------------------------------------------------------------------------------
	int Current()
	{
		if (m_bFailed)
			return -1;
		return m_iCurrent;
	}

	//------------------------------------------------------------------------------------------------
	string Status()
	{
		if (m_bFailed)
			return "Live EQ unavailable";
		if (m_iMode == 2)
		{
			string state = "Next";
			if (m_bReceiving)
				state = "On air";
			return string.Format("%1 %2/4   %3", state, m_iTake + 1, Name(m_iCurrent));
		}
		return "Live   " + Name(m_iCurrent);
	}
#endif
}

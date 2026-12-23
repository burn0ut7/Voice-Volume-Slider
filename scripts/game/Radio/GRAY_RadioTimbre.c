#ifdef ENABLE_DIAG
// The live filter is shared by this listener's normal radio FX bus. Never
// feed a prediction or a particular sender's gain into that shared bus.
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
		string labels[4] = {"Lab", "Field FM", "Patrol", "Stock EQ"};
		return labels[profile];
	}

	//------------------------------------------------------------------------------------------------
	// Use the same order for single-phrase comparisons and live calls.
	static int Order(int step)
	{
		return (STOCK + step) % 4;
	}

	//------------------------------------------------------------------------------------------------
	static bool Apply(int profile, bool air)
	{
		float hp[4] = {750, 350, 500, 1200};
		float lp[4] = {4000, 3200, 3350, 3600};
		float hq[4] = {0.97, 0.75, 0.95, 2};
		float lq[4] = {2, 0.8, 1.2, 1.8};
		// Two measured phrases. These trims only balance the local AI bank.
		float gain[4] = {0.224, 0.213, 0.196, 0.192};
		ResourceName vars = GRAY_RadioTrials.METER;
		string prefix = "GRAY_Demo";
		if (air)
		{
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp"))
				return false;
			vars = AIR;
			prefix = "GRAY_Air";
		}
		else if (!AudioSystem.SetVariableByName("GRAY_DemoTrim", gain[profile], vars))
			return false;

		bool ok = AudioSystem.SetVariableByName(prefix + "HP", hp[profile], vars);
		ok = AudioSystem.SetVariableByName(prefix + "LP", lp[profile], vars) && ok;
		ok = AudioSystem.SetVariableByName(prefix + "HPQ", hq[profile], vars) && ok;
		return AudioSystem.SetVariableByName(prefix + "LPQ", lq[profile], vars) && ok;
	}

	//------------------------------------------------------------------------------------------------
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
}
#endif

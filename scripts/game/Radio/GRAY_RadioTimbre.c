// Single presets for the receiver comparison and signal lab. The live filter
// belongs to the normal radio FX bus and must have just one owner at a time.
class GRAY_RadioTimbre
{
	static const int STOCK = 3;
	static const ResourceName AIR = "{7DF903C43659F103}sounds/VON/GRAY_LocalVariables_VON.conf";
	// Output transducer presets in GRAY_ERadioModel order. The first row
	// follows PRC-68. Cutoffs in Hz and Q are listening fits, not RF ratings.
	protected static const float SPEAKER_HP[GRAY_RadioHardware.COUNT] = {420, 420, 335, 475, 305, 394, 305, 338, 305};
	protected static const float SPEAKER_LP[GRAY_RadioHardware.COUNT] = {2850, 2850, 3020, 2830, 3680, 2640, 3220, 2640, 3220};
	protected static const float SPEAKER_HQ[GRAY_RadioHardware.COUNT] = {1.02, 1.02, 0.85, 1.20, 0.80, 0.72, 0.79, 0.85, 0.79};
	protected static const float SPEAKER_LQ[GRAY_RadioHardware.COUNT] = {0.72, 0.72, 0.89, 1.02, 0.77, 0.71, 0.80, 0.74, 0.80};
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
	// Fixed listening trims from paired Workbench replays. No level tracking
	// or automatic gain during speech. Live pad and speaker losses differ.
	static float Trim(int chain, bool digital, bool air)
	{
		if (!chain)
			return 1;
		if (air && chain == GRAY_RadioResponse.HARDWARE)
		{
			if (digital)
				return 3.50;
			return 3.54;
		}
		if (air && chain >= GRAY_RadioResponse.LIGHT)
		{
			if (digital)
				return 2.985; // +9.5 dB
			return 3.35; // +10.5 dB
		}
		if (digital)
			return 1.38; // +2.8 dB
		return 1.585; // +4 dB
	}

	//------------------------------------------------------------------------------------------------
	static float ReceiverEQ(int profile, int chain, bool digital, int output, int model, int wire,
		out float cutLP, out float qHP, out float qLP)
	{
		float hp[6] = {750, 350, 500, 1200, 625, 375};
		float lp[6] = {4000, 3200, 3350, 3600, 2950, 3700};
		float hq[6] = {0.97, 0.75, 0.95, 2, 1, 0.79};
		float lq[6] = {2, 0.8, 1.2, 1.8, 1.1, 0.85};
		// Keep each receiver's tuning relative to Patrol. The FM midpoint is
		// fitted to the IC-91AD recording. Digital is a speech band, not a codec.
		if (chain >= GRAY_RadioResponse.SPEAKER && chain < GRAY_RadioResponse.HARDWARE && profile >= GRAY_RadioResponse.PATROL && profile != STOCK)
		{
			float low = 415;
			float high = 2515;
			float lowQ = 1.11;
			float highQ = 0.50;
			if (digital)
			{
				low = 300;
				high = 3000;
				lowQ = 0.707;
				highQ = 0.707;
			}
			int patrol = GRAY_RadioResponse.PATROL;
			hp[profile] = low * hp[profile] / hp[patrol];
			lp[profile] = high * lp[profile] / lp[patrol];
			hq[profile] = lowQ * hq[profile] / hq[patrol];
			lq[profile] = highQ * lq[profile] / lq[patrol];
		}
		// Output hardware colors the existing speaker filters only. Keep
		// listener gain, external routing, squelch and bandwidth independent.
		if (chain == GRAY_RadioResponse.HARDWARE)
		{
			hp[profile] = SPEAKER_HP[model];
			lp[profile] = SPEAKER_LP[model];
			hq[profile] = SPEAKER_HQ[model];
			lq[profile] = SPEAKER_LQ[model];
			if (digital)
			{
				// Preserve consonants after the speech-band filter. Leave some
				// of the receiving set's response in the digital comparison.
				hp[profile] = 170 + 0.28 * hp[profile];
				lp[profile] = 2300 + 0.36 * lp[profile];
				hq[profile] = 0.76;
				lq[profile] = 1.07;
			}
			if (wire >= 0)
			{
				// Nominal voice bands. Vehicle follows the AN/VIC-1 control
				// box, aircraft uses a wider microphone and earphones.
				hp[profile] = 330;
				lp[profile] = 3600;
				hq[profile] = 0.78;
				lq[profile] = 0.80;
				if (wire == GRAY_EIntercomSet.VEHICLE)
				{
					hp[profile] = 500;
					lp[profile] = 3000;
				}
				else if (wire == GRAY_EIntercomSet.AIRCRAFT)
				{
					hp[profile] = 350;
					lp[profile] = 5200;
				}
			}
			// Model the output device after the radio electronics. A close
			// earpiece carries lower speech than a small, open panel driver.
			// Preserve some of each set's original response when attaching it.
			if (output == GRAY_ERadioOutput.HANDSET)
			{
				hp[profile] = 185 + 0.51 * hp[profile];
				lp[profile] = 1800 + 0.38 * lp[profile];
				hq[profile] = 0.71;
				lq[profile] = 1.20;
			}
			else if (output == GRAY_ERadioOutput.HEADSET && wire < 0)
			{
				hp[profile] = 140 + 0.36 * hp[profile];
				lp[profile] = 2220 + 0.44 * lp[profile];
				hq[profile] = 0.84;
				lq[profile] = 0.82;
			}
			else if (output == GRAY_ERadioOutput.PANEL_SPEAKER)
			{
				hp[profile] = 360 + 0.57 * hp[profile];
				lp[profile] = 1270 + 0.40 * lp[profile];
				hq[profile] = 1.16;
				lq[profile] = 1.04;
			}
		}
		cutLP = lp[profile];
		qHP = hq[profile];
		qLP = lq[profile];
		return hp[profile];
	}

	//------------------------------------------------------------------------------------------------
	static bool Apply(int profile, bool air, GRAY_RadioSignalMeter meter = null, int chain = 0, bool digital = false, int output = 0, int model = 0, int wire = -1)
	{
		float lp, hq, lq;
		float hp = ReceiverEQ(profile, chain, digital, output, model, wire, lp, hq, lq);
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
		else if (!Write("GRAY_DemoTrim", gain[profile] * Trim(chain, digital, false), vars, meter))
			return false;

		bool ok = Write(prefix + "HP", hp, vars, meter);
		ok = Write(prefix + "LP", lp, vars, meter) && ok;
		ok = Write(prefix + "HPQ", hq, vars, meter) && ok;
		ok = Write(prefix + "LPQ", lq, vars, meter) && ok;
		if (air)
			ok = Write("GRAY_AirTrim", Trim(chain, digital, true), vars, meter) && ok;
		return ok;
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

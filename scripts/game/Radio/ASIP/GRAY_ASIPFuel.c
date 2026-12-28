//! The RT-1523E/F displays estimated remaining eighths. This is the
//! operator's indicator, not a battery item or a second radio power switch.
//! TM 11-5820-890-10-8, 2-3/4, 5-64, 8-25. Use the 33 h BA-5590 at 9:1
//! and HI as the reference. The quoted TX current is an upper bound.
//! Scale the increment over the RX load with RF output at lower settings.
class GRAY_ASIPFuel
{
	static const int BARS = 8;
	static const float RX_MA = 225;
	static const float MAX_TX_MA = 3250;
	static const float HI_MW = 5000;
	static const float NORMAL_HOURS = 33;
	static const float STANDBY_HOURS = 3 * 30 * 24;
	static const float MS_PER_HOUR = 3600000;
	static const float NORMAL_MA = (9 * RX_MA + MAX_TX_MA) / 10;
	static const float CAPACITY = NORMAL_MA * NORMAL_HOURS * MS_PER_HOUR;

	protected float m_fLast;
	protected float m_fUntil;
	protected float m_fUsed;

	void GRAY_ASIPFuel(float now)
	{
		m_fLast = now;
	}

	int Remaining()
	{
		return Math.ClampInt(Math.Ceil(BARS * (1 - m_fUsed)), 0, BARS);
	}

	void Mark(int bars)
	{
		m_fUsed = 1 - Math.ClampInt(bars, 0, BARS) * 1.0 / BARS;
	}

	// Account for the interval using the setting that was in effect before
	// this event. A missing release cannot drain the pack indefinitely.
	void Sample(float now, int fn, bool onRack, int mw)
	{
		float elapsed = now - m_fLast;
		float tx = Math.Max(0, Math.Min(now, m_fUntil) - m_fLast);
		m_fLast = now;
		if (elapsed <= 0 || onRack || fn == GRAY_EASIPFunction.OFF)
			return;
		if (fn == GRAY_EASIPFunction.STBY)
			m_fUsed += elapsed / (STANDBY_HOURS * MS_PER_HOUR);
		else
		{
			float extra = (MAX_TX_MA - RX_MA) * Math.Min(1, mw / HI_MW);
			m_fUsed += (elapsed * RX_MA + tx * extra) / CAPACITY;
		}
		m_fUsed = Math.Min(m_fUsed, 1);
	}

	void Carrier(float until)
	{
		m_fUntil = until;
	}
}

// The server already knows the start, refresh, expiry and release of an
// authorized transmitter. Only look up its equipment on the initial edge.
modded class SCR_PlayerController
{
	protected GRAY_ASIPMachine m_ASIPSending;
	protected SCR_VoNComponent m_ASIPMic;
	protected IEntity m_ASIPBody;

	void GRAY_ASIPCarrier(BaseTransceiver dial, bool first, float now, float until)
	{
		if (first)
		{
			m_ASIPSending = null;
			GRAY_ASIPConsole console = GRAY_ASIPConsole.From(dial);
			if (console)
				m_ASIPSending = console.Machine();
		}
		if (m_ASIPSending)
		{
			m_ASIPSending.Transmission(now, until);
			if (m_ASIPSending.Whisper() && GRAY_Features.Enabled(GRAY_Features.SPEAKING_LEVELS))
			{
				IEntity person = GetControlledEntity();
				if (m_ASIPMic && person != m_ASIPBody)
					StopASIPWhisper();
				m_ASIPBody = person;
				if (!m_ASIPMic && person)
					m_ASIPMic = SCR_VoNComponent.Cast(person.FindComponent(SCR_VoNComponent));
				if (m_ASIPMic)
				{
					m_ASIPMic.GRAY_ASIPWhisper(until);
					return;
				}
			}
		}
		if (m_ASIPMic)
			StopASIPWhisper();
	}

	protected void StopASIPWhisper()
	{
		m_ASIPMic.GRAY_ASIPWhisper(0);
		m_ASIPMic = null;
		m_ASIPBody = null;
	}

	void GRAY_ASIPRelease()
	{
		if (m_ASIPMic)
			StopASIPWhisper();
		if (!m_ASIPSending)
			return;
		m_ASIPSending.Transmission(GRAY_ASIPMachine.Now(), 0);
		m_ASIPSending = null;
	}
}

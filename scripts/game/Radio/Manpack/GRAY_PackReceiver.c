//! The removable set owns tuning, not the carrier, crew endpoint or mirror.
//! Zero is the original RT-1523F on existing prefabs.
enum GRAY_EPackType
{
	ASIP,
	RT1796,
	RT841
}

enum GRAY_EPackKey
{
	PRE_UP = 29,
	PRE_DOWN,
	BAND,
	MHZ,
	KHZ,
	MHZ_STOP,
	KHZ_STOP,
	LIGHT,
	MATCH,
	HIGH_SOCKET
}

//! Shared physical controls for the two non-ASIP sets. Retain the existing
//! owner, dock, access checks, rack feed, view replication and timer queue.
class GRAY_PackReceiver : GRAY_ASIPMachine
{
	static const int READOUT = 32;
	static const int MONITOR = 1 << 4;
	static const int NO_TONE = 1 << 5;
	static const int AM = 1 << 6;
	static const int INHIBIT = 1 << 28;
	static const int SENDING = 1 << 29;
	protected float m_fCarrierUntil;

	// This family has no ASIP battery counter. Keep the normal carrier
	// lease for keyed lockout and the on-air indicator only.
	override void Bind(GRAY_ASIPConsole item)
	{
		m_Manpack = item;
	}

	//------------------------------------------------------------------------------------------------
	override bool Whisper()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override int Page()
	{
		return READOUT;
	}

	//------------------------------------------------------------------------------------------------
	override bool Energized()
	{
		return Feed() && m_iFunction > 0;
	}

	//------------------------------------------------------------------------------------------------
	override void Install(bool rack, bool amplifier, float now)
	{
		Expire(now);
		m_bMounted = rack;
		m_bAmplifier = rack && amplifier;
		m_bSpeakerOn = false;
		m_bBreaker = true;
		m_bRemote = false;
		m_fCarrierUntil = 0;
	}

	//------------------------------------------------------------------------------------------------
	override void Transmission(float now, float until)
	{
		bool active = m_fCarrierUntil > 0;
		super.Transmission(now, until);
		m_fCarrierUntil = until;
		if (active != (until > 0) && m_Manpack)
			AfterNative();
	}

	//! The ordinary PTT release normally wins. A lost release must still free the controls.
	override void Expire(float now)
	{
		if (now >= m_fCarrierUntil)
			m_fCarrierUntil = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected float Earlier(float first, float second)
	{
		if (!first || (second && second < first))
			return second;
		return first;
	}

	//------------------------------------------------------------------------------------------------
	override float Expiry()
	{
		return Earlier(m_fCarrierUntil, m_fExpiry);
	}

	//------------------------------------------------------------------------------------------------
	protected bool AdjustVolume(int step)
	{
		if (!step || !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
			return false;
		m_iLevel = Math.ClampInt(m_iLevel + step, 0, 10);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool Press(int key, int step, float now)
	{
		if (step < -1 || step > 1)
			return false;
		Expire(now);
		if (key == GRAY_EASIPKey.BEND)
		{
			if (m_bMounted || step)
				return false;
			m_bBent = !m_bBent;
			return true;
		}
		if (key == GRAY_EASIPKey.BREAKER)
		{
			if (!m_bMounted || step)
				return false;
			m_bBreaker = !m_bBreaker;
			if (!m_bBreaker)
				m_fCarrierUntil = 0;
			return true;
		}
		if (key == GRAY_EASIPKey.LS_POWER)
		{
			if (!m_bMounted || step)
				return false;
			m_bSpeakerOn = !m_bSpeakerOn;
			return true;
		}
		if (key == GRAY_EASIPKey.LEVEL)
			return Energized() && AdjustVolume(step);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override int Controls()
	{
		int flags = m_iFunction | (m_iLevel << 7) | (m_iLight << 11);
		if (m_bBent)
			flags |= 1 << 16;
		if (m_bMounted)
			flags |= 1 << 17;
		if (m_bBreaker)
			flags |= 1 << 18;
		if (m_fCarrierUntil)
			flags |= SENDING;
		return flags;
	}
}

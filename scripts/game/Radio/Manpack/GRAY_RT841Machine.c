enum GRAY_E841Function
{
	OFF,
	ON,
	SQUELCH,
	RETRANS,
	LITE
}

//! TM 11-5820-667-12 §3-2. A mechanical stop is relative to the
//! shaft. Changing BAND leaves *both* the shaft and its stops in place.
class GRAY_TuningDrum
{
	protected int m_iCount;
	protected int m_iPosition;
	protected int m_iLow;
	protected int m_iHigh;
	protected bool m_bEngaged;

	//------------------------------------------------------------------------------------------------
	void GRAY_TuningDrum(int positions)
	{
		m_iCount = positions;
		m_iHigh = positions - 1;
	}

	//------------------------------------------------------------------------------------------------
	int Position()
	{
		return m_iPosition;
	}

	//------------------------------------------------------------------------------------------------
	bool Engaged()
	{
		return m_bEngaged;
	}

	//------------------------------------------------------------------------------------------------
	bool Allows(int position)
	{
		return !m_bEngaged || (position >= m_iLow && position <= m_iHigh);
	}

	//------------------------------------------------------------------------------------------------
	void Set(int position)
	{
		m_iPosition = Math.ClampInt(position, 0, m_iCount - 1);
	}

	//------------------------------------------------------------------------------------------------
	bool Turn(int step)
	{
		if (!step)
			return false;
		int next = (m_iPosition + step + m_iCount) % m_iCount;
		if (m_bEngaged && (next != m_iPosition + step || !Allows(next)))
			return false;
		Set(next);
		return true;
	}

	//! Push to engage the stop lever. Reverse/forward turn sets the
	//! lower/upper ring while the lever is disengaged.
	bool Preset(int step)
	{
		if (!step)
		{
			if (!m_bEngaged && (m_iPosition < m_iLow || m_iPosition > m_iHigh))
				return false;
			m_bEngaged = !m_bEngaged;
			return true;
		}
		if (m_bEngaged)
			return false;
		if (step < 0)
		{
			m_iLow = m_iPosition;
			if (m_iLow > m_iHigh)
				m_iHigh = m_iCount - 1;
		}
		else
		{
			m_iHigh = m_iPosition;
			if (m_iHigh < m_iLow)
				m_iLow = 0;
		}
		return true;
	}
}

class GRAY_RT841Machine : GRAY_PackReceiver
{
	static const int HIGH_BAND = 1 << 22;
	static const int MHZ_LIMIT = 1 << 23;
	static const int KHZ_LIMIT = 1 << 24;
	protected ref GRAY_TuningDrum m_MHz = new GRAY_TuningDrum(23);
	protected ref GRAY_TuningDrum m_KHz = new GRAY_TuningDrum(20);
	protected bool m_bHigh;
	protected int m_iMatch;

	// The ten AS-1729 load positions have unequal bandwidths.
	static int Loading(int khz)
	{
		if (khz < 33000)
			return 0;
		if (khz < 37000)
			return 1;
		if (khz < 42000)
			return 2;
		if (khz < 47500)
			return 3;
		if (khz < 53000)
			return 4;
		if (khz < 56000)
			return 5;
		if (khz < 60000)
			return 6;
		if (khz < 65000)
			return 7;
		if (khz < 70500)
			return 8;
		return 9;
	}

	//------------------------------------------------------------------------------------------------
	//! ANT FREQ CONTROL selects the matching network on the vehicle.
	//! No measured off-tap curve is available. Approximate the insertion
	//! loss by the number of missed positions, on both legs of the link.
	static int VehicleAerial(int circuit, int khz)
	{
		int detent = (circuit >> 16) & 15;
		int miss = Math.AbsInt(detent - Loading(khz));
		if (!miss)
			return GRAY_EAntenna.VEHICLE_WHIP;
		float loss = GRAY_Antenna.Loss(GRAY_EAntenna.VEHICLE_WHIP, khz * 0.001, true);
		loss += Math.Min(18, miss * 3);
		return GRAY_Antenna.Custom(GRAY_EAntenna.INSTALLED_DBI, -loss);
	}

	//------------------------------------------------------------------------------------------------
	int SpeakerLevel()
	{
		return m_iLevel * GRAY_TransceiverMix.NORMAL_LEVEL / 5;
	}

	//------------------------------------------------------------------------------------------------
	override void Install(bool rack, bool amplifier, float now)
	{
		super.Install(rack, false, now);
		m_iMatch = Loading(Frequency());
	}

	//------------------------------------------------------------------------------------------------
	override int Circuit(bool supplied)
	{
		// Keep tuning in the mechanism word so the observer's drums can
		// move before the readout arrives, even on an unpowered rack.
		return super.Circuit(supplied) | (m_iMatch << 16) | (((Frequency() - 30000) / 50) << 20);
	}

	protected int m_iReturn = GRAY_E841Function.SQUELCH;

	//------------------------------------------------------------------------------------------------
	override void Issue(int carrier, int mw, bool on, array<int> presets = null)
	{
		m_iFunction = GRAY_E841Function.OFF;
		if (on)
			m_iFunction = GRAY_E841Function.SQUELCH;
		SetTuning(carrier);
	}

	//------------------------------------------------------------------------------------------------
	override int Milliwatts()
	{
		// The AM-2060 amplifies audio and supplies DC. It is not an RF PA.
		return 2000;
	}

	//------------------------------------------------------------------------------------------------
	override int Frequency()
	{
		int khz = 30000 + m_MHz.Position() * 1000 + m_KHz.Position() * 50;
		if (m_bHigh)
			khz += 23000;
		return khz;
	}

	//------------------------------------------------------------------------------------------------
	protected bool SetTuning(int khz)
	{
		if (khz < 30000 || khz > 75950 || khz % 50 != 0 || m_fCarrierUntil)
			return false;
		int coarse = (khz / 1000 - 30) % 23;
		int fine = (khz % 1000) / 50;
		if (!m_MHz.Allows(coarse) || !m_KHz.Allows(fine))
			return false;
		m_bHigh = khz >= 53000;
		m_MHz.Set(coarse);
		m_KHz.Set(fine);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool NativeTune(int khz, float now)
	{
		Expire(now);
		return Energized() && SetTuning(khz);
	}

	//------------------------------------------------------------------------------------------------
	override void NativePower(bool on, float now)
	{
		m_iFunction = GRAY_E841Function.OFF;
		if (on)
			m_iFunction = GRAY_E841Function.SQUELCH;
		m_iLight = 0;
		m_fExpiry = 0;
	}

	//------------------------------------------------------------------------------------------------
	override bool InService()
	{
		return Energized();
	}

	//------------------------------------------------------------------------------------------------
	override int Controls()
	{
		int word = super.Controls();
		if (m_bHigh)
			word |= HIGH_BAND;
		if (m_MHz.Engaged())
			word |= MHZ_LIMIT;
		if (m_KHz.Engaged())
			word |= KHZ_LIMIT;
		if (m_iFunction == GRAY_E841Function.ON)
			word |= MONITOR;
		if (m_iFunction == GRAY_E841Function.RETRANS || !InService())
			word |= INHIBIT;
		return word;
	}

	//------------------------------------------------------------------------------------------------
	override string Display()
	{
		// The drum remains visible even when no battery is supplying the set.
		return (Frequency() / 10).ToString(4);
	}

	//------------------------------------------------------------------------------------------------
	override void Expire(float now)
	{
		super.Expire(now);
		if (m_fExpiry && now >= m_fExpiry)
		{
			m_fExpiry = 0;
			m_iLight = 0;
			m_iFunction = m_iReturn;
		}
	}

	//------------------------------------------------------------------------------------------------
	override bool Press(int key, int step, float now)
	{
		if (step < -1 || step > 1)
			return false;
		Expire(now);
		if (key == GRAY_EASIPKey.SELECTOR)
		{
			int next = m_iFunction + step;
			if (!step || next < 0 || next > GRAY_E841Function.LITE)
				return false;
			m_iLight = 0;
			m_fExpiry = 0;
			if (next == GRAY_E841Function.LITE)
			{
				m_iReturn = m_iFunction;
				m_iLight = 1;
				m_fExpiry = now + 1200;
			}
			m_iFunction = next;
			return true;
		}
		if (key == GRAY_EPackKey.LIGHT)
		{
			if (!Energized())
				return false;
			if (step < 0)
			{
				if (m_iFunction == GRAY_E841Function.LITE)
					m_iFunction = m_iReturn;
				m_fExpiry = 0;
				m_iLight = 0;
				return true;
			}
			if (m_iFunction != GRAY_E841Function.LITE)
				m_iReturn = m_iFunction;
			m_iFunction = GRAY_E841Function.LITE;
			m_iLight = 1;
			m_fExpiry = now + 2500;
			return true;
		}
		if (key == GRAY_EASIPKey.LEVEL)
			return AdjustVolume(step);
		if (key == GRAY_EASIPKey.BEND || key == GRAY_EASIPKey.LS_POWER || key == GRAY_EASIPKey.BREAKER)
			return super.Press(key, step, now);
		if (m_fCarrierUntil)
			return false;
		switch (key)
		{
			case GRAY_EPackKey.MATCH:
				if (!m_bMounted || !step || m_iMatch + step < 0 || m_iMatch + step > 9)
					return false;
				m_iMatch += step;
				return true;
			case GRAY_EPackKey.MHZ:
				return m_MHz.Turn(step);
			case GRAY_EPackKey.KHZ:
				return m_KHz.Turn(step);
			case GRAY_EPackKey.MHZ_STOP:
				return m_MHz.Preset(step);
			case GRAY_EPackKey.KHZ_STOP:
				return m_KHz.Preset(step);
			case GRAY_EPackKey.BAND:
				m_bHigh = !m_bHigh;
				return true;
			case GRAY_EASIPKey.CHANNEL:
				return step && SetTuning(30000 + (Frequency() - 30000 + 46000 + step * 50) % 46000);
		}
		return false;
	}
}

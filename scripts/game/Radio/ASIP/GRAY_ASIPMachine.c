//! Only the server owns the programmed memories. A terminal is a view onto
//! this machine. Its battery/display timer sleeps between operator actions.
class GRAY_ASIPMachine : GRAY_ASIPSet
{
	protected GRAY_ASIPConsole m_Manpack;
	protected GRAY_RackUnit m_Rack;
	protected bool m_bPending;
	protected bool m_bQueued;
	protected SCR_PlayerController m_KeyOperator;
	protected int m_iLastKey = -1;
	protected int m_iStroke;
	protected int m_iSequence;
	static const int HELD = 1 << 11;
	protected SCR_PlayerController m_Puller;
	protected float m_fLiftUntil;
	protected int m_iHandsetLevel = GRAY_TransceiverMix.NORMAL_LEVEL;
	protected bool m_bLSOut = true;

	int HardwareCode()
	{
		GRAY_EPackType kind;
		if (m_Manpack)
			kind = m_Manpack.Kind();
		return GRAY_RadioHardware.PanelCode(kind, Controls());
	}

	//------------------------------------------------------------------------------------------------
	int Stroke()
	{
		return m_iStroke;
	}

	void Bind(GRAY_ASIPConsole item)
	{
		m_Manpack = item;
		m_Fuel = new GRAY_ASIPFuel(Now());
	}

	protected void Account(float now)
	{
		if (m_Fuel)
			m_Fuel.Sample(now, Function(), Mounted(), Milliwatts());
	}

	void Transmission(float now, float until)
	{
		if (!m_Fuel)
			return;
		Account(now);
		m_Fuel.Carrier(until);
	}

	void Mount(GRAY_RackUnit unit, bool pa, bool speakerOn = false)
	{
		ResetKey();
		m_iStroke = 0;
		SeatSelector();
		Transmission(Now(), 0);
		m_Rack = unit;
		m_iHandsetLevel = GRAY_TransceiverMix.NORMAL_LEVEL;
		m_bLSOut = true;
		Install(unit != null, pa, Now());
		m_bSpeakerOn = unit && speakerOn && GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS);
		Commit();
	}

	GRAY_ASIPConsole Portable()
	{
		return m_Manpack;
	}

	int Circuit(bool supplied)
	{
		if (!m_Rack)
			return 0;
		int state = GRAY_ASIPSpeaker.PRESENT | (m_Rack.PanelLevel() << 4) | (m_iHandsetLevel << 9);
		if (m_bLSOut)
			state |= GRAY_ASIPSpeaker.OUT;
		if (m_bSpeakerOn)
		{
			state |= GRAY_ASIPSpeaker.SWITCH;
			if (supplied && m_bBreaker)
				state |= GRAY_ASIPSpeaker.LAMP;
		}
		return state;
	}

	static float Now()
	{
		return GetGame().GetWorld().GetWorldTime();
	}

	void Stop()
	{
		if (m_bQueued)
		{
			GetGame().GetCallqueue().Remove(Commit);
			m_bQueued = false;
		}
		if (!m_bPending)
			return;

		GetGame().GetCallqueue().Remove(Finish);
		m_bPending = false;
	}

	protected void Finish()
	{
		m_bPending = false;
		float now = Now();
		Account(now);
		Expire(now);
		if (m_bLifted && (now >= m_fLiftUntil || !m_Puller))
			SeatSelector();
		if (!m_fExpiry || !Energized())
			ResetKey();
		Commit();
	}

	void Commit()
	{
		Stop();
		if (m_Fuel && (!InService() || Mounted()))
			m_Fuel.Carrier(0);
		if (m_Manpack)
			m_Manpack.Apply(this);
		if (m_Rack)
			m_Rack.ASIPChanged(this);

		float due = Expiry();
		if (m_bLifted && (!due || m_fLiftUntil < due))
			due = m_fLiftUntil;
		if (due && (m_Manpack || m_Rack))
		{
			m_bPending = true;
			GetGame().GetCallqueue().CallLater(Finish, Math.Max(1, Math.Ceil(due - Now())));
		}
	}

	protected void SeatSelector()
	{
		m_bLifted = false;
		m_Puller = null;
		m_fLiftUntil = 0;
	}

	protected bool Lift(SCR_PlayerController pc, int step, float now)
	{
		if (!pc || step < 0 || (m_Puller && pc != m_Puller && now < m_fLiftUntil))
			return false;
		if (step == 0)
		{
			if (pc != m_Puller)
				return false;
			SeatSelector();
		}
		else
		{
			m_Puller = pc;
			m_bLifted = true;
			m_fLiftUntil = now + 2600;
		}
		Commit();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the latest key and the operator who pressed it may extend a live display.
	//! A lost release or disconnected player automatically times out. Never defer erase.
	protected void ResetKey()
	{
		m_KeyOperator = null;
		m_iLastKey = -1;
		if (m_iStroke & HELD)
			m_iStroke = 0;
	}

	bool KeepDisplay(SCR_PlayerController pc, int key, bool release)
	{
		float now = Now();
		if (!pc || pc != m_KeyOperator || key != m_iLastKey || !Energized() || m_fEraseAt || !m_fExpiry || now >= m_fExpiry)
			return false;
		if (Function() == GRAY_EASIPFunction.TST || Function() == GRAY_EASIPFunction.Z)
			return false;
		if (release)
			ResetKey();
		else
			m_iStroke |= HELD;
		m_fExpiry = now + DISPLAY_MS;
		Commit();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Operate(int key, int step, SCR_PlayerController pc = null)
	{
		float now = Now();
		if (key == GRAY_EASIPKey.LIFT)
			return Lift(pc, step, now);
		if (key == GRAY_EASIPKey.LS_VOLUME)
		{
			if (!m_Rack || step < -1 || step > 1 || !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
				return false;
			if (!step)
				m_bLSOut = !m_bLSOut;
			else if (m_bLSOut)
				m_Rack.StepLS(step);
			else
				m_iHandsetLevel = Math.ClampInt(m_iHandsetLevel + step, 0, GRAY_ListenerSettings.MAX_DIAL_LEVEL);
			Commit();
			return true;
		}
		if (key == GRAY_EASIPKey.LS_POWER && (!m_Rack || (!m_bSpeakerOn && !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))))
			return false;
		// A click or wheel step includes lifting over the spring stop. An explicit drag still owns the cap.
		if (key == GRAY_EASIPKey.SELECTOR && pc && m_bLifted && now < m_fLiftUntil && pc != m_Puller)
			return false;
		bool oldFeed = Feed();
		Account(now);
		if (!Press(key, step, now))
			return false;

		if (oldFeed != Feed() || (key != GRAY_EASIPKey.LS_POWER && key != GRAY_EASIPKey.LOCAL && key != GRAY_EASIPKey.BREAKER))
			ResetKey();
		if (pc && key >= 0 && key <= GRAY_EASIPKey.BATT)
		{
			m_KeyOperator = pc;
			m_iLastKey = key;
			// Cosmetic echo only. The high bits identify the sender to avoid
			// moving their cap twice. A repeated digit still has a new edge.
			m_iSequence = m_iSequence % 127 + 1;
			m_iStroke = ((pc.GetPlayerId() & 0x7ffff) << 12) | (m_iSequence << 4) | key;
		}
		Commit();
		return true;
	}

	// A correction can call SetFrequency or SetPower on the originating
	// device. Leave the native invoker first and coalesce a burst of changes.
	void AfterNative()
	{
		if (m_bQueued)
			return;
		m_bQueued = true;
		GetGame().GetCallqueue().Call(Commit);
	}

	void Tune(int khz)
	{
		ResetKey();
		float now = Now();
		Account(now);
		NativeTune(khz, now);
		AfterNative();
	}

	void Switch(bool on)
	{
		ResetKey();
		SeatSelector();
		float now = Now();
		Account(now);
		NativePower(on, now);
		AfterNative();
	}
}

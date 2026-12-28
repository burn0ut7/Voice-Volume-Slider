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

	void Mount(GRAY_RackUnit unit, bool pa)
	{
		m_KeyOperator = null;
		Transmission(Now(), 0);
		m_Rack = unit;
		Install(unit != null, pa, Now());
		Commit();
	}

	GRAY_ASIPConsole Portable()
	{
		return m_Manpack;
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

		if (Expiry() && (m_Manpack || m_Rack))
		{
			m_bPending = true;
			GetGame().GetCallqueue().CallLater(Finish, Math.Max(1, Math.Ceil(Expiry() - Now())));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Only the latest key and the operator who pressed it may extend a live display.
	//! A lost release or disconnected player automatically times out. Never defer erase.
	bool KeepDisplay(SCR_PlayerController pc, int key)
	{
		float now = Now();
		if (!pc || pc != m_KeyOperator || key != m_iLastKey || !Energized() || m_fEraseAt || !m_fExpiry || now >= m_fExpiry)
			return false;
		if (Function() == GRAY_EASIPFunction.TST || Function() == GRAY_EASIPFunction.Z)
			return false;
		m_fExpiry = now + DISPLAY_MS;
		Commit();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Operate(int key, int step, SCR_PlayerController pc = null)
	{
		float now = Now();
		Account(now);
		if (!Press(key, step, now))
			return false;

		m_KeyOperator = pc;
		m_iLastKey = key;
		if (pc && key >= 0 && key <= GRAY_EASIPKey.BATT)
		{
			// Cosmetic echo only. The high bits identify the sender to avoid
			// moving their cap twice. A repeated digit still has a new edge.
			int sequence = ((m_iStroke >> 4) + 1) & 255;
			m_iStroke = ((pc.GetPlayerId() & 0x7ffff) << 12) | (sequence << 4) | key;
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
		m_KeyOperator = null;
		float now = Now();
		Account(now);
		NativeTune(khz, now);
		AfterNative();
	}

	void Switch(bool on)
	{
		m_KeyOperator = null;
		float now = Now();
		Account(now);
		NativePower(on, now);
		AfterNative();
	}
}

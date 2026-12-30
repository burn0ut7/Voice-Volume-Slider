//! Intercept the descending wings. Steering moves the interceptor one lane.
//! A trigger pull fires a pair of bolts, while each hit buys brief immunity.
class GRAY_SkyPatrol : GRAY_PhoneArcade
{
	protected int m_iShip;
	protected int m_iArmor;
	protected int m_iShield;
	protected int m_iBurst;
	protected int m_iLeft;
	protected int m_iFall;
	protected int m_iWing;
	protected int m_iFlash;
	protected ref array<int> m_aBolts = {};
	protected ref array<int> m_aFlak = {};

	//------------------------------------------------------------------------------------------------
	static int Column(int id, int left)
	{
		return left + (id % 6) * 14;
	}

	//------------------------------------------------------------------------------------------------
	static int Row(int id, int descent)
	{
		int x = id % 6;
		return descent + (id / 6) * 7 + Math.Min(x, 5 - x);
	}

	//------------------------------------------------------------------------------------------------
	protected void Squadron()
	{
		m_iBeat = 0;
		m_iWing = (1 << 18) - 1;
		m_iFlash = 0;
		m_iBurst = 0;
		m_iLeft = 12;
		m_iFall = 1;
		m_aBolts.Clear();
		m_aFlak.Clear();
	}

	//------------------------------------------------------------------------------------------------
	override protected void Reset()
	{
		m_iArmor = 3;
		m_iShip = 47;
		m_iShield = 0;
		Squadron();
	}

	//------------------------------------------------------------------------------------------------
	override protected int Period()
	{
		return Math.Max(100, 132 - m_iStage * 4);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Move(int direction)
	{
		if (direction == 0)
			m_iShip = Math.Min(91, m_iShip + 6);
		else if (direction == 2)
			m_iShip = Math.Max(4, m_iShip - 6);
		else if (direction == 3 || direction == -1)
		{
			if (m_iBurst == 0)
			{
				if (m_aBolts.Count() < 5)
					m_aBolts.Insert(37 * 96 + m_iShip);
				m_iBurst = 2;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Fire()
	{
		int first = Math.RandomInt(0, 18);
		for (int j; j < 18; j++)
		{
			int n = (first + j) % 18;
			if (!(m_iWing & (1 << n)))
				continue;
			m_aFlak.Insert((Row(n, m_iFall) + 4) * 96 + Column(n, m_iLeft));
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool Strike(int x, int y)
	{
		for (int n = 17; n >= 0; n--)
		{
			if (!(m_iWing & (1 << n)) || Math.AbsInt(x - Column(n, m_iLeft)) > 4)
				continue;
			int top = Row(n, m_iFall);
			if (y > top + 3 || y + 4 < top)
				continue;
			m_iWing &= ~(1 << n);
			m_iFlash = n + 1;
			m_iScore += (3 - n / 6) * 10;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Incoming()
	{
		for (int j = m_aFlak.Count() - 1; j >= 0; j--)
		{
			int x = m_aFlak[j] % 96;
			int y = m_aFlak[j] / 96 + 2;
			if (!m_iShield && y >= 38 && Math.AbsInt(x - m_iShip) <= 4)
			{
				m_aFlak.Remove(j);
				m_iArmor--;
				m_iShield = 16;
				if (m_iArmor <= 0)
					m_iPhase = GRAY_EArcadePhase.OVER;
			}
			else if (y > 41)
				m_aFlak.Remove(j);
			else
				m_aFlak[j] = y * 96 + x;
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void Step()
	{
		m_iFlash = 0;
		if (m_iShield)
			m_iShield--;
		int sweep = (m_iBeat + 9) % 36;
		m_iLeft = 4 + Math.Min(sweep, 36 - sweep);
		m_iFall = 1 + m_iBeat / Math.Max(11, 23 - m_iStage);
		if (m_iBurst)
		{
			m_iBurst--;
			if (!m_iBurst && m_aBolts.Count() < 5)
				m_aBolts.Insert(37 * 96 + m_iShip);
		}

		for (int i = m_aBolts.Count() - 1; i >= 0; i--)
		{
			int x = m_aBolts[i] % 96;
			int y = m_aBolts[i] / 96 - 4;
			if (Strike(x, y) || y < 0)
				m_aBolts.Remove(i);
			else
				m_aBolts[i] = y * 96 + x;
		}
		if (!m_iWing)
		{
			m_iScore += 100;
			if (m_iStage == 9)
				m_iPhase = GRAY_EArcadePhase.WON;
			else
			{
				m_iStage++;
				Squadron();
			}
			return;
		}
		int cadence = Math.Max(5, 12 - m_iStage);
		if (m_iBeat % cadence == 0 && m_aFlak.Count() < 5)
			Fire();
		Incoming();
		for (int n; n < 18; n++)
		{
			if ((m_iWing & (1 << n)) && Row(n, m_iFall) >= 34)
				m_iPhase = GRAY_EArcadePhase.OVER;
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected string Board()
	{
		string data = Pair(m_iShip) + Code(m_iArmor) + Code(m_iShield) + Code(m_iLeft) + Code(m_iFall);
		data += Code(m_iWing >> 12) + Pair(m_iWing) + Code(m_iFlash);
		data += Code(m_aBolts.Count()) + Code(m_aFlak.Count());
		foreach (int bolt : m_aBolts)
			data += Pair(bolt);
		foreach (int flak : m_aFlak)
			data += Pair(flak);
		return data;
	}
}

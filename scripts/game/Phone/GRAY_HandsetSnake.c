//! The body doubles as a compact path. Three cardinal links fit in a six-bit
//! symbol, so a filled board fits in one normal panel update.
class GRAY_HandsetSnake : GRAY_PhoneArcade
{
	static const int WIDTH = 24;
	static const int HEIGHT = 11;
	protected ref array<int> m_aBody = {};
	protected ref array<int> m_aTurns = {};
	protected int m_iHeading;
	protected int m_iFruit;

	//------------------------------------------------------------------------------------------------
	override protected void Reset()
	{
		m_aBody = {128, 127, 126, 125, 124};
		m_aTurns.Clear();
		m_iHeading = 0;
		m_iFruit = 134;
	}

	//------------------------------------------------------------------------------------------------
	override protected int Period()
	{
		return Math.Max(155, 420 - m_iStage * 25);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Move(int direction)
	{
		if (direction < 0 || m_aTurns.Count() >= 2)
			return;
		int last = m_iHeading;
		if (!m_aTurns.IsEmpty())
			last = m_aTurns[m_aTurns.Count() - 1];
		if ((direction & 1) != (last & 1))
			m_aTurns.Insert(direction);
	}

	//------------------------------------------------------------------------------------------------
	protected void Fruit()
	{
		int empty = WIDTH * HEIGHT - m_aBody.Count();
		if (!empty)
		{
			m_iPhase = GRAY_EArcadePhase.WON;
			return;
		}
		int slot = Math.RandomInt(0, empty);
		for (int cell; cell < WIDTH * HEIGHT; cell++)
		{
			if (m_aBody.Contains(cell))
				continue;
			if (slot == 0)
			{
				m_iFruit = cell;
				return;
			}
			slot--;
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void Step()
	{
		if (!m_aTurns.IsEmpty())
		{
			m_iHeading = m_aTurns[0];
			m_aTurns.RemoveOrdered(0);
		}
		int next = Adjacent(m_aBody[0], m_iHeading, WIDTH, HEIGHT);
		if (next != m_iFruit)
			m_aBody.RemoveOrdered(m_aBody.Count() - 1);
		if (next < 0 || m_aBody.Contains(next))
		{
			m_iPhase = GRAY_EArcadePhase.OVER;
			return;
		}
		m_aBody.InsertAt(next, 0);
		if (next == m_iFruit)
		{
			m_iScore += 10;
			m_iStage = 1 + m_iScore / 50;
			Fruit();
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected string Board()
	{
		string data = Pair(m_aBody[0]) + Pair(m_iFruit) + Pair(m_aBody.Count());
		int bits;
		for (int i = 1; i < m_aBody.Count(); i++)
		{
			int diff = m_aBody[i] - m_aBody[i - 1];
			int dir;
			if (diff == WIDTH)
				dir = 1;
			else if (diff == -1)
				dir = 2;
			else if (diff == -WIDTH)
				dir = 3;
			bits |= dir << (((i - 1) % 3) * 2);
			if (i % 3 == 0 || i == m_aBody.Count() - 1)
			{
				data += Code(bits);
				bits = 0;
			}
		}
		return data;
	}
}

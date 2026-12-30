//! Collect three crystals to unlock the vault. A crystal stalls the sentries.
//! The optional trail is worth points on the way out.
class GRAY_VaultRun : GRAY_PhoneArcade
{
	static const int WIDTH = 19;
	static const int HEIGHT = 9;
	static const int GOAL = 170;
	static const int JEWELS[3] = {16, 98, 154};
	static const string LEVELS[3] = {
		"....#.....#........" +
		".##.#.###.#.###.##." +
		"....#...#...#...#.." +
		"##....#.###...#...#" +
		"...##.#.....#.###.." +
		".#....###.#.#....#." +
		".#.##.....#.####.#." +
		"...#..###.#......#." +
		"......#.....##.....",
		"......#......#....." +
		"###.#.#.####.#.###." +
		"....#...#....#...#." +
		".####.###.##...#.#." +
		"..#...#....###.#..." +
		"#...#...##...#...#." +
		"..###.###..#...###." +
		".#.....#..####.#..." +
		"...###...#.........",
		"....#...#......#..." +
		".##...#.#.####...#." +
		"..###.#......###.#." +
		"#.....####.#.....#." +
		"..###......#.###..." +
		".#...#.###.#...#.##" +
		".#.#.#...#.###.#..." +
		"...#...#.#.....###." +
		"##...#...#..##....."
	};

	protected int m_iCell;
	protected int m_iHeading;
	protected int m_iTurn;
	protected int m_iHealth;
	protected int m_iStopped;
	protected int m_iCollected;
	protected int m_iDrone[2];
	protected int m_iPrevious[2];
	protected int m_iTrail[29];

	//------------------------------------------------------------------------------------------------
	protected void Spawn()
	{
		m_iCell = 0;
		m_iHeading = -1;
		m_iTurn = -1;
		m_iStopped = 0;
		m_iDrone[0] = 84;
		m_iDrone[1] = 137;
		m_iPrevious[0] = -1;
		m_iPrevious[1] = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected void Layout()
	{
		Spawn();
		m_iCollected = 0;
		for (int j; j < 29; j++)
			m_iTrail[j] = 0;
		m_iTrail[0] = 1;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Reset()
	{
		m_iHealth = 3;
		Layout();
	}

	//------------------------------------------------------------------------------------------------
	override protected int Period()
	{
		return 395 - 35 * m_iStage;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Move(int direction)
	{
		m_iTurn = direction;
		if (direction < 0)
			m_iHeading = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected int Path(int cell, int dir)
	{
		int next = Adjacent(cell, dir, WIDTH, HEIGHT);
		if (next < 0 || LEVELS[m_iStage - 1].Substring(next, 1) == "#")
			return -1;
		return next;
	}

	//------------------------------------------------------------------------------------------------
	protected void Hunt(int index)
	{
		int cell = m_iDrone[index];
		int best = cell;
		int minimum = 100;
		for (int i; i < 4; i++)
		{
			int next = Path(cell, (m_iBeat + i + index) % 4);
			if (next < 0 || next == m_iDrone[1 - index])
				continue;
			int distance = Math.AbsInt(next % WIDTH - m_iCell % WIDTH) + Math.AbsInt(next / WIDTH - m_iCell / WIDTH);
			if (next == m_iPrevious[index] && next != m_iCell)
				distance += 36;
			if (distance >= minimum)
				continue;
			best = next;
			minimum = distance;
		}
		m_iPrevious[index] = cell;
		m_iDrone[index] = best;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Hit()
	{
		if (m_iCell != m_iDrone[0] && m_iCell != m_iDrone[1])
			return false;
		m_iHealth--;
		if (m_iHealth <= 0)
			m_iPhase = GRAY_EArcadePhase.OVER;
		else
			Spawn();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Step()
	{
		int next = Path(m_iCell, m_iTurn);
		if (next >= 0)
		{
			m_iHeading = m_iTurn;
			m_iTurn = -1;
		}
		else
			next = Path(m_iCell, m_iHeading);
		if (next >= 0)
			m_iCell = next;
		else if (m_iCell == 0 && m_iHeading < 0)
			return;

		int bank = m_iCell / 6;
		int bit = 1 << (m_iCell % 6);
		if (!(m_iTrail[bank] & bit))
		{
			m_iTrail[bank] = m_iTrail[bank] | bit;
			m_iScore++;
			for (int j; j < 3; j++)
			{
				if (m_iCell != JEWELS[j])
					continue;
				m_iCollected |= 1 << j;
				m_iStopped = 12;
				m_iScore += 24;
			}
		}

		if (m_iCell == GOAL && m_iCollected == 7)
		{
			m_iScore += 100;
			if (m_iStage == 3)
				m_iPhase = GRAY_EArcadePhase.WON;
			else
			{
				m_iStage++;
				Layout();
			}
			return;
		}
		if (m_iStopped > 0)
		{
			m_iStopped--;
			return;
		}
		if (Hit())
			return;
		Hunt(m_iBeat % 2);
		Hit();
	}

	//------------------------------------------------------------------------------------------------
	override protected string Board()
	{
		int face = m_iHeading;
		if (face < 0)
			face = 0;
		string data = Pair(m_iCell) + Pair(m_iDrone[0]) + Pair(m_iDrone[1]);
		data += Code(m_iCollected) + Code(m_iStopped) + Code(m_iHealth) + Code(face);
		for (int j; j < 29; j++)
			data += Code(m_iTrail[j]);
		return data;
	}
}

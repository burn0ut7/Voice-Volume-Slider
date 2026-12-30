//! Decodes the same bounded LCD packet for the player and nearby observers.
//! No input, random numbers, timers or simulation on a spectator.
class GRAY_ArcadeScreen
{
	protected static const int WING0 = 0x6CF8A08;
	protected static const int WING1 = 0x82D8E2A;
	protected static const int WING2 = 0x39FD508;
	protected static const int DIAMOND = 0x454544;
	protected static const int ARROW0 = 0x10E7F90;
	protected static const int ARROW1 = 0x1F73884;
	protected static const int ARROW2 = 0x13FCE1;
	protected static const int ARROW3 = 0x4239DF;
	protected static const int DRONE = 0x1176FEA;
	protected static const int FROZEN = 0x1151151;
	protected static const int FRUIT = 0x26F6;
	protected static const int BURST = 0x1554555;
	protected GRAY_PhoneLCD m_LCD;
	protected ref array<int> m_aSymbols = {};
	protected int m_iPaper;
	protected int m_iKind;
	protected int m_iStage;
	protected int m_iPoints;
	protected int m_iPhase;

	//------------------------------------------------------------------------------------------------
	protected void Dot(int x, int y, int w = 1, int h = 1)
	{
		m_LCD.ArcadePixel(x, y, w, h);
	}

	//------------------------------------------------------------------------------------------------
	protected void Stamp(int x, int y, int width, int height, int bits, int scale = 1)
	{
		for (int k; k < width * height; k++)
		{
			if (bits & (1 << (width * height - k - 1)))
				Dot(x + scale * (k % width), y + scale * (k / width), scale, scale);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int Pair(int pos)
	{
		return m_aSymbols[pos] * 64 + m_aSymbols[pos + 1];
	}

	//------------------------------------------------------------------------------------------------
	protected string Points(int value)
	{
		string digits = "00000" + value.ToString();
		return digits.Substring(digits.Length() - 5, 5);
	}

	//------------------------------------------------------------------------------------------------
	protected void Wing(int x, int y, int rank, int scale = 1)
	{
		if (rank == 0)
			Stamp(x, y, 7, 4, WING0, scale);
		else if (rank == 1)
			Stamp(x, y, 7, 4, WING1, scale);
		else
			Stamp(x, y, 7, 4, WING2, scale);
	}

	//------------------------------------------------------------------------------------------------
	protected void Card()
	{
		string top = GRAY_PhoneArcade.TITLES[m_iKind];
		string hint = "2 4 6 8";
		string goal = "3 GEMS > DOOR";
		string action = "START";
		if (m_iKind == GRAY_PhoneArcade.SNAKE)
			goal = "EAT TO GROW";
		else if (m_iKind == GRAY_PhoneArcade.SKY)
		{
			hint = "4 6 MOVE";
			goal = "5 FIRE";
		}
		if (m_iPhase != GRAY_EArcadePhase.READY)
		{
			top = "GAME OVER";
			if (m_iPhase == GRAY_EArcadePhase.WON)
				top = "YOU WIN";
			hint = GRAY_PhoneArcade.TITLES[m_iKind];
			goal = "SCORE " + Points(m_iPoints);
			action = "AGAIN";
		}
		m_LCD.Label(top, -1, 2);
		Dot(2, 11, 96);
		Dot(2, 55, 96);
		Dot(2, 17, 29, 32);
		m_LCD.ColorInk(m_iPaper);
		if (m_iKind == GRAY_PhoneArcade.VAULT)
		{
			Stamp(6, 19, 5, 5, DIAMOND, 3);
			Stamp(15, 36, 5, 5, ARROW0, 2);
		}
		else if (m_iKind == GRAY_PhoneArcade.SNAKE)
		{
			for (int i; i < 4; i++)
			{
				Dot(6 + i * 5, 25, 4, 4);
				Dot(6 + i * 5, 35, 4, 4);
			}
			Dot(21, 30, 4, 4);
			Dot(6, 40, 4, 4);
			Dot(11, 21, 2, 2);
		}
		else
		{
			Wing(6, 23, 0, 3);
			Wing(9, 37, 2, 2);
		}
		m_LCD.ColorInk(GRAY_PhoneLCD.DARK);
		m_LCD.Label(hint, 34, 18);
		m_LCD.Label(goal, 34, 29);
		m_LCD.Label("BEST  " + Points(m_aSymbols[5] * 4096 + Pair(6)), 34, 41);
		m_LCD.Label("BACK", 2, 59);
		m_LCD.Label(action, 98 - action.Length() * 5, 59);
	}

	//------------------------------------------------------------------------------------------------
	protected void Maze(string walls, bool core)
	{
		int w = 3;
		int inset;
		if (core)
		{
			w = 1;
			inset = 1;
		}
		for (int i; i <= GRAY_VaultRun.GOAL; i++)
		{
			if (walls.Substring(i, 1) != "#")
				continue;
			int x = 3 + i % 19 * 5 + inset;
			int y = 12 + i / 19 * 5 + inset;
			Dot(x, y, w, w);
			if (i % 19 < 18 && walls.Substring(i + 1, 1) == "#")
				Dot(x, y, 5, w);
			if (i < 152 && walls.Substring(i + 19, 1) == "#")
				Dot(x, y, w, 5);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string Vault()
	{
		if (m_aSymbols.Count() != 44 || m_iStage < 1 || m_iStage > 3 || Pair(5) > 170 || Pair(7) > 170 || Pair(9) > 170)
			return "";
		string walls = GRAY_VaultRun.LEVELS[m_iStage - 1];
		int collected;
		for (int i; i < 3; i++)
		{
			int cell = GRAY_VaultRun.JEWELS[i];
			if (m_aSymbols[11] & (1 << i))
				collected++;
			else
				Stamp(2 + cell % 19 * 5, 11 + cell / 19 * 5, 5, 5, DIAMOND);
		}
		for (int n; n < 170; n++)
		{
			if (walls.Substring(n, 1) == "#" || n == 16 || n == 98 || n == 154)
				continue;
			if (!(m_aSymbols[15 + n / 6] & (1 << (n % 6))))
				Dot(4 + n % 19 * 5, 13 + n / 19 * 5);
		}
		Maze(walls, false);
		m_LCD.ColorInk(GRAY_PhoneLCD.DARK);
		Maze(walls, true);
		m_LCD.ColorInk(m_iPaper);
		Dot(92, 51, 5);
		Dot(92, 52, 1, 4);
		Dot(96, 52, 1, 4);
		if (collected < 3)
			Dot(94, 53, 1, 2);
		int guard = DRONE;
		if (m_aSymbols[12])
			guard = FROZEN;
		for (int j; j < 2; j++)
		{
			int at = Pair(7 + j * 2);
			Stamp(2 + at % 19 * 5, 11 + at / 19 * 5, 5, 5, guard);
		}

		int hero = Pair(5);
		int x = 2 + hero % 19 * 5;
		int y = 11 + hero / 19 * 5;
		int arrow = ARROW0;
		if (m_aSymbols[14] == 1)
			arrow = ARROW1;
		else if (m_aSymbols[14] == 2)
			arrow = ARROW2;
		else if (m_aSymbols[14] == 3)
			arrow = ARROW3;
		Stamp(x, y, 5, 5, arrow);
		return collected.ToString() + "/3";
	}

	//------------------------------------------------------------------------------------------------
	protected string Snake()
	{
		if (m_aSymbols.Count() < 12 || Pair(5) >= 264 || Pair(7) >= 264)
			return "";
		int length = Pair(9);
		if (length < 2 || length > 264 || m_aSymbols.Count() != 11 + (length + 1) / 3)
			return "";
		int at = Pair(5);
		int fruit = Pair(7);
		Stamp(2 + 4 * (fruit % 24), 12 + 4 * (fruit / 24), 4, 4, FRUIT);
		Dot(2 + 4 * (at % 24), 12 + 4 * (at / 24), 4, 4);
		for (int i; i < length - 1; i++)
		{
			int dir = (m_aSymbols[11 + i / 3] >> (i % 3 * 2)) & 3;
			at = GRAY_PhoneArcade.Adjacent(at, dir, 24, 11);
			if (at < 0)
				return "";
			Dot(2 + 4 * (at % 24), 12 + 4 * (at / 24), 3, 3);
		}
		return "L" + m_iStage.ToString();
	}

	//------------------------------------------------------------------------------------------------
	protected string Sky()
	{
		if (m_aSymbols.Count() < 17)
			return "";
		int bolts = m_aSymbols[15];
		int flak = m_aSymbols[16];
		int ship = Pair(5);
		int left = m_aSymbols[9];
		int fall = m_aSymbols[10];
		if (ship < 4 || ship > 91 || left < 4 || left > 22 || fall > 33 || bolts > 5 || flak > 5 || m_aSymbols.Count() != 17 + 2 * (bolts + flak))
			return "";
		for (int i; i < 10; i++)
			Dot(4 + (i * 37) % 90, 12 + (i * 19 + fall) % 42);
		int mask = m_aSymbols[11] * 4096 + Pair(12);
		for (int n; n < 18; n++)
		{
			int x = GRAY_SkyPatrol.Column(n, left) - 1;
			int y = GRAY_SkyPatrol.Row(n, fall) + 11;
			if (y > 50)
				continue;
			if (mask & (1 << n))
				Wing(x, y, n / 6);
			else if (m_aSymbols[14] == n + 1)
				Stamp(x + 1, y, 5, 5, BURST);
		}

		for (int k; k < bolts + flak; k++)
		{
			int cell = Pair(17 + k * 2);
			int px = cell % 96;
			int py = cell / 96;
			if (k < bolts)
				Dot(px + 2, py + 11, 1, 4);
			else
				Dot(Math.Min(96, px + 1), py + 11, 2, 3);
		}
		int center = ship + 2;
		Dot(center, 49, 1, 6);
		Dot(center - 1, 50, 3, 4);
		Dot(center - 4, 52, 9);
		Dot(center - 4, 53, 2);
		Dot(center + 3, 53, 2);
		Dot(center - 3, 51, 1, 4);
		Dot(center + 3, 51, 1, 4);
		if (m_aSymbols[8])
		{
			Dot(center - 4, 48, 9);
			Dot(center - 4, 49, 1, 2);
			Dot(center + 4, 49, 1, 2);
		}
		return "X" + m_aSymbols[7].ToString();
	}

	//------------------------------------------------------------------------------------------------
	void Draw(GRAY_PhoneLCD lcd, string packet, int paper)
	{
		if (packet.Length() < 8 || packet.Length() > 100)
			return;
		m_aSymbols.Clear();
		for (int i; i < packet.Length(); i++)
		{
			int symbol = GRAY_PhoneArcade.ALPHABET.IndexOf(packet.Substring(i, 1));
			if (symbol < 0)
				return;
			m_aSymbols.Insert(symbol);
		}
		m_iKind = m_aSymbols[0] & 3;
		m_iPhase = m_aSymbols[0] >> 2;
		if (m_iKind > 2 || m_iPhase > GRAY_EArcadePhase.WON)
			return;
		m_iPoints = m_aSymbols[1] * 4096 + Pair(2);
		m_iStage = m_aSymbols[4];
		m_LCD = lcd;
		m_iPaper = paper;
		if (m_iPhase != GRAY_EArcadePhase.RUNNING && m_iPhase != GRAY_EArcadePhase.PAUSED)
		{
			Card();
			return;
		}
		m_LCD.Label(GRAY_PhoneArcade.TITLES[m_iKind], 2, 1);
		m_LCD.Label(Points(m_iPoints), 73, 1);
		Dot(1, 10, 98, 47);
		m_LCD.ColorInk(paper);
		string status;
		if (m_iKind == GRAY_PhoneArcade.SNAKE)
		{
			Dot(2, 11, 96, 45);
			m_LCD.ColorInk(GRAY_PhoneLCD.DARK);
			status = Snake();
		}
		else if (m_iKind == GRAY_PhoneArcade.SKY)
			status = Sky();
		else
			status = Vault();

		string right = "PAUSE";
		m_LCD.ColorInk(GRAY_PhoneLCD.DARK);
		if (m_iPhase == GRAY_EArcadePhase.PAUSED)
		{
			right = "RESUME";
			Dot(25, 24, 50, 19);
			m_LCD.ColorInk(paper);
			Dot(26, 25, 48, 17);
			m_LCD.ColorInk(GRAY_PhoneLCD.DARK);
			m_LCD.Label("PAUSED", -1, 29);
		}
		if (m_iKind == GRAY_PhoneArcade.VAULT && m_aSymbols.Count() == 44)
		{
			for (int shield; shield < Math.Min(3, m_aSymbols[13]); shield++)
				Dot(54 + shield * 4, 3, 3, 4);
		}
		m_LCD.Label("EXIT", 2, 59);
		m_LCD.Label(status, -1, 59);
		m_LCD.Label(right, 98 - right.Length() * 5, 59);
	}
}

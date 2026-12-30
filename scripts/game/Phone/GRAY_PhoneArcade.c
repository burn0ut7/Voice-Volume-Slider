//! Small, self-contained handset games. Only the owner advances the simulation.
//! A spectator can draw any single snapshot without the previous packet.
enum GRAY_EArcadePhase
{
	READY,
	RUNNING,
	PAUSED,
	OVER,
	WON
}

class GRAY_PhoneArcade
{
	static const int VAULT = 0;
	static const int SNAKE = 1;
	static const int SKY = 2;
	static const string TITLES[3] = {"VAULT RUN", "SNAKE", "SKY PATROL"};
	static const string ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

	protected int m_iKind;
	protected int m_iPhase;
	protected int m_iScore;
	protected int m_iBest;
	protected int m_iStage;
	protected float m_fNext;
	protected int m_iBeat;
	protected string m_sPacket;

	//------------------------------------------------------------------------------------------------
	static string Code(int value)
	{
		return ALPHABET.Substring(value & 63, 1);
	}

	//------------------------------------------------------------------------------------------------
	static string Pair(int value)
	{
		return Code(value >> 6) + Code(value);
	}

	//------------------------------------------------------------------------------------------------
	static int Adjacent(int cell, int direction, int width, int height)
	{
		if (direction == 0 && cell % width < width - 1)
			return cell + 1;
		if (direction == 1 && cell < width * (height - 1))
			return cell + width;
		if (direction == 2 && cell % width > 0)
			return cell - 1;
		if (direction == 3 && cell >= width)
			return cell - width;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	int Kind()
	{
		return m_iKind;
	}

	//------------------------------------------------------------------------------------------------
	int Best()
	{
		return m_iBest;
	}

	//------------------------------------------------------------------------------------------------
	void Select(int kind, int best)
	{
		m_iKind = kind;
		m_iBest = best;
		m_iPhase = GRAY_EArcadePhase.READY;
		m_sPacket = "";
	}

	//------------------------------------------------------------------------------------------------
	protected void Reset()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void Move(int direction)
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void Step()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected int Period()
	{
		return 400;
	}

	//------------------------------------------------------------------------------------------------
	protected string Board()
	{
		return "";
	}

	//------------------------------------------------------------------------------------------------
	void Pause()
	{
		if (m_iPhase != GRAY_EArcadePhase.RUNNING)
			return;
		m_iPhase = GRAY_EArcadePhase.PAUSED;
		m_sPacket = "";
	}

	//------------------------------------------------------------------------------------------------
	void Key(int id, float now)
	{
		int direction = -1;
		switch (id)
		{
			case 6:
			case GRAY_EPhoneKey.HASH:
				direction = 0;
				break;
			case 8:
				direction = 1;
				break;
			case 4:
			case GRAY_EPhoneKey.STAR:
				direction = 2;
				break;
			case 2:
				direction = 3;
				break;
		}

		bool soft = id == GRAY_EPhoneKey.RIGHT || id == GRAY_EPhoneKey.MENU || id == 0;
		bool fire = id == 5 || id == GRAY_EPhoneKey.SEND;
		if (m_iPhase != GRAY_EArcadePhase.RUNNING)
		{
			if (!soft && !fire)
				return;
			if (m_iPhase != GRAY_EArcadePhase.PAUSED)
			{
				m_iScore = 0;
				m_iBeat = 0;
				m_iStage = 1;
				Reset();
			}
			m_iPhase = GRAY_EArcadePhase.RUNNING;
			m_fNext = now + Period();
		}
		else if (soft)
			Pause();
		else if (fire || direction >= 0)
			Move(direction);
		m_sPacket = "";
	}

	//------------------------------------------------------------------------------------------------
	bool Tick(float now)
	{
		if (m_iPhase != GRAY_EArcadePhase.RUNNING || now < m_fNext)
			return false;
		// Drop excess time after a hitch. Never play missed turns in a burst.
		m_iBeat++;
		Step();
		m_iScore = Math.ClampInt(m_iScore, 0, 99999);
		m_iBest = Math.Max(m_iBest, m_iScore);
		m_fNext = Math.Max(now + Period() * 0.8, m_fNext + Period());
		m_sPacket = "";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	string Snapshot()
	{
		if (!m_sPacket.IsEmpty())
			return m_sPacket;
		int points = m_iScore;
		if (m_iPhase == GRAY_EArcadePhase.READY)
			points = m_iBest;
		m_sPacket = Code(m_iKind + m_iPhase * 4) + Code(points >> 12) + Pair(points) + Code(m_iStage);
		if (m_iPhase == GRAY_EArcadePhase.RUNNING || m_iPhase == GRAY_EArcadePhase.PAUSED)
			m_sPacket += Board();
		else
			m_sPacket += Code(m_iBest >> 12) + Pair(m_iBest);
		return m_sPacket;
	}
}

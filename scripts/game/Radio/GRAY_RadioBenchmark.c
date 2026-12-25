// Server-only aggregates. No per-player history, audio, coordinates or extra RPCs.
// Active is weak. The game mode owns a single recorder and the recorder owns one window.
class GRAY_RadioWindow
{
	static GRAY_RadioWindow Active;
	int Senders, Reports, Forwarded, Limited;
	int Cached, Solved, Updates, Clears;
	int Deferred, Merged, Cancelled, Expired, Dropped;
	int PeakDepth, PeakAge, Late;
	int Batches, Recipients, Rejected;
	int DispatchMs, DrainMs, RelayMs, PeakMs, WorkFrames;
	protected int m_iFrame = -1;
	protected int m_iSpent;

	//------------------------------------------------------------------------------------------------
	// Measure whole synchronous dispatches and separate queue drains. Never
	// charge an inline solve twice or count unrelated time between callbacks.
	int Measure(int started)
	{
		int elapsed = System.GetTickCount(started);
		int frame = GetGame().GetWorld().GetFrameNumber();
		if (frame != m_iFrame)
		{
			m_iFrame = frame;
			m_iSpent = 0;
			WorkFrames++;
		}

		m_iSpent += elapsed;
		PeakMs = Math.Max(PeakMs, m_iSpent);
		return elapsed;
	}

	//------------------------------------------------------------------------------------------------
	void Enqueued(int depth)
	{
		Deferred++;
		PeakDepth = Math.Max(PeakDepth, depth);
	}

	//------------------------------------------------------------------------------------------------
	void Age(float age)
	{
		PeakAge = Math.Max(PeakAge, age);
		if (age >= 100)
			Late++;
		if (age >= GRAY_RivalTask.EXPIRY_MS)
			Expired++;
	}

	//------------------------------------------------------------------------------------------------
	string Values(int waiting)
	{
		string row = string.Format("%1,%2,%3,%4,%5,", WorkFrames, DispatchMs, DrainMs, RelayMs, PeakMs);
		row += string.Format("%1,%2,%3,%4,", Senders, Reports, Forwarded, Limited);
		row += string.Format("%1,%2,%3,%4,", Cached, Solved, Updates, Clears);
		row += string.Format("%1,%2,%3,%4,%5,", Deferred, Merged, Cancelled, Expired, Dropped);
		row += string.Format("%1,%2,%3,%4,", PeakDepth, waiting, PeakAge, Late);
		return row + string.Format("%1,%2,%3", Batches, Recipients, Rejected);
	}
}

class GRAY_RadioBenchmark
{
	protected static const string HEADER = "session_utc,end_utc,elapsed_ms,players,frames,fps,min_sample_fps,delivery_m,interference,"
		+ "work_frames,dispatch_ms,drain_ms,relay_ms,peak_work_ms,senders,reports,hardware_forwards,hardware_limited,"
		+ "cache_hits,solved,rival_updates,rival_clears,deferred,merged,cancelled,expired,dropped,"
		+ "peak_depth,waiting,peak_age_ms,age_100ms,relay_batches,relay_forwards,relay_limited";
	protected string m_sFile = "$profile:RadioServerV1.csv";
	protected SCR_BaseGameMode m_Mode;
	protected BaseWorld m_World;
	protected ref GRAY_RadioWindow m_Window;
	protected int m_iInterval;
	protected int m_iSession;
	protected int m_iStart;
	protected int m_iFrame;
	protected int m_iLastTick;
	protected int m_iLastFrame;
	protected float m_fMinFps;

	//------------------------------------------------------------------------------------------------
	void Start(SCR_BaseGameMode mode, int seconds)
	{
		if (!Replication.IsServer() || !mode || seconds <= 0 || GRAY_RadioWindow.Active)
			return;

		m_Mode = mode;
		m_World = mode.GetWorld();
		m_iInterval = Math.ClampInt(seconds, 5, 300) * 1000;
		m_iSession = System.GetUnixTime();
		Reset(System.GetTickCount(), m_World.GetFrameNumber(), GRAY_RivalQueue.Waiting(m_World));
		mode.GetOnGameModeEnd().Insert(ModeEnded);
		mode.GetOnGameEnd().Insert(Stop);
		GetGame().GetCallqueue().CallLater(Sample, 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Reset(int tick, int frame, int waiting)
	{
		m_iStart = tick;
		m_iLastTick = tick;
		m_iFrame = frame;
		m_iLastFrame = frame;
		m_fMinFps = -1;
		m_Window = new GRAY_RadioWindow();
		m_Window.PeakDepth = waiting;
		GRAY_RadioWindow.Active = m_Window;
	}

	//------------------------------------------------------------------------------------------------
	protected void Sample()
	{
		if (!m_Mode || !m_World || m_World != GetGame().GetWorld() || m_Mode != SCR_BaseGameMode.GRAY_FeatureOwner())
		{
			Detach();
			return;
		}

		int tick = System.GetTickCount();
		int frame = m_World.GetFrameNumber();
		int span = tick - m_iLastTick;
		if (span > 0)
		{
			float fps = (frame - m_iLastFrame) * 1000.0 / span;
			if (m_fMinFps < 0 || fps < m_fMinFps)
				m_fMinFps = fps;
		}
		m_iLastFrame = frame;
		m_iLastTick = tick;
		if (tick - m_iStart >= m_iInterval)
			Flush(tick, frame);
	}

	//------------------------------------------------------------------------------------------------
	protected void Flush(int tick, int frame)
	{
		int elapsed = tick - m_iStart;
		if (elapsed <= 0)
			return;

		int waiting = GRAY_RivalQueue.Waiting(m_World);
		int players;
		PlayerManager manager = GetGame().GetPlayerManager();
		if (manager)
			players = manager.GetPlayerCount();
		if (players || m_Window.WorkFrames || m_Window.Clears || m_Window.Rejected || m_Window.PeakDepth)
		{
			int frames = frame - m_iFrame;
			float fps = frames * 1000.0 / elapsed;
			string row = string.Format("%1,%2,%3,%4,%5,%6,%7,", m_iSession, System.GetUnixTime(), elapsed, players, frames, fps, m_fMinFps);
			row += string.Format("%1,%2,", GRAY_RadioReach.Metres(m_World), GRAY_RivalMessage.Enabled);
			if (!Append(row + m_Window.Values(waiting)))
			{
				Detach();
				GRAY_VoiceLog.Warn("radio.benchmark", "Cannot write RadioServerV1.csv. Recording stopped for this mission.");
				return;
			}
		}
		Reset(tick, frame, waiting);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Append(string row)
	{
		FileHandle file = FileIO.OpenFile(m_sFile, FileMode.APPEND);
		if (!file)
			return false;

		if (!file.GetLength())
			row = HEADER + "\n" + row;
		row += "\n";
		int written = file.Write(row);
		file.Close();
		return written == row.Length();
	}

	//------------------------------------------------------------------------------------------------
	protected void ModeEnded(SCR_GameModeEndData data)
	{
		Stop();
	}

	//------------------------------------------------------------------------------------------------
	void Stop()
	{
		if (!m_Window)
			return;

		if (m_World && m_World == GetGame().GetWorld())
			Flush(System.GetTickCount(), m_World.GetFrameNumber());
		Detach();
	}

	//------------------------------------------------------------------------------------------------
	protected void Detach()
	{
		GetGame().GetCallqueue().Remove(Sample);
		if (m_Mode)
		{
			m_Mode.GetOnGameModeEnd().Remove(ModeEnded);
			m_Mode.GetOnGameEnd().Remove(Stop);
		}
		if (GRAY_RadioWindow.Active == m_Window)
			GRAY_RadioWindow.Active = null;
		m_Window = null;
	}
}

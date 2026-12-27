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
	int SpeakerTicks, SpeakerPeak, SpeakerStarts, SpeakerMs;
	int SpeakerHardware, SpeakerRelays, SpeakerRivals;
	int SpeakerSeeds, SpeakerChecks;
	int DispatchMs, DrainMs, RelayMs, PeakMs, WorkFrames;
	protected int m_iFrame = -1;
	protected int m_iSpent;
	// Whole server frames, counted only while recording.
	int WorstFrame, WorstFrameWork, SlowFrames, SlowWithWork;
	int BusyFrames, BusyMs, QuietFrames, QuietMs;

	//------------------------------------------------------------------------------------------------
	// Book the frame that just ended. A busy second had at least one hardware report.
	void Frame(int ended, int ms, bool busy)
	{
		int work;
		if (m_iFrame == ended)
			work = m_iSpent;
		if (ms > WorstFrame)
		{
			WorstFrame = ms;
			WorstFrameWork = work;
		}
		if (ms >= GRAY_RadioBenchmark.SLOW_MS)
		{
			SlowFrames++;
			if (work * 4 >= ms)
				SlowWithWork++;
		}
		if (busy)
		{
			BusyFrames++;
			BusyMs += ms;
		}
		else
		{
			QuietFrames++;
			QuietMs += ms;
		}
	}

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
		row += string.Format("%1,%2,%3,", Batches, Recipients, Rejected);
		row += string.Format("%1,%2,%3,%4,", WorstFrame, WorstFrameWork, SlowFrames, SlowWithWork);
		return row + string.Format("%1,%2,%3,%4", BusyFrames, BusyMs, QuietFrames, QuietMs);
	}
}

class GRAY_RadioBenchmark
{
	protected static const string HEADER = "session_utc,end_utc,elapsed_ms,players,frames,fps,min_sample_fps,delivery_m,interference,"
		+ "work_frames,dispatch_ms,drain_ms,relay_ms,peak_work_ms,senders,reports,hardware_forwards,hardware_limited,"
		+ "cache_hits,solved,rival_updates,rival_clears,deferred,merged,cancelled,expired,dropped,"
		+ "peak_depth,waiting,peak_age_ms,age_100ms,relay_batches,relay_forwards,relay_limited,"
		+ "worst_frame_ms,worst_frame_radio_ms,slow_frames,slow_radio_frames,talk_frames,talk_ms,quiet_frames,quiet_ms,"
		+ "vehicle_loss_full,fading_full,squelch_assist,ground_reflection,crowding,full_duplex,terrain_share";
	// A server frame this long is a visible hitch.
	static const int SLOW_MS = 50;
	protected static const int CLIENTS = 128;
	protected string m_sFile = "$profile:RadioServerV3.csv";
	protected string m_sPolicy;
	protected string m_sClients = "$profile:RadioClientsV2.csv";
	protected ref array<string> m_aRows = {};
	protected ref map<int, int> m_mHeard = new map<int, int>();
	protected int m_iFrameTick;
	protected int m_iFrameSeen;
	protected int m_iReports;
	protected float m_fBusyUntil;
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
	// Record mission settings once, independent of any local diagnostic overrides.
	protected static string Policy()
	{
		bool cabin = GRAY_Features.Enabled(GRAY_Features.REALISTIC_VEHICLE_LOSS);
		bool fading = GRAY_Features.Enabled(GRAY_Features.REALISTIC_RADIO_FADING);
		bool assist = GRAY_Features.Enabled(GRAY_Features.RADIO_SQUELCH_ASSIST);
		bool reflection = GRAY_Features.Enabled(GRAY_Features.RADIO_GROUND_REFLECTION);
		return string.Format(",%1,%2,%3,%4,%5,%6,%7", cabin, fading, assist, reflection, GRAY_RivalMessage.Crowding, GRAY_RadioDuplex.FullDuplex(), GRAY_Features.TerrainLoss());
	}

	//------------------------------------------------------------------------------------------------
	void Start(SCR_BaseGameMode mode, int seconds)
	{
		if (!Replication.IsServer() || !mode || seconds <= 0 || GRAY_RadioWindow.Active)
			return;

		m_Mode = mode;
		m_sPolicy = Policy();
		m_World = mode.GetWorld();
		m_iInterval = Math.ClampInt(seconds, 5, 300) * 1000;
		m_iSession = System.GetUnixTime();
		Reset(System.GetTickCount(), m_World.GetFrameNumber(), GRAY_RivalQueue.Waiting(m_World));
		mode.GetOnGameModeEnd().Insert(ModeEnded);
		mode.GetOnGameEnd().Insert(Stop);
		GetGame().GetCallqueue().CallLater(Sample, 1000, true);
		GetGame().GetCallqueue().CallLater(Frame, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	// Runs each frame, and only while recording.
	protected void Frame()
	{
		int tick = System.GetTickCount();
		int frame = GetGame().GetWorld().GetFrameNumber();
		if (m_iFrameTick && frame == m_iFrameSeen + 1)
		{
			float now = GetGame().GetWorld().GetWorldTime();
			if (m_Window.Reports != m_iReports)
				m_fBusyUntil = now + 1000;
			m_Window.Frame(m_iFrameSeen, tick - m_iFrameTick, now < m_fBusyUntil);
		}
		m_iReports = m_Window.Reports;
		m_iFrameTick = tick;
		m_iFrameSeen = frame;
	}

	//------------------------------------------------------------------------------------------------
	// Numbers from one player's own machine. At most one row each per interval.
	void Client(int player, array<int> values)
	{
		if (!m_Window || !values || values.Count() != GRAY_ClientWindow.FIELDS || m_aRows.Count() >= CLIENTS)
			return;
		int tick = System.GetTickCount();
		int last;
		if (m_mHeard.Find(player, last) && tick - last < m_iInterval / 2)
			return;
		m_mHeard.Set(player, tick);
		string row = string.Format("%1,%2,%3", m_iSession, System.GetUnixTime(), player);
		foreach (int value : values)
			row += "," + value.ToString();
		m_aRows.Insert(row);
	}

	//------------------------------------------------------------------------------------------------
	protected void Reset(int tick, int frame, int waiting)
	{
		m_iStart = tick;
		m_iLastTick = tick;
		m_iFrame = frame;
		m_iReports = 0;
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

		if (m_Window.SpeakerTicks || m_Window.SpeakerHardware || m_Window.SpeakerRelays || m_Window.SpeakerRivals)
		{
			// Subsets of the regular server totals. No extra telemetry RPC or CSV columns.
			string tuning = string.Format("seeds=%1 checks=%2", m_Window.SpeakerSeeds, m_Window.SpeakerChecks);
			PrintFormat("[VoiceSlider] speakers elapsed_ms=%1 ticks=%2 peak_listeners=%3 starts=%4 scheduling_ms=%5 hardware=%6 relays=%7 rivals=%8 %9",
				elapsed, m_Window.SpeakerTicks, m_Window.SpeakerPeak, m_Window.SpeakerStarts, m_Window.SpeakerMs,
				m_Window.SpeakerHardware, m_Window.SpeakerRelays, m_Window.SpeakerRivals, tuning);
		}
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
			if (!Append(m_sFile, HEADER, row + m_Window.Values(waiting) + m_sPolicy))
			{
				Detach();
				GRAY_VoiceLog.Warn("radio.benchmark", "Cannot write RadioServerV3.csv. Recording stopped for this mission.");
				return;
			}
		}
		if (!m_aRows.IsEmpty())
		{
			string rows;
			foreach (int i, string line : m_aRows)
			{
				if (i)
					rows += "\n";
				rows += line;
			}
			m_aRows.Clear();
			if (!Append(m_sClients, GRAY_ClientWindow.HEADER, rows))
				GRAY_VoiceLog.Warn("radio.benchmark-clients", "Cannot write RadioClientsV2.csv.");
		}
		Reset(tick, frame, waiting);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Append(string path, string header, string row)
	{
		FileHandle file = FileIO.OpenFile(path, FileMode.APPEND);
		if (!file)
			return false;

		if (!file.GetLength())
			row = header + "\n" + row;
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
		GetGame().GetCallqueue().Remove(Frame);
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

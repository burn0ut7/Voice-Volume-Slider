// Server-only aggregates. No per-player history, audio, coordinates or extra RPCs.
// Active is weak. The game mode owns a single recorder and the recorder owns one window.
class GRAY_RadioWindow
{
	static GRAY_RadioWindow Active;
	ref GRAY_ServiceWindow Services;
	ref GRAY_MeshWindow Mesh;
	int Senders, Reports, Forwarded, Limited;
	int HardwarePaced, HardwarePeak, HardwareStarts, HardwareStartLimited;
	int Cached, Solved, Updates, Clears;
	int Deferred, Merged, Cancelled, Expired, Dropped;
	int PeakDepth, PeakAge, Late;
	int Batches, Recipients, Rejected;
	int SpeakerTicks, SpeakerPeak, SpeakerStarts, SpeakerMs;
	int SpeakerHardware, SpeakerRelays, SpeakerRivals;
	int SpeakerSeeds, SpeakerChecks;
	int SpeakerSources, SpeakerStandby, SpeakerLimited;
	int StationChecks, StationMs, PeakStation, EndpointsIssued, EndpointsRevoked;
	bool CheckingStation;
	// SiteMs is included in DispatchMs. No identifiers or coordinates.
	int SiteSteps, SiteLinks, SiteProbes, SiteReturns, SiteMs;
	int DispatchMs, DrainMs, RelayMs, PeakMs, WorkFrames;
	protected int m_iFrame = -1;
	protected int m_iSpent;
	protected int m_iPreviousFrame = -1;
	protected int m_iPreviousSpent;
	protected int m_iBaseDispatch, m_iBaseDrain, m_iBaseRelay, m_iBaseSpeaker, m_iBaseStation;
	int PeakDispatch, PeakDrain, PeakRelay, PeakSpeaker;
	int ClientRejected, ClientSlots;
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
		else if (m_iPreviousFrame == ended)
			work = m_iPreviousSpent;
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
	// The caller books elapsed time into one category after Measure returns.
	// Take the snapshot only after those totals have been updated.
	protected void KeepPeak()
	{
		if (m_iSpent <= PeakMs)
			return;
		PeakMs = m_iSpent;
		PeakDispatch = DispatchMs - m_iBaseDispatch;
		PeakDrain = DrainMs - m_iBaseDrain;
		PeakRelay = RelayMs - m_iBaseRelay;
		PeakSpeaker = SpeakerMs - m_iBaseSpeaker;
		PeakStation = StationMs - m_iBaseStation;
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
			KeepPeak();
			// The current frame may have dispatched before the sampler
			// closed the previous one. Retain that previous frame's cost.
			m_iPreviousFrame = m_iFrame;
			m_iPreviousSpent = m_iSpent;
			m_iBaseDispatch = DispatchMs;
			m_iBaseDrain = DrainMs;
			m_iBaseRelay = RelayMs;
			m_iBaseSpeaker = SpeakerMs;
			m_iBaseStation = StationMs;
			m_iFrame = frame;
			m_iSpent = 0;
			WorkFrames++;
		}

		m_iSpent += elapsed;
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
		KeepPeak();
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
		+ "vehicle_loss_full,fading_full,squelch_assist,ground_reflection,crowding,full_duplex,terrain_share,path_detail,"
		+ "speaker_ticks,peak_listeners,speaker_starts,speaker_ms,speaker_hardware,speaker_relays,speaker_rivals,speaker_seeds,speaker_checks,"
		+ "peak_dispatch_ms,peak_drain_ms,peak_relay_ms,peak_speaker_ms,client_reports_rejected,"
		+ "hardware_cap,hardware_peak,hardware_paced,hardware_starts,hardware_start_limited,"
		+ "site_steps,site_links,site_probes,site_returns,site_ms,"
		+ "station_checks,station_ms,peak_station_ms,endpoints_issued,endpoints_revoked,"
		+ "peak_sources,peak_standby,panel_checks_limited,client_slots,client_rows,allocation_kb,previous_flush_ms";
	// A server frame this long is a visible hitch.
	static const int SLOW_MS = 50;
	protected static const int CLIENTS = 128;
	protected string m_sFile = "RadioServerV8.csv";
	protected bool m_bServerAnnounced;
	protected int m_iPreviousFlush;
	protected int m_iEmptyWindows;
	protected bool m_bServiceLogFailed;
	protected bool m_bMeshLogFailed;
	protected string m_sPolicy;
	protected string m_sClients = "RadioClientsV4.csv";
	protected ref array<string> m_aRows = {};
	protected ref array<string> m_aDirect = {};
	protected bool m_bDirectFailed;
	protected bool m_bAnnounced;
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
		return string.Format(",%1,%2,%3,%4,%5,%6,%7,%8", cabin, fading, assist, reflection, GRAY_RivalMessage.Crowding, GRAY_RadioDuplex.FullDuplex(), GRAY_Features.TerrainLoss(), GRAY_Features.PathDetail());
	}

	//------------------------------------------------------------------------------------------------
	bool Start(SCR_BaseGameMode mode, int seconds)
	{
		if (!Replication.IsServer() || !mode || seconds <= 0 || GRAY_RadioWindow.Active)
			return false;

		m_Mode = mode;
		m_sPolicy = Policy();
		m_World = mode.GetWorld();
		m_iInterval = Math.ClampInt(seconds, 5, 300) * 1000;
		m_iSession = System.GetUnixTime();
		m_iFrameTick = System.GetTickCount();
		m_iFrameSeen = m_World.GetFrameNumber();
		Reset(m_iFrameTick, m_iFrameSeen, GRAY_RivalQueue.Waiting(m_World));
		mode.GetOnGameModeEnd().Insert(ModeEnded);
		mode.GetOnGameEnd().Insert(Stop);
		GetGame().GetCallqueue().CallLater(Frame, 0, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Keep frame attribution and interval boundaries on one clock. Two
	// independent timers can move a slow frame into the wrong interval.
	protected void Frame()
	{
		if (!m_Mode || !m_World || m_World != GetGame().GetWorld())
		{
			Detach();
			return;
		}
		int tick = System.GetTickCount();
		int frame = m_World.GetFrameNumber();
		Book(tick, frame);
		if (tick - m_iLastTick >= 1000 || tick - m_iStart >= m_iInterval)
			Sample(tick, frame);
	}

	protected void Book(int tick, int frame)
	{
		if (frame == m_iFrameSeen)
			return;
		if (frame == m_iFrameSeen + 1)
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
		if (!m_Window)
			return;
		int tick = System.GetTickCount();
		int last;
		bool known = m_mHeard.Find(player, last);
		if (player <= 0 || !values || (values.Count() != GRAY_ClientWindow.FIELDS && values.Count() != GRAY_ClientWindow.FIELDS + GRAY_DirectWindow.FIELDS)
			|| m_aRows.Count() >= CLIENTS
			|| (known && tick - last < m_iInterval / 2))
		{
			m_Window.ClientRejected++;
			return;
		}
		if (!known || last < m_iStart)
			m_Window.ClientSlots++;
		m_mHeard.Set(player, tick);
		string key = string.Format("%1,%2,%3", m_iSession, System.GetUnixTime(), player);
		string row = key;
		for (int i = 0; i < GRAY_ClientWindow.FIELDS; i++)
			row += "," + values[i].ToString();
		// Older listeners can still submit the original 38 fields. Join the
		// optional extension to that exact sample without a second RPC.
		if (!m_bDirectFailed && values.Count() > GRAY_ClientWindow.FIELDS)
		{
			string direct = key + "," + values[0].ToString();
			for (int j = GRAY_ClientWindow.FIELDS; j < values.Count(); j++)
				direct += "," + values[j].ToString();
			m_aDirect.Insert(direct);
		}
		// Inspect only the reporting connection, once per accepted window.
		// Host-local play has no network leg. Keep it out of latency averages.
		int rtt = -1;
		int loss = -1;
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(player);
		if (pc && pc != GetGame().GetPlayerController())
		{
			RplConnectionStats stats = Replication.GetConnectionStats(pc.GetRplIdentity());
			if (stats)
			{
				rtt = Math.Round(stats.GetRoundTripTimeInMs() * 1000);
				loss = Math.Round(stats.GetPacketLoss() * 1000000);
			}
		}
		m_aRows.Insert(row + string.Format(",%1,%2", rtt, loss));
	}

	//------------------------------------------------------------------------------------------------
	protected void Reset(int tick, int frame, int waiting)
	{
		// Only the last half interval affects admission across a boundary.
		// A long session with reconnects must not keep every departed slot.
		for (int i = m_mHeard.Count() - 1; i >= 0; i--)
		{
			if (tick - m_mHeard.GetElement(i) >= m_iInterval / 2)
				m_mHeard.Remove(m_mHeard.GetKey(i));
		}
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
	protected void Sample(int tick, int frame)
	{
		if (m_Mode != SCR_BaseGameMode.GRAY_FeatureOwner())
		{
			Detach();
			return;
		}

		int span = tick - m_iLastTick;
		if (span >= 1000)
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
		if (players || m_Window.WorkFrames || m_Window.Clears || m_Window.Rejected || m_Window.PeakDepth
			|| m_Window.ClientRejected || !m_aRows.IsEmpty() || m_Window.EndpointsIssued || m_Window.EndpointsRevoked)
		{
			int frames = frame - m_iFrame;
			float fps = frames * 1000.0 / elapsed;
			string row = string.Format("%1,%2,%3,%4,%5,%6,%7,", m_iSession, System.GetUnixTime(), elapsed, players, frames, fps, m_fMinFps);
			row += string.Format("%1,%2,", GRAY_RadioReach.Metres(m_World), GRAY_RivalMessage.Enabled);
			row += m_Window.Values(waiting) + m_sPolicy;
			// Speaker counters describe subsets of work already recorded above.
			row += string.Format(",%1,%2,%3,%4,%5", m_Window.SpeakerTicks, m_Window.SpeakerPeak, m_Window.SpeakerStarts,
				m_Window.SpeakerMs, m_Window.SpeakerHardware);
			row += string.Format(",%1,%2,%3,%4", m_Window.SpeakerRelays, m_Window.SpeakerRivals, m_Window.SpeakerSeeds, m_Window.SpeakerChecks);
			row += string.Format(",%1,%2,%3,%4,%5", m_Window.PeakDispatch, m_Window.PeakDrain, m_Window.PeakRelay,
				m_Window.PeakSpeaker, m_Window.ClientRejected);
			row += string.Format(",%1,%2,%3,%4,%5", GRAY_Features.ServerHardwareLimit, m_Window.HardwarePeak,
				m_Window.HardwarePaced, m_Window.HardwareStarts, m_Window.HardwareStartLimited);
			row += string.Format(",%1,%2,%3,%4,%5", m_Window.SiteSteps, m_Window.SiteLinks, m_Window.SiteProbes, m_Window.SiteReturns, m_Window.SiteMs);
			row += string.Format(",%1,%2,%3,%4,%5", m_Window.StationChecks, m_Window.StationMs, m_Window.PeakStation,
				m_Window.EndpointsIssued, m_Window.EndpointsRevoked);
			row += string.Format(",%1,%2,%3,%4,%5,%6,%7", m_Window.SpeakerSources, m_Window.SpeakerStandby, m_Window.SpeakerLimited,
				m_Window.ClientSlots, m_aRows.Count(), System.MemoryAllocationKB(), m_iPreviousFlush);
			CheckHealth(players, elapsed, fps);
			if (!Append(m_sFile, HEADER, row))
			{
				Detach();
				GRAY_VoiceLog.Warn("radio.benchmark", "Cannot write " + m_sFile + ". Recording stopped for this mission.");
				return;
			}
			if (!m_bServerAnnounced)
			{
				m_bServerAnnounced = true;
				GRAY_VoiceLog.ServerRecorded(m_iSession, m_sFile);
			}
		}
		if (m_Window.Services && !m_bServiceLogFailed && !Append("RadioServicesV1.csv", GRAY_ServiceWindow.HEADER, m_Window.Services.Row(m_iSession, elapsed)))
		{
			m_bServiceLogFailed = true;
			GRAY_VoiceLog.Warn("radio.benchmark-services", "Cannot write RadioServicesV1.csv. Service reporting stopped for this mission.");
		}
		if (m_Window.Mesh && !m_bMeshLogFailed && !Append("RadioMeshV2.csv", GRAY_MeshWindow.HEADER, m_Window.Mesh.Row(m_iSession, elapsed)))
		{
			m_bMeshLogFailed = true;
			GRAY_VoiceLog.Warn("radio.benchmark-mesh", "Cannot write RadioMeshV2.csv. Mesh reporting stopped for this mission.");
		}
		if (!m_aRows.IsEmpty())
		{
			if (!Append(m_sClients, GRAY_ClientWindow.HEADER, TakeRows(m_aRows)))
			{
				// Keep the independent server file running. No more client
				// reports or disk retries for a file that failed to write.
				if (m_Mode)
					m_Mode.GRAY_StopClientWindows(this);
				GRAY_VoiceLog.Warn("radio.benchmark-clients", "Cannot write RadioClientsV4.csv. Client reporting stopped for this mission.");
			}
		}
		if (!m_aDirect.IsEmpty())
		{
			if (!Append("DirectVoiceV1.csv", GRAY_DirectWindow.HEADER, TakeRows(m_aDirect)))
			{
				m_bDirectFailed = true;
				GRAY_VoiceLog.Warn("direct.benchmark", "Cannot write DirectVoiceV1.csv. Direct recording stopped for this mission.");
			}
			else if (!m_bAnnounced)
			{
				m_bAnnounced = true;
				GRAY_VoiceLog.DirectRecorded(m_iSession);
			}
		}
		Reset(tick, frame, waiting);
		m_iPreviousFlush = System.GetTickCount(tick);
		if (m_iPreviousFlush >= SLOW_MS)
			GRAY_VoiceLog.Warn("radio.log-slow", string.Format("session_utc=%1 flush_ms=%2 Check log storage.", m_iSession, m_iPreviousFlush));
	}

	//------------------------------------------------------------------------------------------------
	// Report whole-server stalls separately from measured radio work. These
	// signals do not change reception, shed traffic or adjust server settings.
	protected void CheckHealth(int players, int elapsed, float fps)
	{
		GRAY_RadioWindow w = m_Window;
		int work = w.DispatchMs + w.DrainMs + w.RelayMs + w.SpeakerMs + w.StationMs;
		bool full = elapsed >= m_iInterval;
		if (w.WorstFrame >= 250 || (full && fps < 15))
			GRAY_VoiceLog.Warn("health.frames", string.Format("session_utc=%1 players=%2 fps=%3 worst_ms=%4 radio_on_worst_ms=%5", m_iSession, players, fps, w.WorstFrame, w.WorstFrameWork));
		if (w.PeakMs >= 25 || (full && work * 10 >= elapsed))
		{
			string peak = string.Format("dispatch=%1 drain=%2 relay=%3 speakers=%4 stations=%5", w.PeakDispatch, w.PeakDrain, w.PeakRelay, w.PeakSpeaker, w.PeakStation);
			GRAY_VoiceLog.Warn("health.radio", string.Format("session_utc=%1 work_ms=%2 elapsed_ms=%3 peak_ms=%4 %5", m_iSession, work, elapsed, w.PeakMs, peak));
		}
		if (w.Dropped || w.Expired || w.HardwareStartLimited || w.SpeakerLimited)
			GRAY_VoiceLog.Warn("health.capacity", string.Format("session_utc=%1 interference_dropped=%2 expired=%3 first_reports_limited=%4 panel_checks_limited=%5", m_iSession, w.Dropped, w.Expired, w.HardwareStartLimited, w.SpeakerLimited));
		if (!players || w.ClientSlots || !m_Mode.GRAY_RecordSeconds())
			m_iEmptyWindows = 0;
		else if (full)
			m_iEmptyWindows++;
		if (m_iEmptyWindows >= 2 || w.ClientRejected)
			GRAY_VoiceLog.Warn("health.listeners", string.Format("session_utc=%1 players=%2 reporting_slots=%3 rejected=%4 empty_intervals=%5", m_iSession, players, w.ClientSlots, w.ClientRejected, m_iEmptyWindows));
	}

	//------------------------------------------------------------------------------------------------
	protected static string TakeRows(notnull array<string> batch)
	{
		string rows;
		foreach (int i, string line : batch)
		{
			if (i)
				rows += "\n";
			rows += line;
		}
		batch.Clear();
		return rows;
	}

	//------------------------------------------------------------------------------------------------
	// Reuse each completed batch. A missing session log directory must
	// never disable the existing server profile recorder, or vice versa.
	protected bool Append(string name, string header, string row)
	{
		return GRAY_RadioLogFiles.Batch(name, header, row, true);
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
		{
			int tick = System.GetTickCount();
			int frame = m_World.GetFrameNumber();
			Book(tick, frame);
			Flush(tick, frame);
		}
		Detach();
	}

	//------------------------------------------------------------------------------------------------
	protected void Detach()
	{
		GetGame().GetCallqueue().Remove(Frame);
		if (m_Mode)
		{
			m_Mode.GetOnGameModeEnd().Remove(ModeEnded);
			m_Mode.GetOnGameEnd().Remove(Stop);
			if (m_World && m_World == GetGame().GetWorld())
				m_Mode.GRAY_StopClientWindows(this);
		}
		if (GRAY_RadioWindow.Active == m_Window)
			GRAY_RadioWindow.Active = null;
		m_Window = null;
	}
}

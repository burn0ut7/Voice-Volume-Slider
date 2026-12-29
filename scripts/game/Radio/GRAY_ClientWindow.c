// The direct pass is part of mix_ms. Time the whole roster, never individual
// traces. The weak pointer exists only during a recorded local mixer pass.
class GRAY_DirectWindow
{
	static const string HEADER = "session_utc,end_utc,player,elapsed_ms,passes,acoustic_passes,direct_ms,peak_direct_ms,"
		+ "peak_bodies,evaluated,muffled,blocked,surveys,traces,peak_traces";
	static const int FIELDS = 11;
	static GRAY_DirectWindow Active;
	int Bodies, Evaluated, Muffled, Blocked, Surveys, Traces;
	protected int m_iStarted, m_iBefore;
	protected int m_iPasses, m_iAcoustic, m_iMs, m_iPeak, m_iBodies, m_iTraces;

	void Begin()
	{
		Bodies = 0;
		m_iBefore = Traces;
		Active = this;
		m_iStarted = System.GetTickCount();
	}

	void End(bool acoustics)
	{
		int elapsed = System.GetTickCount(m_iStarted);
		Active = null;
		m_iPasses++;
		if (acoustics)
			m_iAcoustic++;
		m_iMs += elapsed;
		m_iPeak = Math.Max(m_iPeak, elapsed);
		m_iBodies = Math.Max(m_iBodies, Bodies);
		m_iTraces = Math.Max(m_iTraces, Traces - m_iBefore);
	}

	void Report(notnull array<int> values)
	{
		values.Insert(m_iPasses);
		values.Insert(m_iAcoustic);
		values.Insert(m_iMs);
		values.Insert(m_iPeak);
		values.Insert(m_iBodies);
		values.Insert(Evaluated);
		values.Insert(Muffled);
		values.Insert(Blocked);
		values.Insert(Surveys);
		values.Insert(Traces);
		values.Insert(m_iTraces);
	}
}

// One player's frame times and radio script time. One batch per interval
// while the server records. No names, positions, channels or audio.
// See RADIO-PROPAGATION.md#live-server-benchmark.
class GRAY_ClientWindow
{
	static const string METRICS = "elapsed_ms,frames,call_frames,call_ms,quiet_frames,quiet_ms,"
		+ "worst_frame_ms,worst_frame_mod_ms,slow_frames,slow_mod_frames,mod_ms,peak_mod_ms,receiver_ms,mix_ms,readout_ms,"
		+ "most_callers,terrain_paths,width,height,detail,"
		+ "full_duplex,keyed_frames,blocked_callbacks,concurrent_callbacks,contested_frames,anonymous_frames,held_frames,shared_unmarked_frames,peak_interferers,"
		+ "radio_callbacks,overdue_callbacks,fallback_ticks,callback_ms,"
		+ "peak_frame_ms,peak_callback_ms,peak_receiver_ms,peak_mix_ms,peak_readout_ms";
	static const string HEADER = "session_utc,end_utc,player," + METRICS + ",rtt_us,loss_ppm";
	protected static const string LOCAL_HEADER = "end_utc," + METRICS + ",spectator_callbacks,spectator_gaps,peak_gap_ms,gaps_past_mix";
	protected int m_iSpectatorPackets, m_iGaps, m_iLongestGap, m_iExpiredGaps;
	// Three identifiers and the last two connection measurements come from the host.
	static const int FIELDS = 38;
	// A frame under 20 per second.
	static const int SLOW_MS = 50;
	protected static ref GRAY_ClientWindow s_Window;
	ref GRAY_DirectWindow Direct = new GRAY_DirectWindow();
	int ReceiverMs, MixMs, ReadoutMs;
	// Keep a breakdown of the same frame as peak_mod_ms. Adding separate
	// maxima would overstate the work on the worst frame.
	protected int m_iPeakFrame, m_iPeakInput, m_iPeakReceiver, m_iPeakMix, m_iPeakReadout;
	protected int m_iStartInput, m_iStartReceiver, m_iStartMix, m_iStartReadout;
	protected BaseWorld m_World;
	protected Gray_VoiceSlider m_Listener;
	protected int m_iStart;
	protected int m_iLast;
	protected int m_iWork;
	protected int m_iCallbackMs;
	protected bool m_bCall;
	protected int m_iFrames, m_iCallFrames, m_iCallMs, m_iQuietFrames, m_iQuietMs;
	protected int m_iWorst, m_iWorstWork, m_iSlow, m_iSlowWork;
	protected int m_iWorkMs, m_iPeakWork;
	protected int m_iCallers, m_iPaths;
	protected GRAY_RadioField m_LastField;
	protected int m_iScans, m_iLastPackets, m_iLastOverdue, m_iLastFallback;
	protected int m_iPackets, m_iOverdue, m_iFallback;
	protected int m_iKeyed, m_iBlocks, m_iConcurrent, m_iContested, m_iAnonymous, m_iHeld, m_iShared, m_iPeakRivals;
	protected int m_iLastBlocks = -1;
	protected int m_iLastConcurrent = -1;

	//------------------------------------------------------------------------------------------------
	// Incoming packets and equipment reports run outside UpdateSlider.
	// Charge them to the same interval between two mixer frames.
	static GRAY_ClientWindow Recording(out int started)
	{
		if (s_Window)
			started = System.GetTickCount();
		return s_Window;
	}

	void Callback(int started)
	{
		int spent = System.GetTickCount(started);
		m_iCallbackMs += spent;
		m_iWork += spent;
		m_iWorkMs += spent;
	}

	// Local-only details. A callback gap can be a natural pause. Count
	// crossings of the mix hold separately from packet spacing.
	static void SpectatorPacket(int gapMs, bool expired)
	{
		if (!s_Window)
			return;
		s_Window.m_iSpectatorPackets++;
		if (!gapMs)
			return;
		s_Window.m_iGaps++;
		s_Window.m_iLongestGap = Math.Max(s_Window.m_iLongestGap, gapMs);
		if (expired)
			s_Window.m_iExpiredGaps++;
	}

	//------------------------------------------------------------------------------------------------
	// Respawning can leave the same controller in the same world without
	// a receiver for seconds. Never report the gap as one long game frame.
	static void Release(Gray_VoiceSlider slider)
	{
		if (s_Window && s_Window.m_Listener == slider)
			s_Window = null;
	}

	//------------------------------------------------------------------------------------------------
	// Null unless the server is recording. Called every frame while recording.
	static GRAY_ClientWindow Frame(Gray_VoiceSlider slider)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		int seconds;
		if (mode)
			seconds = mode.GRAY_RecordSeconds();
		if (seconds <= 0)
		{
			s_Window = null;
			return null;
		}
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || pc != slider.GetOwner())
			return null;
		int tick = System.GetTickCount();
		if (!s_Window || s_Window.m_World != mode.GetWorld() || s_Window.m_Listener != slider)
		{
			s_Window = new GRAY_ClientWindow();
			s_Window.m_World = mode.GetWorld();
			s_Window.m_Listener = slider;
			// Spread players across the interval.
			s_Window.m_iStart = tick - (pc.GetPlayerId() * 977) % (seconds * 500);
			s_Window.m_iLast = tick;
			return s_Window;
		}
		s_Window.Ended(tick);
		if (tick - s_Window.m_iStart >= seconds * 1000)
			s_Window.Send(SCR_PlayerController.Cast(pc), tick);
		return s_Window;
	}

	//------------------------------------------------------------------------------------------------
	// Milliseconds since the last lap. Restarts the lap.
	int Lap(inout int started)
	{
		int tick = System.GetTickCount();
		int ms = tick - started;
		started = tick;
		return ms;
	}

	//------------------------------------------------------------------------------------------------
	// The slider's work inside the current frame.
	void Spent(int ms, GRAY_RadioField field, GRAY_RadioDuplex policy)
	{
		m_iWork = ms;
		m_iWorkMs += ms;
		if (policy)
		{
			if (policy.Transmitting)
				m_iKeyed++;
			if (policy.Unresolved)
				m_iShared++;
			if (m_iLastBlocks >= 0)
				m_iBlocks += Math.Max(0, policy.Blocks - m_iLastBlocks);
			if (m_iLastConcurrent >= 0)
				m_iConcurrent += Math.Max(0, policy.Concurrent - m_iLastConcurrent);
			m_iLastBlocks = policy.Blocks;
			m_iLastConcurrent = policy.Concurrent;
		}
		m_bCall = field && field.Busy;
		if (m_bCall && field.Rivals.Count && field.Heard())
		{
			m_iContested++;
			if (field.Rivals.Hidden)
				m_iAnonymous++;
			if (field.Held)
				m_iHeld++;
			m_iPeakRivals = Math.Max(m_iPeakRivals, field.Rivals.Count);
		}
		if (!field)
		{
			m_LastField = null;
			return;
		}

		int packets, overdue;
		field.CallbackTotals(packets, overdue);
		// A new listener, respawn or diagnostic restart starts fresh counters.
		// Never include work from before this recorder attached.
		if (field == m_LastField)
		{
			m_iPaths += field.Scans - m_iScans;
			m_iPackets += packets - m_iLastPackets;
			m_iOverdue += overdue - m_iLastOverdue;
			m_iFallback += field.Fallback - m_iLastFallback;
		}
		m_LastField = field;
		m_iScans = field.Scans;
		m_iLastPackets = packets;
		m_iLastOverdue = overdue;
		m_iLastFallback = field.Fallback;
		if (m_bCall)
			m_iCallers = Math.Max(m_iCallers, field.Meter.Active);
	}

	//------------------------------------------------------------------------------------------------
	protected void Ended(int tick)
	{
		int ms = tick - m_iLast;
		m_iLast = tick;
		m_iFrames++;
		if (m_bCall)
		{
			m_iCallFrames++;
			m_iCallMs += ms;
		}
		else
		{
			m_iQuietFrames++;
			m_iQuietMs += ms;
		}
		if (m_iWork > m_iPeakWork)
		{
			m_iPeakWork = m_iWork;
			m_iPeakFrame = ms;
			m_iPeakInput = m_iCallbackMs - m_iStartInput;
			m_iPeakReceiver = ReceiverMs - m_iStartReceiver;
			m_iPeakMix = MixMs - m_iStartMix;
			m_iPeakReadout = ReadoutMs - m_iStartReadout;
		}
		m_iStartInput = m_iCallbackMs;
		m_iStartReceiver = ReceiverMs;
		m_iStartMix = MixMs;
		m_iStartReadout = ReadoutMs;
		if (ms > m_iWorst)
		{
			m_iWorst = ms;
			m_iWorstWork = m_iWork;
		}
		if (ms < SLOW_MS)
			return;
		m_iSlow++;
		// The mod took at least a quarter of a slow frame.
		if (m_iWork * 4 >= ms)
			m_iSlowWork++;
	}

	//------------------------------------------------------------------------------------------------
	protected void Send(SCR_PlayerController pc, int tick)
	{
		int width, height;
		WorkspaceWidget screen = GetGame().GetWorkspace();
		if (screen)
		{
			width = screen.GetWidth();
			height = screen.GetHeight();
		}
		int duplex;
		if (GRAY_RadioDuplex.FullDuplex())
			duplex = 1;
		array<int> values = {
			m_iCallMs + m_iQuietMs, m_iFrames, m_iCallFrames, m_iCallMs, m_iQuietFrames, m_iQuietMs,
			m_iWorst, m_iWorstWork, m_iSlow, m_iSlowWork, m_iWorkMs, m_iPeakWork, ReceiverMs, MixMs, ReadoutMs,
			m_iCallers, m_iPaths, width, height, GRAY_RadioField.PathDetail(),
			duplex, m_iKeyed, m_iBlocks, m_iConcurrent, m_iContested, m_iAnonymous, m_iHeld, m_iShared, m_iPeakRivals,
			m_iPackets, m_iOverdue, m_iFallback, m_iCallbackMs,
			m_iPeakFrame, m_iPeakInput, m_iPeakReceiver, m_iPeakMix, m_iPeakReadout
		};
		string row = System.GetUnixTime().ToString();
		foreach (int value : values)
			row += "," + value.ToString();
		row += string.Format(",%1,%2,%3,%4", m_iSpectatorPackets, m_iGaps, m_iLongestGap, m_iExpiredGaps);
		GRAY_RadioLogFiles.Batch("RadioLocalV1.csv", LOCAL_HEADER, row, false);
		// Keep the original local and host radio schemas. Append only to the
		// existing rate-limited report, after formatting the local row.
		if (pc)
		{
			Direct.Report(values);
			pc.GRAY_SendClientWindow(values);
		}
		Direct = new GRAY_DirectWindow();
		m_iSpectatorPackets = 0;
		m_iGaps = 0;
		m_iLongestGap = 0;
		m_iExpiredGaps = 0;
		m_iStart = tick;
		m_iFrames = 0;
		m_iCallFrames = 0;
		m_iCallMs = 0;
		m_iQuietFrames = 0;
		m_iQuietMs = 0;
		m_iWorst = 0;
		m_iWorstWork = 0;
		m_iSlow = 0;
		m_iSlowWork = 0;
		m_iWorkMs = 0;
		m_iPeakWork = 0;
		m_iPeakFrame = 0;
		m_iPeakInput = 0;
		m_iPeakReceiver = 0;
		m_iPeakMix = 0;
		m_iPeakReadout = 0;
		m_iStartInput = 0;
		m_iStartReceiver = 0;
		m_iStartMix = 0;
		m_iStartReadout = 0;
		ReceiverMs = 0;
		MixMs = 0;
		ReadoutMs = 0;
		m_iCallers = 0;
		m_iPaths = 0;
		m_iPackets = 0;
		m_iOverdue = 0;
		m_iFallback = 0;
		m_iCallbackMs = 0;
		m_iKeyed = 0;
		m_iBlocks = 0;
		m_iConcurrent = 0;
		m_iContested = 0;
		m_iAnonymous = 0;
		m_iHeld = 0;
		m_iShared = 0;
		m_iPeakRivals = 0;
	}
}

// Cache failures per path so a denied write cannot become a periodic
// disk retry. The two destinations are independent.
class GRAY_RadioLogFiles
{
	protected static ref set<string> s_Failed = new set<string>();

	static bool Batch(string name, string header, string rows, bool archive)
	{
		bool logged = Append("$logs:" + name, header, rows);
		if (!archive)
			return logged;
		return Append("$profile:" + name, header, rows) || logged;
	}

	protected static bool Append(string path, string header, string rows)
	{
		if (s_Failed.Contains(path))
			return false;
		FileHandle file = FileIO.OpenFile(path, FileMode.APPEND);
		if (file)
		{
			if (!file.GetLength())
				rows = header + "\n" + rows;
			rows += "\n";
			int written = file.Write(rows);
			file.Close();
			if (written == rows.Length())
				return true;
		}
		s_Failed.Insert(path);
		GRAY_VoiceLog.Warn("radio.log", "Could not append " + path + ". Disabled this output for the session.");
		return false;
	}
}

modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	void GRAY_SendClientWindow(notnull array<int> values)
	{
		if (Replication.IsServer())
			RpcAsk_GRAYClientWindow(values);
		else
			Rpc(RpcAsk_GRAYClientWindow, values);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYClientWindow(array<int> values)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (mode)
			mode.GRAY_ClientReport(GetPlayerId(), values);
	}
}

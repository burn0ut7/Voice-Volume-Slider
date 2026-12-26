// One player's frame times and radio script time, kept in memory and sent to the server
// once per interval while it records. Numbers only. No names, positions, channels or audio.
// See RADIO-PROPAGATION.md#live-server-benchmark.
class GRAY_ClientWindow
{
	static const string HEADER = "session_utc,end_utc,player,elapsed_ms,frames,call_frames,call_ms,quiet_frames,quiet_ms,"
		+ "worst_frame_ms,worst_frame_mod_ms,slow_frames,slow_mod_frames,mod_ms,peak_mod_ms,receiver_ms,mix_ms,readout_ms,"
		+ "most_callers,terrain_paths,width,height,detail,"
		+ "full_duplex,keyed_frames,blocked_callbacks,concurrent_callbacks,contested_frames,anonymous_frames,held_frames,shared_unmarked_frames,peak_interferers";
	static const int FIELDS = 29;
	// A frame under 20 per second.
	static const int SLOW_MS = 50;
	protected static ref GRAY_ClientWindow s_Window;
	int ReceiverMs, MixMs, ReadoutMs;
	protected BaseWorld m_World;
	protected int m_iStart;
	protected int m_iLast;
	protected int m_iWork;
	protected bool m_bCall;
	protected int m_iFrames, m_iCallFrames, m_iCallMs, m_iQuietFrames, m_iQuietMs;
	protected int m_iWorst, m_iWorstWork, m_iSlow, m_iSlowWork;
	protected int m_iWorkMs, m_iPeakWork;
	protected int m_iCallers, m_iPaths;
	protected int m_iScans = -1;
	protected int m_iKeyed, m_iBlocks, m_iConcurrent, m_iContested, m_iAnonymous, m_iHeld, m_iShared, m_iPeakRivals;
	protected int m_iLastBlocks = -1;
	protected int m_iLastConcurrent = -1;

	//------------------------------------------------------------------------------------------------
	// Null unless the server is recording. Called once per frame by the local player's slider.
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
		if (!s_Window || s_Window.m_World != mode.GetWorld())
		{
			s_Window = new GRAY_ClientWindow();
			s_Window.m_World = mode.GetWorld();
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
		m_iPeakWork = Math.Max(m_iPeakWork, ms);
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
			m_iScans = -1;
			return;
		}
		if (m_iScans >= 0 && field.Scans > m_iScans)
			m_iPaths += field.Scans - m_iScans;
		m_iScans = field.Scans;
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
			m_iCallers, m_iPaths, width, height, GRAY_ListenerSettings.Get().FieldDetail,
			duplex, m_iKeyed, m_iBlocks, m_iConcurrent, m_iContested, m_iAnonymous, m_iHeld, m_iShared, m_iPeakRivals
		};
		if (pc)
			pc.GRAY_SendClientWindow(values);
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
		ReceiverMs = 0;
		MixMs = 0;
		ReadoutMs = 0;
		m_iCallers = 0;
		m_iPaths = 0;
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

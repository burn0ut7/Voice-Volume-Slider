//! Server-side counters for the existing opt-in performance recorder.
//! No identities, strings from the radio, positions or audio are logged.
class GRAY_MeshWindow
{
	static const string HEADER = "session,unix_s,elapsed_ms,nodes_peak,links_peak,cycles,housings,pairs,terrain_reads,slices,split_slices,plans,source_trees,ptt,denied,grants,revokes,active_peak,mesh_ms,peak_slice_ms,endpoint_ms,search_ms,peak_frame_ms,deferred_calls,direct_checks,via_checks,no_path_checks,max_hops,min_reserve_db";
	int Nodes, Links, Cycles, Housings, Pairs, Reads, Slices, Split;
	int Plans, Trees, Keys, Denied, Grants, Revokes, Calls, TotalMs, PeakMs;
	int EndpointMs, SearchMs, PeakFrame, Deferred;
	int Direct, Relayed, Unreachable, Longest;
	float Weakest;
	protected int m_iFrame = -1;
	protected int m_iSpent;
	protected int m_iStart;
	protected int m_iDepth;

	//------------------------------------------------------------------------------------------------
	static GRAY_MeshWindow Begin()
	{
		GRAY_RadioWindow live = GRAY_RadioWindow.Active;
		if (!live)
			return null;
		if (!live.Mesh)
			live.Mesh = new GRAY_MeshWindow();
		GRAY_MeshWindow stats = live.Mesh;
		if (!stats.m_iDepth)
			stats.m_iStart = System.GetTickCount();
		stats.m_iDepth++;
		return stats;
	}

	//------------------------------------------------------------------------------------------------
	void End()
	{
		m_iDepth--;
		if (m_iDepth)
			return;
		int ms = System.GetTickCount(m_iStart);
		TotalMs += ms;
		PeakMs = Math.Max(PeakMs, ms);
		int frame = GetGame().GetWorld().GetFrameNumber();
		if (frame != m_iFrame)
		{
			m_iFrame = frame;
			m_iSpent = 0;
		}
		m_iSpent += ms;
		PeakFrame = Math.Max(PeakFrame, m_iSpent);
	}

	//------------------------------------------------------------------------------------------------
	string Row(int session, int elapsed)
	{
		string line = string.Format("%1,%2,%3,%4,%5,%6,%7", session, System.GetUnixTime(), elapsed, Nodes, Links, Cycles, Housings);
		line += string.Format(",%1,%2,%3,%4,%5,%6,%7", Pairs, Reads, Slices, Split, Plans, Trees, Keys);
		line += string.Format(",%1,%2,%3,%4,%5,%6", Denied, Grants, Revokes, Calls, TotalMs, PeakMs);
		line += string.Format(",%1,%2,%3,%4", EndpointMs, SearchMs, PeakFrame, Deferred);
		return line + string.Format(",%1,%2,%3,%4,%5", Direct, Relayed, Unreachable, Longest, Weakest);
	}

	//------------------------------------------------------------------------------------------------
	void Check(int hops, float margin)
	{
		if (hops <= 0)
		{
			Unreachable++;
			return;
		}
		if (!Longest || margin < Weakest)
			Weakest = margin;
		Longest = Math.Max(hops, Longest);
		if (hops == 1)
			Direct++;
		else
			Relayed++;
	}
}

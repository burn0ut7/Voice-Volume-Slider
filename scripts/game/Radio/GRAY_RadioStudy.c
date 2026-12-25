#ifdef ENABLE_DIAG
// Reuse these records after one full window. No player IDs or map coordinates.
class GRAY_RadioReading
{
	float Time;
	float Distance;
	int Model;
	bool Ridges;
	float MHz;
	int Budget;
	bool Gameplay;
	float Margin;
	float Clarity;
	float Native;
	bool Held;
	bool Open;
	string Limit;
	bool Sampled;
	int Cost;
}

// The experiment object doubles as scratch storage. Restore the selected
// frequency and link before presenting results or recording a history sample.
class GRAY_RadioStudy
{
	static const int SIDE = 25;
	static const int HISTORY = 120;
	ref GRAY_RadioExperiment Link = new GRAY_RadioExperiment();
	ref array<float> Sweep = {};
	ref array<float> Grid = {};
	ref array<ref GRAY_RadioReading> Readings = {};
	protected ref GRAY_RadioPath m_Cell = new GRAY_RadioPath();
	protected vector m_vCenter;
	protected float m_fReceiver;
	protected int m_iCap;
	protected int m_iCursor;
	int Radius;
	int TerrainReads;
	int Reuse;
	int GridMs;
	int Reachable;
	int SweepMs;
	int PeakMs;
	bool Scanning;
	string ExportState;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		Scanning = false;
		Grid.Clear();
		Readings.Clear();
		m_iCursor = 0;
		PeakMs = 0;
		Reuse = 0;
		TerrainReads = 0;
		ExportState = "";
	}

	//------------------------------------------------------------------------------------------------
	void History(float now, float nativeQ, int ms, bool scan, float distance, bool held)
	{
		if (scan)
			TerrainReads++;
		else
			Reuse++;
		PeakMs = Math.Max(ms, PeakMs);
		if (Readings.Count() < HISTORY)
			Readings.Insert(new GRAY_RadioReading());
		GRAY_RadioReading entry = Readings[m_iCursor];
		entry.Time = now;
		entry.Distance = distance;
		entry.Model = Link.Model;
		entry.Ridges = Link.Ridges;
		entry.MHz = Link.MHz;
		entry.Budget = Link.Budget;
		entry.Gameplay = Link.Gameplay;
		entry.Margin = Link.Margin;
		entry.Clarity = Link.Quality;
		entry.Native = nativeQ;
		entry.Held = held;
		entry.Open = Link.Open;
		entry.Limit = Link.Reason;
		entry.Sampled = scan;
		entry.Cost = ms;
		m_iCursor = (m_iCursor + 1) % HISTORY;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_RadioReading At(int i)
	{
		return Readings[(m_iCursor + HISTORY - Readings.Count() + i) % HISTORY];
	}

	//------------------------------------------------------------------------------------------------
	void SweepBand(GRAY_RadioPath path)
	{
		int start = System.GetTickCount();
		float selected = Link.MHz;
		Sweep.Clear();
		for (int i = 0; i <= 180; i++)
		{
			float f = 32 + i * 0.2;
			path.Tune(f);
			Link.Evaluate(path, f, Link.Budget, Link.Model);
			Sweep.Insert(Link.Margin);
		}
		path.Tune(selected);
		Link.Evaluate(path, selected, Link.Budget, Link.Model);
		SweepMs = System.GetTickCount(start);
	}

	//------------------------------------------------------------------------------------------------
	void StartGrid(GRAY_RadioPath path, float receiver, int cap, int radius)
	{
		m_Cell.Ridges = path.Ridges;
		m_vCenter = path.Source;
		m_fReceiver = receiver;
		m_iCap = cap;
		Radius = radius;
		Grid.Clear();
		GridMs = 0;
		Reachable = 0;
		Scanning = true;
	}

	//------------------------------------------------------------------------------------------------
	// Bound terrain work per render frame. Never do a full coverage scan on a tick.
	void Advance(GRAY_RadioPath path)
	{
		int start = System.GetTickCount();
		int last = Math.Min(Grid.Count() + 4, SIDE * SIDE);
		BaseWorld world = GetGame().GetWorld();
		for (int i = Grid.Count(); i < last; i++)
		{
			int col = i % SIDE - 12;
			int row = 12 - i / SIDE;
			if (!col && !row)
			{
				Grid.Insert(0);
				continue;
			}
			vector pos = m_vCenter + Vector(col, 0, row) * (Radius / 12.0);
			m_Cell.Sample(world, m_vCenter, pos, m_iCap, Link.Reflection != 0);
			m_Cell.Analyze(m_vCenter[1], m_Cell.Ground[m_Cell.Segments] + m_fReceiver);
			m_Cell.Tune(Link.MHz);
			Link.Evaluate(m_Cell, Link.MHz, Link.Budget, Link.Model, true);
			Grid.Insert(Link.Margin);
			if (Link.Margin >= Link.OpenMargin())
				Reachable++;
		}
		Link.Evaluate(path, Link.MHz, Link.Budget, Link.Model);
		GridMs += System.GetTickCount(start);
		Scanning = Grid.Count() < SIDE * SIDE;
	}

	//------------------------------------------------------------------------------------------------
	void ExportHistory(float now)
	{
		int count = Readings.Count();
		if (!count)
		{
			ExportState = "No history";
			return;
		}
		string filename = "$profile:RadioHistoryV2.csv";
		bool header = !FileIO.FileExists(filename);
		FileHandle file = FileIO.OpenFile(filename, FileMode.APPEND);
		if (!file)
		{
			ExportState = "Write failed";
			return;
		}
		if (header)
			file.WriteLine("export_s,age_s,model,mhz,distance_m,budget_db,held,margin_db,open,predicted_q,native_q,limit,terrain_scan,link_ms,gameplay");
		for (int i = 0; i < count; i++)
		{
			GRAY_RadioReading entry = At(i);
			string line = string.Format("%1,%2,%3,%4,%5,%6,%7,", now * 0.001, (now - entry.Time) * 0.001, GRAY_RadioExperiment.Name(entry.Model, entry.Ridges), entry.MHz, entry.Distance, entry.Budget, entry.Held);
			line += string.Format("%1,%2,%3,", entry.Margin, entry.Open, entry.Clarity);
			if (entry.Native >= 0)
				line += entry.Native.ToString();
			file.WriteLine(line + string.Format(",%1,%2,%3,%4", entry.Limit, entry.Sampled, entry.Cost, entry.Gameplay));
		}
		file.Close();
		ExportState = string.Format("History   %1", count);
	}

	//------------------------------------------------------------------------------------------------
	// User-triggered local snapshots contain no identities, coordinates, keys or audio.
	void Export(GRAY_RadioPath path, float now, float nativeQ, int kind)
	{
		string filename = "$profile:RadioPath.csv";
		bool header = !FileIO.FileExists(filename);
		FileHandle file = FileIO.OpenFile(filename, FileMode.APPEND);
		if (!file)
		{
			ExportState = "Write failed";
			return;
		}

		if (header)
			file.WriteLine("session_s,model,mhz,distance_m,intervals,tx_agl_m,rx_agl_m,budget_db,tx_dbm,rx_preset,antenna,tilt,cover,reflection,noise_dbm,rival_dbm,rx_keyed,free_db,hybrid_db,single_db,deygout_db,bullington_db,reflection_db,antenna_db,tilt_db,cover_db,received_dbm,margin_db,reverse_db,native_q,efficiency_loss_db,sensitivity_dbm,gameplay,excess_db,predicted_q");
		int steps = 1;
		if (kind == 2)
			steps = 181;
		float previous = Link.MHz;
		bool open = Link.Open;
		float quality = Link.Quality;
		for (int i = 0; i < steps; i++)
		{
			float f = previous;
			if (steps > 1)
				f = 32 + 0.2 * i;
			path.Tune(f);
			Link.Evaluate(path, f, Link.Budget, Link.Model);
			string line = string.Format("%1,%2,%3,%4,%5,%6,%7", now * 0.001, GRAY_RadioExperiment.Name(Link.Model, Link.Ridges), f, path.Distance, path.Segments, path.Source[1] - path.Ground[0], path.Listener[1] - path.Ground[path.Segments]);
			line += string.Format(",%1,%2,%3,%4,%5,%6,%7", Link.Budget, Link.Power, Link.Rx, Link.Antenna, Link.Tilt, Link.Clutter, Link.Reflection);
			line += string.Format(",%1,%2,%3,%4,%5,%6,%7,%8", Link.NoiseFloor, Link.RivalPower, Link.Duplex, path.Free, path.Hybrid, path.Single, path.Deygout, path.Bullington);
			line += string.Format(",%1,%2,%3,%4,%5,%6,%7,", Link.Fade, Link.AntennaLoss, Link.TiltLoss, Link.CoverLoss, Link.Received, Link.Margin, Link.Reverse);
			if (nativeQ >= 0 && steps == 1)
				line += nativeQ.ToString();
			// A sweep must not carry the squelch state from one channel to the next.
			if (steps > 1)
				Link.Squelch(true);
			file.WriteLine(line + string.Format(",%1,%2,%3,%4,%5", Link.EfficiencyLoss, Link.Sensitivity, Link.Gameplay, Link.ExcessLoss, Link.Quality));
		}
		file.Close();
		path.Tune(previous);
		Link.Evaluate(path, previous, Link.Budget, Link.Model);
		Link.Open = open;
		Link.Quality = quality;
		ExportState = "Snapshot   1";
		if (steps > 1)
			ExportState = "Band   181";
	}
}
#endif

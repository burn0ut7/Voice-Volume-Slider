#ifdef ENABLE_DIAG
// One immutable comparison at the start of a received burst, or the current
// virtual path. A fresh gate has no hysteresis from a previous transmission.
class GRAY_RadioTrial
{
	int Sender;
	BaseTransceiver Dial;
	float Received;
	float Carrier = -200;
	int SegmentCap;
	float Uncontested;
	float Terrain;
	int TxHeight;
	int RxHeight;
	int KHz;
	float Native = -1;
	float CurrentQ;
	float First;
	int StartEQ = -1;
	float Last;
	float Delay = -1;
	float Tick = -1;
	int Cost;
	int Count;
	int Queue;
	string State = "Queued";
	string Model;
	int Setup;
	int Segments;
	float Distance;
	float PathLoss;
	float CoverLoss;
	float Power;
	float NoiseFloor;
	float EfficiencyLoss;
	float Sensitivity;
	float MarginA;
	float MarginB;
	float QualityA;
	float QualityB;
	bool Keyed;
	int Plays;
	string Verdict;

	//------------------------------------------------------------------------------------------------
	void Compare(GRAY_RadioExperiment link, GRAY_RadioPath path, int setup)
	{
		Model = GRAY_RadioExperiment.Name(link.Model);
		Setup = setup;
		Segments = path.Segments;
		SegmentCap = GRAY_RadioDiagnostics.Limit();
		Distance = path.Distance;
		PathLoss = link.PathLoss;
		Terrain = Math.Max(0, PathLoss - path.Free);
		Received = link.Received;
		Carrier = link.RivalPower;
		Uncontested = Received - link.Threshold + (82 - link.Budget);
		TxHeight = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TX);
		RxHeight = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RX);
		CoverLoss = link.CoverLoss;
		Power = link.Power;
		NoiseFloor = link.NoiseFloor;
		EfficiencyLoss = link.EfficiencyLoss;
		Sensitivity = link.Sensitivity;
		Keyed = link.Duplex;
		MarginA = link.BudgetMargin(PathLoss, 82);
		MarginB = link.BudgetMargin(PathLoss, 92);
		QualityA = GRAY_RadioExperiment.Clarity(MarginA, false, Keyed);
		QualityB = GRAY_RadioExperiment.Clarity(MarginB, false, Keyed);
		State = "Ready";
		if (link.Clutter == GRAY_RadioCover.AUTO_RX && (link.AutoCover == GRAY_RadioCover.UNKNOWN || link.AutoCover == GRAY_RadioCover.PENDING))
			State = "No cover";
	}

	//------------------------------------------------------------------------------------------------
	// Never improve an observed signal or multiply two distance fades.
	float Preview(float quality)
	{
		if (Native >= 0)
			return Math.Min(Native, quality);
		return quality;
	}
}

class GRAY_RadioTrials
{
	static const int PANEL = 9;
	static const int HISTORY = 32;
	static const int LIMIT = 16;
	static const ResourceName SAMPLE = "{B774882597167832}sounds/VON/GRAY_RadioSample.acp";
	static const ResourceName RECEIVER = "{B774882597167835}sounds/VON/GRAY_Receiver.acp";
	static const ResourceName METER = "{B774882597167831}sounds/VON/GRAY_SampleLevel.conf";
	protected ref GRAY_RadioExperiment m_Link = new GRAY_RadioExperiment();
	protected ref GRAY_RadioPath m_Path = new GRAY_RadioPath();
	protected ref GRAY_RadioTrial m_Virtual = new GRAY_RadioTrial();
	protected AudioHandle m_Handle = AudioHandle.Invalid;
	protected GRAY_RadioTrial m_Playing;
	protected int m_iChoice;
	protected int m_iStarted;
	protected int m_iUntimed;
	ref array<ref GRAY_RadioTrial> Starts = {};
	GRAY_RadioTrial LastObserved;
	float UntrackedUntil;
	int Pending;
	int Dropped;
	int MaxQueue;
	float MaxWait;
	int Slowest;
	string Result;
	float Peak;

	//------------------------------------------------------------------------------------------------
	void Observe(int sender, int khz, float nativeQ, float now, BaseTransceiver dial = null, int profile = -1)
	{
		for (int i = Starts.Count() - 1; i >= 0; i--)
		{
			GRAY_RadioTrial row = Starts[i];
			if (row.Sender == sender && row.KHz == khz && row.Dial == dial)
			{
				// Typical callbacks are about 20 ms apart. Split a pause before
				// using first/last callback times to estimate overlap.
				if (now - row.Last >= 150)
					break;
				row.Last = now;
				row.CurrentQ = nativeQ;
				LastObserved = row;
				row.Count++;
				return;
			}
		}
		if (Pending >= LIMIT || m_iUntimed >= HISTORY)
		{
			Dropped++;
			UntrackedUntil = now + 150;
			LastObserved = null;
			return;
		}
		if (Starts.Count() == HISTORY)
			Starts.RemoveOrdered(0);
		GRAY_RadioTrial first = new GRAY_RadioTrial();
		first.Dial = dial;
		first.StartEQ = profile;
		first.First = now;
		first.Last = now;
		first.Count = 1;
		first.Sender = sender;
		first.KHz = khz;
		first.Native = nativeQ;
		first.CurrentQ = nativeQ;
		first.Queue = ++Pending;
		MaxQueue = Math.Max(MaxQueue, Pending);
		m_iUntimed++;
		Starts.Insert(first);
		LastObserved = first;
	}

	//------------------------------------------------------------------------------------------------
	// Compare against the actual diagnostic tick in the same run.
	void MarkTick(float now)
	{
		while (m_iUntimed > 0)
		{
			GRAY_RadioTrial row = Starts[Starts.Count() - m_iUntimed];
			row.Tick = now - row.First;
			m_iUntimed--;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Dequeue one start per frame outside OnReceive. Use observed kHz even
	// if a test frequency overrides the normal profile. No ongoing player scan.
	void Advance(IEntity body, float now, int cover)
	{
		if (!Pending)
			return;
		GRAY_RadioTrial row = Starts[Starts.Count() - Pending];
		Pending--;
		row.Delay = now - row.First;
		MaxWait = Math.Max(MaxWait, row.Delay);
		if (row.Delay >= 1500)
		{
			row.State = "Expired";
			return;
		}
		IEntity speaker = GetGame().GetPlayerManager().GetPlayerControlledEntity(row.Sender);
		if (!speaker)
		{
			row.State = "No body";
			return;
		}
		MeasureStart(row, body.GetWorld(), speaker.GetOrigin(), body.GetOrigin(), cover);
	}

	//------------------------------------------------------------------------------------------------
	protected void MeasureStart(GRAY_RadioTrial row, BaseWorld world, vector tx, vector rx, int cover)
	{
		int start = System.GetTickCount();
		vector delta = tx - rx;
		delta[1] = 0;
		if (delta.LengthSq() < 4)
		{
			row.State = "Under 2 m";
			return;
		}
		int setup = m_Link.Configure();
		m_Link.AutoCover = cover;
		m_Path.Sample(world, tx, rx, GRAY_RadioDiagnostics.Limit(), m_Link.Reflection != 0);
		m_Path.Analyze(tx[1] + GRAY_RadioDiagnostics.TxHeight(), rx[1] + GRAY_RadioDiagnostics.RxHeight());
		float mhz = row.KHz * 0.001;
		m_Path.Tune(mhz);
		m_Link.Evaluate(m_Path, mhz, 82, DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MODEL));
		row.Compare(m_Link, m_Path, setup);
		row.Cost = System.GetTickCount(start);
		Slowest = Math.Max(Slowest, row.Cost);
	}

	//------------------------------------------------------------------------------------------------
	// Require an overlapping callback window on the very same receiving
	// transceiver. Do not use the 1.5 s retention tail as evidence of overlap.
	GRAY_RadioTrial Competitor(GRAY_RadioTrial row)
	{
		if (!row || !row.Dial || row.State != "Ready")
			return null;
		GRAY_RadioTrial best;
		foreach (GRAY_RadioTrial other : Starts)
		{
			if (other.Sender == row.Sender || other.Dial != row.Dial || other.KHz != row.KHz || other.State != "Ready")
				continue;
			if (other.Model != row.Model || other.Setup != row.Setup || other.TxHeight != row.TxHeight || other.RxHeight != row.RxHeight)
				continue;
			if (other.CoverLoss != row.CoverLoss || other.SegmentCap != row.SegmentCap)
				continue;
			if (Math.Min(other.Last, row.Last) <= Math.Max(other.First, row.First))
				continue;
			if (!best || other.Received > best.Received)
				best = other;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_RadioTrial Select(bool live, bool valid, GRAY_RadioExperiment link, GRAY_RadioPath path, int setup)
	{
		if (live)
		{
			int index = Starts.Count() - 1 - DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REVIEW);
			if (index < 0)
				return null;
			return Starts[index];
		}
		if (!valid)
			return null;
		int khz = Math.Round(link.MHz * 1000);
		if (m_Virtual.KHz != khz || m_Virtual.Setup != setup || m_Virtual.Model != GRAY_RadioExperiment.Name(link.Model) || m_Virtual.PathLoss != link.PathLoss || m_Virtual.MarginA != link.BudgetMargin(link.PathLoss, 82))
			m_Virtual = new GRAY_RadioTrial();
		m_Virtual.KHz = khz;
		m_Virtual.Compare(link, path, setup);
		return m_Virtual;
	}

	//------------------------------------------------------------------------------------------------
	void Stop()
	{
		if (m_Handle != AudioHandle.Invalid)
			AudioSystem.TerminateSound(m_Handle);
		m_Handle = AudioHandle.Invalid;
		m_Playing = null;
	}

	//------------------------------------------------------------------------------------------------
	bool HasSound()
	{
		return m_Handle != AudioHandle.Invalid;
	}

	//------------------------------------------------------------------------------------------------
	void Monitor()
	{
		if (m_Handle == AudioHandle.Invalid)
			return;
		// Ignore residual samples from a just-replaced preview.
		int age = System.GetTickCount(m_iStarted);
		if (age < 75)
			return;
		Peak = Math.Max(Peak, AudioSystem.GetVariableValue("GRAY_SampleLevel", METER));
		if (Peak > 0 && m_Playing)
		{
			m_Playing.Plays |= 1 << m_iChoice;
			m_Playing = null;
		}
		// This non-spatial event can meter throughout while IsSoundPlayed returns false.
		// Both sources end on their own. Release the handle after the sample tail.
		if (age >= 2500)
		{
			Stop();
			if (Peak <= 0)
				Result = "No meter output";
		}
	}

	//------------------------------------------------------------------------------------------------
	void Play(GRAY_RadioTrial row, IEntity body, int choice)
	{
		Stop();
		Peak = 0;
		Result = "No reading";
		if (!row)
			return;
		float q = 1;
		string labels[4] = {"A", "B", "Native", "Clear"};
		if (choice < 2)
		{
			if (row.State != "Ready")
			{
				Result = row.State;
				return;
			}
			float clarity = row.QualityA;
			if (choice == 1)
				clarity = row.QualityB;
			if (clarity <= 0)
			{
				Result = labels[choice] + " closed   /   silent";
				row.Plays |= 1 << choice;
				return;
			}
			q = row.Preview(clarity);
		}
		else if (choice == 2)
		{
			if (row.Native < 0)
			{
				Result = "No native reading";
				return;
			}
			q = row.Native;
		}
		PreviewSound(body, q, 1, 0, labels[choice], true);
		if (m_Handle != AudioHandle.Invalid)
		{
			m_Playing = row;
			m_iChoice = choice;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Speech gains precede receiver noise, so a weak voice can sink into
	// static. A closed gate must skip the event, even at native quality zero.
	void PreviewSound(IEntity body, float q, float first, float second, string label, bool stock = false, int profile = 0, GRAY_RadioSignalMeter meter = null, int chain = 0, bool digital = false, int output = 0, int model = 0)
	{
		Stop();
		Peak = 0;
		if (first + second <= 0)
		{
			Result = label + "   /   closed";
			return;
		}
		vector mat[4];
		body.GetWorldTransform(mat);
		array<string> names = {"TransmissionQuality"};
		array<float> values = {q};
		if (stock)
			m_Handle = AudioSystem.PlayEvent(SAMPLE, "GRAY_RADIO_SAMPLE", mat, names, values);
		else
		{
			if (!AudioSystem.PlayEventInitialize(RECEIVER) || !GRAY_RadioTimbre.Apply(profile, false, meter, chain, digital, output, model))
			{
				Result = "Filter unavailable";
				return;
			}
			// At equal input the covering call measured 6 dB louder.
			// Trim it before the shared clipper so swapping is a fairer test.
			second *= 0.47;
			if (!GRAY_RadioTimbre.Write("GRAY_Phrase1", first, METER, meter) || !GRAY_RadioTimbre.Write("GRAY_Phrase2", second, METER, meter))
			{
				Result = "Gain unavailable";
				return;
			}
			m_Handle = AudioSystem.PlayEvent(RECEIVER, "GRAY_RECEIVER", mat, names, values);
		}
		if (m_Handle == AudioHandle.Invalid)
		{
			Result = "Playback failed";
			return;
		}
		m_iStarted = System.GetTickCount();
		Result = label + "   Q " + q.ToString(-1, 3);
	}

	//------------------------------------------------------------------------------------------------
	void Rate(GRAY_RadioTrial row)
	{
		if (!row || (row.Plays & 3) != 3)
		{
			Result = "Try A and B first";
			return;
		}
		string choices[5] = {"A", "B", "Tie", "Neither", ""};
		row.Verdict = choices[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_PREFERENCE)];
		Result = "Choice set";
	}

	//------------------------------------------------------------------------------------------------
	string Export(float now, bool live, GRAY_RadioTrial selected)
	{
		int count = 1;
		if (live)
			count = Starts.Count();
		else if (!selected)
			count = 0;
		if (count == 0)
			return "No trials";
		string filename = "$profile:RadioTrials.csv";
		bool header = !FileIO.FileExists(filename);
		FileHandle file = FileIO.OpenFile(filename, FileMode.APPEND);
		if (!file)
			return "Write failed";
		if (header)
			file.WriteLine("export_s,live,age_ms,khz,callbacks,native_q,queue_depth,first_wait_ms,tick_wait_ms,scan_ms,status,model,setup,segments,distance_m,loss_db,keyed,margin_a_db,margin_b_db,raw_a,raw_b,preview_a,preview_b,played_mask,choice,dropped");
		for (int i = 0; i < count; i++)
		{
			GRAY_RadioTrial row = selected;
			if (live)
				row = Starts[i];
			string line = string.Format("%1,%2,", now * 0.001, live);
			if (live)
				line += string.Format("%1,%2,%3,%4,%5,%6,%7,%8,", now - row.First, row.KHz, row.Count, row.Native, row.Queue, row.Delay, row.Tick, row.Cost);
			else
				line += "," + row.KHz.ToString() + ",,,,,,,";
			line += row.State + ",";
			if (row.State == "Ready")
			{
				line += string.Format("%1,%2,%3,%4,%5,%6,%7,%8,", row.Model, row.Setup, row.Segments, row.Distance, row.PathLoss, row.Keyed, row.MarginA, row.MarginB);
				line += string.Format("%1,%2,%3,%4,", row.QualityA, row.QualityB, row.Preview(row.QualityA), row.Preview(row.QualityB));
			}
			else
				line += ",,,,,,,,,,,,";
			file.WriteLine(line + string.Format("%1,%2,%3", row.Plays, row.Verdict, Dropped));
		}
		file.Close();
		return "Saved   " + count.ToString();
	}
}
#endif

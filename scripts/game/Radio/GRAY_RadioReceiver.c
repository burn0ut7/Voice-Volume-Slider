#ifdef ENABLE_DIAG
// An audition of one selected start. Native VOIP, tuning and the shared
// radio mixer never consume this result.
class GRAY_RadioReceiver
{
	static const int PANEL = 10;
	static const float GATE = 0.035;
	static const int STRICT = 1;
	static const int SUBTRACT = 2;
	static const int CAPTURE = 3;
	static const int MIX = 4;
	int Tone;
	ref GRAY_RadioTimbre EQ = new GRAY_RadioTimbre();
	int Budget;
	int Rule;
	int Rival;
	bool Mask;
	bool Swap;
	bool Paired;
	string Source;
	float Gap;
	float Overlap;
	float Margin;
	float Solo;
	float Other;
	float Strict;
	float Difference;
	float Capture;
	float Output;
	float Voice;
	float RivalVoice;

	//------------------------------------------------------------------------------------------------
	static float Smooth(float x)
	{
		x = Math.Clamp(x, 0, 1);
		return x * x * (3 - 2 * x);
	}

	//------------------------------------------------------------------------------------------------
	static float Fade(float margin)
	{
		return Smooth((margin + 6) / 24);
	}

	//------------------------------------------------------------------------------------------------
	static float Gate(float quality)
	{
		if (quality < GATE)
			return 0;
		return quality;
	}

	//------------------------------------------------------------------------------------------------
	// Cap the unobstructed link first. Only the incremental terrain penalty
	// scales that baseline. A free-space link never gets two distance fades.
	static float Graded(GRAY_RadioTrial row, int budget)
	{
		return GradedAt(row, budget, row.Native);
	}

	//------------------------------------------------------------------------------------------------
	static float GradedAt(GRAY_RadioTrial row, int budget, float nativeQ)
	{
		float margin = row.Uncontested + (budget - 82);
		float clear = Fade(margin + row.Terrain);
		if (row.Keyed || clear <= 0)
			return 0;
		float ceiling = clear;
		if (nativeQ >= 0)
			ceiling = Math.Min(ceiling, nativeQ);
		return Gate(ceiling * Math.Min(1, Fade(margin) / clear));
	}

	//------------------------------------------------------------------------------------------------
	static float Level(float q, bool mask)
	{
		if (q < GATE)
			return 0;
		if (!mask)
			return 1;
		return Math.Min(1, q / 0.65);
	}

	//------------------------------------------------------------------------------------------------
	static string Label(int rule)
	{
		string names[5] = {"Solo", "9 dB open", "Subtract", "Capture", "Both voices"};
		return names[rule];
	}

	//------------------------------------------------------------------------------------------------
	void Configure()
	{
		Tone = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TONE);
		int values[3] = {86, 82, 92};
		Budget = values[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_FADE)];
		Rule = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RULE);
		Rival = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_PAIR);
		Mask = !DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MASK);
		Swap = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_SWAP);
	}

	//------------------------------------------------------------------------------------------------
	// One rival only. Use a real shared receive window, an absolute carrier
	// from Radio conditions, or a controlled advantage over a second voice.
	void Resolve(GRAY_RadioTrial row, GRAY_RadioTrial peer)
	{
		Margin = row.Uncontested + (Budget - 82);
		Solo = Graded(row, Budget);
		Gap = 0;
		Overlap = 0;
		Other = 0;
		Paired = true;
		if (Rival == 0 && peer)
		{
			Source = "RX pair";
			Overlap = Math.Min(row.Last, peer.Last) - Math.Max(row.First, peer.First);
			Gap = row.Received - peer.Received;
			Other = Graded(peer, Budget);
		}
		else if (Rival >= 2)
		{
			Source = "Test pair";
			float leads[8] = {0, 0, -6, 0, 3, 6, 12, 24};
			Gap = leads[Rival];
			Other = Gate(Fade(Margin - Gap));
		}
		else if (Rival == 1 && row.Carrier > -200)
		{
			Source = "Fixed rival";
			Gap = row.Received - row.Carrier;
			Other = Gate(Fade(Margin - Gap));
		}
		else
		{
			Paired = false;
			Source = "No RX pair";
			if (Rival == 1)
				Source = "No fixed rival";
		}
		if (row.Keyed)
			Other = 0;

		Strict = Solo;
		Difference = Solo;
		Capture = Solo;
		if (Other > 0)
		{
			Strict = Math.Min(Solo, GRAY_RadioExperiment.Clarity(Gap - 6, false, false));
			// ACRE-inspired two-signal subtraction. Only the power winner
			// may survive, even when the weaker voice has a higher native Q.
			Difference = 0;
			if (Gap > 0)
				Difference = Gate(Solo - Other);
			Capture = Gate(Solo * Smooth(Gap / 12));
		}

		Output = Solo;
		if (Rule == STRICT)
			Output = Strict;
		if (Rule == SUBTRACT)
			Output = Difference;
		if (Rule == CAPTURE)
			Output = Capture;
		Voice = Level(Output, Mask);
		RivalVoice = 0;
		if (Rule == MIX && Other > 0)
		{
			// Both phrases enter one receiver. Bound their combined gain.
			Output = Math.Max(Solo, Other);
			float share = 0;
			if (Solo > 0)
				share = 1 / (1 + Math.Pow(10, Math.Clamp(-Gap, -60, 60) / 20));
			Voice = share * Level(Solo, Mask);
			RivalVoice = (1 - share) * Level(Other, Mask);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Play(GRAY_RadioTrials trials, IEntity body)
	{
		float first = Voice;
		float second = RivalVoice;
		if (Swap)
		{
			first = RivalVoice;
			second = Voice;
		}
		trials.PreviewSound(body, Output, first, second, GRAY_RadioTimbre.Name(Tone) + " / " + Label(Rule), false, Tone);
	}

	//------------------------------------------------------------------------------------------------
	string Export(GRAY_RadioTrials trials, GRAY_RadioTrial row, float now)
	{
		string filename = "$profile:RadioReceiverEQ.csv";
		bool header = !FileIO.FileExists(filename);
		FileHandle file = FileIO.OpenFile(filename, FileMode.APPEND);
		if (!file)
			return "Write failed";
		if (header)
		{
			string fields = "export_s,khz,native_q,model,setup,segments,distance_m,loss_db,terrain_db,rx_dbm,cover_db,keyed,fade_budget,margin_db";
			fields += ",source,lead_db,pair_ms,other_q,solo,strict,subtract,capture,rule,output_q,mask,swap,voice_gain,rival_gain";
			file.WriteLine(fields + ",first_wait_ms,tick_wait_ms,work_ms,peak_queue,max_wait_ms,max_work_ms,dropped,first_ms,cap,tx_height_index,rx_height_index,selected_preview_eq,live_eq_at_export,live_eq_at_start");
		}
		string line = string.Format("%1,%2,%3,%4,%5,%6,%7,", now * 0.001, row.KHz, row.Native, row.Model, row.Setup, row.Segments, row.Distance);
		line += string.Format("%1,%2,%3,%4,%5,%6,%7,", row.PathLoss, row.Terrain, row.Received, row.CoverLoss, row.Keyed, Budget, Margin);
		line += Source + ",";
		if (Paired)
			line += Gap.ToString(-1, 4);
		line += string.Format(",%1,%2,%3,%4,%5,%6,", Overlap, Other, Solo, Strict, Difference, Capture);
		line += string.Format("%1,%2,%3,%4,%5,%6,", Label(Rule), Output, Mask, Swap, Voice, RivalVoice);
		line += string.Format("%1,%2,%3,%4,%5,%6,%7", row.Delay, row.Tick, row.Cost, trials.MaxQueue, trials.MaxWait, trials.Slowest, trials.Dropped);
		string start;
		if (row.StartEQ >= 0)
			start = GRAY_RadioTimbre.Name(row.StartEQ);
		file.WriteLine(line + string.Format(",%1,%2,%3,%4", row.First, row.SegmentCap, row.TxHeight, row.RxHeight) + "," + GRAY_RadioTimbre.Name(Tone) + "," + EQ.Status() + "," + start);
		file.Close();
		return "Saved";
	}
}
#endif

#ifdef ENABLE_DIAG
// Canvas owns a pointer to the retained command list. Rebuild only on a changed reading.
class GRAY_RadioPlot
{
	static const int OPEN = 0xFF61E5B0;
	static const int CLOSED = 0xFFFF8274;
	static const int GOLD = 0xFFFFCC5C;
	static const int BLUE = 0xFF81C9FF;
	protected static const int WHITE = 0xFFF3F5F4;
	protected static const int MUTED = 0xFFB5C2CA;
	protected static const int BG = 0xFD090D11;
	protected static const int RULE = 0xFF36434C;
	protected Widget m_Root;
	protected CanvasWidget m_Canvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_Root)
			m_Root.RemoveFromHierarchy();
		m_Root = null;
		m_Canvas = null;
		m_aCommands.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Begin(int panel, float height)
	{
		if (panel == 2)
		{
			Close();
			return false;
		}
		if (!m_Canvas)
		{
			m_Root = GetGame().GetWorkspace().CreateWidgets("{BA216D83093A1140}UI/layouts/RadioProfile.layout");
			if (!m_Root)
				return false;
			m_Canvas = CanvasWidget.Cast(m_Root.FindAnyWidget("Profile"));
			if (!m_Canvas)
			{
				Close();
				return false;
			}
		}
		m_aCommands.Clear();
		Box(0, 0, 520, height, BG);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Box(float x, float y, float width, float height, int color)
	{
		PolygonDrawCommand box = new PolygonDrawCommand();
		box.m_iColor = color;
		box.m_Vertices = {x, y, x + width, y, x + width, y + height, x, y + height};
		m_aCommands.Insert(box);
	}

	//------------------------------------------------------------------------------------------------
	protected void Text(float x, float y, string label, int color = WHITE, float size = 16, int font = 0)
	{
		TextDrawCommand item = new TextDrawCommand();
		item.m_Position = Vector(x, y, 0);
		item.m_sText = label;
		item.m_iFontPropertiesId = font;
		item.m_fSize = size;
		item.m_iColor = color;
		m_aCommands.Insert(item);
	}

	//------------------------------------------------------------------------------------------------
	protected LineDrawCommand Stroke(int color, float width = 1)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_iColor = color;
		line.m_fWidth = width;
		line.m_Vertices = {};
		m_aCommands.Insert(line);
		return line;
	}

	//------------------------------------------------------------------------------------------------
	protected string AntennaLine(int id, float loss, GRAY_VerticalCut cut)
	{
		string label = GRAY_Antenna.Label(id);
		int code = id;
		if (code >= GRAY_Antenna.FLAT)
			code -= GRAY_Antenna.FLAT;
		if (!GRAY_Antenna.Installed(code))
			label += "    " + (-loss).ToString(-1, 1) + " dBi";
		if (id >= GRAY_Antenna.FLAT)
			return label;
		if (cut)
			return label + "    vehicle dipole";
		return label + "    short dipole";
	}

	//------------------------------------------------------------------------------------------------
	protected string Processing(GRAY_RadioResponse response)
	{
		string names[6] = {"Original", "Speaker EQ", "Light", "Dynamic", "Balanced", "Hardware"};
		string caption = "Voice   " + names[response.Chain];
		if (response.Chain == GRAY_RadioResponse.HARDWARE)
		{
			string tx = GRAY_RadioTimbre.Name(response.TxProfile);
			string rx = GRAY_RadioTimbre.Name(response.Profile);
			return caption + string.Format("    TX %1    RX %2    /    %3", tx, rx, response.Circuit.OutputName());
		}
		if (response.Chain == GRAY_RadioResponse.BALANCED && response.Digital)
			return caption + string.Format("    Dips %1 ms    Lost %2 ms", response.SoftMs, response.LostMs);
		if (response.Chain == GRAY_RadioResponse.BALANCED)
			return caption + string.Format("    Mic %1    Tilt %2    Bursts %3", response.Dynamics.ToString(-1, 2), response.StaticMix.ToString(-1, 2), response.Bursts);
		if (response.Digital)
			return caption + string.Format("    Gaps %1    Lost %2 ms", response.Gaps, response.LostMs);
		return caption + string.Format("    Bursts %1    Hiss x%2", response.Bursts, response.Noise.ToString(-1, 2));
	}

	//------------------------------------------------------------------------------------------------
	protected string Cause(GRAY_RadioResponse response)
	{
		GRAY_RadioCircuit circuit = response.Circuit;
		if (response.Digital)
			return string.Format("Damaged %1    Run %2    Grain %3    Soft %4 ms", circuit.Damaged, circuit.Run, circuit.Grain().ToString(-1, 2), response.SoftMs);
		GRAY_FMParts parts = circuit.Parts;
		if (!parts.Valid)
			return "No detector split    /    Q only or below squelch";
		string label = "Detector";
		if (circuit.Source)
			label = "Probe";
		return label + string.Format(" (%)    Hiss %1    Clicks %2    Rival %3", Math.Round(parts.Hiss * 100), Math.Round(parts.Clicks * 100), Math.Round(parts.Rival * 100));
	}

	//------------------------------------------------------------------------------------------------
	// 520 by 520, like the hardware panel. The history strip keeps brief
	// reversals visible between redraws. Only authorized calls get numbers.
	void Duplex(GRAY_RadioField field, GRAY_RadioDuplex policy, GRAY_DuplexTrace trace, float now)
	{
		if (!Begin(0, 520))
			return;
		GRAY_DuplexTick tick = trace.Latest;
		string mode = "HALF DUPLEX";
		if (tick.Full)
			mode = "FULL DUPLEX";
		string ptt = "PTT released";
		if (policy.CrewKeyed)
			ptt = "Crew keyed rack";
		if (policy.Transmitting && policy.Key)
			ptt = "TX  " + (policy.Key.GetFrequency() * 0.001).ToString(-1, 3) + " MHz";
		Text(18, 12, "RADIO   /   " + mode, GOLD, 17, 1);
		Text(326, 12, ptt, WHITE, 16, 1);
		string flag = "On";
		if (!tick.Interference)
			flag = "Off";
		Text(18, 44, "Interference   " + flag, MUTED);
		Text(213, 44, tick.State(), BLUE, 17, 1);
		Text(18, 73, string.Format("Keys %1      Same-set callbacks    blocked %2    passed %3", policy.Presses, policy.Blocks, policy.Concurrent), WHITE, 15);
		Box(18, 105, 484, 1, RULE);
		GRAY_DuplexTick sample = tick;
		string tag = "LIVE";
		if (!tick.Others && trace.LastClash)
		{
			sample = trace.LastClash;
			tag = "LAST CONTEST    " + Math.Round(now - sample.At).ToString() + " ms ago";
		}
		Text(18, 120, tag, GOLD, 15, 1);
		Text(302, 120, string.Format("Rivals %1     Anonymous %2", sample.Others, sample.Anonymous), MUTED, 15);
		if (sample.Heard)
		{
			string other = "None";
			if (sample.Others)
			{
				other = "Undecodable";
				if (sample.Rival > 0)
					other = "#" + sample.Rival.ToString();
			}
			string target = "RX #" + sample.Selected.ToString() + "   " + Math.Round(100 * sample.SelectedGain).ToString() + "%";
			if (sample.Rival)
				other += "   " + Math.Round(100 * sample.RivalGain).ToString() + "%";
			Text(18, 149, target, WHITE, 18, 1);
			Text(220, 149, "Rival   " + other, WHITE, 18, 1);
			Pair(182, "Selected at receiver", sample.Signal, "dBm");
			Pair(209, "Receiver noise floor", sample.Floor, "dBm");
			if (sample.Others)
			{
				Pair(236, "Lead over strongest rival", sample.Lead);
				Pair(263, "Carrier / all interference", sample.Ratio);
			}
			Text(18, 297, sample.State(), BLUE, 17, 1);
			Text(310, 297, "Voice Q    " + sample.Quality.ToString(-1, 3), WHITE, 17, 1);
		}
		else if (!field)
			Text(18, 188, "RF processing off. PTT gate remains active.", MUTED);
		else
			Text(18, 188, "Waiting for an authorized signal and a measured path", MUTED);
		Box(18, 333, 484, 1, RULE);
		Text(18, 346, "Recent receiver history", MUTED, 15);
		Text(209, 346, "RX", OPEN, 15);
		Text(251, 346, "Contest", GOLD, 15);
		Text(328, 346, "Closed", CLOSED, 15);
		Text(405, 346, "PTT", BLUE, 15);
		float width = 484.0 / GRAY_DuplexTrace.CAPACITY;
		for (int i = 0; i < trace.Count; i++)
		{
			GRAY_DuplexTick past = trace.At(i);
			float x = 18 + (GRAY_DuplexTrace.CAPACITY - trace.Count + i) * width;
			int color = RULE;
			if (past.Heard && !past.Open)
				color = CLOSED;
			else if (past.Others)
				color = GOLD;
			else if (past.Heard)
				color = OPEN;
			Box(x, 371, width, 17, color);
			if (past.Keyed || past.Rack)
				Box(x, 390, width, 6, BLUE);
		}
		if (field)
			Text(18, 410, field.CaptureStats(), MUTED, 15);
		if (policy.Unresolved)
			Text(18, 440, "Cannot split simultaneous unmarked voices", CLOSED, 16, 1);
		else
			Text(18, 440, "Unresolved shared-audio intervals    " + policy.Mixed.ToString(), WHITE, 16);
		Text(18, 477, string.Format("%1 samples    /    Save gameplay CSV writes RadioDuplexV2", trace.Count), MUTED, 15);
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	void Hardware(GRAY_RadioField field, float now)
	{
		int height = 376;
		if (field && field.Response.Chain == GRAY_RadioResponse.HARDWARE)
			height = 520;
		if (!Begin(0, height))
			return;
		Text(18, 12, "RADIO   /   LIVE HARDWARE", GOLD, 17, 1);
		GRAY_FieldLink row;
		if (field)
			row = field.Heard();
		if (field && !row)
		{
			foreach (GRAY_FieldLink link : field.Links)
			{
				if (!row || link.Last > row.Last)
					row = link;
			}
		}
		if (!row)
			Text(18, 54, "Waiting for a gameplay radio call", MUTED);
		else
		{
			float age = now - row.Last;
			string state = "LIVE";
			if (age >= GRAY_RadioField.RELEASE_MS)
				state = "LAST";
			Text(317, 12, string.Format("%1   %2 ms", state, Math.Round(age)), BLUE);
			Text(18, 44, string.Format("TX %1    %2 mW    /    RX %3    %4 MHz", GRAY_RadioHardware.Label(row.TxModel), row.PowerMW, GRAY_RadioHardware.Label(row.RxModel), row.KHz * 0.001));
			if (row.Remote && row.Ready)
			{
				Text(18, 74, "Predicted TX    " + Received(row), BLUE);
				Text(18, 104, string.Format("Sample %1 ms    terrain %2 dB    cover %3 dB", Math.Round(row.SampleAge), row.TerrainLoss.ToString(-1, 1), row.BuildingLoss), MUTED);
				Text(18, 132, string.Format("Native %1    link %2    bus %3", row.Native.ToString(-1, 3), row.Quality(field.Response.Digital).ToString(-1, 3), field.Response.Input.ToString(-1, 3)), OPEN);
			}
			else if (row.Ready)
			{
				Text(18, 74, Received(row), BLUE);
				Text(18, 103, string.Format("Free %1    ground %2    terrain %3    cover %4 dB", row.Path.Free.ToString(-1, 1), (row.ExcessLoss - GRAY_RadioHardware.PAIR_LOSS).ToString(-1, 1), row.TerrainLoss.ToString(-1, 1), row.BuildingLoss));
				Text(18, 132, string.Format("Native %1    link %2    bus %3", row.Native.ToString(-1, 3), row.Quality(field.Response.Digital).ToString(-1, 3), field.Response.Input.ToString(-1, 3)), OPEN);
			}
			else
				Text(18, 95, "Path unavailable    /    envelope bypassed", CLOSED);
			Text(18, 164, string.Format("Intervals %1    scans %2    bypass %3    errors %4", row.Path.Segments, field.Scans, field.Fallback, field.Meter.Failed), MUTED);
			if (row.Ready)
				Text(18, 194, string.Format("AGL   TX %1 m   RX %2 m    flat gain %3 dB", row.TxAGL.ToString(-1, 1), row.RxAGL.ToString(-1, 1), row.HeightGain.ToString(-1, 1)), BLUE);
			if (!row.TxFit && !row.TxModel)
				Text(18, 227, "TX unconfirmed    /    using 1 W reference", GOLD);
			else
				Text(18, 227, string.Format("TX rack %1    RX rack %2    active %3", row.TxRack, row.RxRack, field.Meter.Active), MUTED);
			if (row.Ready)
			{
				Text(18, 255, "TX   " + AntennaLine(row.TxAntenna, row.TxLoss, row.TxCut));
				Text(18, 282, "RX   " + AntennaLine(row.RxAntenna, row.RxLoss, row.RxCut));
			}
			Text(18, 310, Processing(field.Response), BLUE, 15);
			if (row.Ready && row.Reception.Ready)
				Text(18, height - 32, Channel(row.Reception), BLUE, 15);
			if (field.Response.Chain == GRAY_RadioResponse.HARDWARE)
			{
				GRAY_RadioResponse voice = field.Response;
				GRAY_RadioCircuit circuit = voice.Circuit;
				string gate = voice.State();
				if (!field.Heard())
					gate = "Last";
				else if (field.Held)
					gate = "EQ held";
				else if (field.Tracking && field.Response.Input > 0 && row.Reception.OpenMargin < 0)
					gate = "Holding";
				Box(18, 338, 480, 1, RULE);
				Text(18, 348, Cause(voice), WHITE, 16);
				Text(18, 376, string.Format("Mic %1    Limit %2    Post %3    De-emph %4", voice.Dynamics.ToString(-1, 2), circuit.Limiter.ToString(-1, 2), circuit.Post.ToString(-1, 2), circuit.Deemphasis.ToString(-1, 2)), MUTED, 15);
				if (voice.Digital)
					Text(18, 404, string.Format("%1    Drops %2    Lost %3 ms    Gain %4", gate, voice.Gaps, voice.LostMs, voice.Voice.ToString(-1, 2)), WHITE);
				else
					Text(18, 404, string.Format("%1    Motion %2    Rival mix %3    Bursts %4", gate, circuit.Motion.ToString(-1, 2), circuit.Collision.ToString(-1, 2), voice.Bursts), WHITE);
				Text(18, 432, field.CaptureStats(), MUTED, 15);
				int samples;
				if (field.Trace)
					samples = field.Trace.Count;
				Text(18, 460, string.Format("Trace %1    Writes %2    Skips %3    Peak %4 ms", samples, field.Meter.Writes, field.Meter.Skipped, field.Meter.PeakWork), MUTED, 15);
			}
		}
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Received(GRAY_FieldLink link)
	{
		if (!link.Reception.Ready)
			return "Waiting for channel sample";
		return string.Format("%1 m    %2 dBm    open margin %3 dB", Math.Round(link.Path.Distance), link.Reception.Signal.ToString(-1, 1), link.Reception.OpenMargin.ToString(-1, 1));
	}

	//------------------------------------------------------------------------------------------------
	protected static string Channel(GRAY_LinkReport report)
	{
		string shift = "pending";
		if (report.MotionValid)
			shift = report.DopplerHz.ToString(-1, 2) + " Hz";
		return string.Format("Floor %1 dBm    C/N %2 dB    Direct %3 us    Doppler %4", report.Floor.ToString(-1, 1), report.Margin.ToString(-1, 1), report.FlightUs.ToString(-1, 2), shift);
	}

	//------------------------------------------------------------------------------------------------
	protected void RuleBar(float y, int rule, int selected, float q)
	{
		int color = WHITE;
		if (rule == selected)
			color = BLUE;
		Text(18, y, GRAY_RadioReceiver.Label(rule), color, 17, 1);
		Box(130, y + 6, 269, 8, RULE);
		if (q > 0)
		{
			Box(130, y + 6, 269 * q, 8, color);
			Text(424, y, q.ToString(-1, 3), color, 17, 1);
		}
		else
			Text(424, y, "Closed", CLOSED, 17, 1);
	}

	//------------------------------------------------------------------------------------------------
	void Receiver(GRAY_RadioTrials trials, GRAY_RadioTrial row, GRAY_RadioReceiver receiver, bool live, bool held, string saved)
	{
		if (!Begin(GRAY_RadioReceiver.PANEL, 514))
			return;
		Text(18, 12, "RADIO   /   RECEIVER LAB", GOLD, 17, 1);
		Text(383, 13, saved, BLUE, 15);
		string title = "Virtual path";
		if (live)
			title = "Received start";
		if (held)
			title += "   /   HOLD";
		Text(18, 44, title, WHITE, 18, 1);
		string tone = "Selected   " + GRAY_RadioTimbre.Name(receiver.Tone) + "     /     " + receiver.EQ.Status();
		if (!row || row.State != "Ready")
		{
			string reason = "Look ahead or move away from the pin.";
			if (live)
				reason = "Waiting for a received start.";
			if (row)
				reason = row.State + "   /   No prediction";
			Text(18, 102, reason, WHITE, 20, 1);
			Text(18, 146, "Use Look ahead to set up a virtual path.", MUTED);
			Text(18, 178, "Use Listening test > Received start to review a burst.", MUTED);
			Text(18, 256, "Receiver lab > Play preview uses local AI speech.", BLUE);
			Text(18, 292, tone, GOLD, 17, 1);
			Text(18, 329, "Cycle calls   /   Leave 2 seconds between calls.", MUTED);
			m_Canvas.SetDrawCommands(m_aCommands);
			return;
		}
		string info = string.Format("%1 MHz    /    %2 m", (row.KHz * 0.001).ToString(-1, 1), Math.Round(row.Distance));
		Text(262, 44, info, WHITE, 18, 1);
		Text(18, 76, string.Format("%1    /    %2 dB terrain    /    %3 dB budget", row.Model, row.Terrain.ToString(-1, 1), receiver.Budget), MUTED);
		Text(18, 100, string.Format("Margin   %1 dB", receiver.Margin.ToString(-1, 1)), WHITE, 16, 1);
		string ceiling = "Uncapped";
		if (live)
			ceiling = "Native   " + row.Native.ToString(-1, 3);
		if (row.Keyed)
			ceiling = "RX keyed";
		Text(178, 100, ceiling, GOLD, 16, 1);
		Text(354, 100, row.Received.ToString(-1, 1) + " dBm", WHITE, 16, 1);
		Box(16, 132, 488, 1, RULE);
		string pair = receiver.Source;
		if (receiver.Paired)
		{
			pair += string.Format("    /    Lead   %1 dB    /    Rival Q   %2", receiver.Gap.ToString(-1, 1), receiver.Other.ToString(-1, 3));
			if (receiver.Overlap > 0)
				pair += "   /   Overlap ~" + Math.Round(receiver.Overlap).ToString() + " ms";
		}
		else
			pair += "    /    Set Rival to Tie or +6 dB";
		Text(18, 144, pair, GOLD, 16, 1);
		RuleBar(178, 0, receiver.Rule, receiver.Solo);
		RuleBar(209, 1, receiver.Rule, receiver.Strict);
		RuleBar(240, 2, receiver.Rule, receiver.Difference);
		RuleBar(271, 3, receiver.Rule, receiver.Capture);
		Box(16, 305, 488, 1, RULE);
		string mask = "Full level";
		if (receiver.Mask)
			mask = "Mask weak";
		string phrase = "Move up";
		if (receiver.Swap)
			phrase = "Cover";
		Text(18, 318, GRAY_RadioReceiver.Label(receiver.Rule) + "    /    " + mask + "    /    " + phrase, BLUE, 18, 1);
		Text(18, 347, string.Format("Output Q   %1      Voice   %2      Rival   %3", receiver.Output.ToString(-1, 3), receiver.Voice.ToString(-1, 2), receiver.RivalVoice.ToString(-1, 2)), WHITE);
		string result = "Receiver lab > Play preview";
		if (trials.Result != "")
			result = "Last preview    /    " + trials.Result;
		Text(18, 375, result, MUTED);
		Box(16, 410, 488, 1, RULE);
		if (live)
		{
			Text(18, 425, string.Format("Max wait   %1 ms     /     Max work   %2", Math.Round(trials.MaxWait), Duration(trials.Slowest)), WHITE);
			Text(18, 455, string.Format("Queued   %1     /     Peak   %2     /     Skipped   %3", trials.Pending, trials.MaxQueue, trials.Dropped), MUTED);
			if (row.StartEQ >= 0)
				tone = "Start   " + GRAY_RadioTimbre.Name(row.StartEQ) + "     /     " + receiver.EQ.Status();
			Text(18, 482, tone, GOLD, 16, 1);
		}
		else
		{
			Text(18, 427, tone, GOLD, 17, 1);
			Text(18, 457, "Compare all   /   Stock, Lab, Field FM, Patrol", MUTED);
		}
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	void Listening(GRAY_RadioTrials trials, GRAY_RadioTrial row, bool live, bool held, int sample, string saved)
	{
		if (!Begin(GRAY_RadioTrials.PANEL, 480))
			return;
		Text(18, 12, "RADIO   /   LISTENING TEST", GOLD, 17, 1);
		Text(377, 13, saved, BLUE, 15);
		string origin = "Virtual path";
		if (live)
			origin = "First callback";
		if (held)
			origin += "   /   HOLD";
		Text(18, 44, origin, WHITE, 18, 1);
		if (!row)
		{
			string prompt = "Aim at a path or move away from the pin.";
			if (live)
				prompt = "Select Latest and wait for a radio start.";
			Text(18, 122, prompt, WHITE, 20, 1);
			Text(18, 160, "For a virtual link, set Source to Look ahead.", MUTED);
			Text(18, 212, "Use the Listening test menu to compare the same", MUTED);
			Text(18, 236, "local voice sample at two receiver settings.", MUTED);
			Text(18, 417, trials.Result, BLUE);
			m_Canvas.SetDrawCommands(m_aCommands);
			return;
		}
		string label = (row.KHz * 0.001).ToString(-1, 1) + " MHz";
		if (live)
			label = "#" + row.Sender.ToString() + "    /    " + label;
		Text(232, 44, label, WHITE, 18, 1);
		if (row.State == "Ready")
			Text(18, 73, string.Format("%1    /    %2 m    /    %3 dB path loss", row.Model, Math.Round(row.Distance), row.PathLoss.ToString(-1, 1)), MUTED);
		else
			Text(18, 73, row.State + "    /    No prediction", GOLD);
		if (row.Native >= 0)
			Text(374, 74, "Native   " + row.Native.ToString(-1, 3), GOLD, 15, 1);
		Box(16, 105, 488, 1, RULE);
		Text(18, 115, "BUDGET", MUTED, 14, 1);
		Text(147, 115, "MARGIN", MUTED, 14, 1);
		Text(260, 115, "MODEL Q", MUTED, 14, 1);
		Text(375, 115, "SAMPLE Q", MUTED, 14, 1);
		TrialLine(142, "A    82 dB", row, row.MarginA, row.QualityA, sample == 0);
		TrialLine(184, "B    92 dB", row, row.MarginB, row.QualityB, sample == 1);
		if (live)
		{
			Text(18, 231, "Sample Q cannot exceed the first native reading.", MUTED, 15);
			string speed = "Waiting for measurement";
			if (row.Delay >= 0 && row.Tick >= 0)
				speed = string.Format("First wait   %1 ms     /     Tick wait   %2 ms     /     Work   %3", Math.Round(row.Delay), Math.Round(row.Tick), Duration(row.Cost));
			Text(18, 258, speed, WHITE, 16, 1);
			Text(18, 283, string.Format("Starts   %1     /     Peak queue   %2     /     Skipped   %3", trials.Starts.Count(), trials.MaxQueue, trials.Dropped), MUTED, 15);
		}
		else
		{
			Text(18, 236, "Fresh squelch opens at +3 dB. Closed is silent.", MUTED);
			if (held && row.State == "Ready")
				Text(18, 269, string.Format("Cover   %1 dB     /     TX   %2 dBm     /     Noise   %3 dBm", row.CoverLoss, row.Power.ToString(-1, 1), row.NoiseFloor), WHITE);
			else
				Text(18, 269, "Hold the path before comparing samples.", MUTED);
		}
		Box(16, 312, 488, 1, RULE);
		string names[4] = {"A   82 dB", "B   92 dB", "Native", "Clear"};
		Text(18, 326, "Selected    /    " + names[sample], BLUE, 18, 1);
		string vote = row.Verdict;
		if (vote == "")
			vote = "Unrated";
		Text(347, 327, "Choice   " + vote, WHITE, 16, 1);
		Text(18, 359, "Last action", MUTED, 15);
		Text(119, 358, trials.Result);
		Text(347, 359, "Peak   " + trials.Peak.ToString(-1, 4), MUTED, 15);
		Text(18, 402, "Listening test menu   /   Play sample, then Record choice.", WHITE, 15);
		Text(18, 431, "Save CSV now with Listening test selected.", MUTED, 15);
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	protected void TrialLine(int y, string label, GRAY_RadioTrial row, float margin, float quality, bool selected)
	{
		if (selected)
		{
			Box(12, y - 4, 496, 36, 0xFF263A4A);
			Box(12, y - 4, 3, 36, BLUE);
		}
		Text(22, y, label, WHITE, 19, 1);
		if (row.State != "Ready")
		{
			Text(147, y, "Unavailable", MUTED, 18);
			return;
		}
		Text(147, y, margin.ToString(-1, 1) + " dB", WHITE, 18);
		if (quality <= 0)
		{
			string reason = "Closed";
			if (row.Keyed)
				reason = "Keyed";
			Text(260, y, reason, CLOSED, 18, 1);
			Text(375, y, "Silent", CLOSED, 18, 1);
			return;
		}
		Text(260, y, quality.ToString(-1, 3), WHITE, 18);
		Text(375, y, row.Preview(quality).ToString(-1, 3), OPEN, 19, 1);
	}

	//------------------------------------------------------------------------------------------------
	void Reception(GRAY_RadioTraffic traffic, float now, bool held, string exportState)
	{
		if (!Begin(8, 416))
			return;
		Text(18, 13, "RADIO   /   RECEPTION", GOLD, 17, 1);
		Text(382, 14, exportState, BLUE, 15);
		if (!traffic || !traffic.Count)
		{
			string prompt = "Waiting for a radio transmission";
			if (!traffic)
				prompt = "Set Source to Last receive";
			Text(18, 137, prompt, WHITE, 22, 1);
			Text(18, 181, "Native quality appears even without a sender body.", MUTED);
			Text(18, 207, "Only the most recent link gets a prediction.", MUTED);
			m_Canvas.SetDrawCommands(m_aCommands);
			return;
		}

		Text(18, 44, "Callbacks   " + traffic.Callbacks.ToString(), WHITE, 16, 1);
		Text(196, 44, "Paired   " + traffic.Paired.ToString(), OPEN, 16, 1);
		Text(348, 44, "No body   " + traffic.NoBody.ToString(), GOLD, 16, 1);
		Box(16, 73, 488, 1, RULE);
		Text(18, 84, "AGE", MUTED, 14, 1);
		Text(90, 84, "FROM", MUTED, 14, 1);
		Text(154, 84, "MHz", MUTED, 14, 1);
		Text(225, 84, "N", MUTED, 14, 1);
		Text(274, 84, "NATIVE", MUTED, 14, 1);
		Text(374, 84, "PREDICTED", MUTED, 14, 1);
		int rows = Math.Min(8, traffic.Count);
		for (int i = 0; i < rows; i++)
		{
			GRAY_RadioReception row = traffic.Recent(i);
			int y = 109 + i * 28;
			float age = (now - row.Last) * 0.001;
			string stamp = age.ToString(-1, 1) + "s";
			if (age >= 100)
				stamp = ">99s";
			if (row.Links > 1)
				Box(9, y + 2, 3, 20, BLUE);
			Text(18, y, stamp, MUTED);
			Text(90, y, "#" + row.Sender.ToString());
			Text(154, y, (row.KHz * 0.001).ToString(-1, 1));
			Text(225, y, row.Count.ToString());
			Text(274, y, (row.Sum / row.Count).ToString(-1, 3), GOLD, 17, 1);
			if (row.Predicted < 0)
				Text(374, y, row.Status, MUTED);
			else if (row.Open)
				Text(374, y, row.Predicted.ToString(-1, 3), OPEN, 17, 1);
			else
				Text(374, y, "Closed", CLOSED, 16, 1);
		}
		Box(16, 341, 488, 1, RULE);
		Text(18, 351, "N = callbacks per tick    /    Native = mean quality", MUTED, 15);
		if (held)
			Text(18, 378, "Hold is on. Reception sampling paused.", GOLD, 16, 1);
		else if (traffic.Overflow)
			Text(18, 378, "Over 16 links per tick. Skipped " + traffic.Overflow.ToString(), CLOSED);
		else
			Text(18, 378, "Blue marks multiple links in one tick.", BLUE, 15);
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	protected void Effect(float y, string label, bool on, string amount, string note)
	{
		string state = "off";
		int color = MUTED;
		if (on)
		{
			state = "ON";
			color = OPEN;
		}
		else
			amount = "est. " + amount;
		Text(18, y, label, WHITE);
		Text(205, y, state, color, 16, 1);
		Text(252, y, amount, color, 16, 1);
		Text(342, y, note, MUTED, 15);
	}

	//------------------------------------------------------------------------------------------------
	protected static string DB(float amount)
	{
		if (Math.AbsFloat(amount) < 0.05)
			return "0.0 dB";
		return amount.ToString(-1, 1) + " dB";
	}

	//------------------------------------------------------------------------------------------------
	// Base signal in gold and the signal with the enabled prototypes in green.
	void Realism(GRAY_RadioRealismProbe probe, string source)
	{
		if (!Begin(GRAY_RadioRealismProbe.PANEL, 520))
			return;
		GRAY_FieldLink link = probe.Link;
		GRAY_RadioRealism real = link.Real;
		Text(18, 12, "RADIO   /   REALISM       1 W   PRC-68 PAIR", GOLD, 17, 1);
		Text(18, 40, string.Format("%1    %2 m    %3 MHz", source, Math.Round(link.Path.Distance), (link.KHz * 0.001).ToString(-1, 1)), MUTED);
		GRAY_LinkReport report = link.Reception;
		// This path probe has no call history. Show the band in which an
		// existing analog call can hold, without implying voice is decoded.
		float band = GRAY_RadioHardware.SquelchBand(link.RxModel);
		int color = CLOSED;
		string state = "BELOW";
		if (!report.Ready)
			state = "WAITING";
		else if (report.OpenMargin >= 0)
		{
			color = OPEN;
			state = "ACQUIRE";
		}
		else if (report.OpenMargin >= -band)
		{
			color = GOLD;
			state = "HOLD BAND";
		}
		Text(18, 64, "Base " + link.ReceivedDbm.ToString(-1, 1) + " dBm", GOLD, 18, 1);
		Text(190, 64, "Signal " + report.Signal.ToString(-1, 1) + " dBm", color, 18, 1);
		Text(400, 64, state, color, 18, 1);
		string flutter = "Flutter (reduced)";
		if (GRAY_RadioRealism.FullFlutter())
			flutter = "Flutter (full)";
		if (!GRAY_RadioRealism.Fading)
			flutter = "Signal flutter";
		Effect(98, flutter, GRAY_RadioRealism.Fading, DB(real.Fade), "Raw " + DB(real.RawFade) + "   K " + DB(real.Steady));
		string note = "Searching";
		if (real.Echo && real.Echo.Current)
			note = string.Format("%1 slopes", real.Echo.Slopes);
		Effect(122, "Mountain bounces", GRAY_RadioRealism.Bounces, DB(real.Bounce), note);
		Effect(146, "Ground reflection", GRAY_RadioRealism.GroundReflection(), DB(real.Lobe), string.Format("TX %1 RX %2 m", Math.Round(link.TxAGL), Math.Round(link.RxAGL)));
		Effect(170, "Background noise", GRAY_RadioRealism.Noises, DB(-real.Noise), "Town " + real.Town.ToString(-1, 2));
		float bulge = link.Path.Bulge * link.Path.Segments * link.Path.Segments * 0.25;
		Effect(194, "Earth curvature", GRAY_RadioPath.Curved, DB(probe.Curvature), "Bulge " + bulge.ToString(-1, 2) + " m, air x" + GRAY_RadioPath.Bend.ToString(-1, 2));
		Effect(218, "Weather", GRAY_RadioSky.Weather, DB(real.Air), "Wet " + Math.Round(GRAY_RadioSky.Wet * 100) + "%, rain " + Math.Round(GRAY_RadioSky.Rain * 100) + "%");
		string crash = "No strike";
		if (real.Pulse > GRAY_RadioStatic.NONE)
			crash = "Strike " + real.Pulse.ToString(-1, 0) + " dBm";
		Effect(242, "Lightning and rain", GRAY_RadioSky.Storms, DB(-real.Static), crash);
		string sky = string.Format("Sky  %1:00", Math.Floor(GRAY_RadioSky.Hour));
		sky += "   cloud " + Math.Round(GRAY_RadioSky.Overcast * 100) + "%" + string.Format("   wind %1 m/s   strikes %2", Math.Round(GRAY_RadioSky.Wind), GRAY_RadioSky.Strikes);
		Text(18, 272, sky, MUTED, 15);
		Box(18, 302, 480, 130, 0xFF15222B);
		// 60 dB tall, centred on squelch.
		Box(18, 367, 480, 1, CLOSED);
		Box(18, 367 + 2.1 * band, 480, 1, MUTED);
		if (probe.Samples >= 2)
		{
			LineDrawCommand base = Stroke(GOLD, 2);
			LineDrawCommand total = Stroke(OPEN, 2);
			for (int i = 0; i < probe.Samples; i++)
			{
				int index = (probe.Cursor + GRAY_RadioRealismProbe.HISTORY - probe.Samples + i) % GRAY_RadioRealismProbe.HISTORY;
				float x = 498 - (probe.Samples - 1 - i) * 4;
				base.m_Vertices.Insert(x);
				base.m_Vertices.Insert(Math.Clamp(367 - probe.Base[index] * 2.1, 303, 431));
				total.m_Vertices.Insert(x);
				total.m_Vertices.Insert(Math.Clamp(367 - probe.Level[index] * 2.1, 303, 431));
				if (probe.Hit[index] >= 0)
					Box(x - 3, 303, 3, 3 + 17 * probe.Hit[index], BLUE);
			}
		}
		Text(18, 435, "Red open    /    grey hold limit    /    gold dry    /    blue impulse", MUTED, 15);
		Text(18, 455, Channel(report), BLUE, 15);
		string spread = "searching";
		if (real.Echo && real.Echo.Current)
		{
			spread = real.Echo.Spread(real.Bounce).ToString(-1, 3) + " us";
			if (!report.SpreadValid)
				spread += " (preview)";
		}
		Text(18, 475, "Open margin " + DB(report.OpenMargin) + "     Terrain RMS spread " + spread, WHITE, 15);
		string hull = "full";
		if (!GRAY_Features.Enabled(GRAY_Features.REALISTIC_VEHICLE_LOSS))
			hull = "reduced";
		string crowding = "off";
		if (GRAY_Features.Enabled(GRAY_Features.RADIO_CROWDING))
			crowding = "on";
		Text(18, 495, "Hull " + hull + "     /     FM hold " + DB(band) + "     /     Off-channel crowding " + crowding, MUTED, 15);
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	void Status(string message, int panel, string exportState)
	{
		if (!Begin(panel, 48))
			return;
		Text(16, 13, "RADIO", GOLD, 16, 1);
		Text(82, 13, message, WHITE, 15);
		Text(403, 13, exportState, BLUE, 14);
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	void Show(GRAY_RadioPath path, string source, GRAY_RadioStudy study, bool held, int panel, int ms)
	{
		float height = 520;
		if (panel == 1)
			height = 94;
		if (!Begin(panel, height))
			return;

		GRAY_RadioExperiment link = study.Link;
		float margin = link.Margin;
		string state = "CLOSED";
		int color = CLOSED;
		if (link.Open)
		{
			color = OPEN;
			state = "OPEN   Q " + link.Quality.ToString(-1, 2);
		}
		if (link.Duplex)
			state = "HALF   TX ONLY";
		else if (link.KeyMode && link.Open)
			state = "FULL   RX + TX";
		Box(0, 0, 4, 94, color);
		Text(18, 10, source, MUTED, 15, 1);
		if (held)
			Text(447, 10, "HOLD", GOLD, 15, 1);
		if (study.ExportState != "")
			Text(325, 10, study.ExportState, BLUE, 14);
		Text(18, 29, link.MHz.ToString(-1, 1) + " MHz", WHITE, 24, 1);
		Text(160, 29, Math.Round(path.Distance).ToString() + " m", WHITE, 24, 1);
		Text(334, 29, state, color, 24, 1);
		bool site = link.Model == 5 && path.UseSite;
		string mechanism = path.Mechanism;
		if (site)
		{
			mechanism = "Vertical";
			if (path.Crest > 0)
			{
				mechanism = "Shadow";
				if (path.SiteRatio() >= GRAY_RadioPath.CLEAR_F1)
					mechanism = "Clear";
				else if (path.SiteRatio() >= 0)
					mechanism = "Fresnel";
			}
		}
		Text(18, 64, GRAY_RadioExperiment.Name(link.Model, link.Ridges) + "    /    " + mechanism);
		string scale = "Legacy pair";
		if (link.Handsets)
			scale = "PRC-68 pair";
		else if (!link.Gameplay)
			scale = "Lab " + link.Budget.ToString() + " dB";
		Text(251, 64, scale, MUTED, 15);
		Text(365, 64, "Margin " + margin.ToString(-1, 1) + " dB", WHITE, 15);
		if (panel == 0)
		{
			Profile(path, color, site);
			Compare(path, link, 265, 3);
			Details(path, ms, study.TerrainReads, site);
		}
		else if (panel == 3)
			Models(path, study);
		else if (panel == 4)
			Sweep(study);
		else if (panel == 5)
			Receiver(path, link);
		else if (panel == 6)
			History(study);
		else if (panel == 7)
			Coverage(study);
		m_Canvas.SetDrawCommands(m_aCommands);
	}

	//------------------------------------------------------------------------------------------------
	protected void Models(GRAY_RadioPath path, GRAY_RadioStudy study)
	{
		int rows = 5;
		if (study.Link.Gameplay && path.UseSite)
			rows = 6;
		Compare(path, study.Link, 104, rows);
		Box(16, 282, 488, 1, RULE);
		Text(18, 294, "TERRAIN ADJUSTMENT TO THE COMMON BASELINE    /    dB", MUTED, 14, 1);
		float maximum = Math.Max(20, Math.Max(path.Deygout, Math.Max(path.Hybrid, path.Bullington)));
		if (rows == 6)
			maximum = Math.Max(maximum, path.Site);
		float minimum;
		if (rows == 6)
			minimum = Math.Min(0, path.Site);
		float factor = 302 / (maximum - minimum);
		float zero = 135 - minimum * factor;
		for (int i = 0; i < rows; i++)
		{
			int y = 322 + 25 * i;
			int tint = BLUE;
			if (i == study.Link.Model)
				tint = GOLD;
			Text(18, y, GRAY_RadioExperiment.Name(i, path.Ridges));
			Box(135, y + 5, 302, 9, RULE);
			float amount = path.Loss(i) - path.Free;
			if (amount > 0)
				Box(zero, y + 5, factor * amount, 9, tint);
			else if (amount < 0)
				Box(zero + factor * amount, y + 5, -factor * amount, 9, OPEN);
			Box(zero, y + 2, 1, 15, MUTED);
			Text(450, y, amount.ToString(-1, 1));
		}
		Text(18, 480, string.Format("Same path   /   %1 points   /   %2 m step", path.Segments + 1, path.Step.ToString(-1, 1)), MUTED);
	}

	//------------------------------------------------------------------------------------------------
	protected void Sweep(GRAY_RadioStudy study)
	{
		if (study.Sweep.Count() != 181)
			return;
		float low = study.Sweep[0];
		float high = low;
		int best;
		foreach (int i, float value : study.Sweep)
		{
			low = Math.Min(low, value);
			if (value > high)
			{
				high = value;
				best = i;
			}
		}
		float bottom = Math.Floor(low - 1);
		float top = Math.Ceil(high + 1);
		float scale = 188 / (top - bottom);
		Text(18, 105, "PREDICTED MARGIN     /     dB", MUTED, 15, 1);
		Box(55, 140, 432, 188, 0xFF0B1117);
		for (int j = 0; j <= 4; j++)
		{
			int y = 140 + 47 * j;
			Box(55, y, 432, 1, RULE);
			Text(10, y - 9, (top - j * 0.25 * (top - bottom)).ToString(-1, 1), MUTED, 14);
		}
		for (int j = 0; j <= 6; j++)
		{
			Box(55 + 72 * j, 140, 1, 188, RULE);
			Text(47 + 72 * j, 334, (32 + 6 * j).ToString(), MUTED, 15);
		}
		float opens = study.Link.OpenMargin();
		if (bottom <= opens && top >= opens)
			Box(55, 140 + (top - opens) * scale, 432, 1, GOLD);
		LineDrawCommand line = Stroke(BLUE, 2);
		foreach (int i, float value : study.Sweep)
		{
			line.m_Vertices.Insert(55 + 2.4 * i);
			line.m_Vertices.Insert(140 + (top - value) * scale);
		}
		if (study.Link.MHz >= 32 && study.Link.MHz <= 68)
		{
			float selected = 55 + 12 * (study.Link.MHz - 32);
			Box(selected, 140, 1, 188, WHITE);
			Box(selected - 4, 136 + (top - study.Link.Margin) * scale, 8, 8, WHITE);
		}
		Text(18, 368, "Peak", MUTED);
		Text(135, 368, string.Format("%1 dB at %2 MHz", high.ToString(-1, 2), (32 + best * 0.2).ToString(-1, 1)), BLUE, 18, 1);
		Text(18, 398, "Spread", MUTED);
		Text(135, 398, (high - low).ToString(-1, 2) + " dB");
		Text(18, 428, "Open threshold", MUTED);
		Text(135, 428, opens.ToString(-1, 0) + " dB", GOLD);
		Box(16, 464, 488, 1, RULE);
		Text(18, 480, string.Format("32-68 MHz    /    181 channels    /    200 kHz step    /    %1", Duration(study.SweepMs)), MUTED);
	}

	//------------------------------------------------------------------------------------------------
	protected string Duration(int ms)
	{
		if (ms <= 0)
			return "<1 ms";
		return ms.ToString() + " ms";
	}

	//------------------------------------------------------------------------------------------------
	protected void Pair(int y, string label, float amount, string units = "dB", int color = WHITE)
	{
		Text(18, y, label, MUTED);
		Text(310, y, amount.ToString(-1, 2) + " " + units, color, 17, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Receiver(GRAY_RadioPath path, GRAY_RadioExperiment link)
	{
		Pair(100, "Transmitter", link.Power, "dBm");
		Pair(125, "Free space", -path.Free);
		Pair(150, "Terrain adjustment", path.Free - link.PathLoss);
		Pair(175, "Antenna pair + extra losses", -link.PairDb - link.AntennaLoss - link.EfficiencyLoss);
		if (link.ElevationLoss > 0)
			Pair(200, "Antenna elevation", -link.ElevationLoss);
		else
			Pair(200, "Polarization", -link.TiltLoss);
		if (link.Clutter == GRAY_RadioCover.AUTO_RX)
			Pair(225, GRAY_RadioCover.Label(link.AutoCover), -link.CoverLoss);
		else
			Pair(225, "Obstruction preset", -link.CoverLoss);
		Pair(250, "Ground reflection", link.Fade);
		Box(16, 277, 488, 1, RULE);
		Pair(283, "Received power", link.Received, "dBm", BLUE);
		if (!link.Gameplay)
			Pair(308, "Noise floor", link.NoiseFloor, "dBm");
		else if (link.Model == 5)
			Text(18, 308, string.Format("Terrain row includes woods %1 and town %2 dB", path.Woods.ToString(-1, 1), path.Town.ToString(-1, 1)), MUTED);
		if (link.Gameplay)
			Pair(333, "Flat ground at local heights", link.PairDb - link.ExcessLoss);
		else
			Pair(333, "Lab reserve", link.Reserve);
		Pair(358, "Required power", link.Threshold, "dBm");
		if (link.Rival)
			Pair(383, "Carrier over rival", link.Capture);
		else
		{
			Text(18, 383, "Squelch opens / closes", MUTED);
			string gate = "+3 dB / below 0 dB";
			if (link.Gameplay)
				gate = "0 dB / below 0 dB";
			Text(310, 383, gate, WHITE, 17, 1);
		}
		Pair(410, "Return margin   /   no rival", link.Reverse);
		Box(16, 445, 488, 1, RULE);
		Text(18, 461, "LIMITING FACTOR", MUTED, 14, 1);
		Text(18, 481, link.Reason, GOLD, 19, 1);
		Text(310, 482, "RX  " + link.Sensitivity.ToString(-1, 0) + " dBm", BLUE);
	}

	//------------------------------------------------------------------------------------------------
	protected void History(GRAY_RadioStudy study)
	{
		int count = study.Readings.Count();
		if (count < 1)
			return;
		GRAY_RadioReading latest = study.At(count - 1);
		float now = latest.Time;
		float low = latest.Margin;
		float high = low;
		Text(18, 108, "QUALITY    /    LAST 30 s", MUTED, 15, 1);
		Text(305, 108, "Predicted", OPEN);
		Text(420, 108, "Native", GOLD);
		Box(50, 150, 444, 165, 0xFF0B1117);
		for (int i = 0; i < 3; i++)
		{
			Text(16, 141 + 82 * i, (1.0 - i * 0.5).ToString(-1, 1), MUTED);
			Box(50, 150 + 82 * i, 444, 1, RULE);
		}
		int seen;
		for (int i = 0; i < count; i++)
		{
			GRAY_RadioReading entry = study.At(i);
			float age = now - entry.Time;
			if (age > 30000)
				continue;
			low = Math.Min(low, entry.Margin);
			high = Math.Max(high, entry.Margin);
			float x = 494 - 444 * age / 30000;
			Box(x - 2, 148 + 164 * (1 - entry.Clarity), 4, 4, OPEN);
			if (entry.Native >= 0)
			{
				Box(x - 2, 148 + 164 * (1 - entry.Native), 4, 4, GOLD);
				seen++;
			}
		}
		Text(48, 322, "-30 s", MUTED);
		Text(252, 322, "-15 s", MUTED);
		Text(464, 322, "Now", MUTED);
		Text(18, 361, "Native sample windows", MUTED);
		Text(322, 361, seen.ToString(), GOLD);
		Text(18, 390, "Terrain scans / reuses", MUTED);
		Text(322, 390, string.Format("%1 / %2", study.TerrainReads, study.Reuse));
		Text(18, 419, "Peak link calculation", MUTED);
		Text(322, 419, Duration(study.PeakMs));
		Text(18, 448, "Margin range on plot", MUTED);
		Text(322, 448, string.Format("%1 to %2 dB", low.ToString(-1, 1), high.ToString(-1, 1)));
		Text(18, 485, "4 Hz target   /   Missing callback windows stay blank", MUTED);
	}

	//------------------------------------------------------------------------------------------------
	protected void Coverage(GRAY_RadioStudy study)
	{
		if (study.Link.Clutter == GRAY_RadioCover.AUTO_RX)
			Text(18, 108, "NORTH UP    /    MARGIN WITHOUT LOCAL RX COVER", MUTED, 15, 1);
		else
			Text(18, 108, "NORTH UP    /    POTENTIAL MARGIN", MUTED, 15, 1);
		Box(18, 144, 325, 325, 0xFF091014);
		foreach (int i, float margin : study.Grid)
		{
			int color = 0xFF313941;
			if (margin >= 15)
				color = 0xFF46D395;
			else if (margin >= study.Link.OpenMargin())
				color = 0xFFFFCE60;
			else if (margin >= 0)
				color = 0xFFF47C57;
			if (i == 312)
				color = WHITE;
			int col = i % 25;
			int row = i / 25;
			Box(18 + col * 13, 144 + row * 13, 12, 12, color);
			if (study.Surface[i])
				Box(18 + col * 13, 153 + row * 13, 12, 3, BLUE);
			if (study.Provisional[i])
				Box(18 + col * 13, 144 + row * 13, 3, 3, WHITE);
		}
		Text(362, 150, "TX center", WHITE, 17, 1);
		Text(362, 183, "15+ dB", OPEN);
		int opens = study.Link.OpenMargin();
		Text(362, 209, opens.ToString() + " to 15 dB", GOLD);
		if (opens)
			Text(362, 235, "0 to 3 dB", CLOSED);
		Text(362, 261, "Below 0 dB", MUTED);
		Text(362, 286, "Blue bar   water", BLUE, 15);
		Text(362, 319, "Half-width  " + study.Radius.ToString() + " m", MUTED, 15);
		Text(362, 343, "Spacing  " + (study.Radius / 12.0).ToString(-1, 1) + " m", MUTED, 15);
		if (study.Pending)
			Text(362, 368, string.Format("%1 cover pending", study.Pending), GOLD, 15);
		if (!study.Scanning)
		{
			Text(362, 397, "Above gate", WHITE, 16, 1);
			float percent = 100.0 * study.Reachable / (study.Grid.Count() - 1);
			Text(362, 422, "All   " + percent.ToString(-1, 1) + "%", OPEN, 17, 1);
			if (study.DryCount > 0)
			{
				float dry = 100.0 * study.DryOpen / study.DryCount;
				Text(362, 446, "Land   " + dry.ToString(-1, 1) + "%", OPEN, 17, 1);
			}
			else
				Text(362, 446, "No land cells", MUTED, 15);
		}
		Text(18, 484, string.Format("%1 / 625 cells    /    4 per frame    /    %2 accumulated", study.Grid.Count(), Duration(study.GridMs)), MUTED);
	}

	//------------------------------------------------------------------------------------------------
	protected void Profile(GRAY_RadioPath path, int color, bool site)
	{
		float tx = path.Source[1];
		float rx = path.Listener[1];
		float radius = Math.Sqrt(path.Wavelength * path.Step * path.Segments) * 0.5;
		float top = Math.Max(tx, rx) + radius;
		float bottom = Math.Min(tx, rx) - radius;
		for (int index = 0; index <= path.Segments; index++)
		{
			float elevation = path.Ground[index];
			if (site)
				elevation = path.Level(index);
			top = Math.Max(top, elevation);
			bottom = Math.Min(bottom, elevation);
		}

		float scale = 112.0 / Math.Max(1.0, top - bottom);
		Box(16, 94, 488, 142, 0xFF0B1117);
		for (int i = 1; i < 4; i++)
			Box(26 + 117 * i, 100, 1, 130, 0xFF24303A);

		// A triangle strip between the ground and the chart baseline works on concave profiles.
		TriMeshDrawCommand fill = new TriMeshDrawCommand();
		fill.m_iColor = 0xFF394C46;
		fill.m_Vertices = {};
		fill.m_Indices = {};
		m_aCommands.Insert(fill);
		LineDrawCommand ground = Stroke(0xFF9BB0A3, 1.5);
		LineDrawCommand upper = Stroke(BLUE);
		LineDrawCommand lower = Stroke(BLUE);
		int count = path.Segments;
		for (int i = 0; i <= count; i++)
		{
			float t = i * 1.0 / count;
			float x = 26 + 468 * t;
			float y = path.Ground[i];
			if (site)
				y = path.Level(i);
			float surface = 106 + (top - y) * scale;
			float ray = 106 + (top - Math.Lerp(tx, rx, t)) * scale;
			float r = radius * 2.0 * Math.Sqrt(t * (1 - t)) * scale;
			ground.m_Vertices.Insert(x);
			ground.m_Vertices.Insert(surface);
			upper.m_Vertices.Insert(x);
			upper.m_Vertices.Insert(ray - r);
			lower.m_Vertices.Insert(x);
			lower.m_Vertices.Insert(ray + r);
			fill.m_Vertices.Insert(x);
			fill.m_Vertices.Insert(surface);
			fill.m_Vertices.Insert(x);
			fill.m_Vertices.Insert(230);
			if (i > 0)
			{
				int j = 2 * i;
				fill.m_Indices.Insert(j - 2);
				fill.m_Indices.Insert(j);
				fill.m_Indices.Insert(j - 1);
				fill.m_Indices.Insert(j - 1);
				fill.m_Indices.Insert(j);
				fill.m_Indices.Insert(j + 1);
			}
		}

		LineDrawCommand direct = Stroke(color, 2);
		direct.m_Vertices = {26, 106 + (top - tx) * scale, 494, 106 + (top - rx) * scale};
		Text(26, 237, "TX", WHITE, 14, 1);
		Text(66, 237, "Fresnel zone", BLUE, 14);
		if (site && path.Crest)
		{
			Flag(ground, path.Closest, GOLD);
			Text(168, 237, "Crest", GOLD, 14);
			if (path.Split > 0 && path.SplitShare > 0)
			{
				Box(25 + 468 * path.SplitA / count, 216, 2, 14, BLUE);
				Box(25 + 468 * path.SplitB / count, 216, 2, 14, BLUE);
				Text(226, 237, "Splits", BLUE, 14);
			}
		}
		else if (!site)
		{
			if (path.Single > 0)
			{
				Flag(ground, path.Primary, GOLD);
				Text(168, 237, "Edge 1", GOLD, 14);
			}
			if (path.Secondary)
			{
				Flag(ground, path.Secondary, BLUE);
				Text(226, 237, "Edge 2", BLUE, 14);
			}
		}
		Text(310, 237, "Vertical span " + Math.Round(top - bottom).ToString() + " m", MUTED, 14);
		Text(474, 237, "RX", WHITE, 14, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Flag(LineDrawCommand ground, float index, int color)
	{
		int cell = Math.Min(Math.Floor(index), ground.m_Vertices.Count() / 2 - 2);
		float offset = index - cell;
		int i = 2 * cell;
		float x = Math.Lerp(ground.m_Vertices[i], ground.m_Vertices[i + 2], offset);
		float y = Math.Lerp(ground.m_Vertices[i + 1], ground.m_Vertices[i + 3], offset);
		Box(x - 1, y, 2, 230 - y, color);
		Box(x - 4, y - 4, 8, 8, color);
	}

	//------------------------------------------------------------------------------------------------
	protected void Compare(GRAY_RadioPath path, GRAY_RadioExperiment link, int top, int rows)
	{
		Text(18, top, "MODEL", MUTED, 14, 1);
		Text(165, top, "ADJUSTMENT", MUTED, 14, 1);
		Text(285, top, "FS + ADJ", MUTED, 14, 1);
		Text(406, top, "MARGIN", MUTED, 14, 1);
		for (int row = 0; row < rows; row++)
		{
			int i = row;
			if (rows == 3 && row == 1 && link.Model > 2)
				i = link.Model;
			int y = top + 21 + 25 * row;
			float loss = path.Loss(i);
			int tint = WHITE;
			if (link.Model == i)
			{
				Box(12, y - 1, 496, 24, 0xFF383325);
				Box(12, y - 1, 3, 24, GOLD);
				tint = GOLD;
			}
			Text(22, y, GRAY_RadioExperiment.Name(i, path.Ridges), tint, 17, 1);
			Text(165, y, (loss - path.Free).ToString(-1, 1) + " dB");
			Text(285, y, loss.ToString(-1, 1) + " dB");
			Text(406, y, link.ModelMargin(loss).ToString(-1, 1) + " dB");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Details(GRAY_RadioPath path, int ms, int reads, bool site)
	{
		Box(16, 366, 488, 1, RULE);
		if (site)
		{
			if (path.Crest)
			{
				Text(18, 374, "Gap at crest", MUTED);
				Text(144, 374, path.SiteGap().ToString(-1, 1) + " m");
				Text(285, 374, "F1 clearance", MUTED);
				int percent = Math.Round(100 * path.SiteRatio());
				Text(415, 374, percent.ToString() + "%");
				string split = "none";
				if (path.Split > 0)
					split = Math.Round(path.Split * path.Step).ToString() + " m";
				Text(18, 398, "Crest from TX", MUTED);
				Text(144, 398, Math.Round(path.Closest * path.Step).ToString() + " m");
				Text(285, 398, "Mean split", MUTED);
				Text(415, 398, split);
				Text(18, 422, "Fit TX / RX", MUTED);
				Text(144, 422, path.TxClear.ToString(-1, 1) + " / " + path.RxClear.ToString(-1, 1) + " m");
				Text(18, 446, "Used TX / RX", MUTED);
				Text(144, 446, path.TxSite.ToString(-1, 1) + " / " + path.RxSite.ToString(-1, 1) + " m", BLUE);
			}
			else
				Text(18, 374, "Vertical path    /    no horizontal diffraction profile", MUTED);
			Text(285, 422, "Woods", MUTED);
			Text(415, 422, DB(path.Woods));
			Text(285, 446, "Town", MUTED);
			Text(415, 446, DB(path.Town));
		}
		else
		{
			Text(18, 374, "Ray clearance", MUTED);
			Text(164, 374, path.Clearance.ToString(-1, 1) + " m");
			Text(271, 374, "Fresnel clearance", MUTED);
			Text(410, 374, Math.Round(100 * path.FresnelRatio).ToString() + "%");
			Text(18, 398, "TX / RX horizon", MUTED);
			Text(164, 398, string.Format("%1 / %2 m", Math.Round(path.TxHorizon * path.Step), Math.Round((path.Segments - path.RxHorizon) * path.Step)));
			Text(18, 422, "TX / RX effective", MUTED);
			Text(164, 422, path.TxEffective.ToString(-1, 1) + " / " + path.RxEffective.ToString(-1, 1) + " m");
			Text(18, 446, "Terrain spread", MUTED);
			Text(164, 446, path.Roughness.ToString(-1, 1) + " m");
			Text(312, 398, "TX AGL", MUTED);
			Text(410, 398, (path.Source[1] - path.Ground[0]).ToString(-1, 1) + " m");
			Text(312, 422, "RX AGL", MUTED);
			Text(410, 422, (path.Listener[1] - path.Ground[path.Segments]).ToString(-1, 1) + " m");
			if (path.Secondary)
			{
				Text(312, 446, "Edge 2", MUTED);
				Text(410, 446, path.Extra.ToString(-1, 1) + " dB");
			}
		}
		Box(16, 477, 488, 1, RULE);
		Text(18, 486, string.Format("%1 points   /   %2 m step", path.Segments + 1, path.Step.ToString(-1, 1)), MUTED);
		Text(245, 486, string.Format("Scans %1   /   Last %2", reads, Duration(ms)), MUTED);
	}
	//------------------------------------------------------------------------------------------------
	void Signal(GRAY_RadioSignal lab, string saved)
	{
		if (!Begin(GRAY_RadioSignal.PANEL, 518))
			return;
		GRAY_RadioResponse env = lab.Envelope;
		GRAY_RadioSignalMeter meter = lab.Meter;
		Text(18, 10, "RADIO   /   SIGNAL LAB", GOLD, 17, 1);
		string route = "Preview only";
		if (lab.Armed)
			route = "Live FX armed";
		if (lab.Live)
			route = "Live radio";
		Text(230, 11, route, BLUE, 16, 1);
		Text(394, 11, saved, OPEN, 15);
		string selected = GRAY_RadioTimbre.Name(lab.Selected());
		if (lab.Choice == 3)
			selected = "Auto / " + selected;
		Text(18, 43, selected + "   /   " + GRAY_RadioSignal.Mode(lab.Digital), WHITE, 19, 1);
		Text(326, 45, "Preview   " + GRAY_RadioSignal.Stimulus(lab.Input), MUTED);
		string path = "No path";
		if (lab.Valid)
			path = "Path Q  " + lab.Prediction.ToString(-1, 2);
		if (lab.Native >= 0)
			path += "    Native  " + lab.Native.ToString(-1, 2);
		Text(18, 73, path, WHITE);
		Text(326, 73, string.Format("Fade   %1 dB", lab.Budget), MUTED);
		GRAY_RadioTrial row = lab.Selection;
		if (lab.Valid && row)
			Text(18, 97, string.Format("TX  %1 dBm     Pair loss  %2 dB     RX  %3 dBm", row.Power.ToString(-1, 1), row.EfficiencyLoss.ToString(-1, 1), row.Sensitivity.ToString(-1, 0)), MUTED);
		else
			Text(18, 97, "Waiting for a measured link", MUTED);
		Box(16, 126, 488, 1, RULE);

		string state = lab.Status;
		int color = GOLD;
		if (lab.Samples > 0 || lab.Live)
		{
			state = GRAY_RadioTimbre.Name(env.Profile) + "  /  " + GRAY_RadioSignal.Mode(env.Digital) + "  /  " + lab.Status;
			color = OPEN;
			if (!env.Open || env.Gap)
				color = CLOSED;
			if (env.Dip || lab.Gate() == "Bypass")
				color = GOLD;
			Text(408, 137, lab.Gate(), color, 17, 1);
		}
		Text(18, 137, state, WHITE, 16, 1);
		Text(18, 167, "Signal Q   " + env.Input.ToString(-1, 2), BLUE, 16, 1);
		Text(163, 167, "Speech   " + env.Voice.ToString(-1, 2), OPEN, 16, 1);
		bool showNoise = env.Chain == GRAY_RadioResponse.HARDWARE && !env.Digital;
		if (showNoise)
			Text(328, 167, "Noise / 4   " + lab.Envelope.Noise.ToString(-1, 2), GOLD, 15);
		else
			Text(328, 167, "Last 2.4 s   /   25 ms", MUTED, 15);
		Box(18, 197, 480, 90, 0xFF15222B);
		if (lab.Samples >= 2 && lab.Gate() != "Bypass")
		{
			LineDrawCommand q = Stroke(BLUE, 2);
			LineDrawCommand voice = Stroke(OPEN, 2);
			LineDrawCommand noise;
			if (showNoise)
				noise = Stroke(GOLD, 1.5);
			for (int i = 0; i < lab.Samples; i++)
			{
				int index = (lab.Cursor + GRAY_RadioSignal.HISTORY - lab.Samples + i) % GRAY_RadioSignal.HISTORY;
				float x = 21 + (GRAY_RadioSignal.HISTORY - lab.Samples + i) * 5;
				q.m_Vertices.Insert(x);
				q.m_Vertices.Insert(282 - 80 * lab.Trace[index]);
				voice.m_Vertices.Insert(x);
				voice.m_Vertices.Insert(282 - 80 * lab.Gain[index]);
				if (noise)
				{
					noise.m_Vertices.Insert(x);
					noise.m_Vertices.Insert(282 - 20 * Math.Clamp(lab.NoiseAt(index), 0, 4));
				}
			}
		}
		else if (lab.Live)
			Text(35, 226, "Native levels   /   Waiting for one measured call", WHITE);
		else
		{
			Text(35, 213, "Signal lab   /   Play signal or Compare radios", WHITE, 17, 1);
			Text(35, 247, "Use Two dips to compare weak links.", MUTED);
		}
		if (env.Chain == GRAY_RadioResponse.HARDWARE)
			Text(18, 298, Cause(env), WHITE);
		else
			Text(18, 298, string.Format("Hiss  x%1    Clip mix  %2    Opens  %3    Closes  %4", env.Noise.ToString(-1, 2), env.Clip.ToString(-1, 2), env.Opens, env.Closes), WHITE);
		Text(18, 325, string.Format("Gaps  %1    Lost  %2 ms    Missed ticks  %3", env.Gaps, env.LostMs, meter.LostTicks), MUTED);
		Box(16, 355, 488, 1, RULE);
		if (env.Chain == GRAY_RadioResponse.HARDWARE && !lab.Live)
			Text(18, 366, string.Format("Mic %1    Limit %2    Post %3    De-emph %4", env.Dynamics.ToString(-1, 2), env.Circuit.Limiter.ToString(-1, 2), env.Circuit.Post.ToString(-1, 2), env.Circuit.Deemphasis.ToString(-1, 2)), WHITE);
		else
			Text(18, 366, string.Format("Calls  %1     Peak  %2     Overlaps  %3", meter.Active, meter.MaxActive, meter.Overlaps), GOLD, 17, 1);
		Text(18, 394, string.Format("Writes  %1    Skipped  %2    Failed  %3    EQ sets  %4", meter.Writes, meter.Skipped, meter.Failed, meter.Changes), WHITE);
		Text(18, 422, string.Format("Frame ms    Avg  %1    P95  %2    Max  %3", meter.Mean().ToString(-1, 2), meter.P95(), meter.Peak), WHITE);
		Text(18, 451, string.Format("Control peak  %1 ms    /    %2 frames", meter.PeakWork, meter.Frames), MUTED);
		Text(18, 482, Processing(env), BLUE, 15);
		m_Canvas.SetDrawCommands(m_aCommands);
	}
}
#endif

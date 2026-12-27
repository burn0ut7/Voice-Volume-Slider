#ifdef ENABLE_DIAG
// Listen to the same distant-storm process as a field receiver. Seek to
// just before a flash for this short audition. Never advance the world clock
// or change the field's cached strike. The three sets share the offset.
class GRAY_RadioStormPreview : GRAY_DistantFlash
{
	protected ref GRAY_RadioStatic m_Receiver = new GRAY_RadioStatic();
	protected float m_fOrigin;

	//------------------------------------------------------------------------------------------------
	void Cue(int seed)
	{
		int slot = 1 + (GRAY_RadioSeed.Mix(seed) & 4095);
		float lead = 0.12 + 1.48 * GRAY_RadioSeed.Mix(seed + 12251) / 65535.0;
		m_fOrigin = slot * WINDOW;
		for (int i = 0; i < 20; i++)
		{
			Sample(slot + i);
			if (m_iCount)
			{
				m_fOrigin = (slot + i) * WINDOW + m_fFirst - lead;
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	float Amount(int elapsed)
	{
		float metres = At(m_fOrigin + elapsed * 0.001);
		if (metres <= 0)
			return 0;
		// Fixed reference input for all preview sets, so their response
		// is the only variable. Gameplay uses its own antenna and carrier.
		m_Receiver.Crash = GRAY_RadioStatic.Crackle(metres, 46);
		return GRAY_RadioStatic.Hit(m_Receiver.Heard(GRAY_RadioHardware.PRC68, 0), -63);
	}
}

// The signal lab owns only the diagnostic preview event and an explicitly
// armed normal radio FX comparison. It never creates a live radio stream.
class GRAY_RadioSignal
{
	static const int PANEL = 11;
	static const int HISTORY = 96;
	static const int DIPS = 4;
	static const int DRIVE = 5;
	static const int STORMY = 6;
	static const int FIELD_CLEAR = 7;
	static const int FIELD_WEAK = 8;
	static const int FIELD_TIE = 9;
	static const int DETECTOR = 10;
	static const int DAMAGE = 11;
	static const int PREVIEW_MS = 2100;
	ref GRAY_RadioResponse Envelope = new GRAY_RadioResponse();
	ref GRAY_RadioSignalMeter Meter = new GRAY_RadioSignalMeter();
	float Trace[HISTORY];
	float Gain[HISTORY];
	protected int m_aTime[HISTORY];
	protected float m_aNoise[HISTORY];
	protected float m_aClip[HISTORY];
	protected float m_aBurst[HISTORY];
	protected float m_aTilt[HISTORY];
	protected float m_aImpulse[HISTORY];
	protected float m_aCollision[HISTORY];
	protected float m_aPost[HISTORY];
	protected float m_aGrain[HISTORY];
	protected int m_aRun[HISTORY];
	protected bool m_aOpen[HISTORY];
	protected bool m_aGap[HISTORY];
	protected bool m_aDip[HISTORY];
	int Cursor;
	int Samples;
	int Choice;
	int Treatment;
	int Mic;
	bool Edges;
	protected int m_iTreatment;
	protected int m_iChain;
	protected int m_iOutput;
	protected int m_iSender;
	protected int m_iCause;
	protected int m_iSampleSeed;
	protected ref GRAY_RadioStormPreview m_Storm;
	protected int m_iDialModel;
	protected int m_iMargin;
	protected int m_iLead;
	protected bool m_bFromDial;
	protected bool m_bDetector;
	protected bool m_bEdges;
	protected float m_fMic;
	bool Digital;
	bool Armed;
	bool Playing;
	bool Live;
	int Input;
	int Budget;
	float Prediction;
	float Native = -1;
	bool Valid;
	GRAY_RadioTrial Selection;
	string Status = "Select Play signal";
	protected ref GRAY_RadioSignalBus m_Air;
	protected ref GRAY_RadioSignalBus m_Demo;
	protected BaseTransceiver m_Dial;
	protected int m_iHardware;
	protected int m_iLastTick;
	protected int m_iStarted;
	protected int m_iSequence;
	protected int m_iInput;
	protected int m_iProfile;
	protected bool m_bDigital;
	protected bool m_bSecond;
	protected float m_fFrozen;
	protected float m_fNext;
	protected bool m_bOverlap;
	protected bool m_bFault;
	protected ref GRAY_RadioTrial m_Latest;
	protected ref GRAY_RadioTrial m_CurrentPath = new GRAY_RadioTrial();

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioSignal()
	{
		m_Air = new GRAY_RadioSignalBus(true, Meter);
		m_Demo = new GRAY_RadioSignalBus(false, Meter);
	}

	//------------------------------------------------------------------------------------------------
	static string Stimulus(int index)
	{
		string labels[12] = {"Path", "Clear", "Weak", "Fringe", "Two dips", "Driving", "Thunderstorm", "Field clear", "Field weak", "Field tie", "Detector", "Loss slots"};
		return labels[index];
	}

	//------------------------------------------------------------------------------------------------
	protected bool Sweeping()
	{
		return m_iInput >= DIPS && m_iInput < FIELD_CLEAR;
	}

	protected float Moving(int age)
	{
		if (m_iInput == DRIVE)
			return GRAY_RadioRealism.Drive(age);
		if (m_iInput == STORMY)
			return 0.4;
		return GRAY_RadioResponse.Sweep(age);
	}

	//------------------------------------------------------------------------------------------------
	static string Mode(bool digital)
	{
		if (digital)
			return "Digital";
		return "Analog FM";
	}

	//------------------------------------------------------------------------------------------------
	int Selected()
	{
		if (Choice == 3 && m_Dial)
			return m_iHardware;
		return GRAY_RadioResponse.Family(Choice);
	}

	//------------------------------------------------------------------------------------------------
	int Current()
	{
		if (m_Air.Tone >= 0)
			return m_Air.Tone;
		return GRAY_RadioTimbre.STOCK;
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		Armed = false;
		Live = false;
		Playing = false;
		m_iSequence = 0;
		m_Air.Restore();
		m_Demo.Restore();
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_ARM, 0);
	}

	// Reuse the normal 4 Hz geometry scan on a moving link. Never use the
	// diagnostic frequency override or history selection to alter live speech.
	void Track(GRAY_RadioTrial latest, GRAY_RadioExperiment link, GRAY_RadioPath path, int setup)
	{
		m_Latest = null;
		if (!latest || latest.State != "Ready" || Math.AbsFloat(latest.KHz * 0.001 - link.MHz) > 0.001)
			return;
		m_CurrentPath.Compare(link, path, setup);
		if (m_CurrentPath.State == "Ready")
			m_Latest = latest;
	}

	//------------------------------------------------------------------------------------------------
	protected void Latch()
	{
		// Share the draw across all three sets. A new Play gets a new call.
		m_iSampleSeed = System.GetTickCount() & 65535;
		m_iTreatment = Treatment;
		m_iChain = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_CHAIN);
		if (m_iChain == GRAY_RadioResponse.HARDWARE)
		{
			int outputChoice = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_OUTPUT);
			m_iSender = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_SENDER);
			m_iCause = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_CAUSE);
			m_bFromDial = Choice == 3 && m_Dial != null;
			BaseTransceiver dial;
			if (m_bFromDial)
			{
				dial = m_Dial;
				bool rack;
				GRAY_RadioKit.Read(dial, m_iDialModel, rack);
			}
			m_iOutput = GRAY_RadioKit.Listen(dial, outputChoice);
			int margins[5] = {0, 3, 9, 20, -1};
			int leads[6] = {200, 12, 6, 2, 0, -3};
			m_iMargin = margins[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MARGIN)];
			m_iLead = leads[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_COMPETITOR)];
		}
		m_bEdges = Edges;
		m_fMic = Mic * 0.5;
		if (Mic == 3)
			m_fMic = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected void Begin(int profile, bool digital, bool preview = false)
	{
		Envelope.Start(profile, digital, m_iTreatment, m_bEdges, m_fMic, m_iChain);
		m_bDetector = preview && m_iInput == DETECTOR;
		if (m_iChain == GRAY_RadioResponse.HARDWARE)
		{
			Envelope.Circuit.Seed = m_iSampleSeed;
			if (preview && m_iInput == STORMY)
			{
				if (!m_Storm)
					m_Storm = new GRAY_RadioStormPreview();
				m_Storm.Cue(m_iSampleSeed);
			}
			Envelope.Circuit.Output = m_iOutput;
			Envelope.RxModel = GRAY_RadioHardware.PRC68;
			if (profile == GRAY_RadioResponse.CLASSIC)
				Envelope.RxModel = GRAY_RadioHardware.R148;
			else if (profile == GRAY_RadioResponse.MODERN)
				Envelope.RxModel = GRAY_RadioHardware.FM12;
			if (m_bFromDial && (!preview || !m_iSequence))
				Envelope.RxModel = m_iDialModel;
			Envelope.TxModel = Envelope.RxModel;
			if (preview && m_iSender > 0)
			{
				if (m_iSender < GRAY_RadioHardware.COUNT)
				{
					Envelope.TxModel = m_iSender;
					Envelope.TxProfile = GRAY_RadioHardware.VoiceFamily(m_iSender);
				}
				else
				{
					Envelope.TxModel = GRAY_RadioHardware.FM12;
					Envelope.TxProfile = GRAY_RadioResponse.MODERN;
				}
			}
			if (preview && !digital && !m_bDetector)
				Envelope.Circuit.Probe(m_iCause);
			if (preview && digital && m_iInput == DAMAGE)
				Envelope.Circuit.Source = GRAY_RadioCircuit.DIGITAL_PROBE;
		}
		m_bOverlap = false;
		m_iStarted = System.GetTickCount();
		m_iLastTick = m_iStarted;
		Cursor = 0;
		Samples = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Step(float q, int ms)
	{
		float lead = GRAY_LinkReport.ALONE;
		if (m_bDetector)
			lead = m_iLead;
		else if ((Playing || !Live) && m_iInput == FIELD_TIE && (!Envelope.Circuit.Source || Envelope.Circuit.Source == 3))
			lead = 0;
		Envelope.Tick(q, ms, lead);
		if (Playing && m_iInput == STORMY)
		{
			if (m_iChain == GRAY_RadioResponse.HARDWARE)
				Envelope.Hit(m_Storm.Amount(Envelope.Elapsed));
			else
				Envelope.Hit(GRAY_RadioStatic.Rumble(Envelope.Elapsed));
		}
		Trace[Cursor] = Envelope.Input;
		Gain[Cursor] = Envelope.Voice;
		m_aTime[Cursor] = Envelope.Elapsed;
		m_aNoise[Cursor] = Envelope.Noise;
		m_aClip[Cursor] = Envelope.Clip;
		m_aBurst[Cursor] = Envelope.Burst;
		m_aTilt[Cursor] = Envelope.StaticMix;
		m_aImpulse[Cursor] = Envelope.Circuit.Impulse;
		m_aCollision[Cursor] = Envelope.Circuit.Collision;
		m_aPost[Cursor] = Envelope.Circuit.Post;
		m_aGrain[Cursor] = Envelope.Grain;
		m_aRun[Cursor] = Envelope.Circuit.Run;
		m_aOpen[Cursor] = Envelope.Open;
		m_aGap[Cursor] = Envelope.Gap;
		m_aDip[Cursor] = Envelope.Dip;
		Cursor = (Cursor + 1) % HISTORY;
		Samples = Math.Min(Samples + 1, HISTORY);
	}

	//------------------------------------------------------------------------------------------------
	protected void Fail(GRAY_RadioTrials trials)
	{
		trials.Stop();
		Clear();
		m_bFault = true;
		Status = "Audio control failed";
		GRAY_VoiceLog.Warn("receiver.signal", Status);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartSample(GRAY_RadioTrials trials, IEntity body)
	{
		int profile = m_iProfile;
		if (m_iSequence > 0)
		{
			int order[3] = {GRAY_RadioResponse.CLASSIC, GRAY_RadioResponse.PATROL, GRAY_RadioResponse.MODERN};
			profile = order[m_iSequence - 1];
		}
		Begin(profile, m_bDigital, true);
		if (m_bDetector)
		{
			float carrierDb = GRAY_RadioHardware.OpenAt(Envelope.RxModel) + m_iMargin;
			m_fFrozen = GRAY_FieldLink.Clarity(carrierDb, Envelope.TxModel, Envelope.RxModel, m_iLead, Envelope.Circuit.Parts);
		}
		Envelope.PowerFM = !m_bDigital && m_iInput >= FIELD_CLEAR;
		float q = m_fFrozen;
		if (Sweeping())
			q = Moving(0);
		Step(q, 0);
		// The event's native Q is fixed at launch. During a sweep, reserve
		// headroom for the external noise envelope by using an intermediate Q.
		float carrier = q;
		if (Sweeping() || m_bDetector)
			carrier = 0.40;
		if (m_bDigital)
			carrier = 1;
		// The engine can refuse an event whose voice and noise both start
		// at zero. A stationary closed gate needs no audio handle at all.
		bool audible = Envelope.Open || Sweeping();
		if (!audible)
		{
			trials.Stop();
			trials.Peak = 0;
			trials.Result = "Squelch closed";
		}
		else if (!AudioSystem.PlayEventInitialize(GRAY_RadioTrials.RECEIVER) || !m_Demo.Apply(Envelope))
		{
			Fail(trials);
			return;
		}
		if (audible)
		{
			trials.PreviewSound(body, carrier, !m_bSecond, m_bSecond, "Signal", false, profile, Meter, Envelope.Chain, Envelope.Digital, Envelope.Circuit.Output, Envelope.RxModel);
			if (!trials.HasSound())
			{
				Fail(trials);
				return;
			}
			Meter.Changes++;
		}
		Meter.PreviewCount++;
		Playing = true;
		Status = Stimulus(m_iInput);
		if (m_iSequence > 0)
			Status += string.Format("   %1/3", m_iSequence);
	}

	// Called only at the panel rate. Freeze comparison conditions once.
	void Configure(GRAY_RadioTrials trials, IEntity body, GRAY_RadioTrial row, bool available)
	{
		Treatment = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TREATMENT);
		Mic = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MIC);
		Edges = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_EDGES);
		Choice = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_FAMILY);
		Digital = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DIGITAL) == 1;
		Input = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_INPUT);
		int budgets[3] = {86, 82, 92};
		Budget = budgets[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_FADE)];
		Selection = row;
		Valid = row && row.State == "Ready";
		Prediction = 0;
		Native = -1;
		if (Valid)
		{
			Prediction = GRAY_RadioReceiver.Graded(row, Budget);
			Native = row.Native;
		}
		if (!available || m_bFault)
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_ARM, 0);
		Armed = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_ARM);
		bool compare = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_FAMILIES);
		if (!compare && !DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_SIGNAL_PLAY))
			return;
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_FAMILIES, 0);
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_SIGNAL_PLAY, 0);
		if (Armed || Live || m_bFault)
		{
			Status = "Disarm live FX first";
			return;
		}
		if (Input == DETECTOR && (Digital || DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_CHAIN) != GRAY_RadioResponse.HARDWARE))
		{
			Status = "Select Hardware and Analog FM";
			return;
		}
		if (Input == DAMAGE && (!Digital || DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_CHAIN) != GRAY_RadioResponse.HARDWARE))
		{
			Status = "Select Hardware and Digital";
			return;
		}
		if (!Valid && !Input)
		{
			Status = "No path available";
			return;
		}
		trials.Stop();
		m_iSequence = 0;
		if (compare)
			m_iSequence = 1;
		Latch();
		m_iInput = Input;
		if (m_iInput == DRIVE)
			GRAY_RadioRealism.FlutterSwitch();
		m_iProfile = Selected();
		m_bDigital = Digital;
		m_bSecond = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_SWAP);
		// Matched FM inputs at 30, 10 and ~7 dB recovered SINAD. The last
		// plays one phrase with a simulated equal-power interferer.
		float levels[12] = {Prediction, 1, 0.30, 0.10, 1, 1, 0.4, 1, 0.33334, 0.2325, 0, 1};
		m_fFrozen = levels[Input];
		StartSample(trials, body);
	}

	// Only one normal effects bus exists. Keep the first profile on overlap
	// and return its modulation controls to unity until one call remains.
	protected void Receive(GRAY_RadioTrials trials, GRAY_RadioTrial row, float now)
	{
		int count = 0;
		foreach (GRAY_RadioTrial other : trials.Starts)
		{
			if (now - other.Last < 150)
				count++;
		}
		Meter.Count(count);
		if (!row || now - row.Last >= 150 || !row.Dial)
			return;
		if (row.Dial != m_Dial)
		{
			m_Dial = row.Dial;
			m_iHardware = GRAY_RadioResponse.Device(m_Dial);
		}
		if (!Armed)
			return;
		if (!Live)
		{
			Latch();
			Begin(Selected(), Digital);
			Live = true;
			m_bOverlap = false;
		}
		if (count > 1 || trials.UntrackedUntil > now)
		{
			if (!m_bOverlap)
			{
				Envelope.Input = row.CurrentQ;
				Envelope.Open = false;
				Envelope.Gap = false;
				Envelope.Dip = false;
				Envelope.Emphasis = 0;
				Envelope.Grain = 0;
				Envelope.StaticMix = 0;
				Envelope.Voice = 1;
				Envelope.Noise = 1;
				Envelope.Clip = 1;
				Envelope.Dynamics = 0;
				Envelope.Chain = 0;
				Envelope.Circuit.Reset();
				if (!m_Air.Apply(Envelope))
					Fail(trials);
			}
			m_bOverlap = true;
			Status = "Native fallback";
			return;
		}
		if (m_bOverlap)
		{
			Begin(Envelope.Profile, Envelope.Digital);
			m_bOverlap = false;
		}
		GRAY_RadioTrial link = row;
		if (row == m_Latest)
			link = m_CurrentPath;
		float q = row.CurrentQ;
		if (row.State == "Ready")
			q = GRAY_RadioReceiver.GradedAt(link, Budget, q);
		Status = "Live link";
		if (row.State != "Ready")
			Status = "Native Q";
		Advance(trials, m_Air, q, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Advance(GRAY_RadioTrials trials, GRAY_RadioSignalBus bus, float q, bool sweep)
	{
		int delta = System.GetTickCount(m_iLastTick);
		if (Playing)
			delta = Math.Min(delta, PREVIEW_MS - Envelope.Elapsed);
		if (delta < GRAY_RadioResponse.STEP && Samples > 0)
			return;
		if (delta < GRAY_RadioResponse.STEP)
		{
			Step(q, 0);
		}
		else
		{
			int steps = delta / GRAY_RadioResponse.STEP;
			m_iLastTick += steps * GRAY_RadioResponse.STEP;
			if (steps > 8)
			{
				Meter.LostTicks += steps - 8;
				Envelope.Elapsed += (steps - 8) * GRAY_RadioResponse.STEP;
				steps = 8;
			}
			for (int i = 0; i < steps; i++)
			{
				if (sweep)
					q = Moving(Envelope.Elapsed + GRAY_RadioResponse.STEP);
				Step(q, GRAY_RadioResponse.STEP);
			}
		}
		if (Playing && !trials.HasSound())
			return;
		if (!bus.Apply(Envelope))
			Fail(trials);
	}

	//------------------------------------------------------------------------------------------------
	void Update(GRAY_RadioTrials trials, IEntity body, float now)
	{
		Meter.Frame();
		if (m_bFault)
			return;
		if (Armed && (GRAY_SpectatorVoice.Active(body) || !DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_ARM) || DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_HOLD) || DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_PANEL) != PANEL))
		{
			Clear();
			Status = "Disarmed";
		}
		if (Armed && Playing)
		{
			trials.Stop();
			Playing = false;
			m_iSequence = 0;
			m_Demo.Restore();
		}
		if (Playing)
		{
			if (System.GetTickCount(m_iStarted) >= 2700)
			{
				Playing = false;
				if (!m_Demo.Restore())
				{
					Fail(trials);
					return;
				}
				if (m_iSequence && m_iSequence < 3)
				{
					m_iSequence++;
					StartSample(trials, body);
				}
				else
					Status = "Last   " + Stimulus(m_iInput);
			}
			else if (Envelope.Elapsed < PREVIEW_MS)
				Advance(trials, m_Demo, m_fFrozen, Sweeping());
		}

		if (now < m_fNext)
			return;
		m_fNext = now + GRAY_RadioResponse.STEP;
		GRAY_RadioTrial row = trials.LastObserved;
		if (Live && (!Armed || !row || !row.Dial || now - row.Last >= 70))
		{
			Live = false;
			if (!m_Air.Restore(Armed))
				Fail(trials);
			else
				Status = "Call ended";
		}
		if (row && now - row.Last < 70)
			Receive(trials, row, now);
		else if (Meter.Active > 0)
			Meter.Count(0);
	}
	//------------------------------------------------------------------------------------------------
	protected bool ExportTrace(float now, string tone, string mode)
	{
		if (!Samples || m_bOverlap)
			return true;
		string path = "$profile:RadioSignalTraceV4.csv";
		bool header = !FileIO.FileExists(path);
		FileHandle file = FileIO.OpenFile(path, FileMode.APPEND);
		if (!file)
			return false;
		if (header)
			file.WriteLine("session_s,profile,mode,elapsed_ms,input_q,voice,noise,clip,open,dropout,chain,burst_gain,noise_tilt,dip,impulse,collision_mix,post_lp,grain,loss_run");
		string prefix = string.Format("%1,%2,%3,", now * 0.001, tone, mode);
		for (int i = 0; i < Samples; i++)
		{
			int k = (Cursor + HISTORY - Samples + i) % HISTORY;
			string sample = string.Format("%1,%2,%3,%4,%5,%6,%7", m_aTime[k], Trace[k], Gain[k], m_aNoise[k], m_aClip[k], m_aOpen[k], m_aGap[k]);
			sample += string.Format(",%1,%2,%3,%4", Envelope.Chain, m_aBurst[k], m_aTilt[k], m_aDip[k]);
			file.WriteLine(prefix + sample + string.Format(",%1,%2,%3,%4,%5", m_aImpulse[k], m_aCollision[k], m_aPost[k], m_aGrain[k], m_aRun[k]));
		}
		file.Close();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	float NoiseAt(int index)
	{
		return m_aNoise[index];
	}

	//------------------------------------------------------------------------------------------------
	string Gate()
	{
		if (m_bOverlap)
			return "Bypass";
		if (!Samples)
			return "Idle";
		return Envelope.State();
	}

	//------------------------------------------------------------------------------------------------
	string Export(float now)
	{
		string path = "$profile:RadioTreatmentV5.csv";
		bool header = !FileIO.FileExists(path);
		FileHandle file = FileIO.OpenFile(path, FileMode.APPEND);
		if (!file)
			return "Write failed";
		if (header)
		{
			string keys = "session_s,selected,selected_mode,armed,live,playing,active_profile,active_mode,status,valid,predicted_q,native_q,fade_db,tx_dbm,pair_loss_db,sensitivity_dbm,noise_dbm";
			keys += ",input_q,gate,voice,noise,clip,opens,closes,drops,loss_ms,write_ok,write_failed,write_skipped,control_updates,profile_sets,previews,active,peak_active,overlaps";
			file.WriteLine(keys + ",frames,mean_ms,p95_ms_cap100,peak_ms,control_ms,max_control_ms,missed_ticks,adaptive,edges,mic_mix,chain,bursts,emphasis,grain,soft_ms,tx_family,tx_model,rx_model,detector_margin_db,detector_lead_db" + GRAY_RadioCircuit.Columns());
		}
		string tone = "None";
		string mode = "None";
		if (Samples > 0 || Live)
		{
			tone = GRAY_RadioTimbre.Name(Envelope.Profile);
			mode = Mode(Envelope.Digital);
		}
		string line = string.Format("%1,%2,%3,%4,%5,%6,", now * 0.001, GRAY_RadioTimbre.Name(Selected()), Mode(Digital), Armed, Live, Playing);
		line += string.Format("%1,%2,%3,%4,%5,%6,", tone, mode, Status, Valid, Prediction, Native);
		if (Valid && Selection)
			line += string.Format("%1,%2,%3,%4,%5,", Budget, Selection.Power, Selection.EfficiencyLoss, Selection.Sensitivity, Selection.NoiseFloor);
		else
			line += Budget.ToString() + ",,,,,";
		line += string.Format("%1,%2,%3,%4,%5,", Envelope.Input, Gate(), Envelope.Voice, Envelope.Noise, Envelope.Clip);
		line += string.Format("%1,%2,%3,%4,", Envelope.Opens, Envelope.Closes, Envelope.Gaps, Envelope.LostMs);
		line += string.Format("%1,%2,%3,%4,%5,%6,", Meter.Writes, Meter.Failed, Meter.Skipped, Meter.Controls, Meter.Changes, Meter.PreviewCount);
		line += string.Format("%1,%2,%3,%4,%5,", Meter.Active, Meter.MaxActive, Meter.Overlaps, Meter.Frames, Meter.Mean());
		line += string.Format("%1,%2,%3,%4,%5,", Meter.P95(), Meter.Peak, Meter.WorkMs, Meter.PeakWork, Meter.LostTicks);
		line += string.Format("%1,%2,%3,%4,%5", Envelope.Treatment, Envelope.SquelchFX, Envelope.Dynamics, Envelope.Chain, Envelope.Bursts);
		line += string.Format(",%1,%2,%3,%4,%5,%6", Envelope.Emphasis, Envelope.Grain, Envelope.SoftMs, Envelope.TxProfile, Envelope.TxModel, Envelope.RxModel);
		if (m_bDetector)
			line += string.Format(",%1,%2", m_iMargin, m_iLead);
		else
			line += ",,";
		file.WriteLine(line + Envelope.Circuit.Values());
		file.Close();
		if (!ExportTrace(now, tone, mode))
			return "Trace failed";
		return "Saved";
	}
}
#endif

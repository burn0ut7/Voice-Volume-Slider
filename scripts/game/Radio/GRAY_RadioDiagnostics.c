#ifdef ENABLE_DIAG
modded enum SCR_DebugMenuID
{
	GRAY_RADIO_LAB,
	GRAY_RADIO_MODE,
	GRAY_RADIO_AHEAD,
	GRAY_RADIO_HOLD,
	GRAY_RADIO_MODEL,
	GRAY_RADIO_MHZ,
	GRAY_RADIO_BUDGET,
	GRAY_RADIO_TX,
	GRAY_RADIO_RX,
	GRAY_RADIO_DETAIL,
	GRAY_RADIO_PANEL,
	GRAY_RADIO_DRAW,
	GRAY_RADIO_RADIUS,
	GRAY_RADIO_CSV,
	GRAY_RADIO_SAVE,
	GRAY_RADIO_CONDITIONS,
	GRAY_RADIO_POWER,
	GRAY_RADIO_RETURN,
	GRAY_RADIO_AERIAL,
	GRAY_RADIO_TILT,
	GRAY_RADIO_COVER,
	GRAY_RADIO_BOUNCE,
	GRAY_RADIO_NOISE,
	GRAY_RADIO_RIVAL,
	GRAY_RADIO_DUPLEX,
	GRAY_RADIO_TRIALS,
	GRAY_RADIO_REVIEW,
	GRAY_RADIO_SAMPLE,
	GRAY_RADIO_PLAY,
	GRAY_RADIO_PREFERENCE,
	GRAY_RADIO_RATE,
	GRAY_RADIO_RECEIVER,
	GRAY_RADIO_FADE,
	GRAY_RADIO_RULE,
	GRAY_RADIO_PAIR,
	GRAY_RADIO_MASK,
	GRAY_RADIO_SWAP,
	GRAY_RADIO_AUDITION,
	GRAY_RADIO_TONE,
	GRAY_RADIO_COMPARE,
	GRAY_RADIO_LIVE_EQ,
	GRAY_RADIO_SIGNAL,
	GRAY_RADIO_FAMILY,
	GRAY_RADIO_DIGITAL,
	GRAY_RADIO_INPUT,
	GRAY_RADIO_SIGNAL_PLAY,
	GRAY_RADIO_FAMILIES,
	GRAY_RADIO_ARM,
	GRAY_RADIO_EFFICIENCY,
	GRAY_RADIO_SENSITIVITY,
	GRAY_RADIO_FIELD,
	GRAY_RADIO_FIELD_DETAIL,
	GRAY_RADIO_FIELD_MODEL,
	GRAY_RADIO_FIELD_PANEL,
	GRAY_RADIO_CAPTURE_PANEL,
	GRAY_RADIO_FIELD_SAVE,
	GRAY_RADIO_MIC,
	GRAY_RADIO_TREATMENT,
	GRAY_RADIO_CHAIN,
	GRAY_RADIO_EDGES,
	GRAY_RADIO_REAL,
	GRAY_RADIO_REAL_FADE,
	GRAY_RADIO_REAL_BOUNCE,
	GRAY_RADIO_REAL_LOBE,
	GRAY_RADIO_REAL_NOISE,
	GRAY_RADIO_REAL_CURVE,
	GRAY_RADIO_REAL_WEATHER,
	GRAY_RADIO_REAL_STORM,
	GRAY_RADIO_REAL_SKY,
	GRAY_RADIO_READOUT,
	GRAY_RADIO_OUTPUT,
	GRAY_RADIO_SENDER,
	GRAY_RADIO_CAUSE,
	GRAY_RADIO_MARGIN,
	GRAY_RADIO_COMPETITOR,
	GRAY_RADIO_PROBE_AXES
}

// Local diagnostics. Only a manual listening test starts a separate sound.
class GRAY_RadioDiagnostics
{
	ref GRAY_RadioReadout Readout;
	protected ref GRAY_RadioPath m_Path = new GRAY_RadioPath();
	protected ref GRAY_RayPlot m_Plot = new GRAY_RayPlot();
	protected ref GRAY_RadioStudy m_Study = new GRAY_RadioStudy();
	protected ref GRAY_RadioTraffic m_Traffic;
	protected ref GRAY_RadioTrials m_Trials;
	protected ref GRAY_RadioSignal m_Signal;
	protected ref GRAY_RadioReceiver m_Receiver = new GRAY_RadioReceiver();
	protected ref GRAY_RadioRealismProbe m_Real;
	protected ref GRAY_RadioCover m_CoverRequest;
	protected float m_fCoverDue;
	protected int m_iSetup;
	protected ref GRAY_RadioReceiver m_Sequence;
	protected int m_iNextTone;
	protected int m_iPlayedAt;
	protected bool m_bCallback;
	protected int m_iMode;
	protected int m_iSender;
	protected int m_iKHz;
	protected float m_fQuality;
	protected float m_fExpires;
	protected float m_fExportUntil;
	protected float m_fNext;
	protected vector m_vPin;
	protected vector m_vStart;
	protected vector m_vEnd;
	protected string m_sSource;
	protected bool m_bOpen;
	protected bool m_bValid;
	protected bool m_bHeld;
	protected bool m_bDirty;
	protected float m_fMHz;
	protected int m_iBudget;
	protected int m_iModel;
	protected int m_iPanel;
	protected int m_iLastMs;
	protected bool m_FieldVisible;
	protected float m_FieldNext;
	protected ref GRAY_DuplexTrace m_CaptureTrace;

	// Active traces and trials sample short-lived effects at the frame rate.
	bool Live()
	{
		return m_iMode != 0 || m_FieldVisible || m_CaptureTrace != null;
	}

	void SaveCapture(float now, GRAY_RadioField field, GRAY_RadioDuplex policy)
	{
		if (m_CaptureTrace)
			m_CaptureTrace.Save(now);
		else
		{
			GRAY_DuplexTrace snapshot = new GRAY_DuplexTrace();
			snapshot.Read(now, field, policy);
			snapshot.Save(now);
		}
	}

	void ShowHardware(GRAY_RadioField field, float now, GRAY_RadioDuplex policy)
	{
		if (LiveRays())
		{
			GRAY_FieldLink carrier;
			if (field)
				carrier = field.Heard();
			m_Plot.Rays(carrier, m_iPanel, now, field);
		}
		bool capture = !m_iMode && DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_CAPTURE_PANEL);
		if (capture)
		{
			if (!m_CaptureTrace)
				m_CaptureTrace = new GRAY_DuplexTrace();
			m_CaptureTrace.Read(now, field, policy);
		}
		else
			m_CaptureTrace = null;
		if (m_iMode || (!capture && !DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_FIELD_PANEL)))
		{
			if (field && field.Trace)
				field.Trace = null;
			if (m_FieldVisible && !m_iMode)
				m_Plot.Close();
			m_FieldVisible = false;
			return;
		}
		if (field && !field.Trace)
			field.Trace = new GRAY_VoiceTrace();
		if (m_FieldVisible && now < m_FieldNext)
			return;
		m_FieldVisible = true;
		m_FieldNext = now + 200;
		if (capture)
			m_Plot.Duplex(field, policy, m_CaptureTrace, now);
		else
			m_Plot.Hardware(field, now);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioDiagnostics()
	{
		string menu = "Radio propagation";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_LAB, menu, "GameCode");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_READOUT, "", "Signal quality", menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_FIELD, "", "Gameplay", menu, "Equipment,Off,Analog FM,Digital");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_FIELD_MODEL, "", "Gameplay model", menu, "Site,Original Hybrid,Three ridges");
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_FIELD_MODEL, 2);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_FIELD_DETAIL, "", "Gameplay terrain", menu, "Server,Economy 64,Balanced 128,High 256");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_CHAIN, "", "Voice processing", menu, "Original,Speaker EQ,Light,Dynamic,Balanced,Hardware");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_OUTPUT, "", "Hardware output", menu, "From radio,Radio,Handset,Headset,Panel speaker");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_FIELD_PANEL, "", "Live hardware (Source off)", menu);
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_CAPTURE_PANEL, "", "Duplex and capture (Source off)", menu);
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_FIELD_SAVE, "", "Save gameplay CSV", menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MODE, "", "Source", menu, "Off,Pin here,Last receive,Look ahead");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_AHEAD, "", "Look ahead (m)", menu, "1000,250,500,2000,5000");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_HOLD, "", "Hold path", menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MODEL, "", "Active model", menu, "Gameplay default,Single edge,Free space,Deygout,Bullington");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MHZ, "", "Test MHz", menu, "Auto,32,38,46,46.2,54,68");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_BUDGET, "", "Signal scale", menu, "PRC-68 pair,Lab 82 dB,Lab 92 dB,Lab 102 dB,Legacy pair");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_TX, "", "TX antenna (m)", menu, "1.5,0.5,3,10,30,80,160");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_RX, "", "RX antenna (m)", menu, "1.5,0.5,3,10,30,80,160");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_DETAIL, "", "Terrain segments", menu, "128,64,256");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_PANEL, "", "Panel", menu, "Profile,Compact,Hidden,Models,Frequency sweep,Receiver,History,Coverage,Reception,Listening test,Receiver lab,Signal lab,Realism,Reflections,Scatter");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_RADIUS, "", "Coverage radius (m)", menu, "1000,500,2000,5000");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_CSV, "", "CSV contents", menu, "Snapshot,Band sweep,History,Reception,Listening test,Receiver lab,Signal lab,Coverage,Reflections");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_SAVE, "", "Save CSV now", menu);
		string real = "Realism";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_REAL, real, menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REAL_FADE, "", "Signal flutter", real, "Server,Off,Full,Reduced");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_REAL_BOUNCE, "", "Mountain bounces", real);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REAL_LOBE, "", "Ground reflection", real, "Server,Off,On");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_PROBE_AXES, "", "Ray probe whips", real, "Both upright,TX flat,RX flat,Both flat");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REAL_NOISE, "", "Background noise", real, "On,Off");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REAL_CURVE, "", "Earth curvature", real, "On,Off");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REAL_WEATHER, "", "Weather", real, "On,Off");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REAL_STORM, "", "Lightning and rain", real, "On,Off");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REAL_SKY, "", "Test sky", real, "From game,Thunderstorm,Clear calm night");
		string trials = "Listening test";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_TRIALS, trials, menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_REVIEW, "", "Received start", trials, "Latest,Previous,2 back,3 back");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_SAMPLE, "", "Sample", trials, "A 82 dB,B 92 dB,Native,Clear");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_PLAY, "", "Play sample", trials);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_PREFERENCE, "", "Preference", trials, "A,B,Tie,Neither,Clear vote");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_RATE, "", "Record choice", trials);
		string signal = "Signal lab";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_SIGNAL, signal, menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_FAMILY, "", "Receiver", signal, "Patrol,Classic,Modern,From radio");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_DIGITAL, "", "Mode", signal, "Analog FM,Digital");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MIC, "", "Mic compression", signal, "Auto,Half,Full,Off");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_TREATMENT, "", "Degradation", signal, "Original,Adaptive");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_EDGES, "", "FM squelch noise", signal);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_INPUT, "", "Preview input", signal, "Path,Clear 1.00,Weak 0.30,Fringe 0.10,Two dips,Driving behind a hill,Thunderstorm,Field clear,Field weak,Field tie FM,FM detector,Digital damage");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_SENDER, "", "Preview transmitter", signal, "Match,PRC-68,PRC-77,R-148,R-107M,RF-10,FM 25,FM 12.5,RT-1523F,Modern");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_CAUSE, "", "FM texture probe", signal, "Auto,Hiss,Clicks,Co-channel,Motion");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MARGIN, "", "Detector above open (dB)", signal, "0,3,9,20,-1");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_COMPETITOR, "", "Detector lead (dB)", signal, "Alone,12,6,2,0,-3");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_SIGNAL_PLAY, "", "Play signal", signal);
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_FAMILIES, "", "Compare radios", signal);
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_ARM, "", "Live FX (Last receive)", signal);
		string receiver = "Receiver lab";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_RECEIVER, receiver, menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_FADE, "", "Fade budget (dB)", receiver, "86,82,92");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_PAIR, "", "Rival / lead", receiver, "RX overlap,Radio conditions,-6 dB,Tie,+3 dB,+6 dB,+12 dB,+24 dB");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_RULE, "", "Play rule", receiver, "Solo,9 dB open,Subtract,Capture,Both voices");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MASK, "", "Speech", receiver, "Mask weak,Full level");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_SWAP, "", "Swap phrases", receiver);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_TONE, "", "Sound", receiver, "Lab,Field FM,Patrol,Stock EQ");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_COMPARE, "", "Compare all", receiver);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_LIVE_EQ, "", "Live filter", receiver, "Original,Match sound,Cycle calls");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_AUDITION, "", "Play preview", receiver);
		string conditions = "Radio conditions";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_CONDITIONS, conditions, menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_POWER, "", "TX power", conditions, "1 W,0.1 W,5 W,25 W");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_RETURN, "", "Return power", conditions, "1 W,0.1 W,5 W,25 W");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_EFFICIENCY, "", "Antenna pair (%)", conditions, "100,80,50,25");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_SENSITIVITY, "", "Sensitivity (dBm)", conditions, "-100,-94,-106,-112");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_AERIAL, "", "Antenna match", conditions, "Flat,38 MHz,46 MHz,54 MHz");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_TILT, "", "Polarization", conditions, "Aligned,45 deg,60 deg,Crossed");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_COVER, "", "Obstruction", conditions, "None,Brush 4 dB,Cabin 8 dB,Building 14 dB,Hull 24 dB,Auto RX");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_BOUNCE, "", "Ground reflection", conditions, "Off,Moderate,Strong");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_NOISE, "", "Noise floor (dBm)", conditions, "-110,-100,-90,-80,-122");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_RIVAL, "", "Rival at RX (dBm)", conditions, "None,-85,-70,-55,-40");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_DUPLEX, "", "Receiver PTT (bench)", conditions, "Idle,Keyed mission,Keyed half,Keyed full");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_DRAW, "", "World trace", menu, "Path and edges,Path only,Hidden,Horizons,Reflected rays");
		Defaults();
	}

	//------------------------------------------------------------------------------------------------
	// Workbench keeps menu choices between Play sessions. Start each one with the simulation on
	// and the same effects as any other client.
	protected void Defaults()
	{
		array<int> items = {
			SCR_DebugMenuID.GRAY_RADIO_MODE,
			SCR_DebugMenuID.GRAY_RADIO_READOUT,
			SCR_DebugMenuID.GRAY_RADIO_FIELD_PANEL,
			SCR_DebugMenuID.GRAY_RADIO_CAPTURE_PANEL,
			SCR_DebugMenuID.GRAY_RADIO_FIELD_SAVE,
			SCR_DebugMenuID.GRAY_RADIO_PANEL,
			SCR_DebugMenuID.GRAY_RADIO_HOLD,
			SCR_DebugMenuID.GRAY_RADIO_SAVE,
			SCR_DebugMenuID.GRAY_RADIO_PLAY,
			SCR_DebugMenuID.GRAY_RADIO_RATE,
			SCR_DebugMenuID.GRAY_RADIO_SIGNAL_PLAY,
			SCR_DebugMenuID.GRAY_RADIO_FAMILIES,
			SCR_DebugMenuID.GRAY_RADIO_ARM,
			SCR_DebugMenuID.GRAY_RADIO_SWAP,
			SCR_DebugMenuID.GRAY_RADIO_COMPARE,
			SCR_DebugMenuID.GRAY_RADIO_LIVE_EQ,
			SCR_DebugMenuID.GRAY_RADIO_AUDITION,
			SCR_DebugMenuID.GRAY_RADIO_EDGES,
			SCR_DebugMenuID.GRAY_RADIO_FIELD,
			SCR_DebugMenuID.GRAY_RADIO_FIELD_DETAIL,
			SCR_DebugMenuID.GRAY_RADIO_OUTPUT,
			SCR_DebugMenuID.GRAY_RADIO_SENDER,
			SCR_DebugMenuID.GRAY_RADIO_CAUSE,
			SCR_DebugMenuID.GRAY_RADIO_MARGIN,
			SCR_DebugMenuID.GRAY_RADIO_COMPETITOR,
			SCR_DebugMenuID.GRAY_RADIO_REAL_FADE,
			SCR_DebugMenuID.GRAY_RADIO_REAL_BOUNCE,
			SCR_DebugMenuID.GRAY_RADIO_REAL_LOBE,
			SCR_DebugMenuID.GRAY_RADIO_REAL_NOISE,
			SCR_DebugMenuID.GRAY_RADIO_REAL_WEATHER,
			SCR_DebugMenuID.GRAY_RADIO_REAL_STORM,
			SCR_DebugMenuID.GRAY_RADIO_REAL_SKY,
			SCR_DebugMenuID.GRAY_RADIO_REAL_CURVE,
			SCR_DebugMenuID.GRAY_RADIO_PROBE_AXES
		};
		foreach (int item : items)
			DiagMenu.SetValue(item, 0);
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_DRAW, 2); // Hidden
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_CHAIN, GRAY_RadioResponse.PreferredChain());
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_Trials)
			m_Trials.Stop();
		m_Receiver.EQ.Reset();
		m_Sequence = null;
		EndSignal();
		if (Readout)
			Readout.Close();
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_READOUT);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_SKY);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_STORM);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_WEATHER);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_CURVE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_NOISE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_PROBE_AXES);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_LOBE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_BOUNCE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL_FADE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REAL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_SENSITIVITY);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_EFFICIENCY);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_ARM);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FAMILIES);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_SIGNAL_PLAY);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_INPUT);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_EDGES);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_TREATMENT);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_CHAIN);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_OUTPUT);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_SENDER);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_CAUSE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MARGIN);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_COMPETITOR);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MIC);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_DIGITAL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FAMILY);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_SIGNAL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_LIVE_EQ);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_COMPARE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_TONE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_AUDITION);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_SWAP);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MASK);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RULE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_PAIR);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FADE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RECEIVER);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RATE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_PREFERENCE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_PLAY);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_SAMPLE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_REVIEW);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_TRIALS);
		m_Plot.Close();
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_POWER);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RETURN);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_AERIAL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_TILT);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_COVER);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_BOUNCE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_NOISE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RIVAL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_DUPLEX);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_CONDITIONS);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RADIUS);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_SAVE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_CSV);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_DRAW);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_PANEL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_DETAIL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RX);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_TX);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_BUDGET);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MHZ);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MODEL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_HOLD);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_AHEAD);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FIELD_PANEL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_CAPTURE_PANEL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FIELD_MODEL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FIELD_DETAIL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FIELD_SAVE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_FIELD);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MODE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_LAB);
	}

	//------------------------------------------------------------------------------------------------
	void Observe(int sender, BaseTransceiver dial, int frequency, float quality)
	{
		if (m_iMode != 2 || m_bHeld || sender <= 0 || frequency <= 0 || !dial || !dial.GetRadio())
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if ((endpoint && !endpoint.m_bRack) || dial.GetRadio().GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		m_Traffic.Observe(sender, frequency, quality, now);
		m_Receiver.EQ.Observe(now);
		if (m_Trials && IsTrial(m_iPanel))
		{
			int eq = m_Receiver.EQ.Current();
			if (m_Signal)
				eq = m_Signal.Current();
			m_Trials.Observe(sender, frequency, quality, now, dial, eq);
		}
		if (m_iSender != sender || m_iKHz != frequency || now >= m_fExpires)
			m_bOpen = false;
		if (m_iSender != sender || m_iKHz != frequency || m_fQuality != quality)
			m_bDirty = true;
		m_iSender = sender;
		m_iKHz = frequency;
		m_fQuality = quality;
		m_bCallback = true;
		m_fExpires = now + 1500;
	}

	//------------------------------------------------------------------------------------------------
	void Update(IEntity body, float now)
	{
		if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_READOUT))
		{
			if (!Readout)
				Readout = new GRAY_RadioReadout();
		}
		else if (Readout)
		{
			Readout.Close();
			Readout = null;
		}
		// Pin, coverage and look-ahead suppress live reception. Read the model
		// here so all three work before the first incoming voice packet.
		GRAY_FieldLink.Model = GRAY_FieldLink.Pick(DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_FIELD_MODEL));
		GRAY_RadioPath.Curved = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_REAL_CURVE) == 0;
		int mode = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MODE);
		if (mode != m_iMode)
		{
			if (m_FieldVisible)
				m_Plot.Close();
			EndSignal();
			if (m_iMode == 2)
				m_Receiver.EQ.Reset();
			m_Sequence = null;
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_COMPARE, 0);
			m_iMode = mode;
			if (m_Trials)
				m_Trials.Stop();
			m_Trials = null;
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_AUDITION, 0);
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_PLAY, 0);
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_RATE, 0);
			m_Traffic = null;
			if (mode == 2)
				m_Traffic = new GRAY_RadioTraffic();
			m_Study.Reset();
			ResetCover();
			m_bCallback = false;
			m_iSender = 0;
			m_iKHz = 0;
			m_bValid = false;
			m_bOpen = false;
			if (m_bHeld || !mode)
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_HOLD, 0);
			m_bHeld = false;
			m_bDirty = true;
			m_fNext = 0;
			m_vPin = body.GetOrigin();
			if (!mode)
				m_Plot.Close();
		}
		if (!mode)
		{
			if (DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_ARM) || DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_FAMILIES) || DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_SIGNAL_PLAY))
				EndSignal();
			if (DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_LIVE_EQ))
				m_Receiver.EQ.Reset();
			if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_COMPARE))
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_COMPARE, 0);
			if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_AUDITION))
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_AUDITION, 0);
			if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_PLAY))
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_PLAY, 0);
			if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_RATE))
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_RATE, 0);
			if (DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_SAVE))
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_SAVE, 0);
			return;
		}

		if (m_Trials)
		{
			m_Trials.Monitor();
			m_Trials.Advance(body, now, m_Study.Link.AutoCover);
			if (m_Signal)
			{
				int started = System.GetTickCount();
				m_Signal.Update(m_Trials, body, now);
				m_Signal.Meter.Work(started);
			}
		}
		if (now >= m_fNext)
		{
			m_fNext = now + 250;
			Measure(body, now);
		}
		if (m_bValid && m_iPanel == 7 && m_Study.Scanning)
		{
			m_Study.Advance(m_Path);
			if (!m_Study.Scanning || m_Study.Grid.Count() % 64 == 0)
				Present();
		}
		bool rays = GRAY_RayPlot.RayPanel(m_iPanel);
		if (m_bValid && (m_iPanel == GRAY_RadioRealismProbe.PANEL || rays) && !LiveRays())
		{
			if (!m_Real)
				m_Real = new GRAY_RadioRealismProbe();
			vector ear = m_vEnd;
			if (!m_bHeld)
				ear = body.GetOrigin();
			bool changed = m_Real.Update(body.GetWorld(), m_vStart, ear, m_Path, m_fMHz, now, rays);
			if (rays)
				m_Plot.Rays(m_Real.Link, m_iPanel, now);
			else
			{
				if (changed)
					m_Plot.Realism(m_Real, m_sSource);
				GRAY_RadioBounce echo = m_Real.Link.Real.Echo;
				if (echo && echo.Current && echo.Loss < GRAY_RadioBounce.NONE && DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DRAW) != 2)
					Shape.CreateSphere(0xFFFFDC71, ShapeFlags.ONCE | ShapeFlags.WIREFRAME | ShapeFlags.NOZBUFFER, echo.Best, 2);
			}
		}
		else
		{
			m_Real = null;
		}
		if (m_bValid)
			Draw(DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DRAW));
	}

	//------------------------------------------------------------------------------------------------
	// The unheld auto-band view follows the actual selected receiver,
	// including a predicted or speaker endpoint with no replicated body.
	protected bool LiveRays()
	{
		return m_iMode == 2 && GRAY_RayPlot.RayPanel(m_iPanel) && !m_bHeld && DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MHZ) == 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void EndSignal()
	{
		if (m_Signal)
			m_Signal.Clear();
		m_Signal = null;
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_ARM, 0);
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_SIGNAL_PLAY, 0);
		DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_FAMILIES, 0);
	}

	//------------------------------------------------------------------------------------------------
	// The listening panels drive the radio sound themselves. Other sources only draw a path.
	static bool Listening()
	{
		return DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MODE) != 0 && IsTrial(DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_PANEL));
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsTrial(int panel)
	{
		return panel == GRAY_RadioTrials.PANEL || panel == GRAY_RadioReceiver.PANEL || panel == GRAY_RadioSignal.PANEL;
	}

	//------------------------------------------------------------------------------------------------
	protected void Present()
	{
		if (m_iPanel == 8 || m_iPanel == GRAY_RadioRealismProbe.PANEL || GRAY_RayPlot.RayPanel(m_iPanel) || IsTrial(m_iPanel))
			return;
		m_Plot.Show(m_Path, m_sSource, m_Study, m_bHeld, m_iPanel, m_iLastMs);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Locate(IEntity body, float now, out string reason)
	{
		reason = "";
		m_vEnd = body.GetOrigin();
		m_vStart = m_vPin;
		m_sSource = "PIN";
		if (m_iMode == 2)
		{
			if (!m_iSender || now >= m_fExpires)
			{
				m_sSource = "Waiting for radio";
				reason = "Expired";
				return false;
			}
			m_sSource = string.Format("RX #%1   %2 MHz   Native Q %3", m_iSender, m_iKHz * 0.001, m_fQuality.ToString(-1, 3));
			IEntity sender = GetGame().GetPlayerManager().GetPlayerControlledEntity(m_iSender);
			if (!sender)
			{
				m_sSource += "    No body";
				reason = "No body";
				return false;
			}
			m_vStart = sender.GetOrigin();
		}
		else if (m_iMode == 3)
		{
			m_sSource = "LOOK AHEAD";
			CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
			if (!camera)
				return false;
			vector forward = camera.GetWorldTransformAxis(2);
			forward[1] = 0;
			if (forward.Length() < 0.01)
			{
				m_sSource = "Aim toward the horizon";
				return false;
			}
			int ranges[5] = {1000, 250, 500, 2000, 5000};
			float distance = ranges[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_AHEAD)];
			m_vStart = m_vEnd + forward.Normalized() * distance;
		}
		vector delta = m_vEnd - m_vStart;
		delta[1] = 0;
		if (delta.Length() >= 2)
			return true;

		m_sSource += "    Under 2 m";
		reason = "Under 2 m";
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ResetCover()
	{
		m_CoverRequest = null;
		m_Study.Link.AutoCover = GRAY_RadioCover.PENDING;
		m_fCoverDue = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void ProbeCover(IEntity body, float now, bool receiverChanged)
	{
		GRAY_RadioExperiment link = m_Study.Link;
		if (link.Clutter != GRAY_RadioCover.AUTO_RX)
		{
			ResetCover();
			return;
		}

		// A held path keeps the completed reading. Do not attach a new
		// vehicle or room to a receiver we have since walked away from.
		if (m_bHeld && receiverChanged)
			ResetCover();
		if (m_CoverRequest)
		{
			if (m_CoverRequest.State == GRAY_RadioCover.PENDING && now < m_fCoverDue + 500)
				return;
			link.AutoCover = m_CoverRequest.State;
			if (link.AutoCover == GRAY_RadioCover.PENDING)
				link.AutoCover = GRAY_RadioCover.UNKNOWN;
			m_CoverRequest = null;
		}
		if (m_bHeld && link.AutoCover != GRAY_RadioCover.PENDING)
			return;
		if (m_bHeld && vector.DistanceSq(body.GetOrigin(), m_vEnd) >= 1)
		{
			link.AutoCover = GRAY_RadioCover.UNKNOWN;
			return;
		}
		if (now < m_fCoverDue && !m_bHeld)
			return;

		m_fCoverDue = now + 500;
		m_CoverRequest = new GRAY_RadioCover();
		m_CoverRequest.Probe(body, m_Path.Listener);
		if (m_CoverRequest.State != GRAY_RadioCover.PENDING)
		{
			link.AutoCover = m_CoverRequest.State;
			m_CoverRequest = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	static int Limit()
	{
		int limits[3] = {128, 64, 256};
		return limits[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DETAIL)];
	}

	//------------------------------------------------------------------------------------------------
	static float TxHeight()
	{
		return Height(DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TX));
	}

	//------------------------------------------------------------------------------------------------
	static float RxHeight()
	{
		return Height(DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RX));
	}

	//------------------------------------------------------------------------------------------------
	protected static float Height(int preset)
	{
		float heights[7] = {1.5, 0.5, 3, 10, 30, 80, 160};
		if (preset < 0 || preset >= 7)
			return heights[0];
		return heights[preset];
	}

	//------------------------------------------------------------------------------------------------
	// Freeze the input mix once. A changing link must not bias later takes.
	protected void Audition(IEntity body, bool ready)
	{
		bool compare = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_COMPARE);
		if (compare || DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_AUDITION))
		{
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_COMPARE, 0);
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_AUDITION, 0);
			m_Sequence = null;
			m_Trials.Stop();
			if (!ready)
			{
				m_Trials.Result = "No prediction";
				return;
			}
			if (!compare || m_Receiver.Output <= 0)
			{
				m_Receiver.Play(m_Trials, body);
				return;
			}
			m_Sequence = new GRAY_RadioReceiver();
			m_Sequence.Rule = m_Receiver.Rule;
			m_Sequence.Swap = m_Receiver.Swap;
			m_Sequence.Output = m_Receiver.Output;
			m_Sequence.Voice = m_Receiver.Voice;
			m_Sequence.RivalVoice = m_Receiver.RivalVoice;
			m_iNextTone = 0;
		}

		if (!m_Sequence || (m_iNextTone && System.GetTickCount(m_iPlayedAt) < 2650))
			return;
		m_Sequence.Tone = GRAY_RadioTimbre.Order(m_iNextTone);
		m_Sequence.Play(m_Trials, body);
		m_iPlayedAt = System.GetTickCount();
		m_iNextTone++;
		if (m_iNextTone >= 4 || !m_Trials.HasSound())
			m_Sequence = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishTraffic(IEntity body, float now, string reason, int save, bool valid)
	{
		if (m_Traffic)
			m_Traffic.Finish(now, m_iSender, m_iKHz, reason, m_Study.Link);
		if (save == 4)
		{
			m_Study.ExportState = "No traffic";
			if (m_Traffic)
				m_Study.ExportState = m_Traffic.Export(now);
		}
		if (m_iPanel == 8)
			m_Plot.Reception(m_Traffic, now, m_bHeld, m_Study.ExportState);
		if (m_Trials)
			m_Trials.MarkTick(now);
		if (!IsTrial(m_iPanel))
			return;
		bool live = m_iMode == 2;
		GRAY_RadioTrial row = m_Trials.Select(live, valid, m_Study.Link, m_Path, m_iSetup);
		if (m_Signal)
		{
			GRAY_RadioTrial latest;
			if (live && valid && !m_bHeld && m_Trials.LastObserved)
			{
				GRAY_RadioTrial active = m_Trials.LastObserved;
				if (active.Dial && active.Sender == m_iSender && active.KHz == m_iKHz && now - active.Last < 150)
					latest = active;
			}
			m_Signal.Track(latest, m_Study.Link, m_Path, m_iSetup);
			if (live && m_Signal.Armed)
				row = m_Trials.LastObserved;
			m_Signal.Configure(m_Trials, body, row, live && !DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_HOLD) && !GRAY_SpectatorVoice.Active(body));
			if (save == 7)
				m_Study.ExportState = m_Signal.Export(now);
			m_Plot.Signal(m_Signal, m_Study.ExportState);
			return;
		}
		if (m_iPanel == GRAY_RadioReceiver.PANEL)
		{
			m_Receiver.Configure();
			bool ready = row && row.State == "Ready";
			if (ready)
				m_Receiver.Resolve(row, m_Trials.Competitor(row));
			Audition(body, ready);
			if (save == 6)
			{
				m_Study.ExportState = "No prediction";
				if (ready)
					m_Study.ExportState = m_Receiver.Export(m_Trials, row, now);
			}
			m_Plot.Receiver(m_Trials, row, m_Receiver, live, m_bHeld, m_Study.ExportState);
			return;
		}
		int sample = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_SAMPLE);
		if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_PLAY))
		{
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_PLAY, 0);
			m_Trials.Play(row, body, sample);
		}
		if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_RATE))
		{
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_RATE, 0);
			m_Trials.Rate(row);
		}
		if (save == 5)
			m_Study.ExportState = m_Trials.Export(now, live, row);
		m_Plot.Listening(m_Trials, row, live, m_bHeld, sample, m_Study.ExportState);
	}

	//------------------------------------------------------------------------------------------------
	protected void Measure(IEntity body, float now)
	{
		int panel = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_PANEL);
		bool hold = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_HOLD);
		if (panel == 7)
			hold = true;
		int save;
		if (DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_SAVE))
		{
			save = 1 + DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_CSV);
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_SAVE, 0);
		}
		if (m_Study.ExportState != "" && now >= m_fExportUntil)
		{
			m_Study.ExportState = "";
			m_bDirty = true;
		}
		if (save)
			m_fExportUntil = now + 4500;
		if (save == 3)
			m_Study.ExportHistory(now);
		if (save == 8 && panel != 7)
			m_Study.ExportState = "Use coverage";
		if (save == 9)
		{
			m_Study.ExportState = "Use ray panel";
			if (GRAY_RayPlot.RayPanel(panel) && panel == m_iPanel)
				m_Study.ExportState = m_Plot.SaveRays(now);
		}
		bool switched = panel != m_iPanel;
		if (switched && m_Trials)
		{
			m_Trials.Stop();
			m_Trials.Result = "";
			m_Trials.Peak = 0;
		}
		if (IsTrial(panel) && !m_Trials)
			m_Trials = new GRAY_RadioTrials();
		if (panel != GRAY_RadioSignal.PANEL)
		{
			EndSignal();
			if (save == 7)
				m_Study.ExportState = "Use Signal lab";
		}
		else if (!m_Signal)
			m_Signal = new GRAY_RadioSignal();

		m_Receiver.EQ.Update(panel == GRAY_RadioReceiver.PANEL && m_iMode == 2 && !hold, DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TONE), now);
		if (panel != GRAY_RadioReceiver.PANEL)
		{
			m_Sequence = null;
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_COMPARE, 0);
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_AUDITION, 0);
			if (save == 6)
				m_Study.ExportState = "Use RX lab";
		}
		if (panel != GRAY_RadioTrials.PANEL)
		{
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_PLAY, 0);
			DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_RATE, 0);
			if (save == 5)
				m_Study.ExportState = "Use test panel";
		}
		if (hold != m_bHeld || panel != m_iPanel)
			m_bDirty = true;
		m_iPanel = panel;
		if (!hold && m_iMode == 2 && GRAY_RayPlot.RayPanel(panel) && DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MHZ) == 0)
		{
			m_bHeld = false;
			m_bValid = false;
			m_bCallback = false;
			FinishTraffic(body, now, "Live receiver", save, false);
			return;
		}
		string reason;
		if (!hold || !m_bValid)
		{
			string previous = m_sSource;
			if (!Locate(body, now, reason))
			{
				if (save == 1 || save == 2)
					m_Study.ExportState = "No path";
				m_bHeld = false;
				FinishTraffic(body, now, reason, save, false);
				if (panel != 8 && !IsTrial(panel) && (previous != m_sSource || m_bValid || m_bDirty || save))
					m_Plot.Status(m_sSource, panel, m_Study.ExportState);
				m_bCallback = false;
				ResetCover();
				m_bValid = false;
				m_bDirty = false;
				m_bOpen = false;
				return;
			}
		}
		m_bHeld = hold;
		float bands[7] = {46, 32, 38, 46, 46.2, 54, 68};
		int band = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MHZ);
		float mhz = bands[band];
		if (band == 0 && m_iMode == 2)
			mhz = m_iKHz * 0.001;
		// Voice labs keep their recorded 82 dB reference. Path panels default to gameplay.
		int scale = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_BUDGET);
		bool legacy = scale == 4;
		if (legacy)
			scale = 0;
		int budget = 82 + 10 * Math.Max(0, scale - 1);
		bool gameplay = scale == 0 && !IsTrial(panel);
		bool handsets = gameplay && !legacy;
		int model = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MODEL);
		// The first entry follows the live model. Lab scales keep their recorded Hybrid.
		if (gameplay && model == 0 && GRAY_FieldLink.Model != GRAY_FieldLink.HYBRID)
			model = 5;
		int limit = Limit();
		int start = System.GetTickCount();
		bool sampled = m_Path.NeedsTerrain(m_vStart, m_vEnd, limit);
		if (sampled)
			m_Path.Sample(GetGame().GetWorld(), m_vStart, m_vEnd, limit);
		float tx = m_vStart[1];
		if (m_iMode == 3)
			tx = m_Path.Ground[0];
		tx += TxHeight();
		float rx = m_vEnd[1] + RxHeight();
		bool receiverChanged = Math.AbsFloat(rx - m_Path.Listener[1]) > 0.1;
		bool moved = sampled || m_Path.Bent() || Math.AbsFloat(tx - m_Path.Source[1]) > 0.1 || receiverChanged;
		bool ridges = GRAY_FieldLink.Model == GRAY_FieldLink.RIDGES;
		if (ridges != m_Path.Ridges)
		{
			m_Path.Ridges = ridges;
			moved = true;
		}
		if (moved)
			m_Path.Analyze(tx, rx);

		int setup = m_Study.Link.Configure();
		int previousCover = m_Study.Link.AutoCover;
		ProbeCover(body, now, receiverChanged);
		bool coverChanged = previousCover != m_Study.Link.AutoCover;
		bool changed = mhz != m_fMHz || budget != m_iBudget || model != m_iModel || setup != m_iSetup || gameplay != m_Study.Link.Gameplay;
		if (m_Study.Link.Handsets != handsets)
			changed = true;
		m_Study.Link.Handsets = handsets;
		m_Study.Link.Gameplay = gameplay;
		m_iSetup = setup;
		if (moved || mhz != m_fMHz)
			m_Path.Tune(mhz);
		m_Study.Link.Evaluate(m_Path, mhz, budget, model);
		m_Study.Link.Squelch(changed || !m_bValid || !m_bOpen);
		float nativeQ = -1;
		if (m_bCallback && !hold && m_iMode == 2 && Math.AbsFloat(mhz - m_iKHz * 0.001) < 0.001)
			nativeQ = m_fQuality;
		m_bCallback = false;
		int elapsed = System.GetTickCount(start);
		m_Study.History(now, nativeQ, elapsed, sampled, m_Path.Distance, m_bHeld);
		if (sampled)
			m_iLastMs = elapsed;
		int cover = m_Study.Link.AutoCover;
		bool unresolved = m_Study.Link.Clutter == GRAY_RadioCover.AUTO_RX && (cover == GRAY_RadioCover.PENDING || cover == GRAY_RadioCover.UNKNOWN);
		if (save == 1 || save == 2)
		{
			if (unresolved)
				m_Study.ExportState = "No RX sample";
			else
				m_Study.Export(m_Path, now, nativeQ, save);
		}
		if (hold)
			reason = "Held";
		else if (unresolved)
			reason = "No cover";
		else if (nativeQ < 0)
			reason = "Test MHz";
		FinishTraffic(body, now, reason, save, true);
		int radii[4] = {1000, 500, 2000, 5000};
		int radius = radii[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RADIUS)];
		bool update = changed || moved || switched || !m_bValid || coverChanged;
		if (panel == 7 && (update || radius != m_Study.Radius))
		{
			m_Study.StartGrid(m_Path, rx - m_vEnd[1], limit, radius);
			update = true;
		}
		if (save == 8 && panel == 7)
			m_Study.ExportGrid(now);
		if (!update && !m_bDirty && panel != 6 && !save && m_bOpen == m_Study.Link.Open)
			return;
		if (panel == 4 && update)
			m_Study.SweepBand(m_Path);

		m_bValid = true;
		m_bDirty = false;
		m_fMHz = mhz;
		m_iBudget = budget;
		m_iModel = model;
		m_bOpen = m_Study.Link.Open;
		Present();
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(int mode)
	{
		if (mode == 2)
			return;
		if (mode == GRAY_RayPlot.TRACE && GRAY_RayPlot.RayPanel(m_iPanel))
			return;
		if (mode == GRAY_RayPlot.TRACE)
			mode = 1;
		int color = GRAY_RadioPlot.CLOSED;
		if (m_bOpen)
			color = GRAY_RadioPlot.OPEN;
		vector points[4];
		points[0] = m_Path.Source;
		points[1] = m_Path.Listener;
		Shape.CreateLines(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, points, 2, 2);
		Marker(points[0], color);
		if (mode == 1)
			return;

		bool site = m_Study.Link.Model == 5 && m_Path.UseSite;
		int first = m_Path.Primary;
		int second = m_Path.Secondary;
		if (site)
		{
			first = m_Path.Crest;
			second = 0;
			if (!first || (mode == 0 && m_Path.SiteRatio() >= GRAY_RadioPath.CLEAR_F1))
				return;
		}
		else if (mode == 0 && m_Path.Single <= 0)
			return;
		if (mode == 3)
		{
			first = m_Path.TxHorizon;
			second = m_Path.RxHorizon;
			if (site)
			{
				first = m_Path.SiteTxHorizon;
				second = m_Path.SiteRxHorizon;
			}
			if (first == m_Path.Segments)
				return;
		}
		if (site && mode != 3)
			points[1] = m_Path.ClosestPoint();
		else
			points[1] = m_Path.Point(first);
		Marker(points[1], GRAY_RadioPlot.GOLD);
		int count = 2;
		if (second && second != first)
		{
			points[2] = m_Path.Point(second);
			Marker(points[2], GRAY_RadioPlot.BLUE);
			if (second < first)
			{
				vector swap = points[1];
				points[1] = points[2];
				points[2] = swap;
			}
			count++;
		}
		points[count] = m_Path.Listener;
		Shape.CreateLines(GRAY_RadioPlot.GOLD, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, points, count + 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Marker(vector point, int color)
	{
		float radius = Math.Clamp(vector.Distance(point, m_Path.Listener) * 0.004, 0.25, 6.0);
		Shape.CreateSphere(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER | ShapeFlags.WIREFRAME, point, radius);
	}
}
#endif

#ifdef ENABLE_DIAG
// Only a listener who opens the diagnostic display owns a canvas.
// See RADIO-PROPAGATION.md#signal-readout.
class GRAY_RadioReadout
{
	static const float TOP = 68;
	protected static const float WIDTH = 520;
	protected static const float LINE = 20;
	protected static const string SPARE = "More than the radio needs";
	protected static const float HOLD_MS = 4000;
	protected static const int WHITE = 0xFFF3F5F4;
	protected static const int MUTED = 0xFFB5C2CA;
	protected static const int GREEN = 0xFF61E5B0;
	protected static const int YELLOW = 0xFFFFCC5C;
	protected static const int RED = 0xFFFF8274;
	protected static const int BACK = 0xE6090D11;
	protected static const int TRACK = 0xFF2A363F;

	// What is on screen, for automated checks.
	string Summary;
	protected Widget m_Root;
	protected CanvasWidget m_Canvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected float m_fNext;
	protected bool m_bFailed;
	protected bool m_bWaiting;
	protected int m_iTxKHz;
	protected bool m_bTxFull;
	// The current or last call.
	protected float m_fHeard = -1000000;
	protected int m_iSender;
	protected int m_iKHz;
	protected float m_fNative;
	protected bool m_bMeasured;
	protected float m_fMeasured;
	protected float m_fQuality;
	protected float m_fDbm;
	protected int m_iMeshHops;
	protected string m_sWord;
	protected string m_sInput;
	protected string m_sRecovery;
	protected int m_iColor;
	// What helps and hurts the call. Each step in dB, and in quality where that is linear.
	ref array<string> Causes = {};
	ref array<float> Steps = {};
	ref array<string> Marks = {};
	protected ref GRAY_LinkReport m_Reception;
	protected float m_fStrike;
	protected float m_fStrikeUntil;

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_Root)
			m_Root.RemoveFromHierarchy();
		m_Root = null;
		m_Canvas = null;
		m_aCommands.Clear();
		m_fNext = 0;
		m_bWaiting = false;
		m_iTxKHz = 0;
		Summary = "";
	}

	//------------------------------------------------------------------------------------------------
	// Every delivered packet, including when the simulation is off.
	void Hear(int sender, int khz, float stock, float now)
	{
		if (now - m_fHeard > 150 || sender != m_iSender || khz != m_iKHz)
		{
			m_bMeasured = false;
			m_iMeshHops = 0;
		}
		m_fHeard = now;
		m_iSender = sender;
		m_iKHz = khz;
		m_fNative = stock;
	}

	//------------------------------------------------------------------------------------------------
	// The steps describe the default FM sound and are chosen by judgment.
	static string Word(float quality, bool open, out int color)
	{
		if (!open)
		{
			color = RED;
			return "NO SIGNAL";
		}
		color = GREEN;
		if (quality >= 0.7)
			return "CLEAR";
		if (quality >= 0.45)
			return "GOOD";
		color = YELLOW;
		if (quality >= 0.2)
			return "NOISY";
		color = RED;
		return "BARELY";
	}

	//------------------------------------------------------------------------------------------------
	void Update(GRAY_RadioField field, bool simulated, float now, GRAY_RadioDuplex duplex = null)
	{
		if (m_bFailed)
			return;
		bool live = now - m_fHeard < 150;
		// Keep brief strikes from each receiver update until the next draw.
		GRAY_FieldLink heard;
		if (live && field)
			heard = field.Heard();
		if (heard)
			Strike(heard, now);
		if (now < m_fNext && now > m_fNext - 1000)
			return;
		m_fNext = now + 200;
		if (heard)
		{
			m_bMeasured = true;
			m_fMeasured = now;
			m_iSender = heard.Sender;
			m_iKHz = heard.KHz;
			m_fQuality = field.Response.Input;
			m_fDbm = heard.SignalDbm();
			m_sWord = Word(m_fQuality, field.Response.Open, m_iColor);
			m_Reception = heard.Reception;
			m_sInput = string.Empty;
			GRAY_RepeatedSignal input = heard.Repeated;
			if (input)
			{
				m_sInput = string.Format("%1 MHz    %2 dBm    %3 dB gate", (input.InputKHz * 0.001).ToString(-1, 3), input.InputDbm.ToString(-1, 1), Signed(input.InputMargin, 1));
				m_sRecovery = Math.Round(input.InputQuality() * 100).ToString() + "% before second hop";
				if (input.InputLead < GRAY_LinkReport.ALONE)
					m_sRecovery += "    C/I " + Signed(input.InputLead, 1) + " dB";
			}
			m_iMeshHops = 0;
			if (heard.Mesh && heard.Route)
			{
				m_iMeshHops = heard.Route.Hops;
				m_Reception = null;
				m_fStrikeUntil = 0;
				if (field.Response.Open && m_fQuality < 0.45)
					m_sWord = "MARGINAL";
			}
			else if (m_Reception.Foreign && !field.Response.Open && heard.Quality(field.Response.Digital) > 0)
				m_sWord = "DROWNED OUT";
			Explain(heard, m_fQuality, field.Response.Digital, field.Tracking);
			if (now < m_fStrikeUntil)
				Add("Lightning crackle, brief", 0, Math.Round(m_fStrike * 100).ToString() + "%");
		}
		// A call that lost its path must not keep showing the last numbers as live.
		else if (live && Math.AbsFloat(now - m_fMeasured) > 500)
			m_bMeasured = false;
		Draw(field, heard, simulated, live, now, duplex);
	}

	//------------------------------------------------------------------------------------------------
	protected void Strike(GRAY_FieldLink row, float now)
	{
		float hit = row.PulseStrength();
		if (hit <= 0)
			return;
		if (now >= m_fStrikeUntil || now < m_fStrikeUntil - 2000)
			m_fStrike = 0;
		m_fStrike = Math.Max(m_fStrike, hit);
		m_fStrikeUntil = now + 1500;
	}

	//------------------------------------------------------------------------------------------------
	protected void Add(string cause, float db, string mark)
	{
		Causes.Insert(cause);
		Steps.Insert(db);
		Marks.Insert(mark);
	}

	//------------------------------------------------------------------------------------------------
	protected static string Signed(float value, int decimals)
	{
		string text = value.ToString(-1, decimals);
		if (text.ToFloat() == 0)
			return "0";
		if (value > 0)
			return "+" + text;
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// Tiny steps join the remainder.
	protected void Step(string cause, float db, bool digital, bool always = false)
	{
		if (!always && Math.AbsFloat(db) < 0.35)
			return;
		Add(cause, db, "");
	}

	//------------------------------------------------------------------------------------------------
	// Walks from the weakest signal this receiver hears perfectly to the one received. The steps
	// in dB add up whichever terrain model is in use. Share the steady loss by size,
	// then measure interference and flutter separately with the actual FM receiver.
	void Explain(GRAY_FieldLink row, float final, bool digital, bool tracking = false)
	{
		Causes.Clear();
		Steps.Clear();
		Marks.Clear();
		if (row.Mesh)
		{
			if (!row.Route)
				return;
			Add("Network width", 0, GRAY_MPU5Plan.AddressWidth(row.KHz).ToString() + " MHz");
			Add("Wireless hops", 0, row.Route.Hops.ToString());
			string reserve = row.Route.Margin.ToString(-1, 1) + " dB";
			if (row.Route.Margin >= 20)
				reserve = "20+ dB";
			Add("Weakest hop above sensitivity", 0, reserve);
			return;
		}
		GRAY_RadioPath path = row.Path;
		GRAY_RadioRealism real = row.Real;
		// Explain distance against the original standing 1 W pair. This
		// reference changes only the split between the two displayed steps.
		float open = GRAY_RadioPath.FlatGround(row.TunedMHz, path.Distance, 1.5, 1.5);
		float perfect = row.Base + GRAY_RadioHardware.CleanAt(row.RxModel);
		float range = 30 - perfect - path.Free - (open + GRAY_RadioHardware.PAIR_LOSS);
		string far = " (" + Math.Round(row.Separation).ToString() + " m)";
		if (range > 0)
			Step("Close range" + far, range, digital, true);
		else
			Step("Distance" + far, range, digital, true);
		Step("Radio power (" + GRAY_RadioKit.PowerLabel(row.PowerMW) + ")", GRAY_RadioHardware.PowerDbm(row.PowerMW) - 30, digital);
		Step("Antennas on both radios", row.Antennas + GRAY_RadioHardware.PAIR_LOSS, digital);
		if ((row.TxFit < 0) != (row.RxFit < 0))
			Step("Crossed polarization", -row.ElevationLoss, digital);
		else
			Step("Vertical antenna pattern", -row.ElevationLoss, digital);
		float hills = row.TerrainLoss;
		float height = open - row.ExcessLoss;
		if (path.UseSite)
		{
			// A smooth path has a small edge loss that the ground term already gives back.
			float edge = row.TerrainLoss - (path.SiteGround - row.ExcessLoss) - path.Woods - path.Town - path.Submerged;
			float smooth = Math.Min(edge, path.SmoothKnife);
			hills = edge - smooth;
			height = open - path.SiteGround - path.WaterGain - smooth;
		}
		Step("Hills in the way", -hills, digital);
		Step("Antenna height and ground", height, digital);
		if (path.UseSite)
		{
			Step("Trees", -path.Woods, digital);
			Step("Town buildings", -path.Town, digital);
			Step("Open water", path.WaterGain, digital);
			Step("Antenna under water", -path.Submerged, digital);
		}
		Step("Indoors or under cover", -row.BuildingLoss, digital);
		if (GRAY_RadioSky.Weather)
			Step("Wet ground and leaves", real.Air, digital);
		if (GRAY_RadioRealism.Noises)
		{
			if (real.Noise > 0)
				Step("Town radio noise", -real.Noise, digital);
			else
				Step("Quiet countryside", -real.Noise, digital);
		}
		if (GRAY_RadioSky.Storms)
			Step("Rain static", -real.Static, digital);
		int flutter = -1;
		if (GRAY_RadioRealism.Fading && Math.AbsFloat(real.Fade) >= 0.05)
		{
			flutter = Steps.Count();
			Add("Signal flutter", real.Fade, "");
		}
		if (GRAY_RadioRealism.Bounces)
			Step("Mountain bounce", real.Bounce, digital);
		if (GRAY_RadioRealism.GroundReflection())
			Step("Ground reflection", real.Lobe, digital);
		float dbm = row.ReceivedDbm + real.Total;
		float rest = dbm - perfect;
		foreach (float step : Steps)
			rest -= step;
		Step("Small effects together", rest, digital);
		if (digital)
			return;
		float carrier = dbm - row.Base;
		if (flutter >= 0)
			carrier -= real.Fade;
		float gate = row.OpenAt();
		float alone = GRAY_FieldLink.Recover(carrier, row.TxModel, row.RxModel, GRAY_LinkReport.ALONE, null, tracking, gate);
		float hurt = 0;
		foreach (int index, float loss : Steps)
		{
			if (index != flutter)
				hurt += Math.Max(0, -loss);
		}
		if (hurt > 0 && alone < 0.995)
		{
			for (int i = 0; i < Steps.Count(); i++)
			{
				if (i != flutter && Steps[i] < 0)
					Marks[i] = Signed((1 - alone) * Steps[i] / hurt, 2);
			}
		}
		float over = dbm - row.Squelch();
		float band;
		if (tracking)
			band = GRAY_RadioHardware.SquelchBand(row.RxModel);
		if (over < -band)
			Add("Below squelch by " + (-over - band).ToString(-1, 1) + " dB", 0, "");
		else if (over < 0)
			Add("Holding weak carrier", 0, (over + band).ToString(-1, 1) + " dB left");
		else if (dbm > perfect + 1)
			Add(SPARE, dbm - perfect, "");
		// Same caller and competing signal, with just the ripple removed.
		float steady = alone;
		if (row.Reception.CarrierInterference < GRAY_LinkReport.ALONE)
		{
			// Removing the wanted fade changes both C/N and C/I by the same dB.
			float separation = row.Reception.CarrierInterference;
			if (flutter >= 0)
				separation -= real.Fade;
			steady = GRAY_FieldLink.Recover(carrier, row.TxModel, row.RxModel, separation, null, tracking, gate);
		}
		float withoutRelay = final;
		if (row.Repeated)
		{
			withoutRelay = GRAY_FieldLink.Recover(dbm - row.Base, row.TxModel, row.RxModel, row.Reception.CarrierInterference, null, tracking, gate);
			float firstHop = final - withoutRelay;
			if (firstHop < -0.005)
				Add("Noise already on input", 0, Signed(firstHop, 2));
		}
		if (flutter >= 0)
			Marks[flutter] = Signed(withoutRelay - steady, 2);
		float clash = steady - alone;
		if (clash < -0.005)
		{
			string who = "Someone talking over it";
			if (row.Reception.Foreign)
				who = "Another radio over it";
			Add(who, 0, Signed(clash, 2));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool Begin()
	{
		m_aCommands.Clear();
		if (m_Canvas)
			return true;
		m_Root = GetGame().GetWorkspace().CreateWidgets("{BA216D83093A1140}UI/layouts/RadioProfile.layout");
		if (m_Root)
			m_Canvas = CanvasWidget.Cast(m_Root.FindAnyWidget("Profile"));
		if (!m_Canvas)
		{
			Close();
			m_bFailed = true;
			GRAY_VoiceLog.Warn("readout.layout", "Signal readout is unavailable because its layout did not load.");
			return false;
		}
		FrameSlot.SetPosY(m_Canvas, TOP);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(GRAY_RadioField field, GRAY_FieldLink heard, bool simulated, bool live, float now, GRAY_RadioDuplex duplex)
	{
		// The canvas retains its commands. Rebuild a stationary banner
		// only when the visible state changes or the widget is replaced.
		bool transmitting = !live && duplex && duplex.Transmitting && duplex.Key;
		bool waiting = !transmitting && now - m_fHeard > HOLD_MS;
		int tx;
		if (transmitting)
		{
			tx = duplex.Key.GetFrequency();
			if (m_Canvas && tx > 0 && m_iTxKHz == tx && m_bTxFull == duplex.Full)
				return;
		}
		else if (m_Canvas && m_bWaiting && waiting)
			return;

		if (!Begin())
			return;
		m_bWaiting = waiting;
		m_iTxKHz = tx;
		if (transmitting)
		{
			m_bTxFull = duplex.Full;
			string policy = "Half duplex    Same set muted";
			if (duplex.Full)
				policy = "Full duplex    RX allowed";
			Summary = string.Format("TX    %1 MHz    %2", (tx * 0.001).ToString(-1, 3), policy);
			if (GRAY_MeshReceiver.Routed(duplex.Key, tx))
				Summary = string.Format("MPU5 TX    TG %1    %2 MHz    %3 MHz wide", GRAY_MPU5Plan.Channel(tx), GRAY_MPU5Plan.AddressCentre(tx), GRAY_MPU5Plan.AddressWidth(tx));
			Box(0, 0, WIDTH, 34, BACK);
			Text(16, 8, Summary, WHITE, 17);
			m_Canvas.SetDrawCommands(m_aCommands);
			return;
		}
		if (waiting)
		{
			Summary = "Waiting";
			Box(0, 0, WIDTH, 34, BACK);
			Text(16, 8, "RADIO SIGNAL    waiting for a call", MUTED, 17);
			m_Canvas.SetDrawCommands(m_aCommands);
			return;
		}
		string value = "--";
		string word = "MEASURING";
		int color = MUTED;
		float bar = 0;
		string power = "";
		if (!simulated)
		{
			// Only the game's own fade is acting on the voice.
			value = m_fNative.ToString(-1, 2);
			word = "SIMULATION OFF";
			bar = m_fNative;
#ifdef ENABLE_DIAG
			if (GRAY_RadioDiagnostics.Listening())
				word = "LISTENING TEST IS ON";
#endif
		}
		else if (m_bMeasured)
		{
			value = m_fQuality.ToString(-1, 2);
			word = m_sWord;
			color = m_iColor;
			bar = m_fQuality;
			power = Math.Round(m_fDbm).ToString() + " dBm";
			if (m_iMeshHops > 1)
				power = "MESH";
			else if (m_iMeshHops == 1)
				power = "DIRECT";
		}
		if (!live)
			color = MUTED;
		array<string> others = {};
		if (live && field)
		{
			foreach (GRAY_FieldLink row : field.Links)
			{
				if (others.Count() >= 2)
					break;
				if (row == heard || now - row.Last >= GRAY_RadioField.ROUTE_MS || (!heard && row.Sender == m_iSender))
					continue;
				string line = Name(row.Sender);
				if (row.Mesh && row.Ready && row.Route)
					line += string.Format("    TG %1    hops %2", GRAY_MPU5Plan.Channel(row.KHz), row.Route.Hops);
				else if (row.Ready)
					line += "    " + row.Quality(row.DigitalVoice(field.Response.Digital)).ToString(-1, 2)
						+ "    " + Math.Round(row.SignalDbm()).ToString() + " dBm";
				else
					line += "    measuring";
				others.Insert("Also sending:  " + line);
			}
		}
		int lines;
		if (simulated && m_bMeasured)
			lines = Causes.Count();
		array<string> facts = {};
		if (simulated && m_bMeasured && m_Reception)
		{
			if (!m_sInput.IsEmpty())
			{
				facts.Insert("Relay input");
				facts.Insert(m_sInput);
				facts.Insert("Recovered audio");
				facts.Insert(m_sRecovery);
			}
			facts.Insert("Signal over noise");
			facts.Insert(Math.Round(m_Reception.Margin).ToString() + " dB");
			facts.Insert("Fading");
			facts.Insert(m_Reception.Fading());
			facts.Insert("Interference");
			facts.Insert(m_Reception.Interference());
		}
		float list = 84;
		if (!facts.IsEmpty())
			list += 10 * facts.Count() + 8;
		float below = list + LINE * lines;
		if (lines)
			below += 6;
		Box(0, 0, WIDTH, below + 4 + 22 * others.Count(), BACK);
		Text(16, 6, value, color, 46, 1);
		Text(126, 10, word, color, 24, 1);
		string who = Name(m_iSender) + "    " + (m_iKHz * 0.001).ToString(-1, 1) + " MHz";
		if (m_iMeshHops)
			who = string.Format("%1    TG %2    %3 MHz", Name(m_iSender), GRAY_MPU5Plan.Channel(m_iKHz), GRAY_MPU5Plan.AddressCentre(m_iKHz));
		if (!live)
			who = "Last call:  " + who;
		Text(126, 40, who, WHITE, 16);
		if (!power.IsEmpty())
			Text(410, 13, power, MUTED, 19);
		Box(16, 68, WIDTH - 32, 8, TRACK);
		if (bar > 0)
			Box(16, 68, (WIDTH - 32) * Math.Clamp(bar, 0, 1), 8, color);
		string causes;
		for (int f = 0; f < facts.Count(); f += 2)
		{
			Text(16, 84 + 10 * f, facts[f], MUTED, 16);
			Text(190, 84 + 10 * f, facts[f + 1], WHITE, 16);
			causes += " | " + facts[f] + ": " + facts[f + 1];
		}
		for (int i = 0; i < lines; i++)
		{
			float y = list + LINE * i;
			int tone = MUTED;
			// Spare strength is not harm.
			bool spare = Causes[i] == SPARE;
			if (live && !spare && (Steps[i] < 0 || Marks[i].StartsWith("-")))
				tone = RED;
			else if (live && Steps[i] > 0)
				tone = GREEN;
			Text(16, y, Causes[i], WHITE, 16);
			Text(350, y, Marks[i], tone, 16, 1);
			string db;
			if (Steps[i] != 0)
				db = Signed(Steps[i], 1) + " dB";
			Text(420, y, db, MUTED, 16);
			causes += " | " + Causes[i] + " " + Marks[i] + " " + db;
		}
		foreach (int index, string other : others)
			Text(16, below + 22 * index, other, MUTED, 16);
		m_Canvas.SetDrawCommands(m_aCommands);
		Summary = value + " | " + word + " | " + power + " | " + who + " | others " + others.Count() + causes;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Name(int sender)
	{
		string name = GetGame().GetPlayerManager().GetPlayerName(sender);
		if (name.IsEmpty())
			return "Player " + sender;
		if (name.Length() > 24)
			return name.Substring(0, 24);
		return name;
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
	protected void Text(float x, float y, string label, int color, float size, int font = 0)
	{
		TextDrawCommand item = new TextDrawCommand();
		item.m_Position = Vector(x, y, 0);
		item.m_sText = label;
		item.m_iFontPropertiesId = font;
		item.m_fSize = size;
		item.m_iColor = color;
		m_aCommands.Insert(item);
	}
}
#endif

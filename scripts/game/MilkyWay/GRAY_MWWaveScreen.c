//! ATAK radio controls, connected Wave Relay node, and the BFT roster.
//! The rows here share the handset's native drag, hit and scroll paths.
class GRAY_MWWaveScreen : GRAY_MWTeamScreen
{
	protected const int LINKED = 0xFF78E2AB;

	//------------------------------------------------------------------------------------------------
	protected void WaveButton(int key, string label, float x, float y, float w, bool active = false)
	{
		Button(GRAY_EMWAction.WAVE, label, x, y, w, key, active);
	}

	//------------------------------------------------------------------------------------------------
	protected void RadioControls()
	{
		GRAY_MWWave wave = m_Talk.Wave;
		if (wave.Page == GRAY_EMWWavePage.CONFIRM)
		{
			WireConfirm(wave);
			return;
		}
		if (!wave.Radio || !wave.Available || wave.Draft.Count() != 6 || wave.Page == GRAY_EMWWavePage.RADIOS)
		{
			Radios(wave);
			return;
		}
		if (wave.Page == GRAY_EMWWavePage.STATUS)
			NodeStatus(wave);
		else if (wave.Page == GRAY_EMWWavePage.NETWORK)
			Mesh(wave);
		else
			AudioChannels(wave);
		if (wave.Page != GRAY_EMWWavePage.STATUS || wave.Dirty)
			Footer(wave);
	}

	//------------------------------------------------------------------------------------------------
	protected void WireConfirm(GRAY_MWWave wave)
	{
		Top("Wave Relay");
		string title = "Disconnect MPU5?";
		string detail = "Use the faction network";
		string verb = "Disconnect";
		if (wave.Intent() == GRAY_EMWWire.ATTACH)
		{
			title = "Connect EUD cable?";
			detail = wave.Choice();
			verb = "Connect";
		}
		else if (wave.Intent() == GRAY_EMWWire.PROGRAM)
		{
			title = "Change network?";
			detail = WaveFrequency(wave.Draft);
			verb = "Apply";
		}
		else if (wave.Intent() < 0)
		{
			title = "Discard changes?";
			detail = "Return to the current program";
			verb = "Discard";
		}
		Dot(360, 403, 69, BAR);
		Mast(360, 403, BLUE);
		Center(title, 360, 584, 52, WHITE, true, 670);
		Center(detail, 360, 680, 43, CYAN, true, 650);
		Column(1, 694, 1458);
		if (wave.Intent() >= 0)
		{
			Center("Switching clears this session's", 360, 837, 37, DIM);
			Center("chat, tracks and shared data.", 360, 895, 37, DIM);
		}
		if (wave.Busy())
			Center("Waiting for radio", 360, 1310, 38, GOLD, true);
		else
		{
			WaveButton(GRAY_EMWWaveKey.KEEP, "Cancel", 30, 1269, 300);
			WaveButton(GRAY_EMWWaveKey.APPLY, verb, 350, 1269, 340, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string WaveFrequency(array<int> values)
	{
		if (!values || values.Count() != 6)
			return "Unavailable";
		return string.Format("%1 / %2 MHz", GRAY_MPU5Plan.Centre(values[0]), GRAY_MPU5Plan.Bandwidth(values[1]));
	}

	//------------------------------------------------------------------------------------------------
	protected string Watts(int i)
	{
		array<string> ratings = {"250 mW", "1 W", "4 W"};
		return ratings[i];
	}

	//------------------------------------------------------------------------------------------------
	protected int SignalColor(GRAY_MWWave wave)
	{
		if (!wave.Network)
			return DIM;
		if (wave.Live() && m_Talk.Self)
			return LINKED;
		return GOLD;
	}

	//------------------------------------------------------------------------------------------------
	protected void Radios(GRAY_MWWave wave)
	{
		float shift = BeginList(GRAY_EMWList.RADIOS, 702, 735 + 171 * wave.Units.Count());
		if (wave.Units.IsEmpty())
			Center("No MPU5 found", 360, 887, 44, WHITE, true);
		foreach (int i, GRAY_MPU5Component item : wave.Units)
		{
			float y = 799 + 171 * i - shift;
			if (!InList(y, 90) || !item)
				continue;
			bool active = item == wave.Radio && wave.Available;
			int tint = DIM;
			if (active)
				tint = SignalColor(wave);
			string state = "Off";
			if (item.Powered())
				state = WaveFrequency(item.Settings());
			Label((i + 1).ToString(2), 37, y, 36, tint, true);
			Label(item.NodeName(), 118, y - 31, 44, WHITE, true, 0, 445);
			Label(state, 119, y + 34, 34, DIM, false, 0, 495);
			if (active)
				Dot(567, y, 13, tint);
			Stroke({621, y - 15, 637, y, 621, y + 15}, 5, BLUE);
			Bar(35, y + 84, 663, y + 84, 2, LINE);
			Zone(GRAY_EMWAction.WAVE, 12, y - 81, 654, 162, GRAY_EMWWaveKey.DEVICE + i);
		}
		EndList();
		Box(0, 210, 720, 492, INK);
		Top("Radio Controls");
		Mast(78, 323, SignalColor(wave));
		Label("Wave Relay", 146, 302, 45, WHITE, true);
		Label(wave.State(), 146, 363, 34, SignalColor(wave));
		Toggle(616, 331, wave.Network != 0);
		Zone(GRAY_EMWAction.WAVE, 8, 224, 704, 202, GRAY_EMWWaveKey.SWITCH);
		Box(27, 453, 666, 94, PANEL, 18);
		Label("Data path", 52, 500, 34, DIM);
		Label(wave.Transport(), 666, 500, 36, WHITE, true, 1, 374);
		Label("EUD CABLE", 38, 625, 32, BLUE, true);
		WaveButton(GRAY_EMWWaveKey.SCAN, "Refresh", 446, 582, 235);
		Box(32, 697, 654, 2, LINE);
	}

	//------------------------------------------------------------------------------------------------
	protected void FieldValue(string key, string value, float y, int tint = WHITE)
	{
		Label(key, 41, y, 35, DIM);
		Label(value, 667, y, 38, tint, true, 1, 379);
	}

	//------------------------------------------------------------------------------------------------
	protected void NodeStatus(GRAY_MWWave wave)
	{
		Top("Wave Relay");
		int tint = SignalColor(wave);
		Box(24, 247, 672, 186, PANEL, 22);
		Mast(92, 338, tint);
		Label(wave.Names[0], 164, 307, 45, WHITE, true, 0, 480);
		Label(wave.State(), 164, 373, 36, tint);
		if (wave.Live())
		{
			Stroke({635, 322, 651, 338, 635, 354}, 5, BLUE);
			Zone(GRAY_EMWAction.WAVE, 24, 246, 672, 187, GRAY_EMWWaveKey.NAME);
		}
		if (!wave.Live())
		{
			FieldValue("Power", "OFF", 557, GOLD);
			FieldValue("Network", WaveFrequency(wave.Draft), 675, DIM);
			Column(1, 768, 1358);
			WaveButton(GRAY_EMWWaveKey.SWITCH, "Disconnect", 153, 1015, 414);
			return;
		}
		string peers = "Offline";
		if (m_Talk.Self)
			peers = string.Format("%1 direct   /   %2 total", wave.Direct, m_Talk.OnlineCount());
		FieldValue("Neighbors", peers, 517, tint);
		string position = "Off";
		if (m_OS.m_Map.m_bLocated)
			position = GRAY_MWMap.Grid(m_OS.m_Map.m_vFix);
		FieldValue("GPS", position, 622);
		Column(1, 683, 1247, 77, 504);
		Bar(39, 687, 680, 687, 2, LINE);
		FieldValue("PTT A", wave.Names[1], 743, BLUE);
		FieldValue("PTT B", wave.Names[2], 838, BLUE);
		FieldValue("Earpiece", wave.Draft[5].ToString() + " / 8", 931);
		Bar(39, 992, 680, 992, 2, LINE);
		Row(GRAY_EMWAction.WAVE, "Network", 1052, GRAY_EMWWaveKey.NETWORK, GRAY_MPU5Plan.Centre(wave.Draft[0]).ToString() + " MHz");
		Row(GRAY_EMWAction.WAVE, "Audio channels", 1177, GRAY_EMWWaveKey.AUDIO);
		if (!wave.Dirty)
		{
			Column(1, 1280, 1430, 529, 687);
			TakButton(GRAY_EMWTakCommand.BFT, "Blue Force Tracker", 45, 1308, 630);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Mesh(GRAY_MWWave wave)
	{
		Column(0, 68, 824);
		Top("Network");
		array<int> values = wave.Draft;
		Label("CENTER FREQUENCY", 36, 289, 31, BLUE, true);
		Label("MHz", 681, 289, 33, DIM, true, 1);
		for (int i; i < 8; i++)
		{
			int row = i / 4;
			int column = i % 4;
			WaveButton(GRAY_EMWWaveKey.NET + i, GRAY_MPU5Plan.Centre(i + 1).ToString(), 29 + column * 169, 354 + row * 119, 154, values[0] == i + 1);
		}
		Label("CHANNEL WIDTH", 36, 655, 31, BLUE, true);
		for (int i; i < 3; i++)
		{
			float x = 30 + 225 * i;
			WaveButton(GRAY_EMWWaveKey.WIDTH + i, GRAY_MPU5Plan.Bandwidth(i).ToString() + " MHz", x, 712, 210, values[1] == i);
		}
		Column(1, 842, 1238, 87, 484);
		Label("TRANSMIT POWER", 36, 904, 31, BLUE, true);
		for (int i; i < 3; i++)
			WaveButton(GRAY_EMWWaveKey.OUTPUT + i, Watts(i), 30 + 225 * i, 965, 210, values[2] == i);
		Bar(37, 1123, 681, 1123, 2, LINE);
		FieldValue("Current network", WaveFrequency(wave.Radio.Settings()), 1185);
	}

	//------------------------------------------------------------------------------------------------
	protected void GroupsGrid(GRAY_MWWave wave, int k, float y)
	{
		bool first = k == 1;
		string title = "PTT  B";
		int base = GRAY_EMWWaveKey.CHANNEL_B;
		int key = GRAY_EMWWaveKey.LABEL_B;
		if (first)
		{
			title = "PTT  A";
			base = GRAY_EMWWaveKey.CHANNEL_A;
			key = GRAY_EMWWaveKey.LABEL_A;
		}
		Label(title, 32, y, 36, BLUE, true);
		Label(wave.Names[k], 606, y, 38, WHITE, true, 1, 390);
		Stroke({644, y - 14, 658, y, 644, y + 14}, 4, BLUE);
		Zone(GRAY_EMWAction.WAVE, 20, y - 58, 674, 112, key);
		for (int i; i < GRAY_MPU5Plan.CHANNELS; i++)
		{
			int row = i / 8;
			int column = i % 8;
			WaveButton(base + i, (i + 1).ToString(), 25 + 85 * column, y + 62 + 112 * row, 76, wave.Draft[2 + k] == i + 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AudioChannels(GRAY_MWWave wave)
	{
		Column(0, 68, 604, 72, 499);
		Top("Audio channels");
		GroupsGrid(wave, 1, 290);
		Bar(34, 598, 676, 598, 2, LINE);
		Column(1, 448, 984, 72, 499);
		GroupsGrid(wave, 2, 670);
		Bar(34, 976, 676, 976, 2, LINE);
		Column(0, 996, 1216, 513, 704);
		Label("EARPIECE", 32, 1043, 32, BLUE, true);
		Label("Volume", 684, 1043, 32, DIM, false, 1);
		for (int i; i < 8; i++)
			WaveButton(GRAY_EMWWaveKey.VOLUME + i, (i + 1).ToString(), 25 + 85 * i, 1107, 76, wave.Draft[5] == i + 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Footer(GRAY_MWWave wave)
	{
		Column(1, 1248, 1458, 510, 704);
		Box(0, 1248, 720, 210, PANEL);
		if (wave.Busy())
		{
			Center("Waiting for radio", 360, 1341, 39, GOLD, true);
			return;
		}
		if (wave.Conflict || !wave.Live())
		{
			Center("Radio changed", 220, 1348, 36, GOLD, true);
			WaveButton(GRAY_EMWWaveKey.REVERT, "Reload", 424, 1304, 263, true);
			return;
		}
		if (!wave.Dirty)
		{
			Center("Current program", 224, 1348, 36, DIM);
			TakButton(GRAY_EMWTakCommand.BACK, "Done", 432, 1304, 253);
			return;
		}
		WaveButton(GRAY_EMWWaveKey.REVERT, "Revert", 28, 1304, 264);
		WaveButton(GRAY_EMWWaveKey.SAVE, "Apply changes", 310, 1304, 381, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void BlueForce()
	{
		int now = GRAY_MWTak.Now();
		array<GRAY_MWContact> fixes = {};
		int live;
		foreach (int id, GRAY_MWContact peer : m_Talk.Peers)
		{
			if (!peer.Located(now))
				continue;
			if (peer.Online(now))
				fixes.InsertAt(peer, live++);
			else
				fixes.Insert(peer);
		}
		GRAY_MWMap chart = m_OS.m_Map;
		float shift = BeginList(GRAY_EMWList.BFT, 692, 707 + 165 * fixes.Count());
		if (fixes.IsEmpty())
		{
			FriendIcon(360, 938, BLUE);
			Center("No friendly fixes", 360, 1050, 45, WHITE, true);
		}
		foreach (int i, GRAY_MWContact contact : fixes)
		{
			float y = 775 + i * 165 - shift;
			if (!InList(y, 87))
				continue;
			Dot(69, y, 36, contact.Tint(now));
			Arrow(69, y, contact.Heading, 24, INK);
			Label(contact.Name, 134, y - 32, 41, WHITE, true, 0, 372);
			string details = GRAY_MWMap.Grid(contact.Position);
			if (chart.m_bLocated)
				details = GRAY_MWMap.Distance(vector.DistanceXZ(chart.m_vFix, contact.Position)) + "   " + GRAY_MWMap.Degrees(GRAY_MWMap.Bearing(chart.m_vFix, contact.Position));
			Label(details, 134, y + 35, 34, DIM, false, 0, 330);
			int age = (now - contact.Seen) / 1000;
			Label(age.ToString() + " s", 655, y - 32, 33, contact.Tint(now), true, 1);
			string note = "Live";
			if (!contact.Online(now))
				note = "Stale";
			else if (contact.Alert(now))
				note = "Alert";
			else if (contact.Hidden)
				note = "Hidden";
			Label(note, 656, y + 35, 32, DIM, false, 1, 165);
			Box(31, y + 80, 633, 2, LINE);
			Zone(GRAY_EMWAction.CONTACT, 13, y - 80, 650, 160, contact.Key);
		}
		EndList();
		Box(0, 209, 720, 483, INK);
		Top("Blue Force Tracker");
		Label(m_Talk.Wave.Transport(), 39, 289, 40, WHITE, true, 0, 408);
		Label(m_Talk.Status, 677, 289, 35, BLUE, false, 1, 240);
		Row(GRAY_EMWAction.TAK, "Show on map", 406, GRAY_EMWTakCommand.SHOW_BFT, "", chart.Visible(GRAY_MWMap.L_TRACKS));
		TakButton(GRAY_EMWTakCommand.CONTACTS, "Contacts", 31, 503, 280);
		TakButton(GRAY_EMWTakCommand.RADIO, "Radio Controls", 325, 503, 366);
		Label("FRIENDLY FIXES", 36, 648, 30, BLUE, true);
		Label(string.Format("%1 live    %2 stale", live, fixes.Count() - live), 668, 648, 31, DIM, false, 1);
		Box(34, 690, 634, 2, LINE);
	}
}

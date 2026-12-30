//! The phone edits a local draft. The radio is the authority for every
//! applied setting, including names, the selected channels and the knob.
enum GRAY_EMWWavePage
{
	RADIOS, STATUS, NETWORK, AUDIO, CONFIRM
}

enum GRAY_EMWWaveKey
{
	START, END, SCAN, SWITCH, STATUS, NETWORK, AUDIO, SAVE, REVERT, APPLY, KEEP, DISCARD, NAME, LABEL_A, LABEL_B,
	NET = 20, WIDTH = 30, OUTPUT = 40, VOLUME = 50, CHANNEL_A = 60, CHANNEL_B = 80, DEVICE = 100
}

class GRAY_MWWave
{
	GRAY_MWComms Client;
	GRAY_EMWWavePage Page;
	ref array<GRAY_MPU5Component> Units = {};
	ref array<int> Draft = {};
	ref array<string> Names = {};
	ref array<string> Aliases = {};
	GRAY_MPU5Component Radio;
	int Direct;
	int Reachable;
	int LastTopology;
	int Editing;
	int Network;
	bool Pending;
	bool Dirty;
	bool Conflict;
	bool Available;
	protected RplId m_RadioId = RplId.Invalid();
	protected int m_iSerial;
	protected int m_iExpiry;
	protected int m_iOp;
	protected int m_iSeen = -1;
	protected int m_iExpect = -1;
	protected int m_iCheck;
	protected GRAY_EMWWavePage m_Return;
	protected GRAY_MPU5Component m_Choice;
	protected int m_iConfirm;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWWave(GRAY_MWComms client)
	{
		Client = client;
	}

	//------------------------------------------------------------------------------------------------
	protected InventoryStorageManagerComponent Inventory()
	{
		IEntity body = Client.OS.m_Apps.Body;
		if (!body || body != SCR_PlayerController.GetLocalControlledEntity())
			return null;
		return InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
	}

	//------------------------------------------------------------------------------------------------
	bool Live()
	{
		return Network > 0 && Available && Radio && Radio.Powered() && Radio.Network() == Network;
	}

	//------------------------------------------------------------------------------------------------
	string State()
	{
		if (!Network)
			return "Disconnected";
		if (!Available || !Radio)
			return "Cable unplugged";
		if (!Radio.Powered())
			return "Radio off";
		if (!Client.Enabled)
			return "ATAK offline";
		if (!Client.Self || !Live())
			return "Connecting";
		return "Connected";
	}

	//------------------------------------------------------------------------------------------------
	string Transport()
	{
		if (Network)
			return "Wave Relay";
		return "Faction network";
	}

	//------------------------------------------------------------------------------------------------
	string Channel(int index)
	{
		if (index > 0 && index <= Aliases.Count())
			return Aliases[index - 1];
		return "TG " + index.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	void Scan()
	{
		Units.Clear();
		InventoryStorageManagerComponent storage = Inventory();
		if (!storage)
			return;
		array<IEntity> items = {};
		storage.FindItemsWithComponents(items, {GRAY_MPU5Component}, EStoragePurpose.PURPOSE_DEPOSIT);
		foreach (IEntity item : items)
		{
			GRAY_MPU5Component part = GRAY_MPU5Component.Cast(item.FindComponent(GRAY_MPU5Component));
			if (part && part.Equipped(storage))
				Units.Insert(part);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Snapshot()
	{
		Draft.Clear();
		Names.Clear();
		Aliases.Clear();
		Dirty = false;
		Conflict = false;
		m_iSeen = -1;
		if (!Radio || !Available || !Radio.Settings())
			return;
		m_iSeen = Radio.ProgramVersion();
		Draft.Copy(Radio.Settings());
		for (int i = 1; i <= GRAY_MPU5Plan.CHANNELS; i++)
			Aliases.Insert(Radio.ChannelName(i));
		Names.Insert(Radio.NodeName());
		Names.Insert(Channel(Draft[3]));
		Names.Insert(Channel(Draft[4]));
	}

	//------------------------------------------------------------------------------------------------
	protected void Submit(int op, GRAY_MPU5Component node = null)
	{
		if (Pending)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		RplId radio = RplId.Invalid();
		if (node)
			radio = GRAY_SpeakerReceiver.DeviceId(node.GetOwner());
		array<int> numbers = {};
		array<string> labels = {};
		if (op == GRAY_EMWWire.PROGRAM)
		{
			numbers.Copy(Draft);
			// Keep edits to groups that have since moved off the two PTT buttons.
			labels.Insert(Names[0]);
			foreach (string alias : Aliases)
				labels.Insert(alias);
		}
		m_iSerial++;
		Pending = true;
		m_iExpiry = GRAY_MWTak.Now() + 6500;
		m_iOp = op;
		if (!pc || !pc.GRAY_WireRequest(Client.OS.m_Apps.Device, radio, op, m_iSerial, m_iSeen, numbers, labels))
		{
			Pending = false;
			Client.OS.Notify("No device");
		}
	}

	//------------------------------------------------------------------------------------------------
	void Acknowledge(RplId radio, int serial, int version, int network, string error)
	{
		if (!Pending || serial != m_iSerial)
			return;
		Pending = false;
		Client.OS.m_bRedraw = true;
		if (!error.IsEmpty())
		{
			Client.OS.Notify(error);
			if (Page == GRAY_EMWWavePage.CONFIRM)
				Page = m_Return;
			return;
		}
		bool switched = Network != network || radio != m_RadioId;
		bool present = Client.View == GRAY_EMWTakView.WAVE;
		m_RadioId = radio;
		Network = network;
		Radio = null;
		if (radio != RplId.Invalid())
			Radio = GRAY_MPU5Component.Resolve(radio);
		Available = Radio && Radio.Equipped(Inventory());
		if (switched)
		{
			Client.ResetNetwork();
			if (present)
				Client.Open(GRAY_EMWTakView.WAVE);
		}
		m_iExpect = -1;
		if (m_iOp != GRAY_EMWWire.QUERY || switched || !Dirty)
			Snapshot();
		if (m_iOp == GRAY_EMWWire.PROGRAM)
		{
			m_iExpect = version;
			m_iExpiry = GRAY_MWTak.Now() + 3500;
			Page = GRAY_EMWWavePage.STATUS;
			Client.OS.Notify("Program accepted");
		}
		else if (m_iOp != GRAY_EMWWire.QUERY)
		{
			Scan();
			Page = GRAY_EMWWavePage.RADIOS;
			if (network)
				Page = GRAY_EMWWavePage.STATUS;
			Client.OS.Notify(State());
		}
	}

	//------------------------------------------------------------------------------------------------
	void Tick(int now)
	{
		if (now < m_iCheck)
			return;
		m_iCheck = now + 200;
		if (Pending && now >= m_iExpiry)
		{
			Pending = false;
			Client.OS.Notify("No radio reply");
			Client.OS.m_bRedraw = true;
		}
		if (m_iExpect != -1 && now >= m_iExpiry && (!Available || !Radio))
		{
			m_iExpect = -1;
			Client.OS.Notify("Check radio status");
			Client.OS.m_bRedraw = true;
		}
		if (!Network)
			return;
		if (!Radio && m_RadioId != RplId.Invalid())
			Radio = GRAY_MPU5Component.Resolve(m_RadioId);
		bool carried = Radio && Radio.Equipped(Inventory());
		if (Available != carried)
		{
			Available = carried;
			Client.Refresh();
			Client.OS.m_bRedraw = true;
			if (!carried)
			{
				m_iExpect = -1;
				Page = GRAY_EMWWavePage.RADIOS;
				Snapshot();
			}
		}
		if (!Available)
			return;
		int current = Radio.ProgramVersion();
		if (m_iExpect != -1 && (m_iExpect == current || now >= m_iExpiry))
		{
			if (m_iExpect == current)
				Radio.SyncVolume();
			else
				Client.OS.Notify("Check radio status");
			m_iExpect = -1;
			Client.OS.m_bRedraw = true;
		}
		if (current == m_iSeen)
			return;
		if (Dirty)
		{
			// Keep the original revision for server validation. A stale draft
			// needs one warning, not a fresh network request at every poll.
			if (Conflict)
				return;
			Conflict = true;
		}
		else
			Snapshot();
		Client.OS.m_bRedraw = true;
		Client.Refresh();
	}

	//------------------------------------------------------------------------------------------------
	bool Busy()
	{
		return Pending || m_iExpect != -1;
	}

	//------------------------------------------------------------------------------------------------
	void Show()
	{
		Client.Open(GRAY_EMWTakView.WAVE);
		Page = GRAY_EMWWavePage.RADIOS;
		Scan();
		if (!Busy())
			Submit(GRAY_EMWWire.QUERY);
	}

	//------------------------------------------------------------------------------------------------
	protected void Confirm(int operation, GRAY_MPU5Component radio)
	{
		m_Choice = radio;
		m_iConfirm = operation;
		m_Return = Page;
		Page = GRAY_EMWWavePage.CONFIRM;
	}

	//------------------------------------------------------------------------------------------------
	int Intent()
	{
		return m_iConfirm;
	}

	//------------------------------------------------------------------------------------------------
	string Choice()
	{
		if (m_Choice)
			return m_Choice.NodeName();
		return "MPU5";
	}

	//------------------------------------------------------------------------------------------------
	bool Back()
	{
		if (Page == GRAY_EMWWavePage.CONFIRM)
			Page = m_Return;
		else if (Dirty && !Busy())
			Confirm(-1, Radio);
		else if (Page == GRAY_EMWWavePage.RADIOS)
			return false;
		else if (Page == GRAY_EMWWavePage.STATUS)
			Page = GRAY_EMWWavePage.RADIOS;
		else
			Page = GRAY_EMWWavePage.STATUS;
		Client.OS.m_bRedraw = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void SetName(string text)
	{
		if (Busy() || !Names.IsIndexValid(Editing) || text.IsEmpty() || !GRAY_MWTak.ValidText(text, 14))
			return;
		Names[Editing] = text;
		if (Editing)
			Aliases[Draft[Editing + 2] - 1] = text;
		CheckChanges();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckChanges()
	{
		if (!Radio || !Available || Draft.Count() != 6 || !Radio.Settings())
			return;
		array<int> was = Radio.Settings();
		Dirty = Names[0] != Radio.NodeName();
		foreach (int offset, string alias : Aliases)
		{
			if (alias != Radio.ChannelName(offset + 1))
				Dirty = true;
		}
		foreach (int i, int value : Draft)
		{
			if (value != was[i])
				Dirty = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SetChannel(int path, int channel)
	{
		int other = 7 - path;
		if (Draft[other] == channel)
			Draft[other] = Draft[path];
		Draft[path] = channel;
		Names[1] = Channel(Draft[3]);
		Names[2] = Channel(Draft[4]);
	}

	//------------------------------------------------------------------------------------------------
	void Press(int value)
	{
		if (Busy())
		{
			Client.OS.Notify("Waiting for radio");
			return;
		}
		if (value >= GRAY_EMWWaveKey.DEVICE)
		{
			int index = value - GRAY_EMWWaveKey.DEVICE;
			if (!Units.IsIndexValid(index) || !Units[index] || !Units[index].Equipped(Inventory()))
			{
				Client.OS.Notify("Refresh radios");
				return;
			}
			if (Network && Radio == Units[index])
				Page = GRAY_EMWWavePage.STATUS;
			else
				Confirm(GRAY_EMWWire.ATTACH, Units[index]);
			return;
		}
		if (value == GRAY_EMWWaveKey.SCAN)
		{
			Scan();
			Submit(GRAY_EMWWire.QUERY);
			return;
		}
		if (value == GRAY_EMWWaveKey.SWITCH)
		{
			if (Network)
				Confirm(GRAY_EMWWire.DETACH, null);
			else if (Units.Count() == 1 && Units[0])
				Confirm(GRAY_EMWWire.ATTACH, Units[0]);
			else if (Units.IsEmpty())
				Client.OS.Notify("Carry an MPU5");
			else
				Client.OS.Notify("Choose a radio");
			return;
		}
		if (value == GRAY_EMWWaveKey.KEEP)
		{
			Page = m_Return;
			return;
		}
		if (value == GRAY_EMWWaveKey.APPLY && Page == GRAY_EMWWavePage.CONFIRM)
		{
			if (m_iConfirm < 0)
			{
				Snapshot();
				Page = GRAY_EMWWavePage.STATUS;
			}
			else
				Submit(m_iConfirm, m_Choice);
			return;
		}
		if (!Available || !Radio || Draft.Count() != 6)
		{
			Page = GRAY_EMWWavePage.RADIOS;
			Client.OS.Notify("Check radio");
			return;
		}
		if (value == GRAY_EMWWaveKey.REVERT)
		{
			Snapshot();
			return;
		}
		if (!Live() || Conflict)
		{
			Client.OS.Notify("Check radio status");
			return;
		}
		if (value == GRAY_EMWWaveKey.NETWORK)
			Page = GRAY_EMWWavePage.NETWORK;
		else if (value == GRAY_EMWWaveKey.AUDIO)
			Page = GRAY_EMWWavePage.AUDIO;
		else if (value == GRAY_EMWWaveKey.SAVE)
		{
			if (!Dirty)
				Client.OS.Notify("No changes");
			else if (Network != Draft[0] + Draft[1] * GRAY_MPU5Plan.NETS)
				Confirm(GRAY_EMWWire.PROGRAM, Radio);
			else
				Submit(GRAY_EMWWire.PROGRAM, Radio);
		}
		else if (value >= GRAY_EMWWaveKey.NAME && value <= GRAY_EMWWaveKey.LABEL_B)
		{
			Editing = value - GRAY_EMWWaveKey.NAME;
			Client.RadioLabel(Editing, Names[Editing]);
		}
		else
		{
			if (value >= GRAY_EMWWaveKey.CHANNEL_B)
				SetChannel(4, value - GRAY_EMWWaveKey.CHANNEL_B + 1);
			else if (value >= GRAY_EMWWaveKey.CHANNEL_A)
				SetChannel(3, value - GRAY_EMWWaveKey.CHANNEL_A + 1);
			else if (value >= GRAY_EMWWaveKey.VOLUME)
				Draft[5] = value - GRAY_EMWWaveKey.VOLUME + 1;
			else if (value >= GRAY_EMWWaveKey.OUTPUT)
				Draft[2] = value - GRAY_EMWWaveKey.OUTPUT;
			else if (value >= GRAY_EMWWaveKey.WIDTH)
				Draft[1] = value - GRAY_EMWWaveKey.WIDTH;
			else if (value >= GRAY_EMWWaveKey.NET)
				Draft[0] = value - GRAY_EMWWaveKey.NET + 1;
			CheckChanges();
		}
	}
}

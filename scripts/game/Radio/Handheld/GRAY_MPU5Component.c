//! One game carrier per talk group. The net centre shown to the player is
//! independent of the two VON channels and never leaves the game process.
class GRAY_MPU5Plan
{
	static const int NETS = 8;
	static const int CHANNELS = 16;
	static const int MAX_VOLUME = 8;
	static const int MIN_KHZ = 2230000;
	static const int SPACING = 30000;

	static int Centre(int net)
	{
		return MIN_KHZ / 1000 + (net - 1) * 30;
	}

	//------------------------------------------------------------------------------------------------
	static int Bandwidth(int width)
	{
		return 5 << width;
	}

	//------------------------------------------------------------------------------------------------
	static int Power(int level)
	{
		if (level == 0)
			return 250;
		if (level == 1)
			return 1000;
		return 4000;
	}

	//------------------------------------------------------------------------------------------------
	static int Carrier(int net, int width, int channel)
	{
		return MIN_KHZ + (net - 1) * SPACING + width * 1000 + (channel - 1) * 25;
	}

	//------------------------------------------------------------------------------------------------
	static int Channel(int khz)
	{
		return 1 + (khz % 1000) / 25;
	}

	//------------------------------------------------------------------------------------------------
	static bool Valid(array<int> values)
	{
		return values && values.Count() == 6
			&& values[0] >= 1 && values[0] <= NETS && values[1] >= 0 && values[1] <= 2
			&& values[2] >= 0 && values[2] <= 2 && values[3] >= 1 && values[3] <= CHANNELS
			&& values[4] >= 1 && values[4] <= CHANNELS && values[3] != values[4]
			&& values[5] > 0 && values[5] <= MAX_VOLUME;
	}
}

//! The lamp is the only emissive surface on a screenless radio.
class GRAY_MPU5Lamp : GRAY_RadioSurface
{
	protected int m_iState = -1;
	void Paint(bool powered)
	{
		if (!m_Glass || m_iState == powered)
			return;
		m_iState = powered;
		FrameSlot.SetSize(m_Glass, 32, 32);
		int color = 0xFF1B2328;
		if (powered)
			color = 0xFF32FF74;
		BeginFrame(color, 32, 32);
		EndFrame();
	}
}

[EntityEditorProps(category: "Voice Slider/Radio", description: "MPU5 dual PTT and connected EUD")]
class GRAY_MPU5ComponentClass : GRAY_ChannelRadioComponentClass
{
}

class GRAY_MPU5Component : GRAY_ChannelRadioComponent
{
	static const int KNOB = 1;
	static const int DIAL_STEP = 820;
	[RplProp()]
	protected int m_iNet = 1;
	[RplProp()]
	protected int m_iWidth = 1;
	[RplProp()]
	protected int m_iOutput = 2;
	[RplProp()]
	protected int m_iLevel = 4;
	[RplProp()]
	protected string m_sNode = "MPU5";
	[RplProp()]
	protected ref array<string> m_aNames = {};
	[RplProp()]
	protected int m_iRevision;

	protected GRAY_PanelControl m_Detent;
	protected float m_fNextWrite;
	protected int m_iMonitor = -1;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
	}

	//------------------------------------------------------------------------------------------------
	bool Powered()
	{
		return m_BaseRadioComp && m_BaseRadioComp.IsPowered();
	}

	//------------------------------------------------------------------------------------------------
	bool Equipped(InventoryStorageManagerComponent inventory)
	{
		return inventory && GetOwner() && !GetOwner().IsDeleted() && inventory.Contains(GetOwner())
			&& m_BaseRadioComp && m_BaseRadioComp.GetEncryptionKey() != GRAY_SpectatorVoice.KEY
			&& m_BaseRadioComp.TransceiversCount() == 2 && Dial() && Other();
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver Other()
	{
		if (!m_BaseRadioComp || m_BaseRadioComp.TransceiversCount() < 2)
			return null;
		return m_BaseRadioComp.GetTransceiver(1);
	}

	//------------------------------------------------------------------------------------------------
	int ProgramVersion()
	{
		int code = m_iRevision << 9;
		if (Powered())
			code |= 256;
		if (Other() && Dial())
			code |= ((GRAY_MPU5Plan.Channel(Dial().GetFrequency()) - 1) << 4) | (GRAY_MPU5Plan.Channel(Other().GetFrequency()) - 1);
		return code;
	}

	//------------------------------------------------------------------------------------------------
	int Network()
	{
		return m_iNet + m_iWidth * GRAY_MPU5Plan.NETS;
	}

	//------------------------------------------------------------------------------------------------
	float Reach()
	{
		// Approximate the dismounted data link in world metres. Keep native
		// voice delivery separate from the message and position routing graph.
		int span = 650 << m_iOutput;
		float metres = span;
		if (m_iWidth == 0)
			metres *= 1.25;
		if (m_iWidth == 2)
			metres *= 0.8;
		return metres;
	}

	//------------------------------------------------------------------------------------------------
	int Volume()
	{
		if (!Powered())
			return 0;
		return m_iLevel;
	}

	//------------------------------------------------------------------------------------------------
	string NodeName()
	{
		return m_sNode;
	}

	//------------------------------------------------------------------------------------------------
	string ChannelName(int channel)
	{
		if (channel > 0 && channel <= m_aNames.Count() && !m_aNames[channel - 1].IsEmpty())
			return m_aNames[channel - 1];
		return "TG " + channel.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	array<int> Settings()
	{
		if (!m_BaseRadioComp || !Dial() || !Other())
			return null;
		array<int> values = {m_iNet, m_iWidth, m_iOutput, GRAY_MPU5Plan.Channel(Dial().GetFrequency()), GRAY_MPU5Plan.Channel(Other().GetFrequency()), m_iLevel};
		return values;
	}

	//------------------------------------------------------------------------------------------------
	override string NetLabel()
	{
		return m_sNode;
	}

	//------------------------------------------------------------------------------------------------
	override string DialMHz(int khz)
	{
		return ChannelName(GRAY_MPU5Plan.Channel(khz)) + "   " + GRAY_MPU5Plan.Centre(m_iNet).ToString();
	}

	//------------------------------------------------------------------------------------------------
	override int WheelFrequency(int khz, int delta)
	{
		if (!Powered() || !Other() || !delta)
			return 0;
		int channel = GRAY_MPU5Plan.Channel(khz);
		int occupied = Other().GetFrequency();
		if (occupied == khz)
			occupied = Dial().GetFrequency();
		int step = 1;
		if (delta < 0)
			step = -1;
		int next;
		for (int i; i < 2; i++)
		{
			channel = (channel - 1 + step + 16) % 16 + 1;
			next = GRAY_MPU5Plan.Carrier(m_iNet, m_iWidth, channel);
			if (next != occupied)
				return next;
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_MPU5Component Resolve(RplId device)
	{
		IEntity item = GRAY_SpeakerReceiver.Resolve(device);
		if (!item || item.IsDeleted())
			return null;
		return GRAY_MPU5Component.Cast(item.FindComponent(GRAY_MPU5Component));
	}

	//------------------------------------------------------------------------------------------------
	// One validated write on the game server. Compare both dials as a VON
	// wheel retune can occur while a draft program is on the phone.
	bool Program(SCR_PlayerController pc, GRAY_MilkyWayComponent phone, int revision, array<int> values, array<string> labels)
	{
		if (!Replication.IsServer() || !pc || !phone || !Equipped(phone.HeldBy(pc)) || !Powered() || !pc.GRAY_CanTune(Dial()) || !pc.GRAY_CanTune(Other()))
			return false;
		if (revision != ProgramVersion() || !GRAY_MPU5Plan.Valid(values) || !labels || labels.Count() != GRAY_MPU5Plan.CHANNELS + 1)
			return false;
		foreach (string text : labels)
		{
			if (text.IsEmpty() || !GRAY_MWTak.ValidText(text, 14))
				return false;
			string trimmed = text;
			trimmed.TrimInPlace();
			if (trimmed.IsEmpty() || trimmed != text)
				return false;
		}
		int now = GRAY_MWTak.Now();
		if (now < m_fNextWrite)
			return false;
		m_fNextWrite = now + 200;
		m_iNet = values[0];
		m_iWidth = values[1];
		m_iOutput = values[2];
		m_iLevel = values[5];
		m_sNode = labels[0];
		m_aNames.Resize(GRAY_MPU5Plan.CHANNELS);
		for (int group = 0; group < GRAY_MPU5Plan.CHANNELS; group++)
			m_aNames[group] = labels[group + 1];
		Dial().SetFrequency(GRAY_MPU5Plan.Carrier(m_iNet, m_iWidth, values[3]));
		Other().SetFrequency(GRAY_MPU5Plan.Carrier(m_iNet, m_iWidth, values[4]));
		int model;
		int fit = GRAY_Fit(Dial(), model);
		m_iGRAYSelected = GRAY_RadioKit.Pack(GRAY_MPU5Plan.Power(m_iOutput), GRAY_RadioKit.Aerial(fit, model, false));
		if (GRAY_ActiveSpeaker)
			GRAY_ActiveSpeaker.ReadHardware();
		m_iRevision++;
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GRAY_Cycle(BaseTransceiver dial, bool changePower)
	{
		// Programming owns the shared output of the two channels.
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool ApplyCommand(SCR_PlayerController pc, int command, int index, int value, string label)
	{
		if (!Replication.IsServer() || !HeldBy(pc) || command != DIAL_STEP || index || !label.IsEmpty() || !value || value < -4 || value > 4)
			return false;
		int level = Math.ClampInt(Volume() + value, 0, GRAY_MPU5Plan.MAX_VOLUME);
		if (level == Volume())
			return true;
		if (level)
			m_iLevel = level;
		if ((level > 0) != Powered())
			m_BaseRadioComp.SetPower(level > 0);
		m_iRevision++;
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void SyncVolume()
	{
		if (!Powered() || !Dial() || !Other())
			return;
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		Gray_VoiceSlider mixer = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (!mixer)
			return;
		int target = Math.Round(m_iLevel * 1.25);
		mixer.AdjustFrequency(Dial(), target - mixer.RadioLevel(Dial()), false, false);
		mixer.AdjustFrequency(Other(), target - mixer.RadioLevel(Other()), false, false);
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioSurface CreateDisplay()
	{
		return new GRAY_MPU5Lamp();
	}

	//------------------------------------------------------------------------------------------------
	override protected void StartDisplay()
	{
		m_iMonitor = -1;
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateMechanism(float dt)
	{
		int level = Volume();
		if (!m_Detent || level == m_iMonitor)
			return;
		m_iMonitor = level;
		m_Detent.SetAngle(-36 * level);
		if (m_Display)
			GRAY_MPU5Lamp.Cast(m_Display).Paint(level > 0);
		if (!m_bViewing && m_CharacterOwner == SCR_PlayerController.GetLocalControlledEntity())
			SyncVolume();
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		panel.SetDeck(65);
		panel.SetCase("-0.0337 0 -0.0193", "0.0337 0.2048 0.0192");
		m_Detent = panel.Add(KNOB, GRAY_EPanelPart.KNOB, "0.02145 0.2154 0.00984", "-0.0067 0 0", "0 -0.006 0", 0.75, -1, "i_selector");
		m_Detent.MechanicalStops = true;
		m_Detent.Profile("0.02076 0.20993 0.00984", "0.1106 0.9939 0", {"0 0.00615 0", "0.0024 0.00643 0", "0.0104 0.0056 0", "0.01148 0.00521 0"});
		panel.Navigation(m_Detent, null, null);
	}

	//------------------------------------------------------------------------------------------------
	override vector SecondaryView()
	{
		return "0 65 0";
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing || id != KNOB || phase != GRAY_EPanelEvent.TURN || !delta)
			return;
		Request(DIAL_STEP, 0, Math.ClampInt(delta, -4, 4));
	}
}

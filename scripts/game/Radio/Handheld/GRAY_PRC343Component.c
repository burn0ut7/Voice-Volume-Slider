[EntityEditorProps(category: "Voice Slider/Radio", description: "AN/PRC-343 personal role radio")]
class GRAY_PRC343ComponentClass : GRAY_HandheldRadioComponentClass
{
}

class GRAY_PRC343Component : GRAY_HandheldRadioComponent
{
	static const int CHANNEL = 8;
	static const int VOLUME = 1;
	static const int PTT = 2;
	static const int PACK = 9;
	static const int BLOCK = 10;
	static const int ANTENNA = 11;
	static const string BLOCKS = "0123456789ABCDEF";

	// H4855 test channels 2, 8 and 15. Other centres are estimates on the same 500 kHz grid.
	protected static const ref array<int> CARRIERS = {
		2401500, 2406500, 2412000, 2417500, 2423000, 2428500, 2434000, 2439000,
		2444000, 2449000, 2454000, 2459000, 2464000, 2469000, 2474000, 2479000
	};

	[RplProp()]
	protected bool m_bOpen;

	protected GRAY_PanelControl m_Antenna;
	protected GRAY_PanelControl m_Thread;
	protected GRAY_PanelControl m_Channel;
	protected int m_iLevel;
	protected GRAY_PanelControl m_Volume;
	protected GRAY_PanelControl m_PTT;
	protected GRAY_PanelControl m_Pack;
	protected GRAY_PanelControl m_Screw;
	protected GRAY_PanelControl m_Block;
	protected ref array<GRAY_PanelControl> m_ReturnFaces;
	protected bool m_bWasOpen;
	protected float m_fRelease;
	protected float m_fThumb;
	protected float m_fRefit;
	protected TNodeId m_ThumbBase;
	protected TNodeId m_ThumbJoint;
	protected IEntity m_ThumbOwner;
	protected static const float RELEASE_TIME = 0.16;
	protected Gray_VoiceSlider m_Mixer;
	protected SCR_VONController m_VON;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
	}

	//------------------------------------------------------------------------------------------------
	override string PanelSnapshot()
	{
		return m_iLevel.ToString();
	}

	//------------------------------------------------------------------------------------------------
	override bool ValidPanel(string data)
	{
		return data.Length() == 1 && "01234".Contains(data);
	}

	//------------------------------------------------------------------------------------------------
	override bool PanelKeyValid(int key)
	{
		return key == -1 || key == PTT;
	}

	//------------------------------------------------------------------------------------------------
	override void RestorePanel(string data, bool viewing)
	{
		if (!viewing || !m_bViewing || !m_Panel)
			return;
		m_iLevel = data.ToInt();
		UpdateDisplay(0, false);
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver Dial()
	{
		return m_BaseRadioComp.GetTransceiver(0);
	}

	//------------------------------------------------------------------------------------------------
	bool Opened()
	{
		return m_bOpen;
	}

	//------------------------------------------------------------------------------------------------
	int Next(int khz, int delta)
	{
		int index = CARRIERS.Find(khz);
		if (index < 0)
			index = CARRIERS.Find(Dial().GetFrequency());
		return CARRIERS[(index + 32 + delta % 16) % 16];
	}

	//------------------------------------------------------------------------------------------------
	protected int Bank()
	{
		string key = m_BaseRadioComp.GetEncryptionKey();
		if (key.Length() == 5 && key.StartsWith("PRR-"))
			return BLOCKS.IndexOf(key.Substring(4, 1));
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	string NetLabel()
	{
		int bank = Bank();
		int channel = CARRIERS.Find(Dial().GetFrequency());
		if (bank < 0 || channel < 0)
			return "PRR --";
		return "PRR " + BLOCKS.Substring(bank, 1) + " / " + (channel + 1).ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	override void RadioToggle()
	{
		if (!m_bOpen || m_BaseRadioComp.IsPowered())
			super.RadioToggle();
	}

	//------------------------------------------------------------------------------------------------
	override bool PrepareTransmit()
	{
		return !m_bOpen && m_BaseRadioComp.IsPowered() && Bank() >= 0 && CARRIERS.Contains(Dial().GetFrequency());
	}

	//------------------------------------------------------------------------------------------------
	override bool ApplyCommand(SCR_PlayerController pc, int command, int index, int value, string label)
	{
		if (command == GRAY_EPanelCommand.UNSCREW || command == GRAY_EPanelCommand.ATTACH)
			return super.ApplyCommand(pc, command, index, value, label);
		if (!Replication.IsServer() || !HeldBy(pc) || !Dial() || !value || value < -4 || value > 4)
			return false;
		switch (command)
		{
			case CHANNEL:
				Dial().SetFrequency(Next(Dial().GetFrequency(), value));
				return true;
			case PACK:
				if (m_BaseRadioComp.IsPowered())
					return false;
				m_bOpen = !m_bOpen;
				Replication.BumpMe();
				return true;
			case BLOCK:
				if (!m_bOpen || m_BaseRadioComp.IsPowered() || Bank() < 0)
					return false;
				// Use the native compatibility key as a spreading-code discriminator.
				m_BaseRadioComp.SetEncryptionKey("PRR-" + BLOCKS.Substring((Bank() + value + 16) % 16, 1));
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioSurface CreateDisplay()
	{
		return null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void StartDisplay()
	{
		// Keep the palm behind the pack when turning to the captive screw.
		m_Pose.UseFixedGrip();
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || m_bViewing)
			return;
		Animation anim = m_CharacterOwner.GetAnimation();
		if (anim)
		{
			m_ThumbBase = anim.GetBoneIndex("LeftHandThumb1");
			m_ThumbJoint = anim.GetBoneIndex("LeftHandThumb2");
			if (m_ThumbBase != -1 && m_ThumbJoint != -1)
				m_ThumbOwner = m_CharacterOwner;
		}
		m_Mixer = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		m_VON = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
	}

	//------------------------------------------------------------------------------------------------
	// Keep the stock translations and curl only the two thumb joints below the PTT.
	protected void Thumb(float weight)
	{
		if (!m_ThumbOwner || weight == m_fThumb)
			return;
		Animation anim = m_ThumbOwner.GetAnimation();
		if (!anim)
			return;
		vector local[4];
		local[3] = vector.Zero;
		Math3D.AnglesToMatrix(Vector(0, 5, 0) * weight, local);
		anim.SetBoneMatrix(m_ThumbOwner, m_ThumbBase, local);
		Math3D.AnglesToMatrix(Vector(2, 7, -28) * weight, local);
		anim.SetBoneMatrix(m_ThumbOwner, m_ThumbJoint, local);
		m_fThumb = weight;
	}

	//------------------------------------------------------------------------------------------------
	override protected void StopDisplay()
	{
		Thumb(0);
		m_ThumbOwner = null;
		m_fThumb = 0;
		m_fRefit = 0;
		if (m_VON)
			m_VON.GRAY_PanelPTT(Dial(), false);
		m_VON = null;
		m_Mixer = null;
	}

	//------------------------------------------------------------------------------------------------
	override vector SecondaryView()
	{
		return "-62 0 0";
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		panel.SetDeck(55);
		panel.SetGripViews("-6 39 0", -68, 14, -14, 0.65);
		panel.SetCase("-0.015 0 -0.012", "0.044 0.123 0.012");
		m_Channel = panel.Add(CHANNEL, GRAY_EPanelPart.KNOB, "0.0153 0.13 0.001", "-0.0085 0 0", "0 -0.0065 0", 0.8, -1, "i_channel");
		m_Channel.Profile("0.0153 0.1238 0.001", "0 1 0", {"0 0.0085 0", "0.0131 0.0085 0"});
		m_Volume = panel.Add(VOLUME, GRAY_EPanelPart.KNOB, "-0.0021 0.13 0.001", "-0.0096 0 0", "0 -0.0065 0", 0.8, -1, "i_volume");
		m_Volume.MechanicalStops = true;
		m_Volume.Profile("-0.0021 0.1238 0.001", "0 1 0", {"0 0.0096 0", "0.0132 0.0096 0"});
		m_Antenna = panel.Add(ANTENNA, GRAY_EPanelPart.FITTING, "0.03445 0.115 0.001", "-0.007 0 0", "0 -0.005 0", 1, -1);
		m_Thread = panel.Add(ANTENNA, GRAY_EPanelPart.FITTING, "0.03445 0.114 0.001", "0.007 0 0", "0 0 0.007", 1, -1);
		m_Thread.Profile("0.03445 0.111 0.001", "0 1 0", {"0 0.0073 0", "0.003 0.0073 0", "0.007 0.004 0"});
		m_Thread.Enabled = false;
		m_PTT = panel.Add(PTT, GRAY_EPanelPart.KEY, "-0.044 0.07816 0", "0 0 -0.00635", "0 -0.00635 0", 0.45, -1, "i_ptt", 0.00094);
		m_PTT.ConfigureMotion("1 0 0", vector.Zero);
		m_Screw = panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.043 0.01808 0", "0 0 -0.006", "0 -0.006 0", 1, -1, "i_captivescrew");
		m_Screw.ConfigureMotion(vector.Zero, "0 1 0");
		m_Block = panel.Add(BLOCK, GRAY_EPanelPart.KNOB, "-0.0163 0.052 0.003", "0 0 -0.006", "0 -0.006 0", 1, -1, "i_blockselector");
		m_Block.ConfigureMotion(vector.Zero, "0 1 0");
		// Any exposed face of the lowered pack refits it, including the PTT surface.
		m_ReturnFaces = {};
		m_Pack = panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.044 0.056 0", "0 0 -0.012", "0 -0.055 0", 0.15, -1, "i_switchpack");
		m_ReturnFaces.Insert(m_Pack);
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.030 -0.016 0.0122", "-0.014 0 0", "0 -0.055 0", 0.18, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.030 -0.016 -0.0122", "0.014 0 0", "0 -0.055 0", 0.18, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.016 -0.016 0", "0 0 0.012", "0 -0.055 0", 0.18, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.030 0.039 0", "-0.014 0 0", "0 0 0.012", 0.15, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.033 -0.072 0", "-0.011 0 0", "0 0 -0.012", 0.15, -1));
		m_bWasOpen = m_bOpen;
		m_fRelease = 0;
		panel.Navigation(m_Channel, null, null);
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateDisplay(float dt, bool inspecting)
	{
		if (inspecting && m_Socket)
		{
			IEntity stub = m_Socket.Part();
			m_Antenna.Whip(stub);
			m_Antenna.Enabled = stub != null;
			m_Thread.Enabled = !stub;
			// The empty seat is below the two knob bushings. Keep its top accessible.
			float top = 0.123;
			if (!stub)
				top = 0.111;
			m_Panel.SetCase("-0.015 0 -0.012", Vector(0.044, top, 0.012));
		}
		// The server has accepted the release. Only delay the local visual motion.
		if (m_bOpen && !m_bWasOpen && inspecting && !m_bViewing)
			m_fRelease = RELEASE_TIME;
		if (!m_bViewing)
		{
			// Clear the track before the pack moves. Wait for the return stroke before gripping.
			if (!m_bOpen && m_bWasOpen)
				m_fRefit = 0.145;
			m_fRefit = Math.Max(0, m_fRefit - dt);
			if (m_bOpen || m_fRefit > 0)
				Thumb(Math.Max(0, m_fThumb - dt * 8));
			else
				Thumb(Math.Min(1, m_fThumb + dt * 7));
		}
		m_bWasOpen = m_bOpen;
		if (!m_bOpen || !inspecting)
			m_fRelease = 0;
		if (m_fRelease > 0)
			m_fRelease = Math.Max(0, m_fRelease - dt);

		// The captive screw is a child of the switch pack. Back it out before
		// sliding, then seat it only once the return stroke has finished.
		float loose;
		if (m_bOpen || m_fRefit > 0)
			loose = 1;
		m_Screw.SetStroke("-0.00065 0 0", loose, -65 * loose);
		int position;
		if (m_bOpen && m_fRelease <= 0)
			position = 1;
		foreach (GRAY_PanelControl face : m_ReturnFaces)
			face.Enabled = position == 1;
		m_Screw.Enabled = !m_bOpen && m_fRefit <= 0;
		m_Pack.SetStroke("0 0 -0.072", position, 0, "0 -0.072 0");
		m_Block.Enabled = position == 1;
		m_PTT.Enabled = !m_bOpen;
		m_Block.SetAngle(-22.5 * Bank());
		m_Channel.SetAngle(-22.5 * CARRIERS.Find(Dial().GetFrequency()));
		if (!m_bViewing)
		{
			m_iLevel = 0;
			if (m_BaseRadioComp.IsPowered() && m_Mixer)
				m_iLevel = VolumeStop(m_Mixer.RadioLevel(Dial()));
		}
		m_Volume.SetAngle(-36 * m_iLevel);
	}

	//------------------------------------------------------------------------------------------------
	// Four audible positions and a separate power detent. A wheel mute reads at the lowest stop.
	protected int VolumeStop(int level)
	{
		return Math.ClampInt(1 + Math.Round((level - 1) / 3.0), 1, 4);
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing)
			return;
		if (id == ANTENNA && (phase == GRAY_EPanelEvent.PRESS || phase == GRAY_EPanelEvent.TURN))
			OperateSocket(false);
		if (id == PTT && m_Link)
			m_Link.Control(id, phase);
		if (id == PTT && m_VON && phase != GRAY_EPanelEvent.DRAG)
			m_VON.GRAY_PanelPTT(Dial(), phase == GRAY_EPanelEvent.PRESS && PrepareTransmit());
		if (id == PACK && phase == GRAY_EPanelEvent.PRESS)
			Request(PACK, 0, 1);
		if (phase != GRAY_EPanelEvent.TURN)
			return;
		if (id == CHANNEL || id == BLOCK)
			Request(id, 0, delta);
		if (id != VOLUME || !m_Mixer || m_bOpen)
			return;
		if (!m_BaseRadioComp.IsPowered())
		{
			if (delta > 0)
			{
				m_Mixer.AdjustFrequency(Dial(), 1 - m_Mixer.RadioLevel(Dial()), false, false);
				RadioToggle();
			}
			return;
		}
		int level = m_Mixer.RadioLevel(Dial());
		if (delta < 0 && (level <= 1 || !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME)))
			RadioToggle();
		else
		{
			int stop = Math.ClampInt(VolumeStop(level) + delta, 1, 4);
			m_Mixer.AdjustFrequency(Dial(), 1 + (stop - 1) * 3 - level, false, false);
		}
	}
}

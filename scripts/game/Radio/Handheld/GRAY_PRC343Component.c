[EntityEditorProps(category: "Voice Slider/Radio", description: "AN/PRC-343 personal role radio")]
class GRAY_PRC343ComponentClass : GRAY_ChannelRadioComponentClass
{
}

class GRAY_PRC343Component : GRAY_ChannelRadioComponent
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
	[RplProp()]
	protected bool m_bResumePower;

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
	protected float m_fThumb;
	protected float m_fHold;
	protected float m_fFold;
	protected TNodeId m_PackBone;
	protected vector m_PackBind[4];
	protected bool m_bPackBound;
	protected TNodeId m_ThumbBase;
	protected TNodeId m_ThumbJoint;
	protected TNodeId m_ThumbTip;
	protected TNodeId m_Fingers[4];
	protected IEntity m_ThumbOwner;
	protected static const float TURN_TIME = 0.36;
	protected static const float SCREW_TURN = 75;
	protected static const vector PACK_CENTER = "-0.030 0.0555 0";
	protected static const vector HELD_CENTER = "-0.011 0.054 0.0254";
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
	}

	//------------------------------------------------------------------------------------------------
	bool Opened()
	{
		return m_bOpen;
	}

	//------------------------------------------------------------------------------------------------
	override int WheelFrequency(int khz, int delta)
	{
		if (m_bOpen)
			return 0;
		return Next(khz, delta);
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
	override string NetLabel()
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
		if ((!m_bOpen && !m_bResumePower) || m_BaseRadioComp.IsPowered())
			super.RadioToggle();
	}

	//------------------------------------------------------------------------------------------------
	override bool PrepareTransmit()
	{
		return !m_bOpen && !m_bResumePower && m_BaseRadioComp.IsPowered() && Bank() >= 0 && CARRIERS.Contains(Dial().GetFrequency());
	}

	// The headset and PTT are on the removable pack. Use the native power
	// gate for both audio paths while disconnected. Preserve the switch detent.
	protected void FinishRefit()
	{
		if (!Replication.IsServer() || !m_bResumePower || m_bOpen || !m_BaseRadioComp)
			return;
		m_bResumePower = false;
		m_BaseRadioComp.SetPower(true);
		Replication.BumpMe();
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(FinishRefit);
		super.OnDelete(owner);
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
				// A second click in flight must never reverse the requested stroke.
				if ((value != 1 && value != -1) || (value > 0) == m_bOpen)
					return false;
				if (value > 0)
				{
					if (m_bResumePower)
						return false;
					m_bResumePower = m_BaseRadioComp.IsPowered();
					if (m_bResumePower)
						m_BaseRadioComp.SetPower(false);
					m_bOpen = true;
					// The five-pin receptacle is part of the removable switch pack.
					SCR_VoNComponent wearer = GRAY_AudioLead.Wearer(m_CharacterOwner);
					if (wearer && wearer.GRAY_Primary(m_BaseRadioComp))
						wearer.GRAY_DetachAudio();
					if (wearer && wearer.GRAY_Kit)
						wearer.GRAY_Kit.RecheckKit();
				}
				else
				{
					m_bOpen = false;
					SCR_VoNComponent listener = GRAY_AudioLead.Wearer(m_CharacterOwner);
					if (listener && listener.GRAY_Kit)
						listener.GRAY_Kit.RecheckKit();
					if (m_bResumePower)
						GetGame().GetCallqueue().CallLater(FinishRefit, Math.Ceil((TURN_TIME + SCREW_TURN / 420.0) * 1000));
				}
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
		Animation anim = m_CharacterOwner.GetAnimation();
		if (anim)
		{
			m_ThumbBase = anim.GetBoneIndex("LeftHandThumb1");
			m_ThumbJoint = anim.GetBoneIndex("LeftHandThumb2");
			m_ThumbTip = anim.GetBoneIndex("LeftHandThumb3");
			if (m_ThumbBase != -1 && m_ThumbJoint != -1 && m_ThumbTip != -1)
			{
				m_ThumbOwner = m_CharacterOwner;
				m_Fingers[0] = anim.GetBoneIndex("LeftHandIndex2");
				m_Fingers[1] = anim.GetBoneIndex("LeftHandMiddle2");
				m_Fingers[2] = anim.GetBoneIndex("LeftHandRing2");
				m_Fingers[3] = anim.GetBoneIndex("LeftHandPinky2");
				SupportFingers(anim, true);
			}
		}
		Animation handset = GetOwner().GetAnimation();
		if (handset)
		{
			m_PackBone = handset.GetBoneIndex("i_switchpack");
			m_bPackBound = m_PackBone != -1 && handset.GetBoneMatrix(m_PackBone, m_PackBind);
		}
		if (m_bOpen)
			MovePack(1);
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || m_bViewing)
			return;
		m_Mixer = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		m_VON = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
	}

	//------------------------------------------------------------------------------------------------
	// Open the stock narrow-radio grip at the knuckles. The fingertips rest
	// against the far cover and leave room behind its left edge for the pack.
	protected void SupportFingers(Animation anim, bool holding)
	{
		vector curl[4] = {"0 -8 3", "0 -13 6", "0 -14 7", "0 -12 6"};
		vector local[4];
		Math3D.MatrixIdentity4(local);
		for (int i; i < 4; i++)
		{
			if (m_Fingers[i] == -1)
				continue;
			if (holding)
				Math3D.AnglesToMatrix(curl[i], local);
			anim.SetBoneMatrix(m_ThumbOwner, m_Fingers[i], local);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Preserve every joint length. Lift clear of the PTT housing, then curl
	// onto the far side of the turned pack, leaving the selector accessible.
	protected void Thumb(float grip, float hold)
	{
		if (!m_ThumbOwner || (grip == m_fThumb && hold == m_fHold))
			return;
		Animation anim = m_ThumbOwner.GetAnimation();
		if (!anim)
			return;
		vector local[4];
		local[3] = vector.Zero;
		float free = 1 - grip - hold;
		Math3D.AnglesToMatrix(Vector(-5, -4, 0) * grip + Vector(-3, -1, -9) * free + Vector(3, 8, -11) * hold, local);
		anim.SetBoneMatrix(m_ThumbOwner, m_ThumbBase, local);
		Math3D.AnglesToMatrix(Vector(-2, -2, -36) * grip + Vector(-8, -14, 3) * free + Vector(-8, 0, 25) * hold, local);
		anim.SetBoneMatrix(m_ThumbOwner, m_ThumbJoint, local);
		Math3D.AnglesToMatrix(Vector(-3, 23, -12) * grip + Vector(2, 14, 4) * free + Vector(3, 17, 3) * hold, local);
		anim.SetBoneMatrix(m_ThumbOwner, m_ThumbTip, local);
		m_fThumb = grip;
		m_fHold = hold;
	}

	//------------------------------------------------------------------------------------------------
	protected float Ease(float t)
	{
		t = Math.Clamp(t, 0, 1);
		return t * t * (3 - 2 * t);
	}

	// The upper catch must clear the lip before the module can turn. Rotate
	// around its centre, then nest it against the back in the same left hand.
	protected void MovePack(float t)
	{
		m_fFold = t;
		if (!m_bPackBound || !GetOwner() || !GetOwner().GetAnimation())
			return;
		float release = Ease(t / 0.29);
		float rock = Ease((t - 0.10) / 0.19);
		float turn = Ease((t - 0.16) / 0.76);
		float wrap = Ease((t - 0.25) / 0.56);
		float seat = Ease((t - 0.62) / 0.38);
		// Withdraw straight out of the tapped insert before rocking the foot.
		vector center = PACK_CENTER + Vector(-0.013 * release, -0.004 * rock, 0) + Vector(0, 0.005, 0.030) * wrap;
		vector motion[4], pose[4], local[4];
		Math3D.AnglesToMatrix(Vector(180 * turn, 0, 5 * (rock - wrap)), motion);
		motion[3] = vector.Lerp(center, HELD_CENTER, seat) - motion[0] * PACK_CENTER[0] - motion[1] * PACK_CENTER[1];
		Math3D.MatrixMultiply4(motion, m_PackBind, pose);
		Math3D.MatrixInvMultiply4(m_PackBind, pose, local);
		GetOwner().GetAnimation().SetBoneMatrix(GetOwner(), m_PackBone, local);
	}

	//------------------------------------------------------------------------------------------------
	override protected void StopDisplay()
	{
		if (m_ThumbOwner && m_ThumbOwner.GetAnimation())
		{
			Animation anim = m_ThumbOwner.GetAnimation();
			SupportFingers(anim, false);
			vector rest[4];
			Math3D.MatrixIdentity4(rest);
			anim.SetBoneMatrix(m_ThumbOwner, m_ThumbBase, rest);
			anim.SetBoneMatrix(m_ThumbOwner, m_ThumbJoint, rest);
			anim.SetBoneMatrix(m_ThumbOwner, m_ThumbTip, rest);
		}
		MovePack(0);
		m_bPackBound = false;
		m_ThumbOwner = null;
		m_fThumb = 0;
		m_fHold = 0;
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
	// The soft PTT has a domed square face. Each station gives the local
	// X, half width and corner radius of one LOD0 section in millimetres.
	protected GRAY_PanelSolid TalkFace()
	{
		array<vector> rings = {"-39.15 6.37 0.89", "-42.11 6.37 0.89", "-42.67 6.26 1.02",
			"-43.08 5.975 1.25", "-43.45 5.36 1.93", "-43.78 4.08 2.48", "-43.94 2.625 2.04", "-44 1.235 1.04"};
		GRAY_PanelSolid cap = new GRAY_PanelSolid();
		cap.Begin(8);
		foreach (vector layer : rings)
		{
			float r = layer[1] * 0.001;
			cap.Ring(Vector(layer[0] * 0.001, 0.07816, 0), Vector(0, 0, -r), Vector(0, -r, 0), layer[2] * 0.001);
		}
		cap.End();
		return cap;
	}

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
		m_PTT = panel.Add(PTT, GRAY_EPanelPart.KEY, "-0.044 0.07816 0", "0 0 -0.00637", "0 -0.00637 0", 0.45, -1, "i_ptt", 0.00094);
		m_PTT.Solid = TalkFace();
		m_PTT.ConfigureMotion("1 0 0", vector.Zero);
		m_Screw = panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.04328 0.01808 0", "0 0 -0.004706", "0 -0.004706 0", 1, -1, "i_captivescrew").Pad(2.6, 0.39, 0.38, 7);
		m_Screw.ConfigureMotion(vector.Zero, "0 1 0");
		m_Block = panel.Add(BLOCK, GRAY_EPanelPart.KNOB, "-0.0163 0.052 0.003", "0 0 -0.006", "0 -0.006 0", 1, -1, "i_blockselector").Pad(1.3, 0.25, 0.26, 6);
		m_Block.ConfigureMotion(vector.Zero, "0 1 0");
		// The loose module and the empty threaded insert both start refitting.
		m_ReturnFaces = {};
		m_Pack = panel.Add(PACK, GRAY_EPanelPart.KEY, HELD_CENTER + Vector(-0.014, 0.0175, 0), "0 0 -0.012", "0 -0.038 0", 0.15, -1);
		m_ReturnFaces.Insert(m_Pack);
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, HELD_CENTER + Vector(0, 0, -0.0121), "0.014 0 0", "0 -0.055 0", 0.18, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, HELD_CENTER + Vector(0, 0, 0.0121), "-0.014 0 0", "0 -0.055 0", 0.18, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, HELD_CENTER + Vector(0.014, 0, 0), "0 0 0.012", "0 -0.055 0", 0.18, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, HELD_CENTER + Vector(0, 0.0555, 0), "-0.014 0 0", "0 0 0.012", 0.15, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, HELD_CENTER + Vector(0.0025, -0.0555, 0), "-0.011 0 0", "0 0 -0.012", 0.15, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, HELD_CENTER + Vector(-0.0087, -0.038, 0), "0 0 -0.012", "0 -0.0175 0", 0.15, -1));
		m_ReturnFaces.Insert(panel.Add(PACK, GRAY_EPanelPart.KEY, "-0.02124 0.01808 0", "0 0 -0.0055", "0 -0.0055 0", 1, -1));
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
		// Disconnecting the pack interrupts power without rotating the volume knob.
		m_iLevel = 0;
		if ((m_BaseRadioComp.IsPowered() || m_bResumePower) && m_Mixer)
			m_iLevel = VolumeStop(m_Mixer.RadioLevel(Dial()));
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateMechanism(float dt)
	{
		// Lift the thumb as the screw backs out. On return, seat the pack first.
		if (m_bOpen && m_fFold < 1 && m_Screw.StrokeComplete(1) && m_fThumb <= 0)
			MovePack(Math.Min(1, m_fFold + dt / TURN_TIME));
		else if (!m_bOpen && m_fFold > 0)
			MovePack(Math.Max(0, m_fFold - dt / TURN_TIME));
		bool loose = m_bOpen || m_fFold > 0;
		if (loose)
		{
			Thumb(Math.Max(0, m_fThumb - dt * 8), Ease((m_fFold - 0.65) / 0.35));
			m_Screw.SetStroke("-0.0012 0 0", 1, -SCREW_TURN);
		}
		else
		{
			Thumb(Math.Min(1, m_fThumb + dt * 7), 0);
			m_Screw.SetStroke("-0.0012 0 0", 0);
		}
		bool accessible = m_bOpen && m_fFold == 1;
		foreach (GRAY_PanelControl face : m_ReturnFaces)
			face.Enabled = accessible;
		m_Block.Enabled = accessible;
		m_Screw.Enabled = !loose && !m_bResumePower && m_Screw.StrokeComplete(0);
		m_Volume.Enabled = m_Screw.Enabled;
		m_PTT.Enabled = m_Screw.Enabled;
		m_Block.SetAngle(-22.5 * Bank());
		m_Channel.SetAngle(-22.5 * CARRIERS.Find(Dial().GetFrequency()));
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
		{
			if (m_bOpen && m_Pack.Enabled)
				Request(PACK, 0, -1);
			else if (!m_bOpen && m_Screw.Enabled)
				Request(PACK, 0, 1);
			return;
		}
		if (phase != GRAY_EPanelEvent.TURN)
			return;
		if (id == CHANNEL || id == BLOCK)
			Request(id, 0, delta);
		if (id != VOLUME || !m_Mixer || m_bOpen || m_bResumePower)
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

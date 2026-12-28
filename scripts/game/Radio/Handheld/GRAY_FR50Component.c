[EntityEditorProps(category: "Voice Slider/Radio", description: "Motovola Talkalong FR50")]
class GRAY_FR50ComponentClass : GRAY_ChannelRadioComponentClass
{
}

class GRAY_FR50Component : GRAY_ChannelRadioComponent
{
	static const int VOLUME = 1;
	static const int MON = 2;
	static const int CALL = 3;
	static const int CHAN = 4;
	static const int SCROLL = 5;
	static const int PTT = 6;
	protected static const int SET_CHANNEL = 50;
	protected static const int SEND_CALL = 51;
	protected static const float EDIT_MS = 5000;
	protected static const float CALL_MS = GRAY_FR50Speaker.DURATION_MS;

	protected Gray_VoiceSlider m_Mixer;
	protected SCR_VONController m_VON;
	protected GRAY_PanelControl m_Volume;
	protected int m_iLevel;
	protected int m_iDraft;
	protected float m_fSaveAt;
	protected float m_fFlashUntil;
	protected float m_fCallUntil;
	protected float m_fNextCall;
	protected bool m_bLit;
	protected bool m_bPowered;
	protected bool m_bSidePTT;
	protected bool m_bShortcutPTT;
	protected IEntity m_Hand;
	protected TNodeId m_Thumb[3];
	protected float m_fPress;
	protected AudioHandle m_Hiss = AudioHandle.Invalid;
	protected AudioHandle m_Warning = AudioHandle.Invalid;
	protected AudioHandle m_Call = AudioHandle.Invalid;
	protected string m_sHeld;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
	}

	//------------------------------------------------------------------------------------------------
	// The published two-mile open path is the upper bound for this set.
	// Preserve a shorter native range or a lower server delivery cap.
	override protected void GRAY_ApplyReach(IEntity owner)
	{
		if (!owner || !m_BaseRadioComp || !Dial())
			return;
		Dial().SetRange(Math.Min(Dial().GetRange(), GRAY_RadioReach.Metres(owner.GetWorld())));
	}

	//------------------------------------------------------------------------------------------------
	int Channel()
	{
		return GRAY_FR50Channels.Number(Dial().GetFrequency());
	}

	//------------------------------------------------------------------------------------------------
	override string NetLabel()
	{
		int channel = Channel();
		if (!channel)
			return "FRS --";
		return "FRS " + channel.ToString();
	}

	//------------------------------------------------------------------------------------------------
	override string DialMHz(int khz)
	{
		return GRAY_FR50Channels.MHz(GRAY_FR50Channels.Number(khz));
	}

	//------------------------------------------------------------------------------------------------
	override int WheelFrequency(int khz, int delta)
	{
		// Selecting a net in the VON wheel supersedes an unfinished panel edit.
		m_iDraft = 0;
		int number = GRAY_FR50Channels.Number(khz);
		if (!number)
			number = Channel();
		return GRAY_FR50Channels.Carrier(GRAY_FR50Channels.Step(number, delta));
	}

	//------------------------------------------------------------------------------------------------
	override bool ApplyCommand(SCR_PlayerController pc, int command, int index, int value, string label)
	{
		if (!Replication.IsServer() || !HeldBy(pc) || !Dial() || !m_BaseRadioComp.IsPowered() || index || !label.IsEmpty())
			return false;

		int target = GRAY_FR50Channels.Carrier(value);
		if (!target)
			return false;
		if (command == SET_CHANNEL)
		{
			Dial().SetFrequency(target);
			return true;
		}

		float now = GetGame().GetWorld().GetWorldTime();
		if (command != SEND_CALL || now < m_fNextCall || target != Dial().GetFrequency() || !pc.GRAY_CanTune(Dial()))
			return false;
		m_fNextCall = now + CALL_MS;
		pc.GRAY_AllowFR50Speaker(Dial());
		GRAY_FR50Call message = new GRAY_FR50Call();
		message.Sender = pc.GetPlayerId();
		message.Source = Dial();
		message.Body = pc.GetControlledEntity();
		message.SetEncryptionKey(m_BaseRadioComp.GetEncryptionKey());
		Dial().BeginTransmission(message);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioSurface CreateDisplay()
	{
		return new GRAY_FR50LCD();
	}

	//------------------------------------------------------------------------------------------------
	override protected void StartDisplay()
	{
		m_Pose.UseFixedGrip(180);
		Animation anim = m_CharacterOwner.GetAnimation();
		if (anim)
		{
			m_Thumb[0] = anim.GetBoneIndex("LeftHandThumb2");
			m_Thumb[1] = anim.GetBoneIndex("LeftHandThumb3");
			m_Thumb[2] = anim.GetBoneIndex("LeftHandThumb4");
			m_Hand = m_CharacterOwner;
			SeatThumb(0);
		}
		m_bPowered = m_BaseRadioComp.IsPowered();
		if (m_bViewing)
			return;
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		m_Mixer = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		m_VON = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
	}

	//------------------------------------------------------------------------------------------------
	override protected bool PanelBlocked()
	{
		return super.PanelBlocked() || (m_VON && m_VON.GRAY_RadioWheelOpen());
	}

	//------------------------------------------------------------------------------------------------
	override protected void StopDisplay()
	{
		SeatThumb(0, true);
		m_Hand = null;
		if (m_VON && m_bSidePTT)
			m_VON.GRAY_PanelPTT(Dial(), false);
		ResetControls();
		m_VON = null;
		m_Mixer = null;
		m_Volume = null;
	}

	//------------------------------------------------------------------------------------------------
	// The stock long handset leaves the thumb over the shorter unit's LCD.
	// Curl the existing phalanges around the left shoulder and roll onto PTT.
	protected void SeatThumb(float press, bool clear = false)
	{
		m_fPress = press;
		if (!m_Hand || !m_Hand.GetAnimation())
			return;
		Animation anim = m_Hand.GetAnimation();
		vector relaxed[3] = {"0 16 16", "0 5 -1", "0 -2 6"};
		vector keyed[3] = {"1 12 14", "0 0 -1", "0 -9 8"};
		vector delta[4];
		Math3D.MatrixIdentity4(delta);
		for (int i; i < 3; i++)
		{
			if (m_Thumb[i] == -1)
				continue;
			if (!clear)
				Math3D.AnglesToMatrix(vector.Lerp(relaxed[i], keyed[i], press), delta);
			anim.SetBoneMatrix(m_Hand, m_Thumb[i], delta);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		StopWarning();
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void ResetControls()
	{
		StopWarning();
		MonitorHeld(false);
		SetShortcutPTT(false);
		GRAY_FR50Audio.Stop(m_Call);
		m_fCallUntil = 0;
		m_fFlashUntil = 0;
		m_iDraft = 0;
		m_bSidePTT = false;
		m_bLit = false;
	}

	//------------------------------------------------------------------------------------------------
	// A VON hotkey keys the same physical switch. A panel press already owns
	// its animation and must stay down until release, even after timeout.
	protected void SetShortcutPTT(bool pressed)
	{
		if (pressed == m_bShortcutPTT)
			return;
		m_bShortcutPTT = pressed;
		if (m_bSidePTT || !m_Panel)
			return;
		m_Panel.ShowKey(PTT, pressed);
		if (pressed)
			m_Link.Control(PTT, GRAY_EPanelEvent.PRESS);
		else
			m_Link.Control(PTT, GRAY_EPanelEvent.RELEASE);
	}

	//------------------------------------------------------------------------------------------------
	override int TransmitTimeout()
	{
		return 60;
	}

	//------------------------------------------------------------------------------------------------
	override void TellTimeout()
	{
		StopWarning();
		m_Warning = GRAY_FR50Audio.Play(Dial(), "FR50_LIMIT");
		if (m_Warning == AudioHandle.Invalid)
			return;

		// The native VON watchdog has already ended the transmission.
		// Continue the warning only while its physical switch is still down.
		m_sHeld = GRAY_FR50Audio.HeldAction(m_bSidePTT);
		GetGame().GetCallqueue().CallLater(CheckWarning, 100, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckWarning()
	{
		if (!m_BaseRadioComp || !m_BaseRadioComp.IsPowered() || m_sHeld.IsEmpty() || !GetGame().GetInputManager().GetActionTriggered(m_sHeld))
			StopWarning();
	}

	//------------------------------------------------------------------------------------------------
	protected void StopWarning()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(CheckWarning);
		GRAY_FR50Audio.Stop(m_Warning);
	}

	//------------------------------------------------------------------------------------------------
	override bool PrepareTransmit()
	{
		if (!m_BaseRadioComp || !m_BaseRadioComp.IsPowered() || !Dial())
			return false;

		// Pressing PTT during channel selection saves the draft without keying up.
		if (m_iDraft)
		{
			Commit();
			return false;
		}
		return Channel() > 0 && GetGame().GetWorld().GetWorldTime() >= m_fCallUntil;
	}

	//------------------------------------------------------------------------------------------------
	// Observers see a switch position, a proposed channel and the pilot.
	// Only an accepted command can retune the physical transceiver.
	override string PanelSnapshot()
	{
		int state = m_iLevel | (m_iDraft << 5);
		if (m_bLit)
			state |= 512;
		return state.ToString();
	}

	//------------------------------------------------------------------------------------------------
	override bool ValidPanel(string data)
	{
		if (data.IsEmpty() || data.Length() > 4)
			return false;
		int state = data.ToInt();
		return state >= 0 && state <= 1023 && state.ToString() == data
			&& (state & 31) <= GRAY_ListenerSettings.MAX_DIAL_LEVEL && ((state >> 5) & 15) <= GRAY_FR50Channels.COUNT;
	}

	//------------------------------------------------------------------------------------------------
	override bool PanelKeyValid(int key)
	{
		return key == -1 || (key >= MON && key <= PTT);
	}

	//------------------------------------------------------------------------------------------------
	override void RestorePanel(string data, bool viewing)
	{
		if (!viewing || !m_bViewing || !m_Panel || !ValidPanel(data))
			return;
		int state = data.ToInt();
		m_iLevel = state & 31;
		m_iDraft = (state >> 5) & 15;
		m_bLit = (state & 512) != 0;
	}

	//------------------------------------------------------------------------------------------------
	override vector SecondaryView()
	{
		return "-45 12 0";
	}

	//------------------------------------------------------------------------------------------------
	override int PanelView(vector turn)
	{
		if (turn[1] >= 43 && Math.AbsFloat(turn[0]) <= 58)
			return 2;
		if (turn[0] < -38 && turn[0] > -130)
			return 1;
		if (Math.AbsFloat(turn[0]) <= 58)
			return 0;
		return 3;
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		panel.SetDeck(52);
		panel.SetGripViews(vector.Zero, -52, 54, -18, 0.48);
		// The upper case tapers under the rocker and the side key wraps around it.
		panel.SetCase("-0.024 0 -0.018", "0.0228 0.105 0.012");
		m_Volume = panel.Add(VOLUME, GRAY_EPanelPart.KNOB, "0.0141 0.1157 0", "-0.0072 0 0", "0 -0.0069 0", 0.9, -1, "i_volume");
		m_Volume.MechanicalStops = true;
		m_Volume.Profile("0.0141 0.10906 0", "0 1 0", {"0.00023 0.00708 0", "0.0016 0.00726 0", "0.00532 0.00654 0",
			"0.00890 0.00547 0", "0.01148 0.00423 0", "0.01347 0.00248 0", "0.01430 0.0003 0"});

		GRAY_PanelControl mon = panel.Add(MON, GRAY_EPanelPart.KEY, "0.01612 0.05907 0.01880", "-0.004 0 0.00064", "0 -0.004 0.0002", 1, 0, "i_key_mon", 0.000672);
		mon.Cap = GRAY_FR50Caps.Monitor();
		mon.Cap.Sidewall("-0.00028 0 -0.00174");
		mon.HeldWheel = m_Volume;
		GRAY_PanelControl callKey = panel.Add(CALL, GRAY_EPanelPart.KEY, "0 0.06048 0.02019", "-0.0082 0 0", "0 -0.00345 0", 0.9, 0, "i_key_call", 0.000723);
		callKey.Cap = GRAY_FR50Caps.Call();
		callKey.Cap.Sidewall("0 0 -0.00193");
		GRAY_PanelControl chan = panel.Add(CHAN, GRAY_EPanelPart.KEY, "-0.01612 0.05907 0.01880", "-0.004 0 -0.00064", "0 -0.004 0.0002", 1, 0, "i_key_chan", 0.000672);
		chan.Cap = GRAY_FR50Caps.Channel();
		chan.Cap.Sidewall("0.00028 0 -0.00174");
		// Use the printed arrow centres for navigation and the pivot line for direction.
		GRAY_PanelControl rocker = panel.Add(SCROLL, GRAY_EPanelPart.ROCKER, "-0.01593 0.081 0.01691",
			"-0.003 0 -0.00077", "0.00324 -0.01280 0.00276", 0.79, 0, "i_scroll");
		rocker.Cap = GRAY_FR50Caps.Up();
		rocker.LowerCap = GRAY_FR50Caps.Down();
		rocker.Cap.Sidewall("0.00046 -0.00026 -0.0018");
		rocker.LowerCap.Sidewall("0.00046 -0.00026 -0.0018");
		rocker.Rocker(-4);
		rocker.Repeat = true;
		GRAY_PanelControl talk = panel.Add(PTT, GRAY_EPanelPart.KEY, "0.02898 0.0704 0.00712", "-0.00222 0 0.00665", "0 -0.01545 0", 0.56, 1, "i_side_ptt", 0.000953);
		talk.Cap = GRAY_FR50Caps.Talk();
		talk.Cap.Sidewall("-0.0021 0 -0.0007");
		panel.Navigation(chan, null, null);
	}

	//------------------------------------------------------------------------------------------------
	protected void MonitorHeld(bool down)
	{
		m_bMonitor = down;
		GRAY_FR50Audio.Stop(m_Hiss);
		if (down)
			m_Hiss = GRAY_FR50Audio.Play(Dial(), "FR50_MONITOR");
	}

	//------------------------------------------------------------------------------------------------
	protected void Volume(int delta)
	{
		if (!m_Mixer || !delta)
			return;
		int level = m_Mixer.RadioLevel(Dial());
		if (!m_BaseRadioComp.IsPowered())
		{
			if (delta > 0)
			{
				m_Mixer.AdjustFrequency(Dial(), delta - level, false, false);
				RadioToggle();
			}
			return;
		}
		if (delta < 0 && (level + delta <= 0 || !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME)))
		{
			if (m_VON && m_bSidePTT)
				m_VON.GRAY_PanelPTT(Dial(), false);
			ResetControls();
			RadioToggle();
			return;
		}
		m_Mixer.AdjustFrequency(Dial(), delta, false, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Commit()
	{
		if (m_iDraft != Channel())
			Request(SET_CHANNEL, 0, m_iDraft);
		m_iDraft = 0;
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing || !m_BaseRadioComp || !Dial())
			return;
		if (id == VOLUME)
		{
			if (phase == GRAY_EPanelEvent.TURN)
				Volume(delta);
			return;
		}
		m_Link.Control(id, phase, delta);
		if (phase == GRAY_EPanelEvent.PRESS && m_BaseRadioComp.IsPowered())
			GRAY_FR50Audio.Play(Dial(), "FR50_BUTTON");
		bool down = phase == GRAY_EPanelEvent.PRESS;
		bool powered = m_BaseRadioComp.IsPowered();
		if (id == PTT)
		{
			m_bSidePTT = down;
			if (m_VON)
				m_VON.GRAY_PanelPTT(Dial(), down && PrepareTransmit());
			if (!down)
				StopWarning();
			return;
		}
		if (id == MON)
		{
			MonitorHeld(down && powered);
			return;
		}

		float now = GetGame().GetWorld().GetWorldTime();
		if (!down || !powered || now < m_fCallUntil || (m_VON && m_VON.GRAY_KeyedSet() == Dial()))
			return;

		if (id == CHAN)
		{
			if (m_iDraft)
				Commit();
			else
			{
				m_iDraft = Math.Max(1, Channel());
				m_fSaveAt = now + EDIT_MS;
			}
		}
		else if (id == SCROLL && m_iDraft)
		{
			m_iDraft = GRAY_FR50Channels.Step(m_iDraft, delta);
			m_fSaveAt = now + EDIT_MS;
		}
		else if (id == CALL && !m_iDraft && Channel())
		{
			m_fCallUntil = now + CALL_MS;
			Request(SEND_CALL, 0, Channel());
			if (m_fCallUntil > now)
				m_Call = GRAY_FR50Audio.Alert(Dial());
		}
	}

	//------------------------------------------------------------------------------------------------
	bool SpeakerPosition(IEntity holder, out vector at)
	{
		if (!holder || holder != m_CharacterOwner || GetMode() != EGadgetMode.IN_HAND || !m_BaseRadioComp || !m_BaseRadioComp.IsPowered())
			return false;
		return GRAY_SpeakerReceiver.Locate(holder, GetOwner(), GRAY_SpeakerReceiver.PORTABLE, at, this);
	}

	//------------------------------------------------------------------------------------------------
	override void CommandFailed(int command)
	{
		if (command == SEND_CALL)
		{
			m_fCallUntil = 0;
			GRAY_FR50Audio.Stop(m_Call);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateDisplay(float dt, bool inspecting)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		bool powered = m_BaseRadioComp.IsPowered();
		if (powered != m_bPowered)
		{
			m_bPowered = powered;
			if (powered)
			{
				m_fFlashUntil = now + 230;
				GRAY_FR50Audio.Play(Dial(), "FR50_ON");
			}
			else
				ResetControls();
		}
		if (!powered)
			return;

		int level = GRAY_TransceiverMix.NORMAL_LEVEL;
		if (m_Mixer)
			level = m_Mixer.RadioLevel(Dial());
		if (m_bMonitor && (!inspecting || level != m_iLevel))
			MonitorHeld(inspecting);
		m_iLevel = level;
		if (m_iDraft && now >= m_fSaveAt)
			Commit();
		if (m_Call != AudioHandle.Invalid && now >= m_fCallUntil)
			m_Call = AudioHandle.Invalid;
		bool sending = m_VON && m_VON.GRAY_KeyedSet() == Dial();
		SetShortcutPTT(sending && !m_bSidePTT);
		m_bLit = now < m_fFlashUntil || now < m_fCallUntil || sending;
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateMechanism(float dt)
	{
		float pressed;
		if (m_bSidePTT || m_bShortcutPTT || (m_bViewing && m_iViewKey == PTT))
			pressed = 1;
		if (pressed != m_fPress)
			SeatThumb(m_fPress + Math.Clamp(pressed - m_fPress, -dt * 8, dt * 11));
		bool on = m_BaseRadioComp.IsPowered();
		int channel;
		bool blink;
		float angle;
		if (on)
		{
			angle = 9 + 238.0 * m_iLevel / GRAY_ListenerSettings.MAX_DIAL_LEVEL;
			channel = Channel();
			if (m_iDraft)
			{
				channel = m_iDraft;
				float now = GetGame().GetWorld().GetWorldTime();
				float elapsed = now;
				if (!m_bViewing)
					elapsed = EDIT_MS - (m_fSaveAt - now);
				int cycle = Math.Floor(elapsed * 0.0025);
				blink = (cycle & 1) != 0;
			}
		}
		m_Volume.SetAngle(-angle);
		GRAY_FR50LCD.Cast(m_Display).Show(channel, blink, on && m_bLit);
	}
}

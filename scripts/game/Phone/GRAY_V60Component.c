class GRAY_V60ComponentClass : GRAY_HandheldRadioComponentClass
{
}

//! The flip, keycaps and side switches are independently weighted on all four LODs.
class GRAY_V60Component : GRAY_HandheldRadioComponent
{
	[Attribute("", UIWidgets.EditBox, "Optional unique number (1 to 12 digits). Duplicates receive a free number.", category: "Phone")]
	protected string m_sPreferredNumber;

	protected ref array<GRAY_PanelControl> m_aFace = {};
	protected GRAY_PanelControl m_Flip;
	protected bool m_bOpen;
	protected bool m_bPowered = true;
	protected GRAY_PhoneLine m_Line;
	protected GRAY_PhoneExchange m_Exchange;
	protected ref GRAY_PhoneConsole m_Console;
	protected int m_iGameBest[3];
	protected static GRAY_V60Component s_Held;
	protected bool m_bVibrating;
	protected bool m_bListening;
	protected GRAY_PhonePose m_EarPose;
	static const string NETWORK = "GRAY_V60_NET";
	protected static const string NETWORK_PREFIX = NETWORK + "_";

	//------------------------------------------------------------------------------------------------
	int PersonalBest(int game, int score = 0)
	{
		if (game < 0 || game >= 3)
			return 0;
		m_iGameBest[game] = Math.Max(score, m_iGameBest[game]);
		return m_iGameBest[game];
	}
	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
		if (GetGame().InPlayMode() && Replication.IsServer())
			GetGame().GetCallqueue().Call(RegisterPhone);
	}

	//------------------------------------------------------------------------------------------------
	protected void RegisterPhone()
	{
		if (m_Line || !GetOwner() || GetOwner().IsDeleted() || !Replication.IsServer())
			return;
		m_Exchange = GRAY_PhoneExchange.Get();
		if (m_Exchange)
		{
			m_Line = m_Exchange.Register(this, m_sPreferredNumber);
			Route(0);
		}
	}

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneLine Line()
	{
		if (!m_Line && Replication.IsServer())
			RegisterPhone();
		return m_Line;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(RegisterPhone);
		if (m_Line && m_Exchange)
			m_Exchange.Remove(m_Line);
		m_Line = null;
		if (s_Held == this)
			s_Held = null;
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsPhone(BaseTransceiver dial)
	{
		if (!dial)
			return false;
		BaseRadioComponent radio = dial.GetRadio();
		if (!radio)
			return false;
		return IsPhoneKey(radio.GetEncryptionKey());
	}

	// Reuse the key only within a single observation. A call may
	// switch line, or the dial may become a spectator return.
	static bool IsPhoneKey(string key)
	{
		return key == NETWORK || key.StartsWith(NETWORK_PREFIX);
	}

	//------------------------------------------------------------------------------------------------
	void Route(int channel, int bearer = 0)
	{
		if (!Replication.IsServer() || !m_BaseRadioComp || !m_BaseRadioComp.TransceiversCount())
			return;
		BaseTransceiver dial = m_BaseRadioComp.GetTransceiver(0);
		if (!channel && OnSpeaker() && m_CharacterOwner)
			ToggleOutput(m_CharacterOwner);
		m_BaseRadioComp.SetPower(false);
		if (channel <= 0)
		{
			m_BaseRadioComp.SetEncryptionKey(NETWORK);
			return;
		}
		// A recycled channel must not match an old group or the idle network.
		string key = NETWORK;
		if (bearer > 0)
			key += "_" + bearer.ToString();
		m_BaseRadioComp.SetEncryptionKey(key);
		dial.SetFrequency(900000 + 25 * (channel - 1));
		dial.SetMuteState(false);
		m_BaseRadioComp.SetPower(true);
	}

	//------------------------------------------------------------------------------------------------
	bool CanConnect()
	{
		if (m_Console)
			return m_Console.CanConnect();
		return m_Line && m_Line.Powered && !m_Line.Call && !m_Line.Link;
	}

	//------------------------------------------------------------------------------------------------
	bool OnSpeaker()
	{
		return m_BaseRadioComp && m_BaseRadioComp.TransceiversCount() && SCR_RadioComponent.GRAY_PublicLevel(m_BaseRadioComp.GetTransceiver(0)) > 0;
	}

	//------------------------------------------------------------------------------------------------
	bool ToggleOutput(IEntity body)
	{
		if (!Replication.IsServer() || !body || !m_BaseRadioComp || !m_BaseRadioComp.IsPowered() || !m_BaseRadioComp.TransceiversCount())
			return false;
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		return mode && mode.GRAY_ToggleSpeaker(body, m_BaseRadioComp.GetTransceiver(0), 4) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_V60Component Conversation()
	{
		if (!s_Held || !s_Held.m_Console || !s_Held.m_Console.Active())
			return null;
		if (s_Held.GetMode() != EGadgetMode.IN_HAND || s_Held.m_CharacterOwner != SCR_PlayerController.GetLocalControlledEntity())
			return null;
		return s_Held;
	}

	//------------------------------------------------------------------------------------------------
	vector ReceiverPosition()
	{
		return GetOwner().CoordToParent(GRAY_PhonePose.RECEIVER);
	}

	//------------------------------------------------------------------------------------------------
	bool Receives(BaseTransceiver dial)
	{
		GRAY_MonitorReceiver feed = GRAY_MonitorReceiver.FromDial(dial);
		if (feed)
			return feed.ForHandset(GetOwner());
		return dial && dial.GetRadio() == m_BaseRadioComp && m_BaseRadioComp.IsPowered();
	}

	//------------------------------------------------------------------------------------------------
	//! A private receiver couples to the ear only in the last part of the lift.
	//! The microphone mute affects transmission only.
	void ListenChannels(out float left, out float right)
	{
		left = 0;
		right = 0;
		if (!m_Console || !m_CharacterOwner || !m_EarPose)
			return;

		vector view[4];
		CameraBase camera;
		if (GetGame().GetCameraManager())
			camera = GetGame().GetCameraManager().CurrentCamera();
		if (camera)
			camera.GetWorldTransform(view);
		else
			m_CharacterOwner.GetWorldTransform(view);
		vector offset = ReceiverPosition() - GRAY_SpeakerReceiver.Ear(m_CharacterOwner);
		if (m_Console.Speaker())
		{
			GRAY_SpeakerReceiver.Project(offset, view[0], view[2], 8, left, right, 8);
			return;
		}

		float seal = Math.Clamp((m_EarPose.EarWeight() - 0.79) / 0.21, 0, 1);
		if (!m_bListening || !m_bOpen)
			seal = 0;
		seal = seal * seal * (3 - 2 * seal);
		GRAY_SpeakerReceiver.Project(offset, view[0], view[2], 0.84, left, right);
		// Keep the unsealed receiver at most -58 dB before distance and pan.
		float leak = 0.0012 * (1 - seal);
		left = left * leak + seal;
		right = right * leak + 0.16 * seal;
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver Voice()
	{
		if (!m_Console || m_Console.Muted() || !m_BaseRadioComp || !m_BaseRadioComp.IsPowered() || !m_BaseRadioComp.TransceiversCount())
			return null;
		BaseTransceiver dial = m_BaseRadioComp.GetTransceiver(0);
		if (!IsPhone(dial))
			return null;
		return dial;
	}

	//------------------------------------------------------------------------------------------------
	void ReceiveDetail(int photo, int level, int part, string data)
	{
		GRAY_PhoneLCD screen = GRAY_PhoneLCD.Cast(m_Display);
		if (screen)
			screen.Detail(photo, level, part, data);
	}

	//------------------------------------------------------------------------------------------------
	void Receive(int kind, int arg, int count, string a, string b, string c)
	{
		if (kind == GRAY_EPhoneReply.PICTURE)
		{
			GRAY_PhoneLCD screen = GRAY_PhoneLCD.Cast(m_Display);
			if (screen)
				screen.Fragment(arg, count, a);
			return;
		}
		if (!m_Console || m_bViewing || s_Held != this)
			return;
		bool active = m_Console.Active() && !m_Console.Muted();
		m_Console.Receive(kind, arg, count, a, b, c);
		m_bPowered = m_Console.Powered();
		if (m_Console.Active() && !m_bOpen)
		{
			Flip(true);
			m_Console.Fold(true);
		}
		if (active && (!m_Console.Active() || m_Console.Muted()))
			ReleasePhoneSpeech();
	}

	//------------------------------------------------------------------------------------------------
	protected void ReleasePhoneSpeech()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		SCR_VONController controller = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		if (controller)
			controller.GRAY_EndPhoneSpeech();
	}

	//------------------------------------------------------------------------------------------------
	override void RadioToggle()
	{
		// Only the exchange powers the voice transceiver. PWR controls the handset.
	}

	//------------------------------------------------------------------------------------------------
	override bool ChangeFrequencyStep(bool direction)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GRAY_Cycle(BaseTransceiver dial, bool changePower)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool PrepareTransmit()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioSurface CreateDisplay()
	{
		return new GRAY_PhoneLCD();
	}

	//------------------------------------------------------------------------------------------------
	override string PanelSnapshot()
	{
		// Only the exposed display is legible to nearby players.
		int status = 0;
		if (m_bOpen)
			status++;
		if (m_bPowered)
			status += 2;
		if (m_bListening)
			status += 4;
		GRAY_PhoneLCD lcd = GRAY_PhoneLCD.Cast(m_Display);
		if (lcd && m_bPowered)
			return status.ToString() + lcd.VisiblePage(m_bOpen);
		return status.ToString();
	}

	//------------------------------------------------------------------------------------------------
	override bool ValidPanel(string data)
	{
		if (data.IsEmpty() || data.Length() > 180 || !"01234567".Contains(data.Substring(0, 1)))
			return false;
		return data.Length() == 1 || data.Substring(1, 1) == "|";
	}

	//------------------------------------------------------------------------------------------------
	override bool PanelKeyValid(int key)
	{
		return key >= -1 && key <= GRAY_EPhoneKey.LATCH;
	}

	//------------------------------------------------------------------------------------------------
	override void RestorePanel(string data, bool viewing)
	{
		if (!viewing || !ValidPanel(data))
			return;
		int status = data.Substring(0, 1).ToInt();
		m_bPowered = (status & 2) != 0;
		m_bListening = (status & 4) != 0;
		if (m_EarPose)
			m_EarPose.Listen(m_bListening);
		Flip((status & 1) != 0);
		GRAY_PhoneLCD lcd = GRAY_PhoneLCD.Cast(m_Display);
		if (lcd && data.Length() > 1)
			lcd.Mirror(data, m_bOpen, m_bPowered);
		else
			PublicScreen();
	}

	//------------------------------------------------------------------------------------------------
	protected void PublicScreen()
	{
		GRAY_PhoneLCD lcd = GRAY_PhoneLCD.Cast(m_Display);
		if (lcd)
		{
			lcd.Viewfinder(false);
			lcd.Picture(0);
			string time = GRAY_PhoneText.Clock();
			lcd.Paint("MOTOVOLA", "", time, "", -1, "BOOK", "MSGS", time, time, false, false, m_bPowered);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Flip(bool opened)
	{
		m_bOpen = opened;
		if (!m_Flip)
			return;
		foreach (GRAY_PanelControl part : m_aFace)
			part.Enabled = opened;
		if (opened)
		{
			m_Flip.SetAngle(158);
			m_Flip.Center = "0 0.146 0.042";
			m_Flip.Down = "0 -0.0084 -0.0034";
		}
		else
		{
			m_Flip.SetAngle(0);
			m_Flip.Center = "0 0.041 0.017";
			m_Flip.Down = "0 -0.038 0";
		}
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Cap(GRAY_RadioPanel panel, int id, string name, float x, float y, float width, float height, bool rocker = false)
	{
		GRAY_EPanelPart kind = GRAY_EPanelPart.KEY;
		if (rocker)
			kind = GRAY_EPanelPart.ROCKER;
		GRAY_PanelControl key = panel.Add(id, kind, Vector(x, y, 7.18) * 0.001, Vector(-width, 0, 0) * 0.0005, Vector(0, -height, 0) * 0.0005, 0.7, 0, name, 0.00052);
		m_aFace.Insert(key);
		return key;
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		m_aFace.Clear();
		panel.SetCase("-0.0219 0.002 -0.0104", "0.0219 0.080 0.00622");
		panel.SetGripViews("0 0 0", -112, 112, -59, 0.4);
		m_Flip = panel.Add(GRAY_EPhoneKey.FLIP, GRAY_EPanelPart.KEY, "0 0.041 0.017", "-0.021 0 0", "0 -0.038 0", 0.42, 0, "i_flip");
		m_Flip.MechanicalStops = true;
		for (int row; row < 4; row++)
		{
			for (int column; column < 3; column++)
			{
				int digit = row * 3 + column + 1;
				string bone = "i_dial_" + digit.ToString();
				if (row == 3)
				{
					if (column == 0)
					{
						digit = GRAY_EPhoneKey.STAR;
						bone = "i_dial_star";
					}
					else if (column == 1)
					{
						digit = 0;
						bone = "i_dial_0";
					}
					else
					{
						digit = GRAY_EPhoneKey.HASH;
						bone = "i_dial_hash";
					}
				}
				float y = 49.01 - 8.38 * row;
				if (column == 1)
					y -= 0.66;
				Cap(panel, digit, bone, (1 - column) * (13.62 - 0.14 * row), y, 11.55, 6.75);
			}
		}
		GRAY_PanelControl menu = Cap(panel, GRAY_EPhoneKey.MENU, "i_menu", 0, 68.97, 14.3, 4.9);
		Cap(panel, GRAY_EPhoneKey.LEFT, "i_soft_l", 12.24, 69.08, 10.6, 4.5);
		Cap(panel, GRAY_EPhoneKey.RIGHT, "i_soft_r", -12.24, 69.08, 10.6, 4.5);
		GRAY_PanelControl back = Cap(panel, GRAY_EPhoneKey.END, "i_end", 16.08, 60.01, 6.9, 11.9);
		Cap(panel, GRAY_EPhoneKey.SEND, "i_send", -16.08, 60.01, 6.9, 11.9);
		Cap(panel, GRAY_EPhoneKey.POWER, "i_power", 11.6, 15.83, 8.65, 7.65);
		GRAY_PanelControl scroll = Cap(panel, GRAY_EPhoneKey.SCROLL, "i_scroll", 0, 59.49, 10.2, 10.75, true);
		scroll.Rocker(5);
		scroll.Repeat = true;
		GRAY_PanelControl volume = panel.Add(GRAY_EPhoneKey.VOLUME, GRAY_EPanelPart.ROCKER, "0.0227 0.07137 0.00249", "0 0 0.0029", "0 -0.0085 0", 0.65, -1, "i_volume");
		volume.Rocker(3);
		volume.Repeat = true;
		panel.Add(GRAY_EPhoneKey.SMART, GRAY_EPanelPart.KEY, "0.0227 0.05828 0.00245", "0 0 0.0029", "0 -0.0035 0", 0.85, -1, "i_smart", 0.00052);
		panel.Add(GRAY_EPhoneKey.VOICE, GRAY_EPanelPart.KEY, "-0.0227 0.07613 0.00244", "0 0 -0.0029", "0 -0.00365 0", 0.85, -1, "i_voice", 0.00052);
		panel.Navigation(menu, back, m_Flip);
		Flip(false);
	}

	//------------------------------------------------------------------------------------------------
	override vector SecondaryView()
	{
		return "77 0 0";
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioPose CreateHandPose(IEntity body)
	{
		GRAY_PhonePose pose = new GRAY_PhonePose(body);
		m_EarPose = pose;
		return pose;
	}

	//------------------------------------------------------------------------------------------------
	override protected void StartDisplay()
	{
		PublicScreen();
		if (m_bViewing)
			return;
		s_Held = this;
		m_Console = new GRAY_PhoneConsole(this, GRAY_PhoneLCD.Cast(m_Display));
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GRAY_UsePhone(this, GRAY_EPhoneRequest.SYNC);
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateDisplay(float dt, bool inspecting)
	{
		if (!m_Console)
			return;
		GRAY_PhoneLCD lcd = GRAY_PhoneLCD.Cast(m_Display);
		if (lcd)
			m_Panel.HidePointer(lcd.Exposing());
		m_Console.Tick(inspecting);
		m_Panel.ArcadeKeys(m_Console.GameKeys());
		m_bListening = m_bOpen && m_Console.Active() && !m_Console.Speaker() && !PanelBlocked();
		if (m_EarPose)
			m_EarPose.Listen(m_bListening);
		bool vibrate = m_Console.Buzzing();
		if (vibrate || m_bVibrating)
		{
			vector position = m_vKeypad;
			if (vibrate)
				position[0] = position[0] + 0.00055 * Math.Sin(GetGame().GetWorld().GetWorldTime() * 0.101);
			m_Pose.Configure(m_vGripAngles, m_vGripOffset, position, m_fPivot);
			m_bVibrating = vibrate;
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void StopDisplay()
	{
		if (m_Console)
		{
			if (m_Console.Active())
				ReleasePhoneSpeech();
			m_Console.Close();
		}
		m_Console = null;
		m_EarPose = null;
		m_bListening = false;
		m_bVibrating = false;
		if (s_Held == this)
			s_Held = null;
		m_bOpen = false;
		m_Flip = null;
		m_aFace.Clear();
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing || !PanelKeyValid(id) || id < 0 || (!m_bOpen && id < GRAY_EPhoneKey.FLIP))
			return;
		if (m_Link)
			m_Link.Control(id, phase, delta);
		if (phase != GRAY_EPanelEvent.PRESS)
			return;
		if (id == GRAY_EPhoneKey.FLIP)
		{
			Flip(!m_bOpen);
			if (m_Console)
				m_Console.Fold(m_bOpen);
		}
		else if (m_Console)
			m_Console.Press(id, delta);
	}
}

[EntityEditorProps(category: "Voice Slider/Phones", description: "Milky Way field computer")]
class GRAY_MilkyWayComponentClass : GRAY_HandheldRadioComponentClass
{
}

class GRAY_MilkyWayComponent : GRAY_HandheldRadioComponent
{
	static const int GLASS = 1;
	static const int SIDE = 2;
	static const int LOUDER = 3;
	static const int QUIETER = 4;
	static const int BACK = 5;
	static const int HOME = 6;

	protected ref GRAY_MWSession m_Session;
	protected ref GRAY_MWChest m_Chest;
	protected bool m_bClosing;
	protected float m_fAppliedRoll;
	protected float m_fRemoteRoll;
	// Server only. A broken cable stays offline until the holder changes it.
	protected ref GRAY_MWLink m_Wire;

	//------------------------------------------------------------------------------------------------
	GRAY_MWLink Cable(SCR_PlayerController pc)
	{
		if (m_Wire && m_Wire.Holder == pc && m_Wire.Body == pc.GetControlledEntity())
			return m_Wire;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	void SetCable(SCR_PlayerController pc, GRAY_MPU5Component radio)
	{
		if (!Replication.IsServer() || !HeldBy(pc))
			return;
		m_Wire = null;
		if (radio)
			m_Wire = new GRAY_MWLink(pc, radio);
	}

	protected IEntity m_User;
	protected ref GRAY_PanelControl m_Back;
	protected ref GRAY_PanelControl m_Home;
	protected bool m_bGuideBound;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
	}

	// Only public grip motion travels to nearby players. App state and
	// screen contents are never sent through the radio inspection channel.
	override string PanelSnapshot()
	{
		int angle = Math.Round(m_fAppliedRoll);
		return angle.ToString();
	}

	//------------------------------------------------------------------------------------------------
	override bool ValidPanel(string data)
	{
		if (data.IsEmpty() || data.Length() > 4)
			return false;
		int angle = data.ToInt();
		return angle >= 0 && angle <= 90 && angle.ToString() == data;
	}

	//------------------------------------------------------------------------------------------------
	override void RestorePanel(string data, bool viewing)
	{
		if (viewing && ValidPanel(data))
			m_fRemoteRoll = data.ToInt();
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioPanel CreatePanel(GRAY_PanelTarget target)
	{
		return new GRAY_MWPanel(target);
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioSurface CreateDisplay()
	{
		return new GRAY_MilkyWayScreen();
	}

	//------------------------------------------------------------------------------------------------
	override protected void StartDisplay()
	{
		m_Pose.UseFixedGrip(180);
		m_fRemoteRoll = 0;
		m_fAppliedRoll = 0;
		if (m_Chest)
			m_Chest.Close();
		if (m_bViewing || !m_CharacterOwner || m_CharacterOwner != SCR_PlayerController.GetLocalControlledEntity())
			return;
		// Some Slider configurations offer a shared hold-to-reveal binding.
		// The phone also has an independent Show controls preference.
		m_bGuideBound = false;
		InputManager input = GetGame().GetInputManager();
		if (!m_bViewing && input)
		{
			for (int i = input.GetActionCount() - 1; i >= 0; i--)
			{
				if (input.GetActionName(i) == "GRAY_PanelGuide")
				{
					m_bGuideBound = true;
					break;
				}
			}
		}
		if (!m_Session || m_User != m_CharacterOwner)
		{
			if (m_Session)
				m_Session.Close();
			m_Session = new GRAY_MWSession();
			m_User = m_CharacterOwner;
		}
		GRAY_MWPanel.Cast(m_Panel).SetGlass(GRAY_MilkyWayScreen.Cast(m_Display), m_Session);
		ApplyRoll(m_Session.m_Orientation.Roll);
		m_Session.Resume(m_User, GetOwner());
		GRAY_MilkyWayScreen.Cast(m_Display).Show(m_Session);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWComms TakClient(IEntity user)
	{
		if (!m_Session || !user || user != m_User || user != SCR_PlayerController.GetLocalControlledEntity())
			return null;
		return m_Session.m_Tak;
	}

	//------------------------------------------------------------------------------------------------
	override protected void StopDisplay()
	{
		ApplyRoll(0);
		if (!m_bViewing && m_Session)
		{
			m_Session.Pause();
			if (!m_bClosing)
			{
				if (!m_Chest)
					m_Chest = new GRAY_MWChest();
				m_Chest.Watch(this, m_Session);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		m_bClosing = true;
		if (m_Chest)
			m_Chest.Close();
		super.OnDelete(owner);
		if (m_Session)
			m_Session.Close();
		m_Session = null;
	}

	//------------------------------------------------------------------------------------------------
	// Roll the prop in the palm, not the camera or the entire arm. Offset
	// the hand by the extra half-width to keep the thumb on the left rim.
	protected void ApplyRoll(float degrees)
	{
		if (m_fAppliedRoll == degrees || !m_Pose || !m_Grip || m_Grip.GetAttachedEntity() != GetOwner())
			return;
		vector base[4], grip[4];
		Math3D.AnglesToMatrix(m_vGripAngles, base);
		float s = Math.Sin(degrees * Math.DEG2RAD);
		float c = Math.Cos(degrees * Math.DEG2RAD);
		float wide = s;
		// Intersect the edge at thumb height as the corners pass through
		// the grip. Preserve a small overlap at the rounded corners.
		float lip = 0.017;
		float alongWidth = (0.034 + wide * lip) / Math.Max(0.01, Math.AbsFloat(c));
		float alongHeight = (0.070 - Math.AbsFloat(c) * lip) / Math.Max(0.01, wide);
		float shift = Math.Min(alongWidth, alongHeight) - 0.034;
		grip[0] = base[0] * c - base[1] * s;
		grip[1] = base[0] * s + base[1] * c;
		grip[2] = base[2];
		grip[3] = m_vGripOffset + (base[1] - grip[1]) * m_fPivot + Vector(shift, 0, 0);
		vector keypad = m_vKeypad + Vector(-shift, 0, 0.012 * wide);
		m_Pose.Configure(m_vGripAngles, grip[3], keypad, m_fPivot);
		m_Grip.SetAdditiveTransformLS(grip);
		m_fAppliedRoll = degrees;
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateMechanism(float dt)
	{
		if (!m_bViewing)
		{
			if (m_Session)
				ApplyRoll(m_Session.m_Orientation.Roll);
			return;
		}
		float delta = m_fRemoteRoll - m_fAppliedRoll;
		if (Math.AbsFloat(delta) < 0.25)
			ApplyRoll(m_fRemoteRoll);
		else
			ApplyRoll(m_fAppliedRoll + delta * (1 - Math.Pow(0.5, dt / 0.04)));
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateDisplay(float dt, bool inspecting)
	{
		if (!m_Session || !m_Display || m_bViewing)
			return;
		InputManager input = GetGame().GetInputManager();
		bool guide;
		if (inspecting && m_bGuideBound && input && !m_Session.m_Keyboard.Active())
		{
			input.ActivateAction("GRAY_PanelGuide");
			guide = input.GetActionValue("GRAY_PanelGuide") > 0.5;
		}
		m_Session.Guide(guide);
		m_Session.Update(dt, m_CharacterOwner, inspecting);
		if (GRAY_MWPanel.Cast(m_Panel).RollInput(m_Session.m_Orientation, dt, inspecting))
			m_Session.Reflow();
		GRAY_MilkyWayScreen.Cast(m_Display).Show(m_Session);
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing || !m_Session || !m_Display || !m_CharacterOwner || m_CharacterOwner != SCR_PlayerController.GetLocalControlledEntity())
			return;

		GRAY_MilkyWayScreen screen = GRAY_MilkyWayScreen.Cast(m_Display);
		if (phase == GRAY_EPanelEvent.RELEASE || id != GLASS)
			m_Session.m_Keyboard.Read(m_Session);
		if (id == GLASS)
			m_Session.Input(screen, phase, m_Session.m_Orientation.View.Screen(uv), delta);
		else if (phase == GRAY_EPanelEvent.PRESS)
			m_Session.Key(id);
		if (phase == GRAY_EPanelEvent.RELEASE || id != GLASS)
			m_Session.m_Keyboard.Sync(m_Session);
		screen.Show(m_Session);
	}

	//------------------------------------------------------------------------------------------------
	override void FocusScreen(int id, vector uv, out vector minimum, out vector maximum)
	{
		minimum = vector.Zero;
		maximum = vector.Zero;
		if (id != GLASS || m_bViewing || !m_Session || !m_Display)
			return;
		GRAY_MilkyWayScreen screen = GRAY_MilkyWayScreen.Cast(m_Display);
		GRAY_MWTarget target = m_Session.Focus(screen, m_Session.m_Orientation.View.Screen(uv));
		if (target)
			target.Bounds(minimum, maximum);
	}

	//------------------------------------------------------------------------------------------------
	override vector SecondaryView()
	{
		return "48 0 0";
	}

	//------------------------------------------------------------------------------------------------
	override bool GRAY_Cycle(BaseTransceiver dial, bool changePower)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl SideKey(GRAY_RadioPanel panel, int id, float height, float halfLength, string bone)
	{
		GRAY_PanelControl key = panel.Add(id, GRAY_EPanelPart.KEY, Vector(-0.035932, height, 0), "0 0 -0.0015", Vector(0, -halfLength, 0), 0.78, -1, bone, 0.000295);
		key.ConfigureMotion("1 0 0", vector.Zero);
		return key;
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		panel.SetGripViews(vector.Zero, -45, 55, -27, 0.5);
		panel.SetCase("-0.03545 0 -0.0038", "0.03545 0.1463 0.00379");
		GRAY_PanelControl display = panel.Add(GLASS, GRAY_EPanelPart.SCREEN, "0 0.07315 0.0038", "-0.03225 0 0", "0 -0.069875 0", 0.2);
		SideKey(panel, SIDE, 0.0842, 0.0061, "i_side");
		SideKey(panel, LOUDER, 0.11415, 0.00493, "i_volume_up");
		SideKey(panel, QUIETER, 0.1042, 0.00493, "i_volume_down");
		// The shared Back and alternate shortcuts operate Android navigation, even
		// when the power key is on the far side of the handset.
		m_Back = Shortcut(display, BACK);
		m_Home = Shortcut(display, HOME);
		panel.Navigation(display, m_Back, m_Home);
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Shortcut(GRAY_PanelControl glass, int id)
	{
		GRAY_PanelControl key = new GRAY_PanelControl();
		key.Target = glass.Target;
		key.Visible = true;
		key.Id = id;
		return key;
	}
}

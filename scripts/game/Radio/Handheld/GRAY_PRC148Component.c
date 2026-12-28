enum GRAY_E148Key
{
	MODE,
	GROUP,
	ESC,
	DOWN,
	UP,
	ENTER,
	ALT,
	VOLUME,
	SELECTOR,
	ANTENNA = 10,
	F1,
	F2,
	PTT,
	SQUELCH,
	LOCK
}

[EntityEditorProps(category: "Voice Slider/Radio", description: "AN/PRC-148 JEM")]
class GRAY_PRC148ComponentClass : GRAY_PresetRadioComponentClass
{
}

class GRAY_PRC148Component : GRAY_PresetRadioComponent
{
	protected GRAY_PanelControl m_Volume;
	protected GRAY_PanelControl m_Selector;
	protected GRAY_PanelControl m_Antenna;
	protected int m_iLastMotion;
	protected ref GRAY_JEMConsole m_Console;
	protected int m_iSelector;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
	}

	//------------------------------------------------------------------------------------------------
	override string PanelSnapshot()
	{
		if (!m_Console || m_bViewing)
			return string.Empty;
		return m_Console.Snapshot();
	}

	//------------------------------------------------------------------------------------------------
	override bool ValidPanel(string data)
	{
		return GRAY_JEMConsole.ValidSnapshot(data);
	}

	//------------------------------------------------------------------------------------------------
	override bool PanelKeyValid(int key)
	{
		return key == -1 || (key >= GRAY_E148Key.MODE && key <= GRAY_E148Key.ALT)
			|| (key >= GRAY_E148Key.F1 && key <= GRAY_E148Key.LOCK);
	}

	//------------------------------------------------------------------------------------------------
	override int PanelSelector()
	{
		return m_iSelector;
	}

	//------------------------------------------------------------------------------------------------
	override void RestorePanel(string data, bool viewing)
	{
		if (m_Console && m_bViewing == viewing)
			m_Console.Restore(data, viewing);
	}

	//------------------------------------------------------------------------------------------------
	override protected void ShowSelector(int selector)
	{
		m_iSelector = selector;
		m_Selector.SetAngle(-22.5 * selector);
	}

	//------------------------------------------------------------------------------------------------
	override int LiveChannel(int khz)
	{
		if (m_Console)
		{
			int scanned = m_Console.ScannedChannel(khz);
			if (scanned >= 0)
				return scanned;
		}
		return super.LiveChannel(khz);
	}

	//------------------------------------------------------------------------------------------------
	override int TransmitTimeout()
	{
		if (m_Console)
			return m_Console.TransmitTimeout();
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	override void TellTimeout()
	{
		if (m_Console)
			m_Console.Notify("TX TIMEOUT");
	}

	//------------------------------------------------------------------------------------------------
	override bool PrepareTransmit()
	{
		return !m_Console || m_Console.PrepareTransmit();
	}

	//------------------------------------------------------------------------------------------------
	bool HasAntenna()
	{
		return m_Socket && m_Socket.Part();
	}

	//------------------------------------------------------------------------------------------------
	int AntennaMotion()
	{
		if (!m_Socket)
			return 0;
		return m_Socket.Motion();
	}

	//------------------------------------------------------------------------------------------------
	void AnimateDials(int position, int volume)
	{
		ShowSelector(position);
		if (m_BaseRadioComp.IsPowered())
			m_Volume.SetAngle(-12 * (volume + 1));
		else
			m_Volume.SetAngle(0);
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioSurface CreateDisplay()
	{
		return new GRAY_RadioLCD();
	}

	//------------------------------------------------------------------------------------------------
	override protected void StartDisplay()
	{
		if (!m_Console)
			m_Console = new GRAY_JEMConsole(this);
		if (m_bViewing)
			m_Console.Observe(GRAY_RadioLCD.Cast(m_Display));
		else
			m_Console.Open(GRAY_RadioLCD.Cast(m_Display));
	}

	//------------------------------------------------------------------------------------------------
	override protected void StopDisplay()
	{
		if (m_Console)
			m_Console.Close();
		if (m_bViewing)
			m_Console = null;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool PanelBlocked()
	{
		return super.PanelBlocked() || (m_Console && m_Console.WheelOpen());
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateDisplay(float dt, bool inspecting)
	{
		m_Console.Tick(inspecting);
		int motion = AntennaMotion();
		bool installed = HasAntenna();
		if (inspecting && motion != m_iLastMotion)
		{
			if (motion < 0)
				m_Panel.Present("0 41 0", m_Antenna);
			else if (m_iLastMotion > 0 && installed)
				m_Panel.Present(vector.Zero, m_Selector);
		}
		m_iLastMotion = motion;

		// The case hides an empty connector in a straight-on view. Never offer a hit on the grille.
		vector turn = m_Panel.Rotation();
		m_Antenna.Enabled = (installed && turn[1] >= -12) || (turn[1] >= 21 && Math.AbsFloat(turn[0]) < 52);
		// Switch from the sides of the dials to their caps as the top comes into view.
		if (m_Panel.View() == 2)
		{
			m_Volume.View = 2;
			m_Volume.Center = "0.02208 0.2163 0.00365";
			m_Volume.Down = "0 0 0.0066";
			m_Volume.Radius = 1;
			m_Selector.View = 2;
			m_Selector.Center = "-0.00016 0.2158 0.00003";
			m_Selector.Down = "0 0 0.00805";
			m_Selector.Radius = 1;
			m_Antenna.Center = "0.01528 0.210 -0.00822";
			if (installed)
				m_Antenna.Center = "0.01528 0.231 -0.00822";
			m_Antenna.Right = "-0.0059 0 0";
			m_Antenna.Down = "0 0 0.0059";
			m_Antenna.Radius = 1;
			return;
		}
		m_Volume.View = 0;
		m_Volume.Center = "0.02208 0.211 0.01025";
		m_Volume.Down = "0 -0.0053 0";
		m_Volume.Radius = 0.65;
		m_Selector.View = 0;
		m_Selector.Center = "-0.00016 0.2101 0.00808";
		m_Selector.Down = "0 -0.0057 0";
		m_Selector.Radius = 0.72;
		m_Antenna.Radius = 0.28;
		float yaw = turn[0] * Math.DEG2RAD;
		m_Antenna.Right = Vector(-0.0059 * Math.Cos(yaw), 0, -0.0059 * Math.Sin(yaw));
		if (installed)
		{
			m_Antenna.Center = "0.01528 0.231 -0.00822";
			m_Antenna.Down = "0 -0.016 0";
		}
		else
		{
			m_Antenna.Center = "0.01528 0.210 -0.00822";
			m_Antenna.Down = "0 -0.005 0";
		}
	}

	//------------------------------------------------------------------------------------------------
	override void CommandFailed(int command)
	{
		if (!m_Console)
			return;
		if (command == GRAY_EPanelCommand.UNSCREW)
			m_Console.Notify("NO POUCH SPACE");
		else if (command == GRAY_EPanelCommand.ATTACH || command == GRAY_EPanelCommand.ATTACH_SHORT)
			m_Console.Notify("NO SPARE WHIP");
		else
			m_Console.Notify("NOT CHANGED");
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Key(GRAY_RadioPanel panel, int key, vector center, string bone)
	{
		return panel.Add(key, GRAY_EPanelPart.KEY, center, "-0.00635 0 0", "0 -0.00328 0", 1, 0, bone, 0.00078);
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		panel.SetDeck(68);
		GRAY_PanelControl mode = Key(panel, GRAY_E148Key.MODE, "0.0161 0.11772 0.01955", "i_key_mode");
		Key(panel, GRAY_E148Key.GROUP, "0 0.11772 0.01955", "i_key_group");
		GRAY_PanelControl back = Key(panel, GRAY_E148Key.ESC, "-0.0161 0.11772 0.01955", "i_key_escape");
		GRAY_PanelControl down = Key(panel, GRAY_E148Key.DOWN, "0.0161 0.10945 0.01955", "i_key_down");
		GRAY_PanelControl up = Key(panel, GRAY_E148Key.UP, "0 0.10945 0.01955", "i_key_up");
		Key(panel, GRAY_E148Key.ENTER, "-0.0161 0.10945 0.01955", "i_key_enter");
		GRAY_PanelControl alt = panel.Add(GRAY_E148Key.ALT, GRAY_EPanelPart.KEY, "0.0176 0.09998 0.01955", "-0.00445 0 0", "0 -0.00445 0", 1, 0, "i_key_alt", 0.00078);
		up.Opposite = down;
		down.Opposite = up;
		up.Repeat = true;
		down.Repeat = true;
		panel.Navigation(mode, back, alt);

		m_Volume = panel.Add(GRAY_E148Key.VOLUME, GRAY_EPanelPart.KNOB, "0.02208 0.211 0.01025", "-0.0066 0 0", "0 -0.0053 0", 0.65, 0, "i_volume");
		m_Selector = panel.Add(GRAY_E148Key.SELECTOR, GRAY_EPanelPart.KNOB, "-0.00016 0.2101 0.00808", "-0.00805 0 0", "0 -0.0057 0", 0.72, 0, "i_channel01");

		m_Antenna = panel.Add(GRAY_E148Key.ANTENNA, GRAY_EPanelPart.FITTING, "0.01528 0.231 -0.00822", "-0.0059 0 0", "0 -0.016 0", 0.28, -1);
		panel.Add(GRAY_E148Key.F1, GRAY_EPanelPart.KEY, "0.0335 0.1661 -0.0006", "0 0 0.0068", "0 -0.00375 0", 0.5, 1, "i_side_function1", 0.00064);
		panel.Add(GRAY_E148Key.F2, GRAY_EPanelPart.KEY, "0.0335 0.1566 -0.0006", "0 0 0.0068", "0 -0.00375 0", 0.5, 1, "i_side_function2", 0.00064);
		panel.Add(GRAY_E148Key.PTT, GRAY_EPanelPart.KEY, "0.0335 0.1318 -0.0006", "0 0 0.007", "0 -0.0137 0", 0.35, 1, "i_side_ptt", 0.00091);
		panel.Add(GRAY_E148Key.SQUELCH, GRAY_EPanelPart.KEY, "0.0335 0.1072 -0.0006", "0 0 0.0051", "0 -0.0034 0", 0.65, 1, "i_side_squelch", 0.00064);
		panel.Add(GRAY_E148Key.LOCK, GRAY_EPanelPart.KEY, "0.03325 0.196 0.010445", "0 0 0.0047", "0 -0.0075 0", 0.26, 1, "i_interlock", -0.0031);
	}

	//------------------------------------------------------------------------------------------------
	override vector SecondaryView()
	{
		return "-56 0 0";
	}

	//------------------------------------------------------------------------------------------------
	override int PanelView(vector turn)
	{
		if (turn[1] >= 40 && Math.AbsFloat(turn[0]) <= 58)
			return 2;
		if (turn[0] < -38 && turn[0] > -130)
			return 1;
		if (Math.AbsFloat(turn[0]) <= 58)
			return 0;
		return 3;
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing)
			return;
		if (m_Link && id != GRAY_E148Key.VOLUME)
		{
			if (PanelKeyValid(id))
				m_Link.Control(id, phase);
			else
				m_Link.Control(-1, phase);
		}
		if (id == GRAY_E148Key.ANTENNA)
		{
			if (phase == GRAY_EPanelEvent.PRESS || phase == GRAY_EPanelEvent.TURN)
				OperateSocket(delta < 0);
			return;
		}
		if (m_Console)
			m_Console.Input(id, phase, delta);
	}
}

[EntityEditorProps(category: "Voice Slider/Radio", description: "AN/PRC-152 handheld with physical keypad and fittings")]
class GRAY_PRC152RadioComponentClass : GRAY_PRC152ComponentClass
{
}

class GRAY_PRC152RadioComponent : GRAY_PRC152Component
{
	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Key(GRAY_RadioPanel panel, int id, vector center, string bone)
	{
		return panel.Add(id, GRAY_EPanelPart.KEY, center, "-0.004645 0 0", "0 -0.00329 0", 0.67, 0, bone, 0.00082);
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		panel.SetDeck(74);
		Key(panel, GRAY_E152Key.ONE, "0.0174 0.124 0.02101", "i_key_1");
		GRAY_PanelControl light = Key(panel, GRAY_E152Key.TWO, "0.0058 0.124 0.02101", "i_key_2");
		Key(panel, GRAY_E152Key.THREE, "-0.0058 0.124 0.02101", "i_key_3");
		GRAY_PanelControl clear = Key(panel, GRAY_E152Key.CLEAR, "-0.0174 0.124 0.02101", "i_key_clear");
		Key(panel, GRAY_E152Key.FOUR, "0.0174 0.1144 0.02101", "i_key_4");
		Key(panel, GRAY_E152Key.FIVE, "0.0058 0.1144 0.02101", "i_key_5");
		Key(panel, GRAY_E152Key.SIX, "-0.0058 0.1144 0.02101", "i_key_6");
		GRAY_PanelControl enter = Key(panel, GRAY_E152Key.ENTER, "-0.0174 0.1144 0.02101", "i_key_enter");
		Key(panel, GRAY_E152Key.SEVEN, "0.0174 0.1048 0.02101", "i_key_7");
		Key(panel, GRAY_E152Key.EIGHT, "0.0058 0.1048 0.02101", "i_key_8");
		Key(panel, GRAY_E152Key.NINE, "-0.0058 0.1048 0.02101", "i_key_9");
		Key(panel, GRAY_E152Key.ZERO, "0.0174 0.0952 0.02101", "i_key_0");
		GRAY_PanelControl left = Key(panel, GRAY_E152Key.LEFT, "0.0058 0.0952 0.02101", "i_key_left");
		GRAY_PanelControl right = Key(panel, GRAY_E152Key.RIGHT, "-0.0058 0.0952 0.02101", "i_key_right");
		left.Opposite = right;
		right.Opposite = left;
		left.Repeat = true;
		right.Repeat = true;
		panel.Navigation(enter, clear, light);

		// PRE spans two rows. Both halves move the same bone around the center pivot.
		GRAY_PanelControl preset = panel.Add(GRAY_E152Key.PRESET, GRAY_EPanelPart.ROCKER, "-0.0174 0.100 0.02101",
			"-0.004645 0 0", "0 -0.00807 0", 0.5, 0, "i_preset");
		preset.Rocker(5);
		preset.Repeat = true;
		GRAY_PanelControl volume = panel.Add(GRAY_E152Key.VOLUME, GRAY_EPanelPart.ROCKER, "0.03964 0.1837 0",
			"0 0 0.0052", "0 -0.0068 0", 0.88, 1, "i_volume");
		volume.Rocker(-6);
		volume.Repeat = true;
		panel.Add(GRAY_E152Key.PTT, GRAY_EPanelPart.KEY, "0.04081 0.15962 0", "0 0 0.005445", "0 -0.010265 0", 0.87, 1, "i_side_ptt", 0.0012);
		panel.Add(GRAY_E152Key.MONITOR, GRAY_EPanelPart.KEY, "0.03796 0.14346 0", "0 0 0.005285", "0 -0.00288 0", 1, 1, "i_side_monitor", 0.00085);

		m_Selector = panel.Add(GRAY_E152Key.SELECTOR, GRAY_EPanelPart.KNOB, "0 0.22976 0.01698", "-0.0098 0 0", "0 -0.0086 0", 0.45, 0, "i_channel01");
		m_Cipher = panel.Add(GRAY_E152Key.CIPHER, GRAY_EPanelPart.KNOB, "0 0.23042 -0.01419", "-0.008 0 0", "0 0 0.008", 1, 2, "i_cipher");
		m_Antenna = panel.Add(GRAY_E152Key.ANTENNA, GRAY_EPanelPart.FITTING, "-0.0217 0.248 0.017", "-0.0098 0 0", "0 -0.014 0", 0.3);
		m_GPS = panel.Add(GRAY_E152Key.GPS, GRAY_EPanelPart.FITTING, "-0.02134 0.245 -0.0377", "0.008 0 0", "0 -0.021 0", 0.4, 3);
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
	override protected void UpdateGeometry(float dt, bool inspecting)
	{
		if (!inspecting)
			return;

		vector turn = m_Panel.Rotation();
		bool deck = m_Panel.View() == 2;
		bool whip = HasAntenna();
		if (m_Socket)
			m_Antenna.Whip(m_Socket.Part(), true);
		bool gps = GPS() != null;

		// The front dial hides the rear lever until the wrist has turned far enough.
		m_Cipher.Enabled = turn[1] >= 62;
		m_Antenna.Enabled = deck || whip;
		m_Antenna.View = -1;
		m_GPS.Enabled = (deck && turn[1] >= 62) || (gps && Math.AbsFloat(turn[0]) >= 130 && turn[1] >= -12);
		if (deck)
		{
			// Looking down on the deck, the front edge of the case is +Z.
			m_Selector.View = 2;
			m_Selector.Center = "0 0.23863 0.0072";
			m_Selector.Down = "0 0 0.0098";
			m_Selector.Radius = 1;
			m_Antenna.Center = "-0.0217 0.22935 0.00725";
			if (whip)
				m_Antenna.Center = "-0.0217 0.248 0.00725";
			m_Antenna.Down = "0 0 0.0098";
			m_Antenna.Radius = 1;
			m_GPS.View = 2;
			m_GPS.Center = "-0.02134 0.21893 -0.02925";
			if (gps)
				m_GPS.Center = "-0.02134 0.27354 -0.02925";
			m_GPS.Right = "-0.008 0 0";
			m_GPS.Down = "0 0 0.008";
			m_GPS.Radius = 1;
			return;
		}

		// On the case faces only the installed collars are accessible. The rear reverses X.
		m_Selector.View = 0;
		m_Selector.Center = "0 0.22976 0.01698";
		m_Selector.Down = "0 -0.0086 0";
		m_Selector.Radius = 0.45;
		m_Antenna.Center = "-0.0217 0.248 0.017";
		m_Antenna.Down = "0 -0.014 0";
		m_Antenna.Radius = 0.3;
		m_GPS.View = 3;
		m_GPS.Center = "-0.02134 0.245 -0.0377";
		m_GPS.Right = "0.008 0 0";
		m_GPS.Down = "0 -0.021 0";
		m_GPS.Radius = 0.4;
	}
}

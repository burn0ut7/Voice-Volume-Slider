[EntityEditorProps(category: "Voice Slider/Radio", description: "AN/PRC-152 handheld with physical keypad and fittings")]
class GRAY_PRC152RadioComponentClass : GRAY_PRC152ComponentClass
{
}

class GRAY_PRC152RadioComponent : GRAY_PRC152Component
{
	// The PTT peaks are six grip ridges. The two volume arrows likewise
	// project past the rocker body. Keep the gaps at their measured depth.
	protected GRAY_PanelSolid TalkFace()
	{
		GRAY_PanelSolid cap = new GRAY_PanelSolid();
		cap.Pad("0.04022 0.15962 0", "0 0 0.005445", "0 -0.010265 0", 0.922, 3.32, 0, 0, 4, 0);
		for (int i; i < 6; i++)
			cap.Pad(Vector(0.04081, 0.15361 + i * 0.00241, 0), "0 0 0.004135", "0 -0.00056 0", 0.965, 0.84, 0, 0, 4, 0);
		return cap;
	}

	protected GRAY_PanelSolid VolumeFace()
	{
		GRAY_PanelSolid cap = new GRAY_PanelSolid();
		cap.Pad("0.03904 0.1837 0", "0 0 0.0052", "0 -0.0068 0", 0.869, 2.8, 0, 0, 4, 0);
		array<int> faces = {0,1,2, 3,5,4, 0,4,1, 0,3,4, 1,5,2, 1,4,5, 2,3,0, 2,5,3};
		cap.Skin("0 0.1837 0", {"38.96 1.9 2.62","38.96 4.71 0","38.96 1.9 -2.62",
			"39.64 1.9 2.62","39.64 4.71 0","39.64 1.9 -2.62"}, faces);
		cap.Skin("0 0.1837 0", {"38.96 -1.9 -2.62","38.96 -4.71 0","38.96 -1.9 2.62",
			"39.64 -1.9 -2.62","39.64 -4.71 0","39.64 -1.9 2.62"}, faces);
		return cap;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Key(GRAY_RadioPanel panel, int id, vector center, string bone)
	{
		return panel.Add(id, GRAY_EPanelPart.KEY, center, "-0.004645 0 0", "0 -0.00329 0", 0.7295, 0, bone, 0.00082).Pad(2.15, 0.32, 0.515);
	}

	//------------------------------------------------------------------------------------------------
	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		panel.SetDeck(74);
		panel.SetCase("-0.0364 0 -0.021", "0.0364 0.2182 0.019");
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
			"-0.004645 0 0", "0 -0.00807 0", 0.5167, 0, "i_preset").Pad(2.15, 0.32, 0.515);
		preset.Rocker(5);
		preset.Repeat = true;
		GRAY_PanelControl volume = panel.Add(GRAY_E152Key.VOLUME, GRAY_EPanelPart.ROCKER, "0.03964 0.1837 0",
			"0 0 0.0052", "0 -0.0068 0", 0.869, 1, "i_volume");
		volume.Solid = VolumeFace();
		volume.Rocker(-6);
		volume.Repeat = true;
		GRAY_PanelControl ptt = panel.Add(GRAY_E152Key.PTT, GRAY_EPanelPart.KEY, "0.04081 0.15962 0", "0 0 0.005445", "0 -0.010265 0", 0.922, 1, "i_side_ptt", 0.0012);
		ptt.Solid = TalkFace();
		panel.Add(GRAY_E152Key.MONITOR, GRAY_EPanelPart.KEY, "0.03796 0.14346 0", "0 0 0.005285", "0 -0.00288 0", 0.9653, 1, "i_side_monitor", 0.00085).Pad(1.94, 0, 0, 4);

		m_Selector = panel.Add(GRAY_E152Key.SELECTOR, GRAY_EPanelPart.KNOB, "0 0.22976 0.01698", "-0.0098 0 0", "0 -0.0086 0", 0.45, 0, "i_channel01");
		m_Cipher = panel.Add(GRAY_E152Key.CIPHER, GRAY_EPanelPart.KNOB, "0 0.23042 -0.01419", "-0.008 0 0", "0 0 0.008", 1, 2, "i_cipher");
		m_Selector.Profile("0 0.220885 0.0072", "0 1 0", {"0 0.00978 0", "0.0108 0.009 0", "0.0164 0.008 0", "0.017745 0.00782 0"});
		m_Cipher.Profile("-0.00049 0.21927 -0.01468", "0 1 0", {"0 0.009 0", "0.00644 0.009 0", "0.01115 0.008 0"});
		m_Antenna = panel.Add(GRAY_E152Key.ANTENNA, GRAY_EPanelPart.FITTING, "-0.0217 0.22935 0.00725", "-0.0098 0 0", "0 0 0.0098", 1, -1);
		m_GPS = panel.Add(GRAY_E152Key.GPS, GRAY_EPanelPart.FITTING, "-0.02134 0.21893 -0.02925", "-0.008 0 0", "0 0 0.008", 1, -1);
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

		if (m_Socket)
			m_Antenna.Whip(m_Socket.Part(), true);
		m_GPS.Whip(GPS(), true, true);
	}
}

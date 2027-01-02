//! Receiver-local hit volumes use the same metric dimensions as the meshes.
//! A world item and private model have different joint writers, never two.
class GRAY_PackFace : GRAY_ASIPFace
{
	protected GRAY_EPackType m_Kind;
	protected GRAY_PanelControl m_Coarse, m_Fine, m_Level, m_Band, m_CoarseStop, m_FineStop;
	protected GRAY_PanelControl m_Power, m_Speaker, m_Match, m_UHF;
	protected IEntity m_HighFitting;
	protected bool m_bWorld;
	protected int m_iWord = -1;
	protected int m_iCircuit = -1;

	//------------------------------------------------------------------------------------------------
	void GRAY_PackFace(GRAY_EPackType kind)
	{
		m_Kind = kind;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_ASIPFace Panel(GRAY_ASIPConsole console)
	{
		if (console && console.Kind() != GRAY_EPackType.ASIP)
			return new GRAY_PackFace(console.Kind());
		return new GRAY_ASIPFace();
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Shaft(GRAY_RadioPanel panel, int id, string joint, vector face, float radius, float depth)
	{
		GRAY_PanelControl dial = panel.Add(id, GRAY_EPanelPart.KNOB, face, Vector(-radius, 0, 0), Vector(0, -radius, 0), 1, 0, joint);
		dial.Profile(face - Vector(0, 0, depth), "0 0 1", {Vector(0, radius, 0), Vector(depth, radius, 0)});
		dial.FollowJoint = m_bWorld;
		return dial;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Port(GRAY_RadioPanel panel, int id, vector point, float radius)
	{
		GRAY_PanelControl part = panel.Add(id, GRAY_EPanelPart.FITTING, point, Vector(-radius, 0, 0), Vector(0, -radius, 0), 1);
		part.Pad(point[2] * 1000, 1, 0.8, 5);
		return part;
	}

	//------------------------------------------------------------------------------------------------
	override void Build(GRAY_RadioPanel panel, bool rack, bool physical = false)
	{
		m_bWorld = physical;
		if (m_Kind == GRAY_EPackType.RT1796)
			Keypad(panel, rack);
		else
			Mechanical(panel, rack);
		m_Selector.MechanicalStops = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Keypad(GRAY_RadioPanel panel, bool rack)
	{
		panel.SetCase("-0.118 -0.0405 -0.322", "0.118 0.0405 0.0005");
		m_Selector = Shaft(panel, GRAY_EASIPKey.SELECTOR, "i_selector", "-0.017 -0.0153 0.0186", 0.00785, 0.0166);
		GRAY_PanelControl enter, clear, light, left, right;
		for (int i; i < 18; i++)
		{
			int col = i % 6;
			int row = i / 6;
			int id = GRAY_PackTables.Get().KEY_ORDER[i];
			float x = 0.0665 - col * 0.011;
			if (row && (col == 0 || col == 5))
			{
				if (row == 2)
					continue;
				string bone = "i_vol";
				if (col == 5)
					bone = "i_pre";
				GRAY_PanelControl rocker = panel.Add(id, GRAY_EPanelPart.ROCKER, Vector(x, -0.02025, 0.01803), "-0.00485 0 0", "0 -0.011 0", 0.86, 0, bone);
				rocker.Pad(3.55, 0.46, 0.45, 4);
				rocker.ConfigureMotion(vector.Zero, "0 1 0");
				rocker.Rocker(5.4);
				rocker.Repeat = true;
				continue;
			}
			vector cap = Vector(x, -0.003 - row * 0.0115, 0.01753);
			GRAY_PanelControl part = panel.Add(id, GRAY_EPanelPart.KEY, cap, "-0.00486 0 0", "0 -0.00486 0", 1, 0, "i_key_" + id, 0.0011);
			part.Pad(3.13, 0.59, 0.44, 5);
			if (id == GRAY_EFalconKey.ENT)
				enter = part;
			else if (id == GRAY_EFalconKey.CLR)
				clear = part;
			else if (id == GRAY_EFalconKey.LIGHT)
				light = part;
			else if (id == GRAY_EFalconKey.LEFT)
				left = part;
			else if (id == GRAY_EFalconKey.RIGHT)
				right = part;
		}
		left.Opposite = right;
		right.Opposite = left;
		left.Repeat = true;
		right.Repeat = true;
		panel.Navigation(enter, clear, light);
		if (!rack)
		{
			m_Socket = Port(panel, GRAY_EASIPKey.SOCKET, "-0.017 0.018 0.0155", 0.011);
			m_UHF = Port(panel, GRAY_EPackKey.HIGH_SOCKET, "-0.096 0.018 0.0155", 0.011);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl StopArm(GRAY_RadioPanel panel, int id, string joint, float x)
	{
		GRAY_PanelControl arm = panel.Add(id, GRAY_EPanelPart.KNOB, Vector(x, 0.0185, 0.0145), "-0.0028 0 0", "0 -0.0054 0", 0.48, 0, joint);
		arm.Pad(8.9, 0.7, 0.7);
		arm.RiggedShape(arm.Solid, "180 0 0");
		arm.FollowJoint = m_bWorld;
		arm.PushPull = true;
		return arm;
	}

	//------------------------------------------------------------------------------------------------
	protected void Mechanical(GRAY_RadioPanel panel, bool rack)
	{
		panel.SetCase("-0.134 -0.0505 -0.264", "0.134 0.0505 0.0005");
		m_Selector = Shaft(panel, GRAY_EASIPKey.SELECTOR, "i_selector", "-0.092 -0.023 0.016", 0.00825, 0.014);
		m_Coarse = Shaft(panel, GRAY_EPackKey.MHZ, "i_mhz", "0.01 -0.005 0.020", 0.0161, 0.0178);
		m_Fine = Shaft(panel, GRAY_EPackKey.KHZ, "i_khz", "-0.0475 -0.005 0.020", 0.0161, 0.0178);
		m_Level = Shaft(panel, GRAY_EASIPKey.LEVEL, "i_level", "-0.092 0.004 0.016", 0.00825, 0.014);
		m_Level.MechanicalStops = true;
		m_CoarseStop = StopArm(panel, GRAY_EPackKey.MHZ_STOP, "i_mhz_stop", 0.01);
		m_FineStop = StopArm(panel, GRAY_EPackKey.KHZ_STOP, "i_khz_stop", -0.0475);
		m_Band = panel.Add(GRAY_EPackKey.BAND, GRAY_EPanelPart.KEY, "0.048 -0.021 0.0141", "-0.020 0 0", "0 -0.00245 0", 0.53, 0, "i_band");
		m_Band.Pad(6.2, 0.8, 0.8);
		m_Band.RiggedShape(m_Band.Solid, "180 0 0");
		m_Band.FollowJoint = m_bWorld;
		// The legend is a second hold target for the spring-loaded LITE
		// detent. The shaft also reaches it by turning past RETRANS.
		GRAY_PanelControl lamp = panel.Add(GRAY_EPackKey.LIGHT, GRAY_EPanelPart.KEY, "-0.071 -0.0182 0.0006", "-0.006 0 0", "0 -0.0034 0", 0.15);
		lamp.Repeat = true;
		panel.Navigation(m_Coarse, m_Fine, lamp);
		if (!rack)
			m_Socket = Port(panel, GRAY_EASIPKey.SOCKET, "0.101 -0.026 0.0136", 0.0119);
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Toggle(GRAY_RadioPanel panel, int id, string bone, vector point)
	{
		GRAY_PanelControl part = panel.Add(id, GRAY_EPanelPart.KEY, point, "-0.0046 0 0", "0 -0.005 0", 0.8, 0, bone);
		part.Pad(14.5, 1.1, 1.33, 4);
		part.RiggedShape(part.Solid, "180 0 0");
		part.ConfigureMotion(vector.Zero, "0 1 0");
		part.FollowJoint = m_bWorld;
		return part;
	}

	//------------------------------------------------------------------------------------------------
	void Adapter(GRAY_RadioPanel panel)
	{
		if (m_Kind == GRAY_EPackType.RT1796)
		{
			m_Power = Toggle(panel, GRAY_EASIPKey.BREAKER, "i_breaker", "0.128 -0.091 0.020");
			return;
		}
		m_Power = Toggle(panel, GRAY_EASIPKey.BREAKER, "i_breaker", "0.207 -0.048 0.020");
		m_Speaker = Toggle(panel, GRAY_EASIPKey.LS_POWER, "i_ls_switch", "0.207 -0.009 0.020");
		m_Match = Shaft(panel, GRAY_EPackKey.MATCH, "i_match", "0.204 0.033 0.0116", 0.008, 0.0094);
		m_Match.MechanicalStops = true;
	}

	//------------------------------------------------------------------------------------------------
	protected static float FunctionTurn(GRAY_ASIPConsole console)
	{
		if (console.Kind() == GRAY_EPackType.RT1796)
			return GRAY_PackTables.Get().FALCON_DETENTS[Math.ClampInt(console.Function(), 0, 7)];
		return GRAY_PackTables.Get().RT841_DETENTS[Math.ClampInt(console.Function(), 0, 4)];
	}

	//------------------------------------------------------------------------------------------------
	protected static float Throw(bool on)
	{
		if (on)
			return -24;
		return 24;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Band(int word)
	{
		if (word & GRAY_RT841Machine.HIGH_BAND)
			return 92;
		return -30;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Stop(int word, int bit)
	{
		if (word & bit)
			return 24;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Tuning(int circuit, bool coarse)
	{
		int channel = (circuit >> 20) & 1023;
		int positions = channel % 20;
		if (coarse)
		{
			positions = (channel / 20) % 23;
			return positions * (360.0 / 23);
		}
		return positions * 18;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Match(int circuit)
	{
		int detent = (circuit >> 16) & 15;
		return -127.8 + detent * 28.4;
	}

	//------------------------------------------------------------------------------------------------
	static void Pose(GRAY_ASIPConsole console, IEntity item, IEntity adapter = null)
	{
		if (!console || !item || item.IsDeleted() || System.IsConsoleApp())
			return;
		int word = console.Controls();
		if (console.Kind() == GRAY_EPackType.ASIP)
		{
			vector travel;
			if (word & GRAY_ASIPSet.LIFTED)
				travel[2] = -GRAY_ASIPSet.PULL_METRES;
			Joint(item, "i_selector", Vector(0, 0, DetentAngle(console.Function())), travel);
			item.Update();
			return;
		}
		int circuit = console.Circuit();
		Joint(item, "i_selector", Vector(0, 0, FunctionTurn(console)));
		if (console.Kind() == GRAY_EPackType.RT841)
		{
			Joint(item, "i_mhz", Vector(0, 0, Tuning(circuit, true)));
			Joint(item, "i_khz", Vector(0, 0, Tuning(circuit, false)));
			Joint(item, "i_level", Vector(0, 0, -133 + 26.6 * console.Level()));
			Joint(item, "i_band", Vector(0, 0, Band(word)));
			Joint(item, "i_mhz_stop", Vector(0, 0, Stop(word, GRAY_RT841Machine.MHZ_LIMIT)));
			Joint(item, "i_khz_stop", Vector(0, 0, Stop(word, GRAY_RT841Machine.KHZ_LIMIT)));
		}
		item.Update();
		if (!adapter)
			return;
		Joint(adapter, "i_breaker", Vector(0, Throw((word & (1 << 18)) != 0), 0));
		if (console.Kind() == GRAY_EPackType.RT841)
		{
			Joint(adapter, "i_ls_switch", Vector(0, Throw((circuit & GRAY_ASIPSpeaker.SWITCH) != 0), 0));
			Joint(adapter, "i_match", Vector(0, 0, Match(circuit)));
		}
		adapter.Update();
	}

	//------------------------------------------------------------------------------------------------
	static void Echo(IEntity item, int key, bool down)
	{
		if (key < 0 || key > 15)
			return;
		if (key >= GRAY_EFalconKey.LOUDER)
		{
			float turn;
			if (down)
			{
				turn = 5.4;
				if (key == GRAY_EFalconKey.SOFTER)
					turn = -5.4;
			}
			Joint(item, "i_vol", Vector(0, turn, 0));
			return;
		}
		vector stroke;
		if (down)
			stroke[2] = 0.0011;
		Joint(item, "i_key_" + key, vector.Zero, stroke);
	}

	//------------------------------------------------------------------------------------------------
	protected void SyncJoints(GRAY_ASIPConsole console)
	{
		int word = console.Controls();
		int circuit = console.Circuit();
		if (m_bWorld || (m_iWord == word && m_iCircuit == circuit))
			return;
		m_iWord = word;
		m_iCircuit = circuit;
		m_Selector.SetAngle(FunctionTurn(console));
		if (m_Coarse)
		{
			m_Coarse.SetAngle(Tuning(circuit, true));
			m_Fine.SetAngle(Tuning(circuit, false));
			m_Level.SetAngle(-133 + 26.6 * console.Level());
			m_Band.SetAngle(Band(word));
			m_CoarseStop.SetAngle(Stop(word, GRAY_RT841Machine.MHZ_LIMIT));
			m_FineStop.SetAngle(Stop(word, GRAY_RT841Machine.KHZ_LIMIT));
		}
		if (m_Power)
			m_Power.SetAngle(Throw((word & (1 << 18)) != 0));
		if (m_Speaker)
		{
			m_Speaker.SetAngle(Throw((circuit & GRAY_ASIPSpeaker.SWITCH) != 0));
			m_Match.SetAngle(Match(circuit));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Attach(GRAY_PanelControl socket, IEntity aerial, float length, bool flex)
	{
		if (!aerial)
		{
			socket.Fitting(null, null, vector.Zero);
			socket.Pad(socket.Center[2] * 1000, 1, 0.8, 5);
			return;
		}
		GRAY_PanelSolid form = new GRAY_PanelSolid();
		form.Begin(5);
		form.Ring("0 0 -0.003", "0.0095 0 0", "0 0.0095 0");
		form.Ring("0 0 0.020", "0.0095 0 0", "0 0.0095 0");
		form.Ring("0 0 0.052", "0.0075 0 0", "0 0.0075 0");
		form.End();
		form.Begin(3);
		vector along = "0 0 1";
		vector up = "0 1 0";
		vector tip = "0 0 0.053";
		float radius = 0.0068;
		for (int i = 1; i <= 10; i++)
		{
			if (flex)
				radius = 0.00687 - i * 0.00027;
			form.Ring(tip, Vector(radius, 0, 0), up * radius);
			if (!flex && aerial.GetAnimation())
			{
				vector joint[4];
				if (aerial.GetAnimation().GetBoneMatrix(aerial.GetAnimation().GetBoneIndex("i_flex_" + i.ToString(2)), joint))
				{
					up = joint[1];
					along = -joint[2];
				}
			}
			tip += along * 0.014;
		}
		form.Ring(tip, Vector(radius, 0, 0), up * radius);
		form.End();
		vector w = "0.0078 0 0";
		vector h = up * 0.0017;
		if (flex || length > 1.5)
		{
			w = "0.0039 0 0";
			h = up * 0.0039;
		}
		form.Begin(3);
		form.Ring(tip, w, h);
		form.Ring(tip + along * (length - 0.193), w, h);
		form.End();
		socket.Fitting(aerial, form, "0 0 0.027");
	}

	//------------------------------------------------------------------------------------------------
	void HighFitting(IEntity high)
	{
		if (!m_UHF || m_HighFitting == high)
			return;
		m_HighFitting = high;
		Attach(m_UHF, high, 0.33, true);
	}

	//------------------------------------------------------------------------------------------------
	override void Update(GRAY_ASIPConsole console, IEntity aerial)
	{
		if (!console || !m_Selector)
			return;
		SyncJoints(console);
		if (!m_Socket)
			return;
		if (m_bWorld)
			HighFitting(console.Whip(1));
		if (m_Fitting == aerial && m_bAttached == (aerial != null) && m_bBent == console.Bent())
			return;
		m_bBent = console.Bent();
		m_bAttached = aerial != null;
		m_Fitting = aerial;
		GRAY_WhipComponent part = GRAY_WhipComponent.Find(console.Whip());
		float length = 0.914;
		if (part)
			length = part.LengthCM * 0.01;
		Attach(m_Socket, aerial, length, false);
	}

	//------------------------------------------------------------------------------------------------
	static void Input(GRAY_ASIPConsole console, int id, GRAY_EPanelEvent phase, int delta)
	{
		if (!console)
			return;
		if (id == GRAY_EPackKey.HIGH_SOCKET)
		{
			if (console.Turning(1))
				return;
			if (phase == GRAY_EPanelEvent.TURN && delta < 0 && console.Whip(1))
				console.Request(id, -1);
			else if (phase == GRAY_EPanelEvent.PRESS && !console.Whip(1))
				console.Request(id, 1);
			return;
		}
		if (id == GRAY_EPackKey.LIGHT)
		{
			if (phase == GRAY_EPanelEvent.PRESS)
				console.Request(id, 1);
			else if (phase == GRAY_EPanelEvent.RELEASE || phase == GRAY_EPanelEvent.CANCEL)
				console.Request(id, -1);
			return;
		}
		if (phase == GRAY_EPanelEvent.TURN)
		{
			if (id == GRAY_EASIPKey.SELECTOR || id == GRAY_EASIPKey.LEVEL || id == GRAY_EPackKey.MHZ
				|| id == GRAY_EPackKey.KHZ || id == GRAY_EPackKey.MHZ_STOP || id == GRAY_EPackKey.KHZ_STOP || id == GRAY_EPackKey.MATCH)
			{
				int step = Math.ClampInt(delta, -1, 1);
				for (int i; i < Math.Min(4, Math.AbsInt(delta)); ++i)
					console.Request(id, step);
			}
			return;
		}
		if (phase != GRAY_EPanelEvent.PRESS)
			return;
		if (id == GRAY_EFalconKey.LOUDER && delta < 0)
			id = GRAY_EFalconKey.SOFTER;
		else if (id == GRAY_EPackKey.PRE_UP && delta < 0)
			id = GRAY_EPackKey.PRE_DOWN;
		console.Request(id);
	}
}

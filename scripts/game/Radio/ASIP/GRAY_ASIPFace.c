//! Key pitch, knob centre and switch detents are in the supplied RT's
//! front-plate coordinates. In-hand and remote views use the same layout.
class GRAY_ASIPFace
{
	protected static const int MATRIX[16] = {1,2,3,10, 4,5,6,11, 7,8,9,12, 13,0,14,15};
	protected static const string KEY[16] = {"0","1","2","3","4","5","6","7","8","9","freq","ofst","time","menu","sto","batt"};
	// Angle between the model's pointer at rest and each engraved mark.
	protected static const float ANGLE[9] = {-145.8, -96.3, -61.1, -37.8, 0, 20.5, 56.4, 77.9, 94.6};
	// Joint travel from the supplied mount's retained and operated poses.
	static const float BREAKER_DEG = 15.47;
	static const float LOCAL_DEG = 20.05;

	static void Cap(IEntity owner, int key, bool down)
	{
		if (key < 0 || key > GRAY_EASIPKey.BATT)
			return;
		vector delta;
		if (down)
			delta[2] = 0.00105;
		Joint(owner, "i_key_" + KEY[key], vector.Zero, delta);
	}

	static float DetentAngle(int fn)
	{
		return ANGLE[Math.ClampInt(fn, GRAY_EASIPFunction.STBY, GRAY_EASIPFunction.OFF)];
	}

	static float Breaker(int word)
	{
		if (word & (1 << 18))
			return -BREAKER_DEG;
		return BREAKER_DEG;
	}

	static float Remote(int word)
	{
		if (word & (1 << 19))
			return -LOCAL_DEG;
		return LOCAL_DEG;
	}

	static void Joint(IEntity entity, string joint, vector rotation, vector travel = vector.Zero)
	{
		if (!entity || entity.IsDeleted() || !entity.GetAnimation())
			return;
		Animation anim = entity.GetAnimation();
		TNodeId bone = anim.GetBoneIndex(joint);
		if (bone == -1)
			return;
		vector at[4];
		Math3D.AnglesToMatrix(rotation, at);
		at[3] = travel;
		anim.SetBoneMatrix(entity, bone, at);
	}

	protected GRAY_PanelControl m_Selector;
	protected GRAY_PanelControl m_Socket;
	protected IEntity m_Fitting;
	protected bool m_bAttached;
	protected bool m_bBent;
	protected int m_iLastFunction = -1;
	protected bool m_bLastLift;

	static GRAY_PanelControl ShelfControls(GRAY_RadioPanel panel)
	{
		// Use the existing knob gesture for bidirectional clicks on FREQ.
		GRAY_PanelControl key = panel.Add(GRAY_EASIPKey.FREQ, GRAY_EPanelPart.KNOB, "-0.01961 -0.00042 0.01329", "-0.00486 0 0", "0 -0.0029 0", 0.19, 0, "i_key_freq");
		key.Solid = GRAY_ASIPSkins.Key("-0.01961 -0.00042 0.0113");
		GRAY_PanelControl selector = AddSelector(panel);
		selector.PushPull = true;
		return selector;
	}

	static GRAY_PanelControl AddSelector(GRAY_RadioPanel panel)
	{
		GRAY_PanelControl knob = panel.Add(GRAY_EASIPKey.SELECTOR, GRAY_EPanelPart.KNOB, "0.04128 -0.0192 0.02246", "-0.00854 0 0", "0 -0.00854 0", 1, 0, "i_selector");
		knob.RiggedShape(GRAY_ASIPSkins.Selector("0.04128 -0.0192 0.002"), "180 0 0");
		return knob;
	}

	void Build(GRAY_RadioPanel panel, bool rack, bool physical = false)
	{
		panel.SetCase("-0.0666 -0.0418 -0.212", "0.0666 0.0431 0.00365");
		GRAY_PanelControl menu, freq, power;
		for (int i; i < 16; i++)
		{
			int id = MATRIX[i];
			int column = i % 4;
			int row = i / 4;
			vector at = Vector(0.01471 - 0.01144 * column, -0.00042 - 0.0076 * row, 0.01329);
			GRAY_PanelControl part = panel.Add(id, GRAY_EPanelPart.KEY, at, "-0.00486 0 0", "0 -0.0029 0", 0.19, 0, "i_key_" + KEY[id], 0.00105);
			part.Solid = GRAY_ASIPSkins.Key(Vector(at[0], at[1], 0.0113));
			part.FollowJoint = physical;
			if (id == GRAY_EASIPKey.MENU)
				menu = part;
			else if (id == GRAY_EASIPKey.FREQ)
				freq = part;
			else if (id == GRAY_EASIPKey.CHG)
				power = part;
		}
		panel.Navigation(menu, freq, power);
		m_Selector = AddSelector(panel);
		m_Selector.MechanicalStops = true;
		m_Selector.FollowJoint = physical;
		m_Selector.SpringLoaded = true;
		if (!rack)
		{
			m_Socket = panel.Add(GRAY_EASIPKey.SOCKET, GRAY_EPanelPart.FITTING, "0.04601 0.01462 0.02125", "-0.008 0 0", "0 -0.008 0", 1);
			m_Socket.Solid = GRAY_ASIPContours.Socket();
		}
	}

	void Update(GRAY_ASIPConsole console, IEntity aerial)
	{
		if (!console || !m_Selector)
			return;
		int fn = console.Function();
		bool lifted = (console.Controls() & GRAY_ASIPSet.LIFTED) != 0;
		if (!m_Selector.FollowJoint && (fn != m_iLastFunction || lifted != m_bLastLift) && fn >= 0 && fn < 9)
		{
			float depth;
			if (lifted)
				depth = 1;
			m_Selector.SetStroke(Vector(0, 0, -GRAY_ASIPSet.PULL_METRES), depth, DetentAngle(fn));
			m_iLastFunction = fn;
			m_bLastLift = lifted;
		}
		if (!m_Socket)
			return;
		bool attached = aerial != null;
		bool bent = console.Bent();
		if (m_Fitting == aerial && m_bAttached == attached && (!attached || m_bBent == bent))
			return;
		m_bAttached = attached;
		m_Fitting = aerial;
		m_bBent = bent;
		if (aerial)
		{
			GRAY_WhipComponent unit = GRAY_WhipComponent.Find(console.Whip());
			m_Socket.Fitting(aerial, GRAY_ASIPContours.Antenna(aerial, unit && unit.LengthCM > 150), "0 0 0.026");
		}
		else
			m_Socket.Fitting(null, GRAY_ASIPContours.Socket(), vector.Zero);
	}

	static void Event(GRAY_ASIPConsole console, int id, GRAY_EPanelEvent phase, int delta)
	{
		if (!console)
			return;
		if (id == GRAY_EASIPKey.SELECTOR)
		{
			if (phase == GRAY_EPanelEvent.PULL)
				console.Request(GRAY_EASIPKey.LIFT, 1);
			else if (phase == GRAY_EPanelEvent.RELEASE)
				console.Request(GRAY_EASIPKey.LIFT, 0);
			if (phase != GRAY_EPanelEvent.TURN)
				return;
			// A drag can cross several real detents in one input frame.
			int step = Math.ClampInt(delta, -1, 1);
			for (int i; i < Math.Min(4, Math.AbsInt(delta)); i++)
				console.Request(id, step);
		}
		else if (id >= 0 && id <= GRAY_EASIPKey.BATT)
			console.FaceKey(id, phase);
		else if (phase == GRAY_EPanelEvent.PRESS)
			console.Request(id);
	}
}

class GRAY_ASIPLCD : GRAY_RadioLCD
{
	// Reflective glass with four green backlight steps, from the supplied
	// unlit and powered screen references. Text stays on the render target.
	protected static const int GLASS[5] = {0xFF385333, 0xFF467129, 0xFF4D9620, 0xFF55BE17, 0xFF61EA08};
	protected int m_iLamp;
	protected int m_iPrevious = -1;
	protected int m_iLastPage = -1;
	protected float m_fBlinkUntil;
	protected bool m_bBlink;
	protected string m_sLastText;

	override void BeginFrame(int color, float width, float height)
	{
		super.BeginFrame(GLASS[m_iLamp], width, height);
	}

	override bool Open(IEntity owner, ResourceName layout = "{AC148100FDFE0030}UI/layouts/Radio/HandheldLCD.layout")
	{
		m_fWidth = 1024;
		m_fHeight = 256;
		m_iColumns = 18;
		m_fDotX = 10.5;
		m_fDotY = 11.1;
		m_fLeft = 39;
		m_fTop = 13;
		m_iPrevious = -1;
		return super.Open(owner, layout);
	}

	//------------------------------------------------------------------------------------------------
	//! One draw per state change. The small gaps between electrodes also keep decimal
	//! points, dashes and the entry cursor distinct at the native display resolution.
	override protected void Block(float x, float y, float width, float height)
	{
		if (height < 0.95 || width < height)
		{
			super.Block(x, y, width, height);
			return;
		}
		int cells = Math.Max(1, Math.Round(width / height));
		float pitch = width / cells;
		for (int cell; cell < cells; cell++)
			super.Block(x + cell * pitch, y, pitch - 0.11, height - 0.10);
	}

	//------------------------------------------------------------------------------------------------
	protected void Header(string value, float center, bool selected)
	{
		float start = center - (value.Length() * 6 - 1) * 0.5;
		TextAt(value, start, 1.15, true);
		if (selected)
			Block(start - 0.5, 8.85, value.Length() * 6, 0.53);
	}

	//------------------------------------------------------------------------------------------------
	//! Fixed indicators at the right of the two text rows (TM 11-5820-890-20-1, 1-18).
	//! The power dot is a solid electrode. Both indicators survive a store blink.
	protected void Indicators(bool whisper)
	{
		super.Block(88.35, 0.95, 1.0, 0.2);
		super.Block(87.95, 1.15, 1.8, 0.4);
		super.Block(87.70, 1.55, 2.3, 1.0);
		super.Block(87.95, 2.55, 1.8, 0.4);
		super.Block(88.35, 2.95, 1.0, 0.2);
		if (!whisper)
			return;
		TextAt("W", 87.6, 4.25, true, 0.5);
		TextAt("H", 87.6, 8.35, true, 0.5);
		TextAt("S", 87.6, 12.45, true, 0.5);
		TextAt("P", 87.6, 16.55, true, 0.5);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReadoutLine(string label)
	{
		if (label.IsEmpty())
			return;
		float scale = Math.Min(1.29, 82.0 / (label.Length() * 6));
		TextAt(label, (90 - (label.Length() * 6 - 1) * scale) * 0.5, 10.56, true, scale);
	}

	void Shelf(int khz)
	{
		if (!m_Glass || khz == m_iPrevious)
			return;
		m_iPrevious = khz;
		m_iLamp = 0;
		if (khz)
			m_iLamp = 3;
		if (!Start(khz.ToString(), khz > 0, m_iLamp, 5))
			return;
		if (khz)
		{
			Indicators(false);
			Header("FREQ", 45, true);
			ReadoutLine(GRAY_FrequencyEntry.TunedMHz(khz, true));
		}
		EndFrame();
	}

	void Paint(GRAY_ASIPConsole console)
	{
		if (!console || !m_Glass)
			return;
		string label = console.Readout();
		int control = console.Controls();
		int page = console.ReadoutPage();
		if (m_iPrevious != -1 && (m_iPrevious & GRAY_ASIPSet.STORE_EDGE) != (control & GRAY_ASIPSet.STORE_EDGE))
			m_fBlinkUntil = GRAY_ASIPMachine.Now() + 155;
		bool blink = m_fBlinkUntil > 0 && GRAY_ASIPMachine.Now() < m_fBlinkUntil;
		if (!blink)
			m_fBlinkUntil = 0;
		if (m_iPrevious == control && m_iLastPage == page && m_bBlink == blink && m_sLastText == label)
			return;
		m_iPrevious = control;
		m_iLastPage = page;
		m_bBlink = blink;
		m_sLastText = label;
		int light = console.Brightness();
		m_iLamp = Math.ClampInt(light, 0, 4);
		if (label.IsEmpty() || page == GRAY_EASIPPage.BLANK)
			m_iLamp = 0;
		string frame = string.Format("%1/%2/%3/%4", control, page, label, blink);
		if (!Start(frame, m_iLamp > 0, m_iLamp, 5))
			return;
		// An unpowered console sends an empty readout. A timed-out, powered
		// console still has its resting legend even when the lamp is off.
		bool test = console.Function() == GRAY_EASIPFunction.TST && label == "888888";
		if (!label.IsEmpty())
			Indicators(test || console.Level() == 0);
		if (!label.IsEmpty() && !blink)
		{
			if (test)
			{
				TextAt("88888888888888", 3, 1.15, true);
				TextAt("88888888888888", 3, 11.35, true);
			}
			else
			{
				Header(GRAY_ASIPSet.PowerName(control), 6.8, page == GRAY_EASIPPage.PWR);
				Header(GRAY_ASIPSet.ModeName(control), 27.2, page == GRAY_EASIPPage.MODE);
				Header(GRAY_ASIPSet.ChannelName((control >> 4) & 7), 51.5, page == GRAY_EASIPPage.CHAN);
				Header(GRAY_ASIPSet.SecurityName(control), 77.5, page == GRAY_EASIPPage.CMSC);
				ReadoutLine(label);
			}
		}
		EndFrame();
	}
}

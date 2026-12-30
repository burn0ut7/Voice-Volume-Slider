//! Visible control positions follow the crew terminal. A control is mounted
//! only once and the short interpolation runs only after a detent changes.
class GRAY_CrewDials : GRAY_PanelTarget
{
	protected IEntity m_Body;
	protected int m_iBox;
	protected int m_iFirst;
	protected GRAY_PanelControl m_aSwitches[4];
	protected int m_aDetent[4];
	protected bool m_bMoving;
	protected float m_fLast;
	protected bool m_bOverride;
	protected GRAY_VehicleComms m_Rear;
	protected GRAY_LavPanel m_Face;
	protected bool m_bFollowing;

	void InstallLav(GRAY_RadioPanel panel, IEntity body, IEntity car)
	{
		m_Face = GRAY_LavPanel.ForPlate(Owner);
		if (!body)
			m_Rear = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
		else if (m_Face)
			m_Face.SeatedDials = this;
		Install(panel, body, GRAY_ECrewModel.C2298);
	}

	//------------------------------------------------------------------------------------------------
	protected void Dial(GRAY_RadioPanel panel, int id, string bone, float width, float height, vector axis = "0 0 -1")
	{
		vector pose[4];
		if (!GRAY_LeadOutlet.Bone(Owner, bone, pose))
			return;
		vector center = pose[3] + pose[2] * (height * 0.55);
		GRAY_PanelControl part = panel.Add(id, GRAY_EPanelPart.KNOB, center, -pose[0] * width, -pose[1] * width, 1, -1, bone);
		// The authored markings advance clockwise as seen from +Z.
		part.ConfigureMotion(vector.Zero, axis);
		part.MechanicalStops = true;
		if (m_iBox == GRAY_ECrewModel.C2298 && id == GRAY_ECrewControl.MONITOR)
			part.RiggedShape(MonitorShape(pose[3]), vector.Zero);
		else
			part.Profile(pose[3], pose[2], {Vector(-0.003, width, 0), Vector(height, width, 0)});
		m_aSwitches[id - m_iFirst] = part;
		m_aDetent[id - m_iFirst] = -1;
	}

	//------------------------------------------------------------------------------------------------
	// The round base and pointer form one moving target. The same
	// solid drives ray hits and the highlighted silhouette on the bone.
	protected GRAY_PanelSolid MonitorShape(vector pivot)
	{
		float scale = 1;
		if (pivot[2] < 0.01)
			scale = 0.9;
		GRAY_PanelSolid shape = new GRAY_PanelSolid();
		shape.Begin(6);
		shape.Ring(pivot + "0 0 -0.003", "0.018 0 0", "0 0.018 0");
		shape.Ring(pivot + "0 0 0.018", "0.018 0 0", "0 0.018 0");
		shape.End();

		// C-2298 pointer at INT ONLY, 45 degrees from vertical.
		vector along = "-0.707107 0.707107 0";
		vector across = "-0.707107 -0.707107 0";
		vector center = pivot + along * (0.01841 * scale);
		vector arm = along * (0.033 * scale);
		vector edge = across * 0.004;
		shape.Begin(3);
		shape.Ring(center + vector.Forward * (0.003 * scale), arm, edge, 0.001);
		shape.Ring(center + vector.Forward * (0.0145 * scale), arm, edge, 0.001);
		shape.End();
		return shape;
	}

	void Install(GRAY_RadioPanel panel, IEntity body, int model)
	{
		m_Body = body;
		m_iBox = model;
		panel.UseTarget(this);
		if (model == GRAY_ECrewModel.C2298)
		{
			Dial(panel, GRAY_ECrewControl.MONITOR, "i_monitor", 0.018, 0.018);
			Dial(panel, GRAY_ECrewControl.VOLUME, "i_volume", 0.010, 0.019);
		}
		else
		{
			Dial(panel, GRAY_ECrewControl.WORK, "i_work", 0.014, 0.013);
			Dial(panel, GRAY_ECrewControl.MONITOR, "i_monitor", 0.014, 0.013);
			Dial(panel, GRAY_ECrewControl.VOLUME, "i_volume", 0.014, 0.013);
			Dial(panel, GRAY_ECrewControl.MODE, "i_intercom", 0.014, 0.013);
		}
		panel.UseTarget();
		Read(true);
	}

	//------------------------------------------------------------------------------------------------
	//! The master switches share the panel input and animation path but
	//! use the vehicle state. The preset screwdriver slot cannot be turned.
	void InstallMaster(GRAY_RadioPanel panel, IEntity body)
	{
		m_Body = body;
		m_iFirst = GRAY_ECrewControl.POWER;
		panel.UseTarget(this);
		Dial(panel, GRAY_ECrewControl.POWER, "i_power", 0.018, 0.021);
		Dial(panel, GRAY_ECrewControl.ACCENT, "i_accent", 0.015, 0.021);
		Dial(panel, GRAY_ECrewControl.TRANSMIT, "i_transmit", 0.018, 0.021);
		Dial(panel, GRAY_ECrewControl.BREAKER, "i_breaker", 0.011, 0.017, "0 1 0");
		panel.UseTarget();
		Read(true);
	}

	//------------------------------------------------------------------------------------------------
	protected float Angle(int id, int value)
	{
		if (id == GRAY_ECrewControl.POWER || id == GRAY_ECrewControl.TRANSMIT)
			return 90 - value * 45;
		if (id == GRAY_ECrewControl.ACCENT)
			return value * 40;
		// Positive pitch rotates +Z toward +Y in AnglesToMatrix.
		if (id == GRAY_ECrewControl.BREAKER)
			return value * 60;
		if (m_iBox == GRAY_ECrewModel.C2298)
		{
			if (id == GRAY_ECrewControl.VOLUME)
				return 13.5 * (value - 10);
			return 30 * (value - 2);
		}
		if (id == GRAY_ECrewControl.VOLUME)
			return 15 * value - 90;
		return 30 * value;
	}

	//------------------------------------------------------------------------------------------------
	void Read(bool snap = false)
	{
		if ((!m_Body && !m_Rear) || !Owner)
			return;
		if (m_Rear && m_Face && m_Face.SeatedDials)
		{
			m_bFollowing = true;
			return;
		}
		// On handoff, take the current switches without replaying movement
		// that already happened while the other user was operating the box.
		if (m_bFollowing)
		{
			m_bFollowing = false;
			snap = true;
			for (int slot; slot < 4; slot++)
				m_aDetent[slot] = -1;
		}
		// Resolve the current occupant's hardware once for these four controls.
		// Seat changes and handoffs take effect on the next read.
		int settings;
		GRAY_VehicleComms amplifier;
		if (m_iFirst == GRAY_ECrewControl.POWER)
		{
			amplifier = GRAY_CrewBox.Amplifier(m_Body);
			if (!amplifier)
				return;
		}
		else if (m_Rear)
			settings = m_Rear.RearSettings();
		else
			settings = GRAY_CrewBox.Settings(m_Body);

		bool changed;
		for (int i = 0; i < 4; i++)
		{
			GRAY_PanelControl control = m_aSwitches[i];
			if (!control)
				continue;
			int id = i + m_iFirst;
			int value;
			if (amplifier)
				value = amplifier.SwitchPosition(id);
			else
				value = GRAY_CrewBox.Value(settings, id);
			if (value < 0 || m_aDetent[i] == value)
				continue;
			m_aDetent[i] = value;
			control.SetAngle(Angle(id, value));
			if (snap)
				control.Animate(Owner, 1);
			changed = true;
		}
		if (snap || !changed || m_bMoving)
			return;
		m_fLast = Owner.GetWorld().GetWorldTime();
		m_bMoving = true;
		GetGame().GetCallqueue().CallLater(Advance, 16, true);
	}

	//------------------------------------------------------------------------------------------------
	// The lean camera may refresh more often than the parked animation
	// timer. Advance against one clock so each interval is consumed once.
	void Advance()
	{
		if (!m_bMoving)
			return;
		m_bMoving = false;
		if (Owner && (m_Body || m_Rear) && (!m_Face || !m_Face.SeatedDials || m_Face.SeatedDials == this))
		{
			float now = Owner.GetWorld().GetWorldTime();
			float dt = (now - m_fLast) * 0.001;
			m_fLast = now;
			for (int i = 0; i < 4; i++)
			{
				GRAY_PanelControl part = m_aSwitches[i];
				if (!part || part.StrokeComplete(0))
					continue;
				part.Animate(Owner, dt);
				m_bMoving = true;
			}
		}
		if (!m_bMoving)
			GetGame().GetCallqueue().Remove(Advance);
	}

	//------------------------------------------------------------------------------------------------
	//! O/R is spring loaded. Letting go, looking away or closing a panel
	//! all return the switch. No microphone is opened by this presentation.
	bool OverrideDown(GRAY_PanelControl knob)
	{
		if (!m_Body || !knob || m_iBox != GRAY_ECrewModel.FFCS || knob != m_aSwitches[GRAY_ECrewControl.MODE]
			|| m_aDetent[GRAY_ECrewControl.MODE] != 2 || m_Body != SCR_PlayerController.GetLocalControlledEntity())
			return false;
		m_bOverride = GRAY_CrewBox.Change(m_Body, GRAY_ECrewControl.MODE, 3);
		Read();
		return m_bOverride;
	}

	//------------------------------------------------------------------------------------------------
	void OverrideUp()
	{
		if (!m_bOverride)
			return;
		m_bOverride = false;
		if (m_Body && m_Body == SCR_PlayerController.GetLocalControlledEntity())
			GRAY_CrewBox.Change(m_Body, GRAY_ECrewControl.MODE, 2);
		Read();
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (phase != GRAY_EPanelEvent.TURN || !Owner || m_bOverride || !delta)
			return;
		if (m_Rear)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc && GRAY_LavPanel.Controls(m_Rear.GetOwner(), pc.GetControlledEntity()))
				pc.GRAY_TurnRear(m_Rear.GetOwner(), id, delta);
			return;
		}
		if (!m_Body || m_Body != SCR_PlayerController.GetLocalControlledEntity() || id < m_iFirst || id >= m_iFirst + 4 || !m_aSwitches[id - m_iFirst])
			return;
		// Several wheel detents may arrive before the previous position
		// replicates. The authority applies each turn to the actual knob.
		int was = GRAY_CrewBox.Read(m_Body, id);
		if (was >= 0 && GRAY_CrewBox.Change(m_Body, id, was, delta))
			Read();
	}

	//------------------------------------------------------------------------------------------------
	void ReleaseDials()
	{
		OverrideUp();
		GetGame().GetCallqueue().Remove(Advance);
		m_bMoving = false;
		if (m_Face && m_Face.SeatedDials == this)
			m_Face.SeatedDials = null;
		m_Face = null;
		m_Body = null;
		m_Rear = null;
	}
}

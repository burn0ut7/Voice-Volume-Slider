//! The same fitting target works on the radio being inspected and on a fixed
//! front plate. A seat supplies an endpoint. An outside station must issue one.
class GRAY_InstalledTarget : GRAY_AudioTarget
{
	IEntity Station;
	BaseRadioComponent Endpoint;
	string Context;
	IEntity Wearer;

	//------------------------------------------------------------------------------------------------
	bool Available(IEntity user)
	{
		if (!Owner || !Station || (Wearer && user != Wearer))
			return false;
		if (Endpoint)
			return GRAY_AudioLead.Eligible(user, Endpoint);
		return !Context.IsEmpty() && !CompartmentAccessComponent.GetVehicleIn(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (phase != GRAY_EPanelEvent.PRESS)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !Available(pc.GetControlledEntity()))
			return;
		if (Endpoint)
			pc.GRAY_RequestPlug(Endpoint.GetTransceiver(0), GRAY_EPlugAction.LEAD);
		else
			pc.GRAY_RequestOutlet(Station, Context);
	}
}

//! Client-only sights for reachable hardware. Objects offer themselves from their
//! existing distance/seat checks. No world search, second input mapping or menu.
class GRAY_FixedPanel : GRAY_RadioPanel
{
	protected static ref array<GRAY_FixedPanel> s_Nearby = {};
	protected static GRAY_FixedPanel s_Active;
	protected GRAY_InstalledTarget m_Jack;
	protected vector m_vCentre;
	protected vector m_vOut;
	protected float m_fRadius = 0.146;
	protected bool m_bFitted;
	protected ref TraceParam m_Sight;

	//------------------------------------------------------------------------------------------------
	static GRAY_FixedPanel Socket(IEntity owner, IEntity station, vector pose[4], string context, BaseRadioComponent endpoint = null, IEntity wearer = null)
	{
		GRAY_InstalledTarget target = new GRAY_InstalledTarget(owner);
		target.Station = station;
		target.Context = context;
		target.Endpoint = endpoint;
		target.Wearer = wearer;
		GRAY_FixedPanel panel = new GRAY_FixedPanel(target);
		panel.m_Jack = target;
		panel.m_vCentre = pose[3];
		panel.m_vOut = pose[2];
		target.Attach(panel, pose, GRAY_LeadOutlet.U229);
		target.Fitted(false);
		s_Nearby.Insert(panel);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	void Fitted(bool status)
	{
		if (m_bFitted == status)
			return;
		m_bFitted = status;
		m_Jack.Fitted(status);
	}

	//------------------------------------------------------------------------------------------------
	void Remove()
	{
		if (s_Active == this)
			s_Active = null;
		s_Nearby.RemoveItem(this);
		Close();
	}

	//------------------------------------------------------------------------------------------------
	static bool Nearby()
	{
		return !s_Nearby.IsEmpty() || s_Active;
	}

	//------------------------------------------------------------------------------------------------
	static bool AtSocket(IEntity station)
	{
		return s_Active && s_Active.m_Focus && s_Active.m_Jack.Station == station;
	}

	//------------------------------------------------------------------------------------------------
	//! Reject the rear of a panel and occluded controls. Only a precise hit
	//! incurs the line check. The mounted case is allowed at the end of the ray.
	protected bool Clear(IEntity user, vector eye, vector point)
	{
		if (!m_Sight)
		{
			m_Sight = new TraceParam();
			m_Sight.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
			m_Sight.LayerMask = EPhysicsLayerPresets.Projectile;
		}
		m_Sight.Exclude = user;
		m_Sight.Start = eye;
		m_Sight.End = point;
		float fraction = user.GetWorld().TraceMove(m_Sight, null);
		if (fraction >= 1)
			return true;
		return (m_Sight.TraceEnt == m_Jack.Station || m_Sight.TraceEnt == m_Jack.Owner)
			&& vector.DistanceSq(m_Sight.ContactPoint, point) < 0.0064;
	}

	//------------------------------------------------------------------------------------------------
	protected float Aim(IEntity user, vector eye[4], float dt, float best)
	{
		IEntity owner = m_Jack.Owner;
		if (!owner || !m_Jack.Station)
			return best;
		vector point = owner.CoordToParent(m_vCentre);
		vector toward = point - eye[3];
		float depth = vector.Dot(toward, eye[2]);
		if (depth < 0.05 || depth > 1.65 || depth >= best || toward.LengthSq() - depth * depth > m_fRadius * m_fRadius)
			return best;
		if (vector.DistanceSq(point, user.GetOrigin()) > 4.0 || vector.Dot(owner.CoordToParent(m_vOut) - owner.GetOrigin(), toward) >= 0)
			return best;
		if (!m_Jack.Available(user))
			return best;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return best;
		workspace.GetScreenSize(m_fWidth, m_fHeight);
		if (m_fWidth <= 0 || m_fHeight <= 0)
			return best;
		m_Cursor = Vector(m_fWidth / 2, m_fHeight / 2, 0);
		m_Projection.Begin(workspace, owner, m_fWidth, m_fHeight, dt, vector.Zero);
		foreach (GRAY_PanelControl part : m_aParts)
			part.Project(part.Target.Owner, m_Projection, 0, true, m_fWidth, m_fHeight);
		GRAY_PanelControl focus = HitAt(m_Cursor);
		if (!focus || !Clear(user, eye[3], focus.Target.Owner.CoordToParent(focus.Center)))
			return best;
		m_Focus = focus;
		return depth;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Interact(ActionManager am, float dt)
	{
		if (!m_Canvas)
		{
			GRAY_PanelControl focus = m_Focus;
			if (!Open())
				return false;
			m_Focus = focus;
		}
		m_fScale = Math.Max(0.8, m_fHeight / 1080);
		m_Canvas.SetSizeInUnits(Vector(m_fWidth, m_fHeight, 0));
		int buttons;
		if (am.GetActionTriggered("MouseLeft"))
			buttons = 1;
		if (am.GetActionTriggered("MouseRight"))
			buttons |= 2;
		float wheel;
		if (m_Focus.Kind == GRAY_EPanelPart.KNOB)
			wheel = am.GetActionValue("MouseWheel");
		Process(buttons, vector.Zero, wheel, dt);
		Draw();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool Prepare(IEntity user, ActionManager am, float dt, bool allowed)
	{
		GRAY_FixedPanel choice;
		if (allowed && !GetGame().GetMenuManager().GetTopMenu())
		{
			vector eye[4];
			user.GetWorld().GetCurrentCamera(eye);
			float best = 1.66;
			foreach (GRAY_FixedPanel panel : s_Nearby)
			{
				if (!panel)
					continue;
				float depth = panel.Aim(user, eye, dt, best);
				if (depth < best)
				{
					best = depth;
					choice = panel;
				}
			}
		}
		if (s_Active && choice != s_Active)
			s_Active.Close();
		s_Active = choice;
		return choice && choice.Interact(am, dt);
	}
}

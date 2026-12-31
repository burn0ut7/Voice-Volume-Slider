//! The same fitting target works on the radio being inspected and on a fixed
//! front plate. A seat supplies an endpoint. An outside station must issue one.
class GRAY_InstalledTarget : GRAY_AudioTarget
{
	IEntity Station;
	BaseRadioComponent Endpoint;
	string Context;
	IEntity Wearer;
	int Action;
	int SocketIndex;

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
	void Reserve(bool occupied)
	{
		if (m_Control)
			m_Control.Enabled = !occupied;
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (phase == GRAY_EPanelEvent.TURN && delta < 0 && Action == GRAY_EPlugAction.LEAD)
		{
			GRAY_AudioStorage ports = GRAY_AudioStorage.Find(Station);
			if (ports && ports.Shared() && GRAY_AudioStorage.Phone(ports.Get(SocketIndex)))
			{
				GRAY_AudioChoice choice = new GRAY_AudioChoice();
				choice.Open(null, this);
			}
			return;
		}
		if (phase != GRAY_EPanelEvent.PRESS)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !Available(pc.GetControlledEntity()))
			return;
		if (Endpoint)
			pc.GRAY_RequestPlug(Endpoint.GetTransceiver(0), Action);
		else if (!Context.IsEmpty())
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
	protected float m_fSightRange = 1.65;
	protected GRAY_LeadView m_View;
	protected bool m_bFitted;
	protected bool m_bAlternate;
	protected bool m_bPhone;
	protected bool m_bPhoneAlt;
	protected bool m_bOverriding;
	protected GRAY_InstalledTarget m_Alternate;
	protected ref GRAY_CrewDials m_Dials;
	protected ref TraceParam m_Sight;
	protected bool m_bMaster;
	protected bool m_bPrivate;
	protected int m_iBox;

	//------------------------------------------------------------------------------------------------
	//! Resolve the seat endpoint even on profiles without a physical mount.
	static BaseRadioComponent CrewEndpoint(IEntity actor, bool master)
	{
		if (!actor || !GRAY_CrewMount.Supported(GRAY_CrewBox.Model(actor)) || (master && !GRAY_CrewBox.HasMaster(actor)))
			return null;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(actor);
		if (!mic)
			return null;
		BaseRadioComponent endpoint = mic.GRAY_ResolveVehicleRadio(false, actor);
		if (!endpoint || !GRAY_AudioLead.Eligible(actor, endpoint))
			return null;
		return endpoint;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_FixedPanel CopyControls(IEntity model, IEntity car, IEntity actor, bool master)
	{
		BaseRadioComponent endpoint = CrewEndpoint(actor, master);
		if (!endpoint)
			return null;
		GRAY_FixedPanel copy = BasePlate(model, car, endpoint, actor, false);
		copy.m_bPrivate = true;
		copy.m_bMaster = master;
		copy.m_iBox = GRAY_CrewBox.Model(actor);
		copy.m_Dials = new GRAY_CrewDials(model);
		if (master)
		{
			copy.m_vCentre = "0 0 0.024";
			copy.m_Dials.InstallMaster(copy, actor);
		}
		else
		{
			copy.m_vCentre = "0 0 0.039";
			GRAY_AudioStorage ports = GRAY_AudioStorage.Find(car);
			vector pin[4];
			if (ports && !ports.Shared() && ports.Port(GRAY_AudioChoice.Seat(actor), 0) >= 0 && GRAY_LeadOutlet.Bone(model, "i_headset", pin))
			{
				copy.m_Jack.Action = GRAY_EPlugAction.LEAD;
				copy.m_Jack.Attach(copy, pin, GRAY_LeadOutlet.U229);
				copy.m_Jack.Fitted(false);
				copy.Crew(copy.m_iBox);
			}
			else
				copy.m_Dials.Install(copy, actor, copy.m_iBox);
		}
		return copy;
	}

	//------------------------------------------------------------------------------------------------
	override protected int Buttons(InputManager input)
	{
		// Ctrl belongs to system selection. Mounted panels never wrist-turn.
		return super.Buttons(input) & ~(128 | 1024);
	}

	//------------------------------------------------------------------------------------------------
	bool CrewControls()
	{
		return m_Dials != null;
	}

	//------------------------------------------------------------------------------------------------
	IEntity Plate()
	{
		return m_Jack.Owner;
	}

	//------------------------------------------------------------------------------------------------
	vector Centre()
	{
		return m_vCentre;
	}

	//------------------------------------------------------------------------------------------------
	bool CanLean(IEntity user)
	{
		if (GRAY_LavTarget.Cast(m_Jack))
			return s_Nearby.Contains(this) && m_Jack.Available(user);
		if (m_bPrivate)
			return m_Jack.Endpoint && m_Jack.Wearer == user && CompartmentAccessComponent.GetVehicleIn(user) == m_Jack.Station
				&& m_iBox == GRAY_CrewBox.Model(user) && CrewEndpoint(user, m_bMaster) == m_Jack.Endpoint;
		return m_Dials && s_Nearby.Contains(this) && m_Jack.Wearer == user && m_Jack.Available(user)
			&& CompartmentAccessComponent.GetVehicleIn(user) == m_Jack.Station;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_FixedPanel CrewPanel(IEntity user, IEntity vehicle, bool master)
	{
		foreach (GRAY_FixedPanel panel : s_Nearby)
		{
			if (panel && panel.m_bMaster == master && panel.m_Dials && panel.m_Jack.Station == vehicle && panel.m_Jack.Wearer == user && panel.CanLean(user))
				return panel;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Crew dials already schedule and advance their own motion, even when
	// the player is outside the inspection view.
	override void WakeMotion(GRAY_PanelControl control)
	{
		if (!m_Dials)
			super.WakeMotion(control);
	}

	//------------------------------------------------------------------------------------------------
	override void Animate(float dt)
	{
		if (m_Dials)
			m_Dials.Advance();
		else
			super.Animate(dt);
	}

	void RefreshPlate()
	{
		if (m_Dials)
			m_Dials.Read();
		if (m_bPrivate && m_Alternate)
			SyncJack();
	}

	// Recheck on a change of borrower or jack and on the ordinary 250 ms
	// station tick for headset changes at the neighbouring seat.
	void RefreshRearPlug(GRAY_VehicleComms kit)
	{
		if (!m_Alternate || !m_Jack.Station || m_Jack.Station != kit.GetOwner())
			return;
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(kit.GetOwner());
		BaseCompartmentSlot rear = GRAY_LavPanel.RearSeat(kit.GetOwner());
		if (ports && rear && ports.Port(rear, 1) >= 0)
		{
			m_Jack.Action = GRAY_EPlugAction.LEAD;
			m_Alternate.Action = GRAY_EPlugAction.INTERCOM;
			m_Jack.Reserve(false);
			m_Alternate.Reserve(false);
			SyncJack();
			return;
		}
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		BaseRadioComponent radio;
		GRAY_VehicleEndpoint home;
		if (body && kit.Holding(body, false) && CompartmentAccessComponent.GetVehicleIn(body) == m_Jack.Station
			&& kit.PhoneJackFree(home))
			radio = CrewEndpoint(body, false);
		m_Jack.Endpoint = radio;
		m_Alternate.Endpoint = radio;
		m_Jack.Reserve(!radio || !kit.FreeJack());
		m_Alternate.Reserve(!radio || kit.FreeJack());
	}

	//------------------------------------------------------------------------------------------------
	void EndLean()
	{
		Close();
		if (m_bPrivate && m_Dials)
			m_Dials.ReleaseDials();
	}

	//------------------------------------------------------------------------------------------------
	protected static GRAY_FixedPanel BasePlate(IEntity owner, IEntity station, BaseRadioComponent endpoint, IEntity wearer, bool local)
	{
		GRAY_InstalledTarget target = new GRAY_InstalledTarget(owner);
		target.Station = station;
		target.Endpoint = endpoint;
		target.Wearer = wearer;
		GRAY_FixedPanel panel = new GRAY_FixedPanel(target);
		panel.m_Jack = target;
		panel.m_Highlight.Quiet = true;
		if (local)
			s_Nearby.Insert(panel);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_FixedPanel Socket(IEntity owner, IEntity station, vector pose[4], string context, BaseRadioComponent endpoint = null, IEntity wearer = null, ResourceName plug = GRAY_LeadOutlet.U229, int action = GRAY_EPlugAction.LEAD, bool local = true)
	{
		GRAY_FixedPanel panel = BasePlate(owner, station, endpoint, wearer, local);
		GRAY_InstalledTarget target = panel.m_Jack;
		target.Context = context;
		target.Action = action;
		panel.m_vCentre = pose[3];
		panel.m_vOut = pose[2];
		target.Attach(panel, pose, plug);
		target.Fitted(false);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_FixedPanel Master(IEntity owner, IEntity station, BaseRadioComponent endpoint, IEntity wearer, bool local)
	{
		GRAY_FixedPanel panel = BasePlate(owner, station, endpoint, wearer, local);
		panel.m_vCentre = "0 0 0.024";
		panel.m_vOut = "0 0 1";
		panel.m_fRadius = 0.16;
		panel.m_bMaster = true;
		panel.m_Dials = new GRAY_CrewDials(owner);
		panel.m_Dials.InstallMaster(panel, wearer);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	//! Underside jacks share the case and the sight with its front controls.
	void Crew(int model, bool builtIn = false)
	{
		m_vCentre = "0 0 0.039";
		m_vOut = "0 0 1";
		m_fRadius = 0.18;
		if (model == GRAY_ECrewModel.C2298)
		{
			vector face[4];
			vector primary[4];
			if (builtIn)
				GRAY_LavPanel.Jacks(primary, face);
			if (builtIn || GRAY_LeadOutlet.Bone(m_Jack.Owner, "i_intercom", face))
			{
				GRAY_InstalledTarget alt = new GRAY_InstalledTarget(m_Jack.Owner);
				alt.Station = m_Jack.Station;
				alt.Wearer = m_Jack.Wearer;
				alt.Endpoint = m_Jack.Endpoint;
				alt.Action = GRAY_EPlugAction.INTERCOM;
				alt.Attach(this, face, GRAY_LeadOutlet.U229);
				alt.Fitted(false);
				m_Alternate = alt;
				SyncJack(true);
			}
		}
		m_Dials = new GRAY_CrewDials(m_Jack.Owner);
		if (builtIn)
		{
			m_vCentre = "0 -0.008 0.003";
			m_Dials.InstallLav(this, m_Jack.Wearer, m_Jack.Station);
		}
		else
			m_Dials.Install(this, m_Jack.Wearer, model);
	}

	static GRAY_FixedPanel Rear(IEntity car, IEntity anchor)
	{
		if (!anchor)
			return null;
		GRAY_LavTarget target = new GRAY_LavTarget(anchor);
		target.Station = car;
		GRAY_FixedPanel panel = new GRAY_FixedPanel(target);
		panel.m_Jack = target;
		// A seated borrower can move the installed plug but cannot patch
		// a headset into the other passenger's terminal.
		vector rad[4], intercom[4];
		GRAY_LavPanel.Jacks(rad, intercom);
		target.Attach(panel, rad, GRAY_LeadOutlet.U229);
		target.Fitted(true, true);
		target.Reserve(true);
		target.Action = GRAY_EPlugAction.PHONE_INT;
		GRAY_LavTarget second = new GRAY_LavTarget(anchor);
		second.Station = car;
		second.Attach(panel, intercom, GRAY_LeadOutlet.U229);
		second.Fitted(true, true);
		second.Reserve(true);
		second.Action = GRAY_EPlugAction.PHONE_RAD;
		panel.m_Alternate = second;
		// The hull sits high above a standing player's feet. Reach still
		// checks the doorway and eye position before allowing input.
		panel.m_fSightRange = 2.35;
		panel.m_vCentre = "0 -0.008 0.003";
		panel.m_vOut = "0 0 1";
		panel.m_Highlight.Quiet = true;
		panel.m_Dials = new GRAY_CrewDials(anchor);
		panel.m_Dials.InstallLav(panel, null, car);
		s_Nearby.Insert(panel);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	//! A handset occupies one socket. The opposite one keeps its normal
	//! headset action. A move is only offered when its destination is free.
	void Handset(bool held, bool alternate, int move = 0)
	{
		if (m_Alternate && m_Jack.Wearer)
		{
			GRAY_AudioStorage storage = GRAY_AudioStorage.Find(m_Jack.Station);
			if (storage && !storage.Shared())
			{
				SyncJack();
				return;
			}
		}
		bool primary = held && (!m_Alternate || alternate);
		bool secondary = held && m_Alternate && !alternate;
		m_Jack.Action = GRAY_EPlugAction.LEAD;
		if (move && (primary || !m_Alternate))
			m_Jack.Action = move;
		m_Jack.Reserve(primary && !move);
		if (m_Alternate)
		{
			m_Alternate.Action = GRAY_EPlugAction.INTERCOM;
			if (secondary && move)
				m_Alternate.Action = move;
			m_Alternate.Reserve(secondary && !move);
		}
		if (primary != m_bPhone || secondary != m_bPhoneAlt)
		{
			m_bPhone = primary;
			m_bPhoneAlt = secondary;
			SyncJack(true);
		}
	}

	//------------------------------------------------------------------------------------------------
	void BindPort(int index, bool phone)
	{
		m_Jack.SocketIndex = index;
		m_bPhone = phone;
		SyncJack(true);
	}

	void Fitted(GRAY_LeadView view)
	{
		m_View = view;
		if (m_Dials)
			m_Dials.Read();
		SyncJack();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity m_FirstDevice;
	protected IEntity m_SecondDevice;

	protected void SyncJack(bool force = false)
	{
		if (m_Alternate && (m_Jack.Wearer || GRAY_LavTarget.Cast(m_Jack)))
		{
			GRAY_AudioStorage storage = GRAY_AudioStorage.Find(m_Jack.Station);
			BaseCompartmentSlot seat = GRAY_AudioChoice.Seat(m_Jack.Wearer);
			if (!m_Jack.Wearer)
				seat = GRAY_LavPanel.RearSeat(m_Jack.Station);
			IEntity primary, other;
			if (storage && storage.StationDevices(seat, primary, other))
			{
				if (force || primary != m_FirstDevice || other != m_SecondDevice)
				{
					m_FirstDevice = primary;
					m_SecondDevice = other;
					m_Jack.Fitted(primary != null, GRAY_AudioStorage.Phone(primary));
					m_Alternate.Fitted(other != null, GRAY_AudioStorage.Phone(other));
				}
				return;
			}
		}
		if (!m_Alternate && !m_Dials && m_Jack && m_Jack.SocketIndex >= 0)
		{
			GRAY_AudioStorage rack = GRAY_AudioStorage.Find(m_Jack.Station);
			if (rack && rack.Shared() && m_Jack.SocketIndex < rack.GetSlotsCount())
			{
				IEntity device = rack.Get(m_Jack.SocketIndex);
				if (force || device != m_FirstDevice)
				{
					m_FirstDevice = device;
					m_Jack.Fitted(device != null, GRAY_AudioStorage.Phone(device));
				}
				return;
			}
		}
		bool status = m_View && m_View.Seated();
		bool alternate = status && m_View.Alternate();
		if (!force && m_bFitted == status && m_bAlternate == alternate)
			return;
		m_bFitted = status;
		m_bAlternate = alternate;
		m_Jack.Fitted(m_bPhone || (status && !alternate), m_bPhone);
		if (m_Alternate)
			m_Alternate.Fitted(m_bPhoneAlt || (status && alternate), m_bPhoneAlt);
	}

	//------------------------------------------------------------------------------------------------
	void Remove()
	{
		if (s_Active == this)
			s_Active = null;
		s_Nearby.RemoveItem(this);
		Close();
		if (m_Dials)
			m_Dials.ReleaseDials();
		m_Dials = null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Press()
	{
		if (m_Dials && m_Dials.OverrideDown(m_Focus))
		{
			m_bOverriding = true;
			m_Captured = m_Focus;
			return;
		}
		super.Press();
	}

	//------------------------------------------------------------------------------------------------
	override protected void Release(bool cancel)
	{
		if (m_bOverriding)
		{
			m_bOverriding = false;
			if (m_Dials)
				m_Dials.OverrideUp();
			cancel = true;
		}
		super.Release(cancel);
	}

	//------------------------------------------------------------------------------------------------
	static bool Nearby()
	{
		return !s_Nearby.IsEmpty() || s_Active;
	}

	//------------------------------------------------------------------------------------------------
	//! The native switch-seat label is anchored to the seat back. It can
	//! cover a fitted control. Hide that one prompt only during a direct hit.
	static bool CoversSeat(IEntity user, IEntity owner)
	{
		if (!s_Active || !s_Active.m_Focus || !owner || !user || s_Active.m_Jack.Wearer != user)
			return false;
		return (AtSocket(owner) || AtSocket(owner.GetRootParent())) && user == SCR_PlayerController.GetLocalControlledEntity();
	}

	//------------------------------------------------------------------------------------------------
	// Keep the native action list available beside the ports. Only a
	// direct dial hit takes the wheel away from the list.
	static bool OnCrewDial(IEntity owner)
	{
		return owner && s_Active && s_Active.m_Dials && s_Active.m_Focus
			&& s_Active.m_Focus.Kind == GRAY_EPanelPart.KNOB
			&& (AtSocket(owner) || AtSocket(owner.GetRootParent()));
	}

	static bool AtSocket(IEntity station)
	{
		return s_Active && (s_Active.m_Choices || s_Active.m_Focus) && s_Active.m_Jack.Station == station;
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
		if (depth < 0.05 || depth > m_fSightRange || depth >= best || toward.LengthSq() - depth * depth > m_fRadius * m_fRadius)
			return best;
		float bodyRange = m_fSightRange + 0.35;
		if (vector.DistanceSq(point, user.GetOrigin()) > bodyRange * bodyRange || vector.Dot(owner.CoordToParent(m_vOut) - owner.GetOrigin(), toward) >= 0)
			return best;
		if (!m_Jack.Available(user))
			return best;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return best;
		workspace.GetScreenSize(m_fWidth, m_fHeight);
		if (m_fWidth <= 0 || m_fHeight <= 0)
			return best;
		SyncJack();
		m_Cursor = Vector(m_fWidth / 2, m_fHeight / 2, 0);
		m_Projection.Begin(workspace, owner, m_fWidth, m_fHeight, dt, vector.Zero);
		foreach (GRAY_PanelControl part : m_aParts)
			part.Project(part.Target.Owner, m_Projection, 0, true, m_fWidth, m_fHeight, true);
		GRAY_PanelControl focus = HitAt(m_Cursor);
		if (!focus || !focus.Enabled)
		{
			// The reticle belongs to the face, even over labels and gaps.
			// A nearby F action can stay available without owning the dot.
			if (!m_Dials)
				return best;
			vector low, high;
			owner.GetBounds(low, high);
			vector margin = "0.012 0.015 0.008";
			vector start = owner.CoordToLocal(eye[3]);
			vector end = owner.CoordToLocal(eye[3] + eye[2] * m_fSightRange);
			float t = Math3D.IntersectionRayBox(start, end, low - margin, high + margin);
			if (t < 0 || t > 1 || !Clear(user, eye[3], owner.CoordToParent(vector.Lerp(start, end, t))))
				return best;
			m_Focus = null;
			return depth;
		}
		if (!Clear(user, eye[3], focus.Target.Owner.CoordToParent(focus.Center)))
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
		// A mouse button already held when the sight enters this
		// control must not count as a click on the socket.
		if (!m_bReady)
		{
			m_iButtons = buttons;
			m_bReady = true;
		}
		if (m_Choices)
		{
			// Open menus bypass Aim, so refresh the camera even off the jack.
			m_Projection.Begin(GetGame().GetWorkspace(), m_Jack.Owner, m_fWidth, m_fHeight, dt, vector.Zero);
			m_Cursor = Vector(m_fWidth / 2, m_fHeight / 2, 0);
			ReadPointer(am);
			Process(buttons, vector.Zero, m_fWheel, dt);
			m_fWheel = 0;
			Draw(true);
			return true;
		}
		if (!m_Focus && !m_Captured)
		{
			// Never convert a held mouse button into a new panel click.
			m_iButtons = buttons;
			Draw(true);
			return false;
		}
		float wheel;
		if (m_Focus && m_Focus.Kind == GRAY_EPanelPart.KNOB)
		{
			wheel = am.GetActionValue("MouseWheel");
			if (m_Dials)
			{
				if (!wheel)
					wheel = GetGame().GetInputManager().GetActionValue("MouseWheel");
				if (wheel)
				{
					am.SetActionValue("MouseWheel", 0);
					am.SetActionValue("CharacterSpeedAnalog", 0);
				}
			}
		}
		// Aim already selected the nearest visible part at this exact sight
		// position. Menus above and moving inspection pointers still re-aim.
		ProcessAtFocus(buttons, wheel, dt);
		Draw();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Share the wheel gate between cockpit controls and the nearby F prompt.
	//! A selection click must never move the plug directly behind the wheel.
	protected static SCR_VONController s_LocalVoice;

	static bool WheelOpen()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return false;
		if (!s_LocalVoice || s_LocalVoice.GetOwner() != pc)
			s_LocalVoice = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		return s_LocalVoice && s_LocalVoice.GRAY_RadioWheelOpen();
	}

	//------------------------------------------------------------------------------------------------
	static bool Prepare(IEntity user, ActionManager am, float dt, bool allowed)
	{
		GRAY_FixedPanel choice;
		if (allowed && !GetGame().GetMenuManager().GetTopMenu() && !WheelOpen())
		{
			vector eye[4];
			user.GetWorld().GetCurrentCamera(eye);
			float best = float.MAX;
			if (s_Active && s_Active.m_Choices && s_Active.m_Choices.Valid() && s_Active.m_Jack.Available(user) && !GRAY_ASIPView.Current())
				return s_Active.Interact(am, dt);
			if (!GRAY_ASIPView.Current())
			{
				GRAY_FixedPanel face;
				float faceDepth = float.MAX;
				foreach (GRAY_FixedPanel panel : s_Nearby)
				{
					if (!panel)
						continue;
					float depth = panel.Aim(user, eye, dt, best);
					if (depth >= best)
						continue;
					if (panel.m_Focus)
					{
						best = depth;
						choice = panel;
					}
					else if (depth < faceDepth)
					{
						faceDepth = depth;
						face = panel;
					}
				}
				if (!choice)
					choice = face;
			}
		}
		if (s_Active && choice != s_Active)
			s_Active.Close();
		s_Active = choice;
		return choice && choice.Interact(am, dt);
	}
}

// The stock action has no per-seat prompt filter. Retain its checks and
// keybind everywhere except the local user's currently targeted control.
modded class SCR_SwitchSeatAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (GRAY_FixedPanel.CoversSeat(user, GetOwner()))
			return false;
		return super.CanBeShownScript(user);
	}
}

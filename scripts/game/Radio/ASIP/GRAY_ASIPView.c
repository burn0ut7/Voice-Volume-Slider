//! F moves the camera to installed hardware. Inspect uses private meshes.
//! Both views operate the same equipment and never spawn a second radio.
class GRAY_ASIPViewClass : GenericEntityClass
{
}

class GRAY_ASIPView : GenericEntity
{
	protected static const ResourceName RADIO = "{AA10DBBF257CD5BE}Assets/Items/Equipment/Radios/RT1523/Radio_RT1523.xob";
	protected static const ResourceName MOUNT = "{B44D578FEF407DA4}Assets/Items/Equipment/Radios/RT1523/Mount_MX12275.xob";
	protected static const ResourceName AUDIO = "{D5E41CC6EED7B596}Assets/Items/Equipment/Radios/RT1523/Audio_LS671.xob";

	protected static GRAY_ASIPView s_Active;
	protected ref GRAY_ASIPPanel m_Face;
	protected ref GRAY_PackLCD m_LCD;
	protected GRAY_ASIPHousing m_Physical;
	protected ref GRAY_ASIPFocus m_Lens;
	protected ref GRAY_PrivatePanelPose m_Pose;

	static bool Viewing(IEntity actor)
	{
		return s_Active && s_Active.m_Operator == actor && (s_Active.m_Lens || s_Active.m_Pose);
	}

	// F can still operate the real receiver during a physical close-up.
	// The door and seat checks remain on the ordinary handset action.
	UserActionContext HandsetPoint()
	{
		if (!m_Model || !m_Physical || !m_Lens || !m_Lens.Settled())
			return null;
		IEntity car = m_Model.GetParent();
		if (!car)
			return null;
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(car.FindComponent(ActionsManagerComponent));
		if (!manager)
			return null;
		if (car.FindComponent(GRAY_HandsetRack))
		{
			// The desk handset rests on top of the case, tight to its front edge.
			vector camera[4];
			car.GetWorld().GetCurrentCamera(camera);
			vector delta = car.CoordToParent("0.001 0.081 -0.058") - camera[3];
			float depth = vector.Dot(delta, camera[2]);
			if (depth > 0 && (delta - camera[2] * depth).LengthSq() < 0.043 * 0.043)
				return manager.GetContext("handset");
			return null;
		}
		if (AtHandset(car))
			return manager.GetContext("gray_rack_phone");
		return null;
	}

	bool PhysicalRadio()
	{
		return m_Lens && m_Face && !m_bClose;
	}

	static bool AtHandset(IEntity car)
	{
		GRAY_ASIPView view = s_Active;
		if (!view || !view.m_Lens || !view.m_Lens.Settled() || !view.m_Physical || !view.m_Model || view.m_Model.GetParent() != car)
			return false;
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(car.FindComponent(ActionsManagerComponent));
		if (!manager)
			return false;
		UserActionContext point = manager.GetContext("gray_rack_phone");
		if (!point)
			return false;
		vector camera[4];
		car.GetWorld().GetCurrentCamera(camera);
		vector delta = point.GetOrigin() - camera[3];
		float depth = vector.Dot(delta, camera[2]);
		return depth > 0 && (delta - camera[2] * depth).LengthSq() <= 0.075 * 0.075;
	}

	static bool Lean(GRAY_FixedPanel panel)
	{
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!actor || !panel || s_Active || GetGame().GetMenuManager().GetTopMenu() || !panel.CanLean(actor))
			return false;
		GRAY_ASIPView view = GRAY_ASIPView.Cast(GetGame().SpawnEntity(GRAY_ASIPView, actor.GetWorld()));
		if (!view)
			return false;
		view.m_Fixed = panel;
		view.m_Operator = actor;
		view.m_Controls = actor.GetCharacterController();
		view.m_Frame = CompartmentAccessComponent.GetVehicleIn(actor);
		if (!view.m_Frame)
			view.m_Frame = actor;
		view.m_Model = panel.Plate();
		view.m_Lens = new GRAY_ASIPFocus();
		if (!view.m_Lens.Open(view.m_Model, view.m_Frame == actor, panel.Centre(), panel.CrewControls()) || !view.ValidOperator())
		{
			view.Exit();
			return false;
		}
		view.StartView();
		s_Active = view;
		return true;
	}

	protected ref GRAY_FixedPanel m_Fixed;

	protected static const int RADIO_PAGE = 0;
	protected static const int CREW_PAGE = 1;
	protected static const int MASTER_PAGE = 2;
	protected static const int SPEAKER_PAGE = 3;
	protected static const int SECOND_RACK = 4;
	protected static const int PAGE_COUNT = 5;
	protected int m_iPage;
	protected int m_iScroll;

	//------------------------------------------------------------------------------------------------
	static GRAY_ASIPConsole Receiver(IEntity car, SCR_ChimeraCharacter actor)
	{
		GRAY_ASIPHousing rack = GRAY_ASIPHousing.Station(car, 1);
		if (!rack)
			rack = GRAY_ASIPHousing.Station(car, 0);
		if (rack)
			return rack.Source(actor, true);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Available(IEntity car, SCR_ChimeraCharacter actor, int page)
	{
		if (!car || !actor)
			return false;
		if (page == RADIO_PAGE || page == SECOND_RACK)
			return GRAY_ASIPHousing.CrewRadio(actor, page == SECOND_RACK) != null;
		if (CompartmentAccessComponent.GetVehicleIn(actor) != car)
			return false;
		if (page == SPEAKER_PAGE)
			return !GRAY_ASIPHousing.CrewRadio(actor, 0) && GRAY_LS671.Installation(actor) != null;
		return GRAY_FixedPanel.CrewEndpoint(actor, page == MASTER_PAGE) != null;
	}

	//------------------------------------------------------------------------------------------------
	static bool Systems(IEntity car, int page = RADIO_PAGE)
	{
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!actor || !car || CompartmentAccessComponent.GetVehicleIn(actor) != car || s_Active || GetGame().GetMenuManager().GetTopMenu())
			return false;
		if (page == RADIO_PAGE && !Available(car, actor, page))
		{
			page = CREW_PAGE;
			if (!Available(car, actor, page))
				page = SECOND_RACK;
		}
		if (page == RADIO_PAGE || page == SECOND_RACK)
		{
			GRAY_ASIPConsole receiver = GRAY_ASIPHousing.CrewRadio(actor, page == SECOND_RACK);
			if (!receiver || !Inspect(receiver, true))
				return false;
			s_Active.m_iPage = page;
			return true;
		}
		if (!Available(car, actor, page))
			return false;
		GRAY_ASIPView view = GRAY_ASIPView.Cast(GetGame().SpawnEntity(GRAY_ASIPView, actor.GetWorld()));
		if (!view)
			return false;
		if (!view.ConnectPanel(car, actor, page))
		{
			view.Exit();
			return false;
		}
		s_Active = view;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool ConnectPanel(IEntity car, SCR_ChimeraCharacter actor, int page)
	{
		m_Operator = actor;
		m_Controls = actor.GetCharacterController();
		m_Frame = CompartmentAccessComponent.GetVehicleIn(actor);
		if (!m_Frame)
			m_Frame = actor;
		m_iPage = page;
		ResourceName mesh;
		int box = GRAY_CrewBox.Model(actor);
		if (page == CREW_PAGE)
			mesh = GRAY_CrewMount.Mesh(box);
		else if (page == MASTER_PAGE)
			mesh = GRAY_CrewMount.MASTER;
		else if (page == SPEAKER_PAGE)
			mesh = GRAY_LS671Panel.MODEL;
		m_Model = Part(mesh);
		if (!m_Model)
			return false;
		if (page == SPEAKER_PAGE)
			m_Fixed = GRAY_LS671Panel.CopySpeaker(m_Model, actor, GRAY_VehicleStation.Resolve(car));
		else
			m_Fixed = GRAY_FixedPanel.CopyControls(m_Model, car, actor, page == MASTER_PAGE);
		if (!m_Fixed)
			return false;
		m_Fixed.EnablePrivatePointer();
		m_Pose = new GRAY_PrivatePanelPose();
		float extent = 0.121;
		if (page == MASTER_PAGE)
			extent = 0.173;
		if (!m_Pose.Open(m_Model, m_Frame, m_Fixed.Centre(), extent) || !ValidOperator())
			return false;
		StartView();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Cycle(int direction)
	{
		if (!m_Operator || !m_Frame || CompartmentAccessComponent.GetVehicleIn(m_Operator) != m_Frame)
			return;
		for (int i = 1; i < PAGE_COUNT; i++)
		{
			int next = (m_iPage + PAGE_COUNT + direction * i) % PAGE_COUNT;
			if (!Available(m_Frame, m_Operator, next))
				continue;
			IEntity car = m_Frame;
			CharacterControllerComponent controls = m_Controls;
			bool ownLook = m_bOwnLook;
			m_bOwnLook = false;
			Exit();
			if (Systems(car, next))
				s_Active.m_bOwnLook = ownLook || s_Active.m_bOwnLook;
			else if (ownLook && controls && controls.IsFreeLookForced())
				controls.SetForcedFreeLook(false);
			return;
		}
	}

	protected GRAY_ASIPConsole m_Console;
	protected SCR_ChimeraCharacter m_Operator;
	protected CharacterControllerComponent m_Controls;
	protected IEntity m_Frame;
	protected IEntity m_Model;
	protected IEntity m_Mount;
	protected IEntity m_Audio;
	protected IEntity m_Fitting;
	protected IEntity m_Aerial;
	protected IEntity m_HighAerial;
	protected IEntity m_HighFitting;
	protected vector m_Bearing[4];
	protected float m_fNextCheck;
	protected float m_fPackDistance = 0.16;
	protected bool m_bOwnLook;
	protected bool m_bCurved;
	protected bool m_bRack;
	protected bool m_bGround;
	protected bool m_bClose;
	protected bool m_bReady;

	static GRAY_ASIPView Current()
	{
		return s_Active;
	}

	static GRAY_ASIPFocus LensFor(IEntity actor)
	{
		if (s_Active && s_Active.m_Operator == actor && s_Active.m_Lens && s_Active.m_Lens.Active())
			return s_Active.m_Lens;
		return null;
	}

	static bool Inspect(GRAY_ASIPConsole console, bool personal = false)
	{
		if (!console || (!console.Dial() && !GRAY_ASIPHousing.Cast(console)) || System.IsConsoleApp())
			return false;
		MenuManager menus = GetGame().GetMenuManager();
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!menus || menus.GetTopMenu() || !actor)
			return false;
		if (s_Active)
		{
			bool same = s_Active.m_Console == console;
			s_Active.Exit();
			if (same)
				return true;
		}

		GRAY_ASIPView view = GRAY_ASIPView.Cast(GetGame().SpawnEntity(GRAY_ASIPView, actor.GetWorld()));
		if (!view)
			return false;
		if (!view.Connect(console, actor, personal))
		{
			view.Exit();
			return false;
		}
		s_Active = view;
		return true;
	}

	protected bool ValidOperator()
	{
		if ((!m_Console && !m_Fixed) || !m_Operator || !m_Controls || !m_Frame || SCR_PlayerController.GetLocalControlledEntity() != m_Operator)
			return false;
		if (!GRAY_RadioSpeaker.Alive(m_Operator) || m_Controls.IsUnconscious() || m_Controls.GetInspect() || GRAY_SpectatorVoice.Active(m_Operator))
			return false;
		if (m_Fixed)
			return ((m_Lens && m_Lens.Active()) || (m_Pose && m_Pose.Active())) && m_Fixed.CanLean(m_Operator);
		if (m_Lens && (!m_Lens.Active() || (!m_bGround && (!m_Physical || !m_Mount))))
			return false;
		if (m_Physical)
			return m_Physical.Source(m_Operator, true) == m_Console;
		if (!m_Console.Dial())
			return false;
		if (m_bRack)
			return m_Console.Terminal() && m_Console.Terminal().Attached(m_Operator);
		if (m_bGround)
			return m_Console.WithinReach(m_Operator, true);
		InventoryStorageManagerComponent mgr = InventoryStorageManagerComponent.Cast(m_Operator.FindComponent(InventoryStorageManagerComponent));
		return !m_Console.Mounted() && mgr && mgr.Contains(m_Console.GetOwner());
	}

	protected IEntity Part(ResourceName asset)
	{
		Resource res = Resource.Load(asset);
		if (!res || !res.IsValid())
			return null;
		IEntity obj = GetGame().SpawnEntity(GenericEntity, GetWorld());
		if (!obj)
			return null;
		obj.SetObject(res.GetResource().ToMeshObject(), "");
		obj.ClearFlags(EntityFlags.TRACEABLE);
		obj.SetFlags(EntityFlags.VISIBLE);
		return obj;
	}

	protected bool Connect(GRAY_ASIPConsole console, SCR_ChimeraCharacter actor, bool personal)
	{
		m_Console = console;
		m_Operator = actor;
		m_Controls = actor.GetCharacterController();
		m_Physical = GRAY_ASIPHousing.Cast(console);
		if (console.Terminal() && !personal)
			m_Physical = GRAY_ASIPHousing.Station(CompartmentAccessComponent.GetVehicleIn(actor), console.Terminal().Slot());
		m_bRack = console.Terminal() != null || m_Physical != null;
		m_bGround = !m_bRack && console.WithinReach(actor, false);
		m_Frame = CompartmentAccessComponent.GetVehicleIn(actor);
		if (!m_Frame)
			m_Frame = actor;
		if (!ValidOperator())
			return false;
		if (m_bGround)
		{
			// Keep the exposed set in place, using its own display and joints.
			m_Lens = new GRAY_ASIPFocus();
			m_Model = console.GetOwner();
			if (!m_Lens.Open(m_Model, true))
				return false;
		}
		else if (m_Physical && !personal)
		{
			m_Model = m_Physical.GetOwner();
			m_Mount = m_Physical.Adapter();
			m_Audio = m_Physical.Accessory();
			m_Lens = new GRAY_ASIPFocus();
			if (!m_Lens.Open(m_Model, m_Operator == m_Frame))
				return false;
		}
		else
		{
			ResourceName receiver = RADIO;
			ResourceName adapter = MOUNT;
			if (console.Kind() == GRAY_EPackType.RT1796)
			{
				receiver = "{7FF79C07990C4E37}Assets/Items/Equipment/Radios/Manpacks/Radio_RT1796.xob";
				adapter = "{C450F575EC6CA8EB}Assets/Items/Equipment/Radios/Manpacks/Mount_VRC103.xob";
			}
			else if (console.Kind() == GRAY_EPackType.RT841)
			{
				receiver = "{E05D3B317A0B40DE}Assets/Items/Equipment/Radios/Manpacks/Radio_RT841.xob";
				adapter = "{FE0D80A8AD3CFA19}Assets/Items/Equipment/Radios/Manpacks/Mount_VRC64.xob";
			}
			m_Model = Part(receiver);
			if (m_bRack)
			{
				m_Mount = Part(adapter);
				if (console.Kind() == GRAY_EPackType.ASIP)
					m_Audio = Part(AUDIO);
			}
		}
		if (!m_Model || (m_bRack && !m_Mount))
			return false;
		// A rack owns its one render target for all viewing angles. Never
		// replace it when leaning closer or unbind it on the way back out.
		if (m_Lens)
		{
			if (m_Physical)
				m_Physical.RefreshGlass();
			else
				m_Console.RefreshGlass();
		}
		else
		{
			if (personal)
			{
				m_Pose = new GRAY_PrivatePanelPose();
				vector center = "0 -0.005 0.014";
				float extent = 0.076;
				if (console.Kind() == GRAY_EPackType.RT1796)
				{
					center = "0 -0.035 0.014";
					extent = 0.126;
				}
				else if (console.Kind() == GRAY_EPackType.RT841)
				{
					center = "0.043 -0.006 0.014";
					extent = 0.145;
				}
				if (!m_Pose.Open(m_Model, m_Frame, center, extent))
					return false;
			}
			m_LCD = GRAY_PackLCD.ForRadio(m_Console);
			if (!m_LCD.Open(m_Model))
				return false;
		}
		GRAY_ASIPTarget target = new GRAY_ASIPTarget(m_Model);
		target.Console = m_Console;
		m_Face = new GRAY_ASIPPanel(target);
		m_Face.Bind(m_Console, m_Mount, m_Lens != null, m_Audio);
		if (m_Pose)
			m_Face.EnablePrivatePointer();

		// Capture the direction once. A turning hull carries the set with it,
		// but turning the head leaves the face still under the centre sight.
		vector basis[4], camera[4];
		m_Frame.GetWorldTransform(basis);
		GetWorld().GetCurrentCamera(camera);
		Math3D.MatrixInvMultiply3(basis, camera, m_Bearing);
		StartView();
		return true;
	}

	protected void StartView()
	{
		if (!m_Controls.IsFreeLookForced())
		{
			m_bOwnLook = true;
			m_Controls.SetForcedFreeLook(true);
		}
		if (!m_Lens && !m_Pose)
			Place(true);
		if (m_LCD)
			m_LCD.Paint(m_Console);
		SetFlags(EntityFlags.ACTIVE);
		SetEventMask(EntityEvent.FRAME | EntityEvent.POSTFRAME);
	}

	protected void Place(bool first)
	{
		vector basis[4], camera[4], pose[4], at[4], twist[4];
		m_Frame.GetWorldTransform(basis);
		GetWorld().GetCurrentCamera(camera);
		Math3D.MatrixMultiply3(basis, m_Bearing, pose);
		vector target = "0 -0.010 0.223";
		if (m_bRack)
			target = "0 0.028 0.252";
		if (m_Console && m_Console.Kind() != GRAY_EPackType.ASIP)
		{
			if (m_bRack)
				target = "0 0.03 0.302";
			else
			{
				// Size the loose plate once for the player's projection. Leave
				// space for the near grip as the operator turns the radio.
				if (first)
				{
					WorkspaceWidget workspace = GetGame().GetWorkspace();
					float width, height;
					workspace.GetScreenSize(width, height);
					float pixels = Math.Min(0.77 * width, 1.44 * height);
					if (pixels > 0)
					{
						float focal = GRAY_PanelProjection.FocalLength(workspace, GetWorld(), camera);
						m_fPackDistance = Math.Clamp(0.024 + 0.28 * focal / pixels, 0.145, 0.36);
					}
				}
				vector rotation = m_Face.Rotation();
				target = Vector(0, -0.003, m_fPackDistance + 0.0016 * Math.AbsFloat(rotation[0]) + 0.0009 * Math.AbsFloat(rotation[1]));
			}
		}
		pose[3] = camera[3] + pose[0] * target[0] + pose[1] * target[1] + pose[2] * target[2];
		Math3D.AnglesToMatrix("180 0 0" + m_Face.Rotation(), twist);
		Math3D.MatrixMultiply4(pose, twist, at);
		m_Model.SetWorldTransform(at);
		m_Model.Update();
		if (m_Mount)
		{
			m_Mount.SetWorldTransform(at);
			m_Mount.Update();
			if (m_Audio)
			{
				m_Audio.SetWorldTransform(at);
				m_Audio.Update();
			}
		}
		else
		{
			FitAntenna(first);
			if (m_Console.Kind() == GRAY_EPackType.RT1796)
			{
				Borrow(m_Console.Whip(1), m_HighFitting, m_HighAerial);
				m_Face.HighFitting(m_HighAerial);
			}
		}
	}

	// Borrow the actual item's mesh. The copy has no inventory, radio or
	// physics. The real threaded joint supplies its animated local transform.
	protected bool Borrow(IEntity part, inout IEntity source, inout IEntity copy)
	{
		if (copy && (source != part || !part))
		{
			delete copy;
			copy = null;
			source = null;
		}
		if (!part || part.IsDeleted() || !part.GetVObject())
			return false;
		bool added = !copy;
		if (added)
		{
			copy = GetGame().SpawnEntity(GenericEntity, GetWorld());
			if (!copy)
				return false;
			copy.SetObject(part.GetVObject(), "");
			copy.ClearFlags(EntityFlags.TRACEABLE);
			copy.SetFlags(EntityFlags.VISIBLE);
			source = part;
		}
		vector at[4], fitting[4], scene[4];
		m_Model.GetWorldTransform(at);
		part.GetLocalTransform(fitting);
		Math3D.MatrixMultiply4(at, fitting, scene);
		copy.SetWorldTransform(scene);
		copy.Update();
		return added;
	}

	protected void FitAntenna(bool reframe)
	{
		bool added = Borrow(m_Console.Whip(), m_Fitting, m_Aerial);
		bool bent = m_Console.Bent();
		if (m_Aerial && (added || reframe || bent != m_bCurved))
		{
			GRAY_RT1523Component.Flex(m_Aerial, bent);
			m_bCurved = bent;
		}
	}

	bool Prepare(IEntity body, ActionManager actions, float dt)
	{
		if (m_bClose || m_Operator != body || (!m_Fixed && (!m_Face || !m_Console)))
			return false;
		if (m_Lens)
		{
			// The rack camera has the look input while the character stays put.
			if (m_Lens.ReadLook(actions, dt) != vector.Zero && m_Face)
				m_Face.ResumeLook();
			actions.SetActionValue("FreelookRight", 0);
			actions.SetActionValue("FreelookLeft", 0);
			actions.SetActionValue("FreelookDown", 0);
			actions.SetActionValue("FreelookUp", 0);
			actions.SetActionValue("FreelookGamepadRight", 0);
			actions.SetActionValue("FreelookGamepadLeft", 0);
			actions.SetActionValue("FreelookGamepadDown", 0);
			actions.SetActionValue("FreelookGamepadUp", 0);
			actions.SetActionValue("CharacterTurnRight", 0);
			actions.SetActionValue("CharacterTurnUp", 0);
		}
		if (m_Pose)
		{
			InputManager input = GetGame().GetInputManager();
			input.ActivateAction("GRAY_SystemModifier");
			float wheel = actions.GetActionValue("MouseWheel");
			if (!wheel)
				wheel = input.GetActionValue("MouseWheel");
			if (wheel)
			{
				actions.SetActionValue("WeaponOpticsZoomIn", 0);
				actions.SetActionValue("WeaponOpticsZoomOut", 0);
				actions.SetActionValue("CharacterSpeedAnalog", 0);
				if (input.GetActionValue("GRAY_SystemModifier") > 0.5)
				{
					actions.SetActionValue("MouseWheel", 0);
					m_iScroll = 1;
					if (wheel > 0)
						m_iScroll = -1;
					return true;
				}
			}
		}
		if (m_Fixed && (!m_Lens || m_Lens.Settled()))
			m_Fixed.ReadPointer(actions);
		if (m_Face && (!m_Lens || m_Lens.Settled()))
			m_Face.ReadPointer(actions);
		return true;
	}

	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		if (m_bClose)
			return;
		if ((!m_Console && !m_Fixed) || !m_Model || !m_Operator || !m_Frame || !m_Controls || (m_Pose && !m_Pose.Active()) || (m_Lens && ((!m_Mount && !m_Fixed && !m_bGround) || !m_Lens.Active())) || GetGame().GetMenuManager().GetTopMenu())
		{
			Exit();
			return;
		}
		m_fNextCheck -= timeSlice;
		if (m_fNextCheck <= 0)
		{
			IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(m_Operator);
			if (!ValidOperator() || (vehicle && vehicle != m_Frame) || (!vehicle && m_Frame != m_Operator))
			{
				Exit();
				return;
			}
			m_fNextCheck = 0.1;
		}
		InputManager input = GetGame().GetInputManager();
		input.ActivateAction("GRAY_ASIPInspect");
		bool held = input.GetActionTriggered("GRAY_ASIPInspect");
		if (m_bReady && held)
		{
			Back();
			return;
		}
		if (!held)
			m_bReady = true;
		if (m_Lens)
		{
			m_Lens.Update(timeSlice);
			if (m_Lens.Returned())
			{
				Exit();
				return;
			}
			if (m_Lens.Returning())
				return;
		}
		if (m_iScroll)
		{
			int direction = m_iScroll;
			m_iScroll = 0;
			Cycle(direction);
			if (m_bClose)
				return;
		}
		if (m_Fixed)
		{
			m_Fixed.RefreshPlate();
			m_Fixed.Update(timeSlice, (!m_Lens || m_Lens.Settled()) && !GRAY_FixedPanel.WheelOpen());
			return;
		}
		if (m_bGround)
			m_Face.Refresh(timeSlice, m_Console.Whip());
		else
		{
			if (m_Aerial && m_Console.Bent() != m_bCurved)
				FitAntenna(false);
			m_Face.Refresh(timeSlice, m_Aerial);
		}
		if (m_LCD)
			m_LCD.Paint(m_Console);
	}

	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (m_bClose || !m_Frame || !m_Model)
			return;
		if (m_Lens && !m_Lens.Settled())
			return;
		if (m_Pose)
			m_Pose.Place(m_Mount, m_Audio);
		else if (!m_Lens)
			Place(false);
		if (m_Fixed)
		{
			m_Fixed.PostFrame(timeSlice, vector.Zero);
			return;
		}
		if (!m_Face || !m_Console)
			return;
		m_Face.PostFrame(timeSlice, vector.Zero);
	}

	void Back()
	{
		if (!m_Lens || !m_Lens.Active())
		{
			Exit();
			return;
		}
		if (!m_Lens.Returning())
		{
			m_Lens.Back();
			if (m_Fixed)
				m_Fixed.Close();
			if (m_Console)
				m_Console.EndHold();
			if (m_Face)
				m_Face.Finish();
		}
	}


	void Exit()
	{
		if (m_bClose)
			return;
		m_bClose = true;
		if (m_Fixed)
			m_Fixed.EndLean();
		m_Fixed = null;
		ClearEventMask(EntityEvent.FRAME | EntityEvent.POSTFRAME);
		if (s_Active == this)
			s_Active = null;
		if (m_bOwnLook && m_Controls && m_Controls.IsFreeLookForced())
			m_Controls.SetForcedFreeLook(false);
		m_bOwnLook = false;
		if (m_Console)
			m_Console.EndHold();
		if (m_Face && (!m_Lens || !m_Lens.Returning()))
			m_Face.Finish();
		m_Face = null;
		if (m_LCD)
			m_LCD.Close(m_Model);
		m_LCD = null;
		if (m_Aerial)
			delete m_Aerial;
		if (m_HighAerial)
			delete m_HighAerial;
		if (m_Lens)
		{
			m_Lens.Close();
			m_Lens = null;
		}
		else
		{
			if (m_Pose)
				m_Pose.Close();
			m_Pose = null;
			if (m_Audio)
				delete m_Audio;
			if (m_Mount)
				delete m_Mount;
			if (m_Model)
				delete m_Model;
		}
		m_Physical = null;
		m_Model = null;
		m_Mount = null;
		m_Audio = null;
		m_Console = null;
		m_Operator = null;
		GetGame().GetCallqueue().Call(Dispose);
	}

	protected void Dispose()
	{
		delete this;
	}
}

//! The view has no gadget entity in the player's hands. Only intercept the
//! pointer while it is open. Keep movement, driving, radio and look contexts.
modded class SCR_CharacterControllerComponent
{
	protected bool m_bASIPLeft;
	protected bool m_bASIPRight;
	protected bool m_bASIPInspect;

	// The base action is HoldOnce on R / gamepad Y. Preserve native inspection
	// for held gear outside the rack or the selected ground action.
	protected bool GRAY_FocusASIP(IEntity owner)
	{
		GRAY_ASIPView current = GRAY_ASIPView.Current();
		if (current)
		{
			current.Back();
			return true;
		}
		if (GetInspect() || GetGame().GetMenuManager().GetTopMenu())
			return false;

		IEntity car = CompartmentAccessComponent.GetVehicleIn(owner);
		if (car)
		{
			if (IsGadgetInHands() || GRAY_FixedPanel.WheelOpen())
				return false;
			return GRAY_ASIPView.Systems(car);
		}

		SCR_InteractionHandlerComponent handler = SCR_InteractionHandlerComponent.Cast(GetGame().GetPlayerController().FindComponent(SCR_InteractionHandlerComponent));
		if (handler)
		{
			BaseUserAction selected = handler.GetSelectedAction();
			GRAY_ASIPRackAction rack = GRAY_ASIPRackAction.Cast(selected);
			if (rack)
				return rack.Focus(owner);
			GRAY_ASIPInspectAction loose = GRAY_ASIPInspectAction.Cast(selected);
			if (loose)
				return loose.Focus(owner);
		}
		return false;
	}

	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		GRAY_ASIPView view = GRAY_ASIPView.Current();
		if (player && am && owner == SCR_PlayerController.GetLocalControlledEntity())
		{
			InputManager input = GetGame().GetInputManager();
			SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(owner);
			if (view || (body && body.IsInVehicle()))
				input.ActivateAction("CharacterInspect");
			bool inspect = am.GetActionTriggered("CharacterInspect") || input.GetActionTriggered("CharacterInspect");
			if (inspect && !m_bASIPInspect && GRAY_FocusASIP(owner))
			{
				am.SetActionValue("CharacterInspect", 0);
				view = GRAY_ASIPView.Current();
			}
			m_bASIPInspect = inspect;
		}
		if (player && am && (view || m_bASIPLeft || m_bASIPRight) && owner == SCR_PlayerController.GetLocalControlledEntity())
		{
			bool active = view && view.Prepare(owner, am, dt);
			if (active || m_bASIPLeft || m_bASIPRight)
				am.SetActionValue("CharacterWeaponRaised", 0);
			if (active || m_bASIPLeft)
			{
				am.SetActionValue("CharacterFire", 0);
				am.SetActionValue("CharacterFireStatic", 0);
				am.SetActionValue("TurretFire", 0);
				am.SetActionValue("CharacterThrowGrenade", 0);
				m_bASIPLeft = am.GetActionTriggered("MouseLeft");
			}
			if (active || m_bASIPRight)
			{
				am.SetActionValue("CharacterWeaponADS", 0);
				am.SetActionValue("CharacterWeaponADSHold", 0);
				m_bASIPRight = am.GetActionTriggered("MouseRight");
			}
			if (active)
			{
				am.SetActionValue("CharacterInspect", 0);
				am.SetActionValue("CharacterMelee", 0);
				am.SetActionValue("CharacterWeaponBipod", 0);
			}
		}
		super.OnPrepareControls(owner, am, dt, player);
	}
}

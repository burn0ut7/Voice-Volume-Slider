[EntityEditorProps(category: "Voice Slider/Radio", description: "Interactive handheld radio")]
class GRAY_HandheldRadioComponentClass : SCR_RadioComponentClass
{
}

class GRAY_HandheldRadioComponent : SCR_RadioComponent
{
	GRAY_AudioTarget m_GRAYJackTarget;


	protected ref GRAY_RadioSurface m_Display;
	protected SCR_GadgetManagerComponent m_CancelOwner;
	[Attribute("180 0 0", UIWidgets.Coords, "Orientation in the stock left-hand slot", category: "Grip")]
	protected vector m_vGripAngles;
	[Attribute("0 0.05 0", UIWidgets.Coords, "Translation in the hand slot, metres", category: "Grip")]
	protected vector m_vGripOffset;
	[Attribute("0 -0.015 0.202", UIWidgets.Coords, "Raised keypad position in eye space, metres", category: "Grip")]
	protected vector m_vKeypad;
	[Attribute("0.169", UIWidgets.EditBox, "Keypad pivot above grip, metres", category: "Grip")]
	protected float m_fPivot;
	protected InventoryStorageSlot m_Grip;
	protected ref GRAY_RadioPose m_Pose;
	protected ref GRAY_RadioPanel m_Panel;
	protected GRAY_RadioSocketComponent m_Socket;
	protected int m_iPath = -1;
	protected bool m_bMonitor;
	protected ref GRAY_PanelLink m_Link;
	protected bool m_bViewing;
	protected bool m_bPanelFrame;
	protected bool m_bRaised;
	protected float m_fViewUntil;
	protected float m_fViewTick;
	protected vector m_ViewTurn;
	protected vector m_ViewGoal;
	protected int m_iViewKey = -1;
	protected int m_iViewDirection = 1;

	//------------------------------------------------------------------------------------------------
	// The manager may also return a hidden gadget. Only an equipped handset
	// with explicit melee properties can substitute for the current weapon.
	static SCR_MeleeWeaponProperties HeldMelee(IEntity body)
	{
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(body);
		if (!gadgets)
			return null;

		GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.Cast(gadgets.GetHeldGadgetComponent());
		if (!radio || radio.GetMode() != EGadgetMode.IN_HAND || radio.m_CharacterOwner != body)
			return null;

		return SCR_MeleeWeaponProperties.Cast(radio.GetOwner().FindComponent(SCR_MeleeWeaponProperties));
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_HandheldRadioComponent FromDial(BaseTransceiver dial)
	{
		if (!dial || !dial.GetRadio() || !dial.GetRadio().GetOwner())
			return null;
		return GRAY_HandheldRadioComponent.Cast(dial.GetRadio().GetOwner().FindComponent(GRAY_HandheldRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	int AudioPath()
	{
		return m_iPath;
	}

	//------------------------------------------------------------------------------------------------
	void SetAudioPath(int path)
	{
		m_iPath = path;
	}

	//------------------------------------------------------------------------------------------------
	int SquelchLevel()
	{
		return 3;
	}

	//------------------------------------------------------------------------------------------------
	bool Monitor()
	{
		return m_bMonitor;
	}

	//------------------------------------------------------------------------------------------------
	void ToggleMonitor()
	{
		m_bMonitor = !m_bMonitor;
	}

	//------------------------------------------------------------------------------------------------
	// A local inhibit is independent of RF power, monitor and the selected preset.
	bool ReceptionBlocked()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	float SquelchOffset()
	{
		// Level 3 is the normal FM setting. This control changes only the gate.
		return (SquelchLevel() - 3) * 2;
	}

	//------------------------------------------------------------------------------------------------
	override protected void SetKnobAnim(int signal, float targetAngle, float speed, bool clumpAnim)
	{
		// The panel animates the physical shaft, so the stock signal driver must stay idle.
	}

	//------------------------------------------------------------------------------------------------
	int TransmitTimeout()
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	void TellTimeout()
	{
	}

	//------------------------------------------------------------------------------------------------
	bool UsesPhysicalSocket()
	{
		return m_Socket != null;
	}

	//------------------------------------------------------------------------------------------------
	bool PreparePanelInput(IEntity body, ActionManager actions)
	{
		if (!m_Panel || m_bViewing || m_CharacterOwner != body || GetMode() != EGadgetMode.IN_HAND || PanelBlocked())
			return false;

		m_Panel.ReadPointer(actions);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool OwnsPanelClick()
	{
		return m_CancelOwner != null;
	}

	//------------------------------------------------------------------------------------------------
	bool PrepareTransmit()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_RadioSurface CreateDisplay()
	{
		return new GRAY_RadioSurface();
	}

	//------------------------------------------------------------------------------------------------
	protected void StartDisplay()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void StopDisplay()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected bool PanelBlocked()
	{
		return GetGame().GetMenuManager().GetTopMenu() != null;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateDisplay(float dt, bool inspecting)
	{
	}

	// Physical linkages run for the holder and nearby viewers, independent of panel input.
	protected void UpdateMechanism(float dt)
	{
	}


	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Socket = GRAY_RadioSocketComponent.Cast(owner.FindComponent(GRAY_RadioSocketComponent));
	}

	//------------------------------------------------------------------------------------------------
	InventoryStorageManagerComponent HeldBy(SCR_PlayerController pc)
	{
		if (!pc || !m_CharacterOwner || pc.GetControlledEntity() != m_CharacterOwner || GetMode() != EGadgetMode.IN_HAND)
			return null;
		CharacterControllerComponent controller = m_CharacterOwner.GetCharacterController();
		if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE || controller.IsUnconscious() || GRAY_SpectatorVoice.Active(m_CharacterOwner))
			return null;
		if (!m_BaseRadioComp || m_BaseRadioComp.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return null;

		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(m_CharacterOwner.FindComponent(InventoryStorageManagerComponent));
		if (!inventory || !inventory.Contains(GetOwner()))
			return null;
		return inventory;
	}

	//------------------------------------------------------------------------------------------------
	protected void Request(int command, int index = 0, int value = 0, string label = "")
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GRAY_Operate(this, command, index, value, label);
	}

	//------------------------------------------------------------------------------------------------
	bool ApplyCommand(SCR_PlayerController pc, int command, int index, int value, string label)
	{
		return m_Socket && m_Socket.Begin(pc, command);
	}

	//------------------------------------------------------------------------------------------------
	void CommandFailed(int command)
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void OperateSocket(bool shortWhip)
	{
		if (!m_Socket || m_Socket.Busy())
			return;
		if (m_Socket.Part())
			Request(GRAY_EPanelCommand.UNSCREW);
		else if (shortWhip)
			Request(GRAY_EPanelCommand.ATTACH_SHORT);
		else
			Request(GRAY_EPanelCommand.ATTACH);
	}

	//------------------------------------------------------------------------------------------------
	IEntity GPS()
	{
		if (m_Socket)
			return m_Socket.Part(1);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	int GPSMotion()
	{
		if (m_Socket)
			return m_Socket.Motion(1);
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void RequestGPS()
	{
		if (!m_Socket || m_Socket.Busy())
			return;
		if (GPS())
			Request(GRAY_EPanelCommand.DETACH_GPS);
		else
			Request(GRAY_EPanelCommand.ATTACH_GPS);
	}

	//------------------------------------------------------------------------------------------------
	void RefreshHardware(int mw = 0)
	{
		if (!Replication.IsServer() || !m_Socket || !m_BaseRadioComp || !m_BaseRadioComp.TransceiversCount())
			return;

		int model;
		int fit = GRAY_Fit(m_BaseRadioComp.GetTransceiver(0), model);
		if (mw <= 0)
			mw = GRAY_RadioKit.Power(fit, model);
		int next = GRAY_RadioKit.Pack(mw, m_Socket.Aerial());
		if (fit == next)
			return;
		m_iGRAYSelected = next;
		if (GRAY_ActiveSpeaker)
			GRAY_ActiveSpeaker.ReadHardware();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	override bool GRAY_Cycle(BaseTransceiver dial, bool changePower)
	{
		// There is no virtual spare list on equipment with a physical socket.
		if (m_Socket)
			return false;
		return super.GRAY_Cycle(dial, changePower);
	}


	//------------------------------------------------------------------------------------------------
	GRAY_PanelLink PanelLink()
	{
		return m_Link;
	}

	//------------------------------------------------------------------------------------------------
	string PanelSnapshot()
	{
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	bool ValidPanel(string data)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	bool PanelKeyValid(int key)
	{
		return key == -1;
	}

	//------------------------------------------------------------------------------------------------
	int PanelSelector()
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	void RestorePanel(string data, bool viewing)
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowSelector(int selector)
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildPanel(GRAY_RadioPanel panel)
	{
	}

	//------------------------------------------------------------------------------------------------
	vector SecondaryView()
	{
		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	int PanelView(vector turn)
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	void FocusScreen(int id, vector uv, out vector minimum, out vector maximum)
	{
		minimum = vector.Zero;
		maximum = "1 1 0";
	}

	//------------------------------------------------------------------------------------------------
	void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
	}


	//------------------------------------------------------------------------------------------------
	override protected void UpdateKnobState()
	{
		// These radios use physical preset positions, independent of tuning resolution.
	}

	//------------------------------------------------------------------------------------------------
	override void ModeSwitch(EGadgetMode mode, IEntity charOwner)
	{
		if (m_Panel)
		{
			ReleaseDisplay(GetOwner());
			DeactivateGadgetUpdate();
		}
		super.ModeSwitch(mode, charOwner);
		if (mode != EGadgetMode.IN_HAND)
			return;

		InventoryItemComponent item = InventoryItemComponent.Cast(GetOwner().FindComponent(InventoryItemComponent));
		if (!item)
			return;
		m_Grip = item.GetParentSlot();
		if (m_Grip)
		{
			vector grip[4];
			Math3D.AnglesToMatrix(m_vGripAngles, grip);
			grip[3] = m_vGripOffset;
			m_Grip.SetAdditiveTransformLS(grip);
		}

		if (!charOwner || charOwner != SCR_PlayerController.GetLocalControlledEntity())
			return;

		OpenPanel(charOwner, false);
		ActivateGadgetUpdate();
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_RadioPose CreateHandPose(IEntity body)
	{
		return new GRAY_RadioPose(body);
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_RadioPanel CreatePanel(GRAY_PanelTarget target)
	{
		return new GRAY_RadioPanel(target);
	}

	//------------------------------------------------------------------------------------------------
	protected void OpenPanel(IEntity charOwner, bool viewing)
	{
		m_bViewing = viewing;
		m_Panel = CreatePanel(new GRAY_HandheldTarget(GetOwner()));
		BuildPanel(m_Panel);
		if (!viewing)
			GRAY_AudioTarget.Install(this, m_Panel);
		m_Pose = CreateHandPose(charOwner);
		m_Pose.Configure(m_vGripAngles, m_vGripOffset, m_vKeypad, m_fPivot);
		m_Display = CreateDisplay();
		if (m_Display)
			m_Display.Open(GetOwner());
		StartDisplay();
	}

	//------------------------------------------------------------------------------------------------
	// A bystander gets a display and physical motion only. No input polling or VON bindings.
	bool Swing()
	{
		if (!m_Pose || !m_Link || m_bViewing || PanelBlocked())
			return false;
		m_Pose.Swing();
		m_Link.Swing();
		return true;
	}

	void ViewPanel(IEntity body, int bits, vector aim, string data)
	{
		if (!m_Link || !body || body != m_CharacterOwner || GetMode() != EGadgetMode.IN_HAND || (m_Panel && !m_bViewing))
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (!m_Panel)
		{
			if (data.IsEmpty() || !GetGame().GetWorkspace() || !body.GetAnimation())
				return;
			OpenPanel(body, true);
			m_fViewTick = now;
			GetGame().GetCallqueue().CallLater(AnimateViewer, 20, true);
		}

		m_fViewUntil = now + 1750;
		m_bRaised = (bits & GRAY_PanelMotion.RAISED) != 0;
		m_ViewGoal = GRAY_PanelMotion.Turn(bits);
		m_Pose.SetRemote(aim);
		if (bits & GRAY_PanelMotion.SWING)
			m_Pose.Swing();
		int key = GRAY_PanelMotion.Key(bits);
		int direction = 1;
		if (bits & GRAY_PanelMotion.REVERSE)
			direction = -1;
		if (key != m_iViewKey || direction != m_iViewDirection)
		{
			m_Panel.ShowKey(m_iViewKey, false);
			m_Panel.ShowKey(key, true, direction);
			m_iViewDirection = direction;
			m_iViewKey = key;
		}
		ShowSelector((bits >> 22) & 15);
		if (!data.IsEmpty())
			RestorePanel(data, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void AnimateViewer()
	{
		if (!m_bViewing)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		IEntity viewer = SCR_PlayerController.GetLocalControlledEntity();
		if (!m_Panel || !m_Pose || now > m_fViewUntil || GetMode() != EGadgetMode.IN_HAND || !GRAY_PanelLink.Nearby(viewer, m_CharacterOwner))
		{
			ReleaseDisplay(GetOwner());
			return;
		}
		float dt = Math.Clamp((now - m_fViewTick) * 0.001, 0.001, 0.1);
		m_fViewTick = now;
		m_ViewTurn = vector.Lerp(m_ViewTurn, m_ViewGoal, 1 - Math.Pow(0.5, dt / 0.05));
		UpdateMechanism(dt);
		m_Panel.Animate(dt);
		m_Pose.Update(dt, m_bRaised, m_ViewTurn, m_Grip);
	}

	//------------------------------------------------------------------------------------------------
	override protected void ModeClear(EGadgetMode mode)
	{
		if (mode == EGadgetMode.IN_HAND)
		{
			if (m_Socket)
				m_Socket.CancelRemoval();
			if (m_Grip && m_Grip.GetAttachedEntity() == GetOwner())
			{
				vector grip[4];
				Math3D.MatrixIdentity4(grip);
				m_Grip.SetAdditiveTransformLS(grip);
			}
			m_Grip = null;
			ReleaseDisplay(GetOwner());
			DeactivateGadgetUpdate();
		}
		super.ModeClear(mode);
	}

	//------------------------------------------------------------------------------------------------
	// Stock GadgetCancel is also a left click. Borrow only that binding while the mouse is
	// on our raised panel. Restore only a listener that we successfully removed, on its owner.
	protected void CaptureClick(bool active)
	{
		if (!GetGame() || (!m_CancelOwner && !active))
			return;
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;
		if (active)
		{
			if (m_CancelOwner || !m_CharacterOwner || !input.IsUsingMouseAndKeyboard())
				return;
			SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(m_CharacterOwner);
			if (gadgets && input.RemoveActionListener("GadgetCancel", EActionTrigger.DOWN, gadgets.RemoveHeldGadget))
				m_CancelOwner = gadgets;
			return;
		}
		if (m_CancelOwner.GetOwner() == SCR_PlayerController.GetLocalControlledEntity())
			input.AddActionListener("GadgetCancel", EActionTrigger.DOWN, m_CancelOwner.RemoveHeldGadget);
		m_CancelOwner = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void PanelFrame(IEntity owner, bool active)
	{
		if (active == m_bPanelFrame)
			return;

		m_bPanelFrame = active;
		if (active)
			SetEventMask(owner, EntityEvent.POSTFRAME);
		else
			ClearEventMask(owner, EntityEvent.POSTFRAME);
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (m_bPanelFrame && m_Panel && !m_bViewing && m_CharacterOwner == SCR_PlayerController.GetLocalControlledEntity())
			m_Panel.PostFrame(timeSlice, m_Pose.EyeToGrip());
	}

	//------------------------------------------------------------------------------------------------
	protected void ReleaseDisplay(IEntity owner)
	{
		PanelFrame(owner, false);
		CaptureClick(false);
		if (m_Link)
			m_Link.Reset();
		if (m_bViewing)
		{
			GetGame().GetCallqueue().Remove(AnimateViewer);
			m_iViewKey = -1;
			m_ViewTurn = vector.Zero;
			m_ViewGoal = vector.Zero;
			if (m_Pose && m_Grip && m_Grip.GetAttachedEntity() == owner)
				m_Pose.RestGrip(m_Grip);
		}
		if (m_Panel)
		{
			m_Panel.Close();
			m_Panel.ResetMotion();
			StopDisplay();
		}
		m_bViewing = false;
		m_Panel = null;
		if (m_Pose)
			m_Pose.Clear();
		m_Pose = null;
		if (m_Display)
			m_Display.Close(owner);
		m_Display = null;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		ReleaseDisplay(owner);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	override void Update(float timeSlice)
	{
		if (!m_Pose || m_bViewing)
			return;

		CharacterControllerComponent cc;
		if (m_CharacterOwner && m_CharacterOwner == SCR_PlayerController.GetLocalControlledEntity())
			cc = m_CharacterOwner.GetCharacterController();
		if (!cc || GetMode() != EGadgetMode.IN_HAND || cc.GetLifeState() != ECharacterLifeState.ALIVE)
		{
			ReleaseDisplay(GetOwner());
			DeactivateGadgetUpdate();
			return;
		}

		bool raised = !cc.IsUnconscious() && cc.GetInspect() && cc.GetInspectEntity() == GetOwner() && !PanelBlocked();
		UpdateDisplay(timeSlice, raised);
		UpdateMechanism(timeSlice);
		m_Panel.Update(timeSlice, raised);
		PanelFrame(GetOwner(), m_Panel.PointerActive());
		CaptureClick(m_Panel.PointerActive() && GetGame().GetInputManager().IsUsingMouseAndKeyboard());
		m_Pose.Update(timeSlice, raised, m_Panel.Rotation(), m_Grip);
		if (m_Link)
			m_Link.Update(raised, m_Panel.Rotation(), m_Pose.Bearing());
	}
}

//! Only the native GADGET_UNEQUIP hint uses this condition.
[BaseContainerProps()]
class GRAY_UnequipHintCondition : SCR_AvailableActionCondition
{
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.Cast(data.GetHeldGadgetComponent());
		return !radio || !radio.OwnsPanelClick();
	}
}

// The gadget update runs too late to keep native weapon controls from consuming a
// panel click. Filter only the local inspected handset, before the character acts.
modded class SCR_CharacterControllerComponent
{
	protected bool m_bGRAYPanelLeft;
	protected bool m_bGRAYPanelRight;

	//------------------------------------------------------------------------------------------------
	protected float m_fGRAYNextSwing;
	protected float m_fGRAYNextImpact;
	protected bool m_bGRAYMeleeDown;

	bool GRAY_CanSwing()
	{
		return m_MeleeComponent && !GetInspect() && !IsFalling() && GetStance() != ECharacterStance.PRONE
			&& GetLifeState() == ECharacterLifeState.ALIVE && !IsUnconscious() && !IsMeleeAttack()
			&& !GetCharacter().IsInVehicle() && !GRAY_SpectatorVoice.Active(GetOwner());
	}

	// The native melee command stows a left-hand gadget before impact.
	// Consume only the held radio's action and drive its separate arm pose.
	void GRAY_RadioInput(bool down)
	{
		bool pressed = down && !m_bGRAYMeleeDown;
		m_bGRAYMeleeDown = down;
		if (!pressed || !GRAY_CanSwing() || GetGame().GetMenuManager().GetTopMenu())
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYNextSwing)
			return;
		SCR_MeleeWeaponProperties props = GRAY_HandheldRadioComponent.HeldMelee(GetOwner());
		if (!props)
			return;
		GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.Cast(props.GetOwner().FindComponent(GRAY_HandheldRadioComponent));
		if (radio && radio.Swing())
			m_fGRAYNextSwing = now + 800;
	}

	bool GRAY_RequestImpact(GRAY_HandheldRadioComponent radio, SCR_PlayerController sender)
	{
		if (!Replication.IsServer() || !GRAY_CanSwing())
			return false;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYNextImpact)
			return false;
		m_fGRAYNextImpact = now + 800;
		GetGame().GetCallqueue().CallLater(GRAY_RadioImpact, 315, false, radio, sender);
		return true;
	}

	protected void GRAY_RadioImpact(GRAY_HandheldRadioComponent radio, SCR_PlayerController sender)
	{
		if (!Replication.IsServer() || !radio || !sender || sender.GetControlledEntity() != GetOwner() || !radio.HeldBy(sender) || !GRAY_CanSwing())
			return;
		// HeldBy above verifies the same equipped item and inventory on the server.
		// A remote player's local gadget selection need not be available here.
		SCR_MeleeWeaponProperties props = SCR_MeleeWeaponProperties.Cast(radio.GetOwner().FindComponent(SCR_MeleeWeaponProperties));
		if (props)
			m_MeleeComponent.GRAY_Strike(props);
	}

	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		if (player && am && owner == SCR_PlayerController.GetLocalControlledEntity())
		{
			if (IsGadgetInHands() && GRAY_HandheldRadioComponent.HeldMelee(owner))
			{
				GRAY_RadioInput(am.GetActionTriggered("CharacterMelee") || am.GetActionTriggered("MouseMiddle"));
				am.SetActionValue("CharacterMelee", 0);
			}
			else
				m_bGRAYMeleeDown = false;
		}
		if (player && am && (GetInspect() || m_bGRAYPanelLeft || m_bGRAYPanelRight || GRAY_FixedPanel.Nearby()) && owner == SCR_PlayerController.GetLocalControlledEntity())
			GRAY_PrepareHandset(owner, am, dt);

		super.OnPrepareControls(owner, am, dt, player);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_PrepareHandset(IEntity owner, ActionManager am, float dt)
	{
		bool inspecting;
		IEntity item = GetInspectEntity();
		if (GetInspect() && item && !IsUnconscious())
		{
			GRAY_HandheldRadioComponent radio = GRAY_HandheldRadioComponent.Cast(item.FindComponent(GRAY_HandheldRadioComponent));
			inspecting = radio && radio.PreparePanelInput(owner, am);
		}

		if (GRAY_FixedPanel.Nearby())
		{
			bool ready = !GetInspect() && !IsUnconscious() && !IsGadgetInHands();
			if (GRAY_FixedPanel.Prepare(owner, am, dt, ready))
				inspecting = true;
		}

		// Finish a click that began on the handset even if R is released first.
		// Include the release frame because ADS can trigger on button-up.
		if (inspecting || m_bGRAYPanelLeft || m_bGRAYPanelRight)
			am.SetActionValue("CharacterWeaponRaised", 0);
		if (inspecting || m_bGRAYPanelLeft)
		{
			am.SetActionValue("CharacterFire", 0);
			am.SetActionValue("CharacterFireStatic", 0);
			am.SetActionValue("TurretFire", 0);
			am.SetActionValue("CharacterThrowGrenade", 0);
			m_bGRAYPanelLeft = am.GetActionTriggered("MouseLeft");
		}
		if (inspecting || m_bGRAYPanelRight)
		{
			am.SetActionValue("CharacterWeaponADS", 0);
			am.SetActionValue("CharacterWeaponADSHold", 0);
			am.SetActionValue("TurretADS", 0);
			am.SetActionValue("TurretADSHold", 0);
			m_bGRAYPanelRight = am.GetActionTriggered("MouseRight");
		}
		if (inspecting)
		{
			am.SetActionValue("CharacterMelee", 0);
			am.SetActionValue("CharacterWeaponBipod", 0);
		}
	}
}

// Retain the engine's authority check and damage handling for the handset.
modded class SCR_MeleeComponent
{
	void GRAY_Strike(notnull SCR_MeleeWeaponProperties props)
	{
		if (!Replication.IsServer() || m_bAttackAlreadyExecuted || !m_MeleeHitData)
			return;
		m_MeleeHitData.m_Weapon = props.GetOwner();
		m_MeleeHitData.m_fDamage = props.GetWeaponDamage();
		m_MeleeHitData.m_Bayonet = null;
		m_fWeaponMeleeRange = props.GetWeaponRange();
		m_fWeaponMeleeAccuracy = props.GetWeaponMeleeAccuracy();
		m_bGRAYBatterySweep = true;
		ProcessMeleeAttack();
		m_bGRAYBatterySweep = false;
	}

	protected bool m_bGRAYBatterySweep;

	// The weapon sweep goes straight from the eye. Trace the battery along
	// the reach and downswing, stopping at the first surface on either leg.
	override protected bool CheckCollisionsSimple(out SCR_MeleeHitDataClass pHitData)
	{
		if (!m_bGRAYBatterySweep)
			return super.CheckCollisionsSimple(pHitData);

		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!body)
			return false;

		vector eye = body.EyePosition();
		vector forward = GetAimingVector(body) * m_fWeaponMeleeRange;
		vector crest = eye + forward * 0.49 + "0 0.32 0";
		vector end = eye + forward * 0.98 - "0 0.17 0";
		array<IEntity> excluded = {body, pHitData.m_Weapon};
		TraceSphere sweep = new TraceSphere();
		sweep.LayerMask = EPhysicsLayerDefs.Projectile;
		sweep.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		sweep.ExcludeArray = excluded;
		sweep.Radius = Math.Min(0.115, m_fWeaponMeleeAccuracy);
		sweep.Start = eye;
		sweep.End = crest;
		float fraction = body.GetWorld().TraceMove(sweep, TraceFilter);
		if (fraction >= 1)
		{
			sweep.Start = crest;
			sweep.End = end;
			fraction = body.GetWorld().TraceMove(sweep, TraceFilter);
		}
		if (fraction >= 1 || !sweep.TraceEnt)
			return false;

		pHitData.m_Entity = sweep.TraceEnt;
		pHitData.m_iColliderIndex = sweep.ColliderIndex;
		pHitData.m_vHitPosition = vector.Lerp(sweep.Start, sweep.End, fraction);
		pHitData.m_vHitDirection = (sweep.End - sweep.Start).Normalized();
		pHitData.m_vHitNormal = sweep.TraceNorm;
		pHitData.m_SurfaceProps = sweep.SurfaceProps;
		pHitData.m_iNodeIndex = sweep.NodeIndex;
		return true;
	}
}

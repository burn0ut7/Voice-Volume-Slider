//! A glass drag owns relative motion from press through release. The stock inspection
//! continues to handle looking around whenever the player is not touching this phone.
class GRAY_MWPanel : GRAY_RadioPanel
{
	protected GRAY_MilkyWayScreen m_Display;
	protected GRAY_MWSession m_OS;
	protected bool m_bWaitKeys;
	protected vector m_vMotion;
	protected vector m_vContact;
	protected vector m_vSight;
	protected vector m_vRight;
	protected vector m_vDown;
	protected vector m_vNav;
	protected bool m_bNav;
	protected vector m_vRollInput;
	protected bool m_bRolling;
	protected bool m_bHandle;
	protected bool m_bChord;
	protected bool m_bCtrlDown;
	protected bool m_bHomePending;
	protected bool m_bHandleTap;
	protected bool m_bRollMoved;
	protected float m_fHeld;
	protected float m_fTravel;

	//------------------------------------------------------------------------------------------------
	void SetGlass(GRAY_MilkyWayScreen display, GRAY_MWSession session)
	{
		m_Display = display;
		m_OS = session;
		if (display)
			display.BindKeyboard(session.m_Keyboard);
	}

	//------------------------------------------------------------------------------------------------
	override void Close()
	{
		if (m_OS)
			m_OS.m_Keyboard.Close();
		m_bWaitKeys = false;
		super.Close();
		// Reset both axes together. Keep the running app and its draft.
		if (m_OS && (m_OS.m_Orientation.Roll != 0 || m_OS.m_Orientation.Moving()))
		{
			m_OS.m_Orientation = new GRAY_MWOrientation();
			m_OS.Reflow();
		}
		m_vMotion = vector.Zero;
		m_bNav = false;
		m_vRollInput = vector.Zero;
		m_bRolling = false;
		m_bHandle = false;
		m_bChord = false;
		m_bCtrlDown = false;
		m_bHomePending = false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnGlass(GRAY_PanelControl part)
	{
		return part && part.Kind == GRAY_EPanelPart.SCREEN && part.Visible && part.Enabled;
	}

	//------------------------------------------------------------------------------------------------
	protected bool ControlHeld(InputManager input)
	{
		return input.GetActionTriggered("GRAY_PanelAlt") || input.GetActionTriggered("GRAY_MWRightCtrl");
	}

	//------------------------------------------------------------------------------------------------
	// Left Ctrl is the shared panel's Alt shortcut. Resolve a standalone
	// tap at release so even a slow Ctrl-first chord cannot leave the app.
	override protected int Buttons(InputManager input)
	{
		int buttons = super.Buttons(input);
		if (!input.IsUsingMouseAndKeyboard())
		{
			m_bCtrlDown = false;
			m_bHomePending = false;
			m_bWaitKeys = false;
			return buttons;
		}

		// Return, Backspace, V, arrows and Ctrl belong to the editor. Wait for
		// release after confirmation so held keys cannot operate the next page.
		bool typing = m_OS && m_OS.m_Keyboard.Active();
		if (m_bWaitKeys || typing)
		{
			m_bCtrlDown = false;
			m_bHomePending = false;
			m_bWaitKeys = typing || (buttons & ~3) != 0 || input.GetActionTriggered("GRAY_PanelPress");
			int mouse = buttons & 2;
			if (input.GetActionTriggered("MouseLeft"))
				mouse |= 1;
			if (input.GetActionTriggered("MouseMiddle"))
				mouse |= 1024;
			return mouse;
		}

		bool ctrl = (buttons & 128) != 0;
		buttons &= ~128;
		bool alone = !buttons && !m_Captured && !m_bRolling && !m_bTurning;
		if (ctrl && !m_bCtrlDown)
			m_bHomePending = alone;
		if (!alone)
			m_bHomePending = false;
		if (!ctrl && m_bCtrlDown && m_bHomePending)
		{
			buttons |= 128;
			m_bHomePending = false;
		}
		m_bCtrlDown = ctrl;
		return buttons;
	}

	//------------------------------------------------------------------------------------------------
	// Inspect owns R. Ctrl + middle is a one-axis roll. Keep that axis
	// until the mouse button comes up, whichever key is released first.
	protected bool RollHeld(InputManager input)
	{
		if (!input || !input.IsUsingMouseAndKeyboard())
		{
			m_bHandle = false;
			m_bChord = false;
			return false;
		}
		bool middle = input.GetActionTriggered("MouseMiddle");
		if (!middle)
			m_bChord = false;
		else if (ControlHeld(input))
			m_bChord = true;
		if (!input.GetActionTriggered("MouseLeft") || input.GetActionTriggered("MouseRight") || middle)
			m_bHandle = false;
		return m_bHandle || m_bChord;
	}

	//------------------------------------------------------------------------------------------------
	protected vector MouseMotion(InputManager input, ActionManager actions)
	{
		float x = input.GetActionValue("GRAY_PanelMouseX");
		float y = input.GetActionValue("GRAY_PanelMouseY");
		if (!x)
			x = actions.GetActionValue("FreelookRight") - actions.GetActionValue("FreelookLeft");
		if (!y)
			y = actions.GetActionValue("FreelookDown") - actions.GetActionValue("FreelookUp");
		return Vector(x, y, 0);
	}

	//------------------------------------------------------------------------------------------------
	override void ReadPointer(ActionManager actions)
	{
		InputManager input = GetGame().GetInputManager();
		if (m_Canvas && m_bReady && !GetGame().GetMenuManager().GetTopMenu() && RollHeld(input))
		{
			m_vRollInput += MouseMotion(input, actions);
			StopLook(actions);
			return;
		}
		super.ReadPointer(actions);
		if (!m_Canvas || !m_bReady || m_bTurning)
			return;
		bool mouse = input.IsUsingMouseAndKeyboard();
		bool typing = mouse && (m_bWaitKeys || (m_OS && m_OS.m_Keyboard.Active()));
		if (input.GetActionTriggered("MouseMiddle") || (!typing && input.GetActionValue("GRAY_PanelFace") >= 0.5))
			return;
		if (!OnGlass(m_Captured))
		{
			// Take the press frame too, before the engine applies the first look delta.
			if (m_Captured || !OnGlass(m_Focus) || (!input.GetActionTriggered("MouseLeft") && !actions.GetActionTriggered("MouseLeft") && (typing || !input.GetActionTriggered("GRAY_PanelPress"))))
				return;
		}

		if (mouse)
			m_vMotion += MouseMotion(input, actions);
		else
		{
			input.ActivateAction("GRAY_PanelStickX");
			input.ActivateAction("GRAY_PanelStickY");
			actions.SetActionValue("FreelookGamepadRight", 0);
			actions.SetActionValue("FreelookGamepadLeft", 0);
			actions.SetActionValue("FreelookGamepadDown", 0);
			actions.SetActionValue("FreelookGamepadUp", 0);
		}
		StopLook(actions);
	}

	//------------------------------------------------------------------------------------------------
	protected void StopLook(ActionManager actions)
	{
		actions.SetActionValue("FreelookRight", 0);
		actions.SetActionValue("FreelookLeft", 0);
		actions.SetActionValue("FreelookDown", 0);
		actions.SetActionValue("FreelookUp", 0);
		actions.SetActionValue("CharacterTurnRight", 0);
		actions.SetActionValue("CharacterTurnUp", 0);
	}

	//------------------------------------------------------------------------------------------------
	bool RollInput(GRAY_MWOrientation orientation, float dt, bool active)
	{
		InputManager input = GetGame().GetInputManager();
		bool open = active && input && !GetGame().GetMenuManager().GetTopMenu();
		if (open)
			input.ActivateContext("GRAY_MilkyWayContext");
		bool ready = open && m_Canvas && m_bReady;
		bool held = ready && RollHeld(input);
		vector motion = m_vRollInput;
		m_vRollInput = vector.Zero;
		if (held && motion == vector.Zero)
			motion = Vector(input.GetActionValue("GRAY_PanelMouseX"), input.GetActionValue("GRAY_PanelMouseY"), 0);

		return RollGesture(orientation, dt, held, motion, ready && !input.GetActionTriggered("MouseRight"));
	}

	//------------------------------------------------------------------------------------------------
	protected bool RollGesture(GRAY_MWOrientation orientation, float dt, bool held, vector motion, bool active)
	{
		if (held)
		{
			if (!m_bRolling)
			{
				Release(true);
				m_bSnapped = false;
				m_bNav = false;
				m_fHeld = 0;
				m_fTravel = 0;
				m_bRollMoved = false;
				m_bHandleTap = m_bHandle;
			}
			m_fHeld += dt;
			m_fTravel += motion.Length();
			// Ignore vertical travel completely for the wrist. A vertical
			// drag on the icon still disqualifies the press as a tap.
			if (motion[0])
			{
				orientation.Drag(Math.Clamp(-motion[0] * 0.42, -75, 75));
				m_bRollMoved = true;
			}
		}
		else if (m_bRolling)
		{
			if (active && m_bHandleTap && m_fTravel < 3 && m_fHeld <= 0.24)
				orientation.Step();
			else if (m_bRollMoved)
				orientation.Settle();
		}
		m_bRolling = held;
		if (orientation.Moving() && m_Captured)
			Release(true);
		return orientation.Advance(dt, held);
	}

	// Follow the requested pose even if another tap arrives mid-animation.
	// Order is upright, camera-left landscape, upright right edge, upright.
	protected void NextGrip()
	{
		vector side = m_Device.SecondaryView();
		if (m_OS.m_Orientation.TargetsLandscape())
		{
			m_OS.m_Orientation.SetLandscape(false);
			m_TargetTurn = side;
		}
		else
		{
			bool atSide = vector.DistanceSq(m_StartTurn, side) < vector.DistanceSq(m_StartTurn, m_PrimaryTurn);
			m_OS.m_Orientation.SetLandscape(!atSide);
			m_TargetTurn = m_PrimaryTurn;
		}
		m_bSnapped = false;
		m_bNav = false;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Rotate(bool held, vector delta, float dt)
	{
		if (m_bRolling)
		{
			super.Rotate(true, vector.Zero, dt);
			m_bDragged = true;
			return;
		}
		if (!held && m_bTurning && !m_bDragged && m_fGestureTime <= 0.23 && m_OS)
		{
			NextGrip();
			m_bDragged = true; // Consume this tap before the two-face radio toggle.
		}
		super.Rotate(held, delta, dt);
	}

	//------------------------------------------------------------------------------------------------
	protected vector GlassPixel(GRAY_PanelControl part, vector uv)
	{
		m_Projection.Use(part.HighlightParent());
		return m_Projection.Point(part.ProjectedCenter() + part.Right * (uv[0] * 2 - 1) + part.Down * (uv[1] * 2 - 1));
	}

	//------------------------------------------------------------------------------------------------
	override protected void Press()
	{
		m_bHandle = false;
		super.Press();
		if (!OnGlass(m_Captured))
			return;

		// Latch the owner once. A map swipe passing over Rotate belongs to
		// the map for its entire lifetime, even after the finger leaves it.
		if (m_Display)
		{
			GRAY_MWTarget first = m_Display.Hit(m_Display.View().Screen(m_LastTouch));
			m_bHandle = first && first.m_eAction == GRAY_EMWAction.ROTATE;
		}

		// Convert motion at the contact point once. There is no moving virtual
		// cursor, and a long stroke cannot run off the edge of the glass.
		m_vSight = m_Cursor;
		m_vContact = m_LastTouch;
		m_vRight = (m_Captured.Coordinates(m_Cursor + "1 0 0") - m_Captured.Coordinates(m_Cursor - "1 0 0")) * 0.5;
		m_vDown = (m_Captured.Coordinates(m_Cursor + "0 1 0") - m_Captured.Coordinates(m_Cursor - "0 1 0")) * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Process(int buttons, vector motion, float wheel, float dt, bool pad = false)
	{
		if (OnGlass(m_Captured))
		{
			if (pad)
			{
				InputManager input = GetGame().GetInputManager();
				vector stick = Vector(input.GetActionValue("GRAY_PanelStickX"), input.GetActionValue("GRAY_PanelStickY"), 0);
				if (stick.LengthSq() > 0.04)
					m_vMotion += stick * (stick.Length() * dt * m_fHeight * 0.68);
			}
		}
		super.Process(buttons, motion, wheel, dt, pad);
		if (!m_Captured)
			m_vMotion = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	protected void ConsumeMotion()
	{
		m_vContact += m_vRight * m_vMotion[0] + m_vDown * m_vMotion[1];
		m_vMotion = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Held(float dt)
	{
		if (!OnGlass(m_Captured))
		{
			super.Held(dt);
			return;
		}
		ConsumeMotion();
		// Preserve subpixel motion. Smooth the sampled deltas, limiting latency on
		// fast swipes to seven display pixels. Never smooth the sight or camera.
		vector pending = m_vContact - m_LastTouch;
		float distance = Vector(720 * pending[0], 1560 * pending[1], 0).Length();
		if (distance < 0.18)
			return;
		float retained = Math.Min(7 / distance, Math.Pow(0.5, dt / 0.012));
		m_LastTouch = m_vContact - pending * retained;
		m_Captured.Target.PanelEvent(m_Captured.Id, GRAY_EPanelEvent.DRAG, m_LastTouch, 0);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Release(bool cancel)
	{
		if (!OnGlass(m_Captured) || cancel)
		{
			m_vMotion = vector.Zero;
			super.Release(cancel);
			return;
		}
		ConsumeMotion();
		GRAY_PanelControl glass = m_Captured;
		m_Captured = null;
		glass.Press(false);
		if (glass.Target)
			glass.Target.PanelEvent(glass.Id, GRAY_EPanelEvent.RELEASE, m_vContact, 0);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Point(vector motion)
	{
		if (OnGlass(m_Captured))
		{
			m_Cursor = m_vSight;
			m_Focus = m_Captured;
			return;
		}
		if (!m_bSnapped)
			m_bNav = false;
		if (m_bNav && OnGlass(m_First))
		{
			m_Cursor = GlassPixel(m_First, m_vNav);
			m_Focus = HitAt(m_Cursor);
			return;
		}
		super.Point(motion);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Navigate(vector direction)
	{
		if (m_Display && OnGlass(m_First) && (!m_Focus || m_Focus == m_First))
		{
			vector uv = m_First.Coordinates(m_Cursor);
			if (m_Display.MoveFocus(uv, direction, m_vNav))
			{
				m_bSnapped = true;
				m_bNav = true;
				m_Focus = m_First;
				m_Cursor = GlassPixel(m_First, m_vNav);
				return;
			}
		}
		m_bNav = false;
		super.Navigate(direction);
	}
}

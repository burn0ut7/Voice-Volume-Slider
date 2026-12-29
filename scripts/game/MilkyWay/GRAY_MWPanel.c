//! A glass drag owns relative motion from press through release. The stock inspection
//! continues to handle looking around whenever the player is not touching this phone.
class GRAY_MWPanel : GRAY_RadioPanel
{
	protected GRAY_MilkyWayScreen m_Display;
	protected vector m_vMotion;
	protected vector m_vContact;
	protected vector m_vSight;
	protected vector m_vRight;
	protected vector m_vDown;
	protected vector m_vNav;
	protected bool m_bNav;

	//------------------------------------------------------------------------------------------------
	void SetGlass(GRAY_MilkyWayScreen display)
	{
		m_Display = display;
	}

	//------------------------------------------------------------------------------------------------
	override void Close()
	{
		super.Close();
		m_vMotion = vector.Zero;
		m_bNav = false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnGlass(GRAY_PanelControl part)
	{
		return part && part.Kind == GRAY_EPanelPart.SCREEN && part.Visible && part.Enabled;
	}

	//------------------------------------------------------------------------------------------------
	override void ReadPointer(ActionManager actions)
	{
		super.ReadPointer(actions);
		if (!m_Canvas || !m_bReady || m_bTurning)
			return;
		InputManager input = GetGame().GetInputManager();
		bool mouse = input.IsUsingMouseAndKeyboard();
		if (input.GetActionTriggered("MouseMiddle") || input.GetActionValue("GRAY_PanelFace") >= 0.5)
			return;
		if (!OnGlass(m_Captured))
		{
			// Take the press frame too, before the engine applies the first look delta.
			if (m_Captured || !OnGlass(m_Focus) || (!input.GetActionTriggered("MouseLeft") && !actions.GetActionTriggered("MouseLeft") && !input.GetActionTriggered("GRAY_PanelPress")))
				return;
		}

		if (mouse)
		{
			float x = input.GetActionValue("GRAY_PanelMouseX");
			float y = input.GetActionValue("GRAY_PanelMouseY");
			if (!x)
				x = actions.GetActionValue("FreelookRight") - actions.GetActionValue("FreelookLeft");
			if (!y)
				y = actions.GetActionValue("FreelookDown") - actions.GetActionValue("FreelookUp");
			m_vMotion += Vector(x, y, 0);
		}
		else
		{
			input.ActivateAction("GRAY_PanelStickX");
			input.ActivateAction("GRAY_PanelStickY");
			actions.SetActionValue("FreelookGamepadRight", 0);
			actions.SetActionValue("FreelookGamepadLeft", 0);
			actions.SetActionValue("FreelookGamepadDown", 0);
			actions.SetActionValue("FreelookGamepadUp", 0);
		}
		actions.SetActionValue("FreelookRight", 0);
		actions.SetActionValue("FreelookLeft", 0);
		actions.SetActionValue("FreelookDown", 0);
		actions.SetActionValue("FreelookUp", 0);
		actions.SetActionValue("CharacterTurnRight", 0);
		actions.SetActionValue("CharacterTurnUp", 0);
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
		super.Press();
		if (!OnGlass(m_Captured))
			return;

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

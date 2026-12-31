//! The panel owns its controls. Hardware, pages and gameplay effects belong to the held device.
class GRAY_RadioPanel
{
	// Activate individual bindings only for this frame. Do not replace any character context.
	protected static const ref array<string> ACTIONS = {
		"GRAY_PanelUp",
		"GRAY_PanelDown",
		"GRAY_PanelLeft",
		"GRAY_PanelRight",
		"GRAY_PanelPress",
		"GRAY_PanelBack",
		"GRAY_PanelAlt",
		"GRAY_PanelMinus",
		"GRAY_PanelPlus",
		"GRAY_PanelFace",
		"MouseLeft",
		"MouseRight",
		"MouseMiddle",
		"GRAY_PanelMouseX",
		"GRAY_PanelMouseY",
		"MouseWheel"
	};

	protected ref array<ref GRAY_PanelControl> m_aParts = {};
	protected ref array<int> m_aMoving;
	protected ref GRAY_PanelProjection m_Projection = new GRAY_PanelProjection();
	protected ref GRAY_PanelTarget m_Device;
	protected ref GRAY_PanelTarget m_Module;
	protected Widget m_Root;
	protected CanvasWidget m_Canvas;
	protected bool m_bHidePointer;
	protected bool m_bArcade;
	protected ref array<ref CanvasWidgetCommand> m_aDraw = {};
	protected ref GRAY_PanelHighlight m_Highlight = new GRAY_PanelHighlight();
	protected ref array<ref GRAY_PanelHighlight> m_aHighlights = {};
	protected bool m_bAll;
	protected ref PolygonDrawCommand m_Shadow;
	protected ref PolygonDrawCommand m_Dot;
	protected vector m_DotCenter;
	protected float m_fDotScale;
	protected bool m_bDotLit;
	protected GRAY_PanelControl m_Focus;

	protected GRAY_PanelControl m_Captured;
	protected bool m_bPulled;
	protected GRAY_PanelControl m_First;
	protected vector m_CaseMin;
	protected vector m_CaseMax;
	protected vector m_Cursor;
	protected ref GRAY_PanelChoices m_Choices;

	void ShowChoices(GRAY_PanelChoices menu)
	{
		if (!menu.Anchor(m_Focus, m_Projection, m_Cursor))
			return;
		m_Choices = menu;
		m_bSnapped = false;
		menu.Place(m_Cursor, m_fWidth, m_fHeight, m_fScale, TextWidget.Cast(m_Root.FindAnyWidget("ChoiceMeasure")));
	}
	protected bool m_bPrivatePointer;

	void EnablePrivatePointer()
	{
		m_bPrivatePointer = true;
	}
	protected vector m_Anchor;
	protected vector m_LastTouch;
	protected float m_fWidth;
	protected float m_fHeight;
	protected float m_fScale;
	protected float m_fRepeat;
	protected int m_iButtons;
	protected int m_iSample;
	protected bool m_bStepped;
	protected bool m_bSnapped;
	protected bool m_bReady;
	protected int m_iView;
	protected int m_iHalf = 1;
	protected float m_fDeck;
	protected float m_fMinYaw = -180;
	protected float m_fMaxYaw = 180;
	protected float m_fMinPitch = -36;
	protected float m_fTiltFalloff;
	protected vector m_PrimaryTurn;
	protected vector m_TargetTurn;
	protected vector m_EasedTurn;
	protected vector m_Turn;
	protected vector m_StartTurn;
	protected vector m_Drag;
	protected float m_fGestureTime;
	protected bool m_bDragged;
	protected vector m_MouseTurn;
	protected float m_fWheel;
	protected bool m_bTurning;


	//------------------------------------------------------------------------------------------------
	// An optional top face adds a third inspection stop after the side controls.
	void SetDeck(float degrees)
	{
		m_fDeck = Math.Clamp(degrees, 0, 74);
	}

	//------------------------------------------------------------------------------------------------
	void SetGripViews(vector primary, float minYaw, float maxYaw, float minPitch, float tiltFalloff)
	{
		m_fMinYaw = minYaw;
		m_fMaxYaw = maxYaw;
		m_fMinPitch = minPitch;
		m_fTiltFalloff = tiltFalloff;
		m_PrimaryTurn = LimitTurn(primary);
		ResetTurn();
	}

	protected void ResetTurn()
	{
		m_Turn = m_PrimaryTurn;
		m_EasedTurn = m_PrimaryTurn;
		m_TargetTurn = m_PrimaryTurn;
	}

	//------------------------------------------------------------------------------------------------
	protected vector LimitTurn(vector angle)
	{
		angle[0] = Math.Clamp(angle[0], m_fMinYaw, m_fMaxYaw);
		// Leave room for wrist flexion as the hand turns toward the side controls.
		float top = Math.Max(52, m_fDeck) + Math.Min(0, angle[0]) * m_fTiltFalloff;
		angle[1] = Math.Clamp(angle[1], m_fMinPitch, top);
		return angle;
	}

	//------------------------------------------------------------------------------------------------
	vector Rotation()
	{
		return m_Turn;
	}

	//------------------------------------------------------------------------------------------------
	// Move the grip to reveal a service point. Manual rotation always takes priority.
	void Present(vector angle, GRAY_PanelControl part)
	{
		if (m_bTurning || !m_Canvas)
			return;
		m_TargetTurn = LimitTurn(angle);
		if (m_bSnapped)
			m_Focus = part;
	}

	//------------------------------------------------------------------------------------------------
	protected void Rotate(bool held, vector delta, float dt)
	{
		if (held)
		{
			if (!m_bTurning)
			{
				Release(true);
				m_StartTurn = m_TargetTurn;
				// Grab the visible pose, even halfway through a preset transition.
				m_TargetTurn = m_Turn;
				m_Drag = vector.Zero;
				m_fGestureTime = 0;
				m_bDragged = false;
			}
			m_fGestureTime += dt;
			m_Drag += delta;
			// Once the gesture travels, returning to the start is still a drag.
			if (!m_bDragged && m_Drag.LengthSq() >= 0.64)
				m_bDragged = true;
			m_TargetTurn = LimitTurn(m_TargetTurn + Vector(-delta[0], delta[1], 0));
		}
		else if (m_bTurning && m_fGestureTime <= 0.23 && !m_bDragged)
		{
			if (m_PrimaryTurn != vector.Zero)
			{
				// After a manual drag, switch to the farther of the two control faces.
				vector secondary = m_Device.SecondaryView();
				if (vector.DistanceSq(m_StartTurn, secondary) < vector.DistanceSq(m_StartTurn, m_PrimaryTurn))
					m_TargetTurn = m_PrimaryTurn;
				else
					m_TargetTurn = secondary;
			}
			else if (m_fDeck > 0 && vector.DistanceSq(m_StartTurn, m_Device.SecondaryView()) < 4)
				m_TargetTurn = Vector(0, m_fDeck, 0);
			else if (m_StartTurn.LengthSq() > 25)
				m_TargetTurn = vector.Zero;
			else
				m_TargetTurn = m_Device.SecondaryView();
		}
		m_bTurning = held;
		// Ease into preset turns as well as out of them. Keep direct drag responsive.
		float response = 1 - Math.Pow(0.5, dt / 0.035);
		if (held)
		{
			m_EasedTurn = m_TargetTurn;
			m_Turn = m_TargetTurn;
		}
		else
		{
			m_EasedTurn = vector.Lerp(m_EasedTurn, m_TargetTurn, response);
			m_Turn = vector.Lerp(m_Turn, m_EasedTurn, response);
		}
		if (vector.DistanceSq(m_Turn, m_TargetTurn) < 0.001)
			m_Turn = m_TargetTurn;
		m_iView = m_Device.PanelView(m_Turn);
	}


	//------------------------------------------------------------------------------------------------
	void GRAY_RadioPanel(GRAY_PanelTarget device)
	{
		m_Device = device;
		m_Module = device;
	}

	//------------------------------------------------------------------------------------------------
	// Subsequent controls belong to this physical subassembly, even when its key IDs repeat.
	void UseTarget(GRAY_PanelTarget module = null)
	{
		m_Module = module;
		if (!m_Module)
			m_Module = m_Device;
	}

	//------------------------------------------------------------------------------------------------
	// Capture mouse motion and signed wheel input before native movement consumes them.
	void ReadPointer(ActionManager actions)
	{
		InputManager input = GetGame().GetInputManager();
		if (!m_Canvas || !m_bReady || !input.IsUsingMouseAndKeyboard())
			return;

		if (m_Choices)
		{
			float scroll = actions.GetActionValue("MouseWheel");
			if (!scroll)
				scroll = input.GetActionValue("MouseWheel");
			if (scroll)
			{
				m_fWheel = scroll;
				actions.SetActionValue("MouseWheel", 0);
				actions.SetActionValue("CharacterSpeedAnalog", 0);
			}
			return;
		}
		if (actions.GetActionTriggered("MouseMiddle") || input.GetActionTriggered("MouseMiddle") || input.GetActionValue("GRAY_PanelFace") >= 0.5)
		{
			// Read the inspection axes before the character consumes them. Keep
			// inspection itself active so releasing the modifier resumes free look.
			float x = actions.GetActionValue("FreelookRight") - actions.GetActionValue("FreelookLeft");
			float y = actions.GetActionValue("FreelookDown") - actions.GetActionValue("FreelookUp");
			if (!x)
				x = input.GetActionValue("GRAY_PanelMouseX");
			if (!y)
				y = input.GetActionValue("GRAY_PanelMouseY");
			m_MouseTurn = m_MouseTurn + Vector(x, y, 0);
			actions.SetActionValue("FreelookRight", 0);
			actions.SetActionValue("FreelookLeft", 0);
			actions.SetActionValue("FreelookDown", 0);
			actions.SetActionValue("FreelookUp", 0);
			actions.SetActionValue("CharacterTurnRight", 0);
			actions.SetActionValue("CharacterTurnUp", 0);
			return;
		}
		if (m_bTurning)
			return;

		float wheel = actions.GetActionValue("MouseWheel");
		if (!wheel)
			wheel = GetGame().GetInputManager().GetActionValue("MouseWheel");
		if (!wheel)
			wheel = actions.GetActionValue("CharacterSpeedAnalog");
		if (wheel)
		{
			m_fWheel = wheel;
			actions.SetActionValue("CharacterSpeedAnalog", 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	bool PointerActive()
	{
		// Keep the stock release listener suspended during a wrist turn as well.
		return m_Canvas != null;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_PanelControl Add(int id, GRAY_EPanelPart kind, vector center, vector right, vector down, float radius, int view = 0, string bone = "", float travel = 0)
	{
		GRAY_PanelControl part = new GRAY_PanelControl();
		part.Target = m_Module;
		part.Id = id;
		part.Kind = kind;
		part.Center = center;
		part.Right = right;
		part.Down = down;
		part.Radius = radius;
		part.View = view;
		part.Bind(m_Module.Owner, bone, travel, this);
		m_aParts.Insert(part);
		return part;
	}

	//------------------------------------------------------------------------------------------------
	void Navigation(GRAY_PanelControl first, GRAY_PanelControl back, GRAY_PanelControl alt)
	{
		if (!m_First || m_Module == m_Device)
			m_First = first;
		m_Module.BackKey = back;
		m_Module.AltKey = alt;
	}

	//------------------------------------------------------------------------------------------------
	int View()
	{
		return m_iView;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Open()
	{
		m_Root = GetGame().GetWorkspace().CreateWidgets("{AC148100FDFE0040}UI/layouts/Radio/HandheldControls.layout");
		if (!m_Root)
			return false;
		m_Canvas = CanvasWidget.Cast(m_Root.FindAnyWidget("Focus"));
		if (!m_Canvas)
		{
			Close();
			return false;
		}
		m_Shadow = new PolygonDrawCommand();
		m_Shadow.m_Vertices = {};
		m_Dot = new PolygonDrawCommand();
		m_Dot.m_Vertices = {};
		m_fDotScale = 0;

		m_bSnapped = false;
		m_Focus = null;
		m_bReady = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool GuideActive()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return false;
		input.ActivateAction("GRAY_PanelGuide");
		return input.GetActionValue("GRAY_PanelGuide") > 0.5;
	}

	//------------------------------------------------------------------------------------------------
	//! Use precisely the same local mesh and paint as pointer hover. Check
	//! availability while held so folding the lid releases the keypad too.
	protected void AllHighlights(bool active)
	{
		if (!active)
		{
			if (m_bAll)
			{
				foreach (GRAY_PanelHighlight light : m_aHighlights)
					light.Hide();
			}
			m_bAll = false;
			return;
		}
		if (!m_bAll)
			m_Highlight.Hide();
		m_bAll = true;
		while (m_aHighlights.Count() < m_aParts.Count())
			m_aHighlights.Insert(new GRAY_PanelHighlight());
		foreach (int i, GRAY_PanelControl part : m_aParts)
		{
			if (part.Enabled)
				m_aHighlights[i].Show(part, vector.Zero, "1 1 0");
			else
				m_aHighlights[i].Hide();
		}
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		m_Choices = null;
		AllHighlights(false);
		if (!m_Root)
			return;
		Release(true);
		m_Highlight.Hide();
		m_Root.RemoveFromHierarchy();
		m_Root = null;
		m_Canvas = null;
		m_iView = 0;
		ResetTurn();
		m_bTurning = false;
		m_Focus = null;
		m_aDraw.Clear();
		m_fWidth = 0;
		m_MouseTurn = vector.Zero;
		m_fWheel = 0;
		m_iButtons = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Circle(PolygonDrawCommand disc, float radius)
	{
		disc.m_Vertices.Clear();
		for (int i; i < 16; i++)
		{
			float a = i * Math.PI2 / 16;
			disc.m_Vertices.Insert(m_Cursor[0] + Math.Cos(a) * radius);
			disc.m_Vertices.Insert(m_Cursor[1] + Math.Sin(a) * radius);
		}
		m_aDraw.Insert(disc);
	}

	//------------------------------------------------------------------------------------------------
	void HidePointer(bool hidden)
	{
		m_bHidePointer = hidden;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(bool steadyDot = false)
	{
		GRAY_PanelControl part = m_Focus;
		if (m_Captured)
			part = m_Captured;
		if (!m_bAll && part && part.Visible)
		{
			vector minimum;
			vector maximum = "1 1 0";
			if (part.Kind == GRAY_EPanelPart.SCREEN)
				part.Target.FocusScreen(part.Id, part.Coordinates(m_Cursor), minimum, maximum);
			else if (part.Kind == GRAY_EPanelPart.ROCKER)
			{
				int sign = part.Direction(part.Coordinates(m_Cursor));
				int axis;
				if (Math.AbsFloat(part.Axis[1]) > Math.AbsFloat(part.Axis[0]))
					axis = 1;
				if (sign * part.Axis[axis] > 0)
					minimum[axis] = 0.5;
				else
					maximum[axis] = 0.5;
			}
			if (minimum[0] >= 0 && maximum[0] <= 1 && minimum[0] < maximum[0]
				&& minimum[1] >= 0 && maximum[1] <= 1 && minimum[1] < maximum[1])
			{
				m_Highlight.Show(part, minimum, maximum);
			}
			else
				m_Highlight.Hide();
		}
		else
			m_Highlight.Hide();

		// The canvas retains its commands. Keep the 3D highlight live, but
		// rebuild the two sight discs only when their appearance changes.
		bool lit = steadyDot || (part && part.Visible);
		if (!m_Choices && m_fDotScale == m_fScale && m_bDotLit == lit
			&& m_DotCenter[0] == m_Cursor[0] && m_DotCenter[1] == m_Cursor[1])
			return;
		m_aDraw.Clear();
		m_DotCenter = m_Cursor;
		m_bDotLit = lit;
		m_fDotScale = m_fScale;
		// Keep the sight unobtrusive over non-interactive glass.
		float radius = 1.65;
		m_Shadow.m_iColor = 0x68171919;
		m_Dot.m_iColor = 0xA4FFFEF2;
		if (lit)
		{
			radius = 2.35;
			m_Shadow.m_iColor = 0xA8171919;
			m_Dot.m_iColor = 0xF5FFFEF2;
		}
		if (m_Choices)
		{
			m_fDotScale = 0;
			m_Highlight.Hide();
			m_Choices.Draw(m_aDraw);
			m_Dot.m_iColor = 0xFFFFFFFF;
			m_Shadow.m_iColor = 0xFF000000;
		}
		Circle(m_Shadow, (radius + 1) * m_fScale);
		Circle(m_Dot, radius * m_fScale);
		m_Canvas.SetDrawCommands(m_aDraw);
	}

	//------------------------------------------------------------------------------------------------
	// Local casing bounds, excluding raised controls and inventory attachments.
	void SetCase(vector minimum, vector maximum)
	{
		m_CaseMin = minimum;
		m_CaseMax = maximum;
	}

	//------------------------------------------------------------------------------------------------
	protected float CaseDepth(vector cursor)
	{
		if (m_CaseMin == m_CaseMax)
			return float.MAX;
		vector eye, ray;
		m_Projection.ControlRay(m_Device.Owner, cursor, eye, ray);
		float enter = 0.025;
		float leave = float.MAX;
		for (int i; i < 3; i++)
		{
			if (Math.AbsFloat(ray[i]) < 0.000001)
			{
				if (eye[i] < m_CaseMin[i] || eye[i] > m_CaseMax[i])
					return float.MAX;
				continue;
			}
			float a = (m_CaseMin[i] - eye[i]) / ray[i];
			float b = (m_CaseMax[i] - eye[i]) / ray[i];
			enter = Math.Max(enter, Math.Min(a, b));
			leave = Math.Min(leave, Math.Max(a, b));
			if (leave < enter)
				return float.MAX;
		}
		return enter;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl HitAt(vector cursor)
	{
		float nearest = CaseDepth(cursor);
		GRAY_PanelControl result;
		foreach (GRAY_PanelControl part : m_aParts)
		{
			float depth = part.HitDepth(cursor, m_Projection);
			if (depth < nearest)
			{
				result = part;
				nearest = depth;
			}
		}
		return result;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl InitialFocus()
	{
		if (m_First && m_First.Visible && m_First.Enabled && HitAt(m_First.Pixel) == m_First)
			return m_First;
		GRAY_PanelControl closest;
		float distance = float.MAX;
		foreach (GRAY_PanelControl part : m_aParts)
		{
			if (!part.Visible || !part.Enabled || part == m_First)
				continue;
			float offset = vector.DistanceSq(part.Pixel, m_Cursor);
			if (offset < distance && HitAt(part.Pixel) == part)
			{
				distance = offset;
				closest = part;
			}
		}
		return closest;
	}

	//------------------------------------------------------------------------------------------------
	// The first search ranks targets by their screen position. If the
	// winner was obscured, check the remaining contenders as we go.
	protected GRAY_PanelControl DirectionalFocus(vector direction, out int selectedHalf, GRAY_PanelControl blocked = null, int blockedHalf = 0)
	{
		GRAY_PanelControl nearest;
		GRAY_PanelControl wrap;
		int nearestHalf = 1;
		int wrapHalf = 1;
		float best = float.MAX;
		float farthest;
		foreach (GRAY_PanelControl part : m_aParts)
		{
			if (!part.Visible || !part.Enabled)
				continue;
			int first = 1;
			if (part.Kind == GRAY_EPanelPart.ROCKER)
				first = -1;
			for (int half = first; half <= 1; half += 2)
			{
				if (part == m_Focus && (first == 1 || half == part.Direction(part.Coordinates(m_Cursor))))
					continue;
				vector target = part.FocusPoint(half);
				vector d = target - m_Cursor;
				float along = vector.Dot(d, direction);
				float across = Math.AbsFloat(d[0] * direction[1] - d[1] * direction[0]);
				float score = along + 2.5 * across;
				// A forward hit always beats wrapping.
				bool forward = along > 3 && score < best;
				bool wrapCandidate = !nearest && score < farthest;
				if (!forward && !wrapCandidate)
					continue;
				if (blocked && ((part == blocked && half == blockedHalf) || HitAt(target) != part))
					continue;
				if (forward)
				{
					nearest = part;
					nearestHalf = half;
					best = score;
				}
				else
				{
					wrap = part;
					wrapHalf = half;
					farthest = score;
				}
			}
		}
		if (nearest)
		{
			selectedHalf = nearestHalf;
			return nearest;
		}
		selectedHalf = wrapHalf;
		return wrap;
	}

	//------------------------------------------------------------------------------------------------
	protected void Navigate(vector direction)
	{
		if (!m_Focus)
		{
			m_Focus = InitialFocus();
			if (m_Focus)
			{
				m_bSnapped = true;
				m_Cursor = m_Focus.FocusPoint(m_iHalf);
			}
			return;
		}
		int nearestHalf;
		GRAY_PanelControl nearest = DirectionalFocus(direction, nearestHalf);
		if (nearest && HitAt(nearest.FocusPoint(nearestHalf)) != nearest)
		{
			int blockedHalf = nearestHalf;
			nearest = DirectionalFocus(direction, nearestHalf, nearest, blockedHalf);
		}
		if (nearest)
		{
			m_Focus = nearest;
			m_iHalf = nearestHalf;
			m_bSnapped = true;
			m_Cursor = nearest.FocusPoint(m_iHalf);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Press()
	{
		if (!m_Focus || !m_Focus.Visible || !m_Focus.Enabled)
			return;
		GRAY_InstalledTarget jack = GRAY_InstalledTarget.Cast(m_Focus.Target);
		if (jack && m_Focus.Kind == GRAY_EPanelPart.FITTING)
		{
			GRAY_AudioChoice options = new GRAY_AudioChoice();
			if (options.Open(this, jack))
				return;
		}
		m_Captured = m_Focus;
		m_Anchor = m_Cursor - m_Captured.Pixel;
		m_bStepped = false;
		m_fRepeat = 0.42;
		m_bPulled = false;
		if (m_Captured.SpringLoaded)
			m_fRepeat = 0.23;
		m_LastTouch = m_Captured.Coordinates(m_Cursor);
		m_Captured.Press(true, m_Captured.Direction(m_LastTouch));
		if (m_Captured.Kind != GRAY_EPanelPart.KNOB)
			m_Captured.Target.PanelEvent(m_Captured.Id, GRAY_EPanelEvent.PRESS, m_LastTouch, m_Captured.Direction(m_LastTouch));
	}

	//------------------------------------------------------------------------------------------------
	protected void Release(bool cancel)
	{
		GRAY_PanelControl part = m_Captured;
		m_Captured = null;
		if (!part)
			return;
		part.Press(false);
		if (!part.Target)
			return;
		if (part.Kind == GRAY_EPanelPart.KNOB)
		{
			if (m_bPulled)
			{
				m_bPulled = false;
				part.Target.PanelEvent(part.Id, GRAY_EPanelEvent.RELEASE, vector.Zero, 0);
				return;
			}
			if (!cancel && part.Visible && part.Enabled && !m_bStepped && part == m_Focus)
			{
				if (part.PushPull)
					part.Target.PanelEvent(part.Id, GRAY_EPanelEvent.PRESS, vector.Zero, 0);
				else
					part.Target.PanelEvent(part.Id, GRAY_EPanelEvent.TURN, vector.Zero, 1);
			}
			return;
		}
		if (cancel || !part.Visible || !part.Enabled)
			part.Target.PanelEvent(part.Id, GRAY_EPanelEvent.CANCEL, m_LastTouch, 0);
		else
			part.Target.PanelEvent(part.Id, GRAY_EPanelEvent.RELEASE, part.Coordinates(m_Cursor), 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Held(float dt)
	{
		if (!m_Captured || !m_Captured.Visible || !m_Captured.Enabled)
		{
			Release(true);
			return;
		}

		if (m_Captured.Kind == GRAY_EPanelPart.KNOB)
		{
			if (m_Captured.SpringLoaded)
			{
				m_fRepeat -= dt;
				if (m_fRepeat <= 0)
				{
					m_fRepeat = 1.35;
					m_bPulled = true;
					m_Captured.Target.PanelEvent(m_Captured.Id, GRAY_EPanelEvent.PULL, vector.Zero, 0);
				}
			}
			vector drag = (m_Cursor - m_Captured.Pixel) - m_Anchor;
			int steps = (drag[0] - drag[1]) / (18 * m_fScale);
			if (steps)
			{
				m_bStepped = true;
				m_Anchor = m_Cursor - m_Captured.Pixel;
				m_Captured.Target.PanelEvent(m_Captured.Id, GRAY_EPanelEvent.TURN, vector.Zero, Math.ClampInt(steps, -4, 4));
			}
			return;
		}
		if (m_Captured.Kind == GRAY_EPanelPart.SCREEN || m_Captured.Kind == GRAY_EPanelPart.HANDLE)
		{
			vector uv = m_Captured.Coordinates(m_Cursor);
			if (vector.DistanceSq(uv, m_LastTouch) > 0.0001)
			{
				m_LastTouch = uv;
				m_Captured.Target.PanelEvent(m_Captured.Id, GRAY_EPanelEvent.DRAG, uv, 0);
			}
			return;
		}
		if (!m_Captured.Repeat || m_Captured != m_Focus)
			return;
		m_fRepeat -= dt;
		if (m_fRepeat <= 0)
		{
			m_fRepeat = 0.115;
			m_Captured.Target.PanelEvent(m_Captured.Id, GRAY_EPanelEvent.PRESS, m_LastTouch, m_Captured.Direction(m_LastTouch));
		}
	}

	//------------------------------------------------------------------------------------------------
	void ArcadeKeys(bool active)
	{
		m_bArcade = active;
	}

	//------------------------------------------------------------------------------------------------
	protected void Digit(int id)
	{
		foreach (GRAY_PanelControl part : m_aParts)
		{
			if (part.Target == m_Device && part.Id == id)
			{
				Shortcut(part);
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayKeys(int pressed)
	{
		if (pressed & 64)
			Digit(GRAY_EPhoneKey.LEFT);
		else if (pressed & 128)
			Digit(GRAY_EPhoneKey.RIGHT);
		else
		{
			if (pressed & 4)
				Digit(2);
			else if (pressed & 8)
				Digit(8);
			else if (pressed & 16)
				Digit(4);
			else if (pressed & 32)
				Digit(6);

			if (pressed & 2048)
				Digit(5);
		}
	}

	//--
	protected int Buttons(InputManager input)
	{
		int buttons;
		if (input.GetActionTriggered("MouseLeft"))
			buttons |= 1;
		if (input.GetActionTriggered("GRAY_PanelPress"))
		{
			if (m_bArcade)
				buttons |= 2048;
			else
				buttons |= 1;
		}
		if (input.GetActionTriggered("MouseRight"))
			buttons |= 2;
		if (input.GetActionTriggered("GRAY_PanelUp"))
			buttons |= 4;
		if (input.GetActionTriggered("GRAY_PanelDown"))
			buttons |= 8;
		if (input.GetActionTriggered("GRAY_PanelLeft"))
			buttons |= 16;
		if (input.GetActionTriggered("GRAY_PanelRight"))
			buttons |= 32;
		if (input.GetActionTriggered("GRAY_PanelBack"))
			buttons |= 64;
		if (input.GetActionTriggered("GRAY_PanelAlt"))
			buttons |= 128;
		if (input.GetActionTriggered("GRAY_PanelMinus"))
			buttons |= 256;
		if (input.GetActionTriggered("GRAY_PanelPlus"))
			buttons |= 512;
		float threshold = 0.5;
		if (m_bTurning)
			threshold = 0.3;
		if (input.GetActionTriggered("MouseMiddle") || input.GetActionValue("GRAY_PanelFace") >= threshold)
			buttons |= 1024;

		return buttons;
	}

	//------------------------------------------------------------------------------------------------
	protected void Shortcut(GRAY_PanelControl part)
	{
		if (!part || !part.Enabled || !part.Visible)
			return;
		part.Press(true);
		part.Target.PanelEvent(part.Id, GRAY_EPanelEvent.PRESS, vector.Zero, 0);
		part.Press(false);
		part.Target.PanelEvent(part.Id, GRAY_EPanelEvent.RELEASE, vector.Zero, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Point(vector motion)
	{
		if (motion.LengthSq() > 0)
		{
			m_bSnapped = false;
			m_Cursor[0] = Math.Clamp(m_Cursor[0] + motion[0], 0, m_fWidth);
			m_Cursor[1] = Math.Clamp(m_Cursor[1] + motion[1], 0, m_fHeight);
		}
		if (m_bSnapped)
		{
			if (!m_Focus || !m_Focus.Visible || !m_Focus.Enabled || HitAt(m_Focus.FocusPoint(m_iHalf)) != m_Focus)
				m_Focus = InitialFocus();
			if (m_Focus)
				m_Cursor = m_Focus.FocusPoint(m_iHalf);
		}
		else
			m_Focus = HitAt(m_Cursor);
	}

	//------------------------------------------------------------------------------------------------
	protected void Process(int buttons, vector motion, float wheel, float dt, bool pad = false)
	{
		Point(motion);
		ProcessAtFocus(buttons, wheel, dt, pad);
	}

	//------------------------------------------------------------------------------------------------
	protected void ProcessAtFocus(int buttons, float wheel, float dt, bool pad = false)
	{
		int pressed = buttons & ~m_iButtons;
		m_iButtons = buttons;
		if (m_Choices)
		{
			if (!m_Choices.Project(m_Projection) || !m_Choices.Update(m_Cursor, pressed, wheel))
				m_Choices = null;
			return;
		}

		if (!m_Captured && m_bArcade)
			PlayKeys(pressed);
		else if (!m_Captured)
		{
			if (pressed & 4)
				Navigate("0 -1 0");
			else if (pressed & 8)
				Navigate("0 1 0");
			else if (pressed & 16)
				Navigate("-1 0 0");
			else if (pressed & 32)
				Navigate("1 0 0");
			GRAY_PanelTarget keys = m_Device;
			if (m_Focus)
				keys = m_Focus.Target;
			if (pressed & 128)
			{
				// X reverses a dial under the dot. Both shoulders remain available to the game.
				if (pad && m_Focus && (m_Focus.Kind == GRAY_EPanelPart.KNOB || m_Focus.Kind == GRAY_EPanelPart.FITTING))
					pressed |= 256;
				else
					Shortcut(keys.AltKey);
			}
			if (pressed & 64)
				Shortcut(keys.BackKey);
		}

		// A reverse click releases a held key, including PTT. A held dial can
		// still be stepped without also advancing on the eventual left release.
		if (m_Captured && (pressed & 2) && m_Captured.Kind != GRAY_EPanelPart.KNOB)
		{
			Release(true);
			return;
		}
		// A held spring selector stays captured as it rises away from the
		// pointer. Pull before the first wheel step, even on the press frame.
		if (wheel && (buttons & 1) && (pressed & 1) && !m_Captured && m_Focus && m_Focus.SpringLoaded)
			Press();
		if (wheel && (buttons & 1) && m_Captured && m_Captured.SpringLoaded)
		{
			m_bStepped = true;
			m_Anchor = m_Cursor - m_Captured.Pixel;
			if (!m_bPulled)
				m_fRepeat = 0;
			Held(dt);
			int detent = 1;
			if (wheel < 0)
				detent = -1;
			m_Captured.Target.PanelEvent(m_Captured.Id, GRAY_EPanelEvent.TURN, vector.Zero, detent);
			return;
		}
		// A momentary monitor key can be held while adjusting its volume dial.
		if (wheel != 0 && m_Captured && m_Captured.HeldWheel && (buttons & 1))
		{
			GRAY_PanelControl dial = m_Captured.HeldWheel;
			int direction = 1;
			if (wheel < 0)
				direction = -1;
			dial.Target.PanelEvent(dial.Id, GRAY_EPanelEvent.TURN, vector.Zero, direction);
			return;
		}
		if (m_Focus && m_Focus.Kind == GRAY_EPanelPart.KNOB && (wheel != 0 || (pressed & 2)) && (!m_Captured || m_Captured == m_Focus))
		{
			int step = -1;
			if (wheel > 0 && !(pressed & 2))
				step = 1;
			if (m_Captured)
			{
				m_bStepped = true;
				m_Anchor = m_Cursor - m_Captured.Pixel;
				if (!(buttons & 1))
					Release(true);
			}
			m_Focus.Target.PanelEvent(m_Focus.Id, GRAY_EPanelEvent.TURN, vector.Zero, step);
			return;
		}
		if (pressed & 1)
			Press();
		else if (buttons & 1)
			Held(dt);
		else if (m_Captured)
			Release(false);

		if (!m_Focus || !m_Focus.Visible || !m_Focus.Enabled || m_Captured)
			return;
		if (m_Focus.Kind == GRAY_EPanelPart.KEY)
		{
			if (pressed & 2)
				Shortcut(m_Focus.Opposite);
			return;
		}
		int turn;
		if (wheel > 0 || (pressed & 512))
			turn = 1;
		else if (wheel < 0 || (pressed & 256) || (pressed & 2))
			turn = -1;
		if (!turn)
			return;
		if (m_Focus.Kind == GRAY_EPanelPart.ROCKER)
		{
			if (pressed & 2)
				turn = -m_Focus.Direction(m_Focus.Coordinates(m_Cursor));
			vector uv = "0.5 0.5 0" + m_Focus.Axis * (0.25 * turn);
			m_Focus.Press(true, turn);
			m_Focus.Target.PanelEvent(m_Focus.Id, GRAY_EPanelEvent.PRESS, uv, turn);
			m_Focus.Press(false);
			m_Focus.Target.PanelEvent(m_Focus.Id, GRAY_EPanelEvent.RELEASE, uv, 0);
			return;
		}
		m_Focus.Target.PanelEvent(m_Focus.Id, GRAY_EPanelEvent.TURN, m_Focus.Coordinates(m_Cursor), turn);
	}

	//------------------------------------------------------------------------------------------------
	void ShowKey(int key, bool down, int direction = 1)
	{
		if (key < 0)
			return;
		foreach (GRAY_PanelControl part : m_aParts)
		{
			if (part.Id == key && part.Target == m_Device && (part.Kind == GRAY_EPanelPart.KEY || part.Kind == GRAY_EPanelPart.ROCKER))
			{
				part.Press(down, direction);
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Controls stay in registration order for the lifetime of this panel.
	// Reverse indices let us remove settled parts while advancing in that order.
	void WakeMotion(GRAY_PanelControl control)
	{
		if (control.FollowJoint)
			return;
		int index = m_aParts.Find(control);
		if (index < 0)
			return;
		if (!m_aMoving)
			m_aMoving = {};
		if (m_aMoving.Find(index) >= 0)
			return;
		m_aMoving.Insert(index);
		if (m_aMoving.Count() > 1)
			m_aMoving.Sort(true);
	}

	//------------------------------------------------------------------------------------------------
	void Animate(float dt)
	{
		if (!m_aMoving)
			return;
		for (int i = m_aMoving.Count() - 1; i >= 0; i--)
		{
			GRAY_PanelControl control = m_aParts[m_aMoving[i]];
			control.Animate(control.Target.Owner, dt);
			if (!control.MotionPending())
				m_aMoving.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	void ResetMotion()
	{
		foreach (GRAY_PanelControl part : m_aParts)
			part.Rest(part.Target.Owner);
	}

	//------------------------------------------------------------------------------------------------
	void Update(float dt, bool active)
	{
		Animate(dt);

		if (!m_Device.Owner || GetGame().GetMenuManager().GetTopMenu())
		{
			Close();
			return;
		}
		if (!active && m_Root)
			Close();
		AllHighlights(GuideActive());
		if (!active)
			return;
		InputManager input = GetGame().GetInputManager();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float width, height;
		if (workspace)
			workspace.GetScreenSize(width, height);
		if (!input || width <= 0 || height <= 0)
		{
			Close();
			return;
		}
		if (!m_Canvas && !Open())
			return;

		foreach (string action : ACTIONS)
			input.ActivateAction(action);
		if (width != m_fWidth || height != m_fHeight)
		{
			m_fWidth = width;
			m_fHeight = height;
			m_fScale = Math.Max(0.8, height / 1080);
			m_Canvas.SetSizeInUnits(Vector(width, height, 0));
			m_Cursor = Vector(width / 2, height / 2, 0);
		}

		int buttons = Buttons(input);
		bool turning = (buttons & 1024) != 0;
		bool pad = !input.IsUsingMouseAndKeyboard();
		// The stock inspection owns both look axes. In normal use the target moves underneath
		// the fixed sight as the player looks around. Sample relative input only for a wrist turn.
		vector rotation;
		if (turning && pad)
		{
			input.ActivateAction("GRAY_PanelStickX");
			input.ActivateAction("GRAY_PanelStickY");
			vector stick = Vector(input.GetActionValue("GRAY_PanelStickX"), -input.GetActionValue("GRAY_PanelStickY"), 0);
			if (stick.LengthSq() > 0.04)
				rotation = stick * (stick.Length() * dt * 157.5);
		}
		else if (turning)
		{
			// A relative sample is already a distance. Only rate-limit spikes.
			vector motion = m_MouseTurn;
			if (motion == vector.Zero)
				motion = Vector(input.GetActionValue("GRAY_PanelMouseX"), input.GetActionValue("GRAY_PanelMouseY"), 0);
			rotation = motion * 0.4;
			float limit = Math.Min(2, dt * 90);
			if (rotation.LengthSq() > limit * limit)
				rotation = rotation.Normalized() * limit;
		}
		m_MouseTurn = vector.Zero;
		Rotate(turning, rotation, dt);
		m_iSample = buttons;
	}

	//------------------------------------------------------------------------------------------------
	// GadgetsSystem runs at Frame. Project and hit-test together after animation
	// and camera updates, using the same transforms for the dot and the stroke.
	void PostFrame(float dt, vector eyeToGrip)
	{
		if (!m_Canvas || !m_Device.Owner)
			return;

		InputManager input = GetGame().GetInputManager();
		int buttons = m_iSample;
		float wheel = m_fWheel;
		m_fWheel = 0;
		bool pad = !input.IsUsingMouseAndKeyboard();
		float width = m_fWidth;
		float height = m_fHeight;
		m_Projection.Begin(GetGame().GetWorkspace(), m_Device.Owner, width, height, dt, eyeToGrip);
		bool physical = m_CaseMin != m_CaseMax;
		if (m_bTurning && !m_Captured && !m_Choices && !m_bAll)
		{
			// A wrist turn hides the pointer. Keep checking focus
			// visibility and refresh every control before input resumes.
			if (m_Focus)
				m_Focus.Project(m_Focus.Target.Owner, m_Projection, m_iView, physical, width, height, true);
		}
		else
		{
			foreach (GRAY_PanelControl part : m_aParts)
				part.Project(part.Target.Owner, m_Projection, m_iView, physical, width, height, true);
		}

		if (m_Captured && (!m_Captured.Visible || !m_Captured.Enabled))
			Release(true);
		if (m_Focus && (!m_Focus.Visible || !m_Focus.Enabled))
			m_Focus = null;

		if (m_bTurning)
		{
			m_iButtons = buttons;
			Release(true);
			m_Highlight.Hide();
			m_Canvas.SetVisible(false);
			return;
		}

		// D-pad and arrow navigation are explicit alternatives to aiming. Resume sight-based
		// selection on the next native look movement, without moving the player's camera.
		if (m_bSnapped && (input.GetActionValue("FreelookUp") || input.GetActionValue("FreelookDown")
			|| input.GetActionValue("FreelookLeft") || input.GetActionValue("FreelookRight")
			|| input.GetActionValue("FreelookGamepadUp") > 0.2 || input.GetActionValue("FreelookGamepadDown") > 0.2
			|| input.GetActionValue("FreelookGamepadLeft") > 0.2 || input.GetActionValue("FreelookGamepadRight") > 0.2))
			m_bSnapped = false;
		vector cursorDelta;
		if (m_bPrivatePointer)
		{
			if (pad)
			{
				input.ActivateAction("GRAY_PanelStickX");
				input.ActivateAction("GRAY_PanelStickY");
				vector stick = Vector(input.GetActionValue("GRAY_PanelStickX"), -input.GetActionValue("GRAY_PanelStickY"), 0);
				if (stick.LengthSq() > 0.04)
					cursorDelta = stick * (stick.Length() * dt * height);
			}
			else
				cursorDelta = Vector(input.GetActionValue("GRAY_PanelMouseX"), input.GetActionValue("GRAY_PanelMouseY"), 0) * m_fScale;
		}
		else if (!m_bSnapped)
			m_Cursor = Vector(width / 2, height / 2, 0);
		if (!m_bReady)
		{
			m_iButtons = buttons;
			m_bReady = true;
			Point(vector.Zero);
		}
		else
			Process(buttons, cursorDelta, wheel, dt, pad);

		m_Canvas.SetVisible(!m_bHidePointer);
		if (m_bHidePointer)
			m_Highlight.Hide();
		else
			Draw();
	}
}

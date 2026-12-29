//! The focused native field lives on the handset's render target. Enfusion
//! draws the caret and selection on the glass and handles the keyboard layout.
class GRAY_MWKeyboard
{
	protected RTTextureWidget m_Glass;
	protected MultilineEditBoxWidget m_Input;
	protected GRAY_MWSession m_Session;
	protected string m_sMirror;

	//------------------------------------------------------------------------------------------------
	void Attach(RTTextureWidget glass)
	{
		Close();
		m_Glass = glass;
	}

	//------------------------------------------------------------------------------------------------
	bool Layout(int order, vector origin, float scale, int size)
	{
		WorkspaceWidget work = GetGame().GetWorkspace();
		m_Input.SetZOrder(order);
		FrameSlot.SetPos(m_Input, work.DPIUnscale(origin[0]), work.DPIUnscale(origin[1]));
		FrameSlot.SetSize(m_Input, work.DPIUnscale(596 * scale), work.DPIUnscale(348 * scale));
		m_Input.SetExactFontSize(Math.Round(work.DPIUnscale(size * scale)));
		// Native wrapping leaves long words intact. Keep the editor focused
		// and let the handset break that run without inserting line feeds.
		m_Input.Update();
		float width, height;
		m_Input.GetTextSize(width, height);
		if (width > 622 * scale || height > 360 * scale)
		{
			m_Input.SetOpacity(0);
			return false;
		}
		m_Input.SetOpacity(1);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Active()
	{
		return m_Input != null;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_Session)
			m_Session.m_bRedraw = true;
		m_Session = null;
		if (!m_Input)
			return;

		WorkspaceWidget workspace;
		if (GetGame())
			workspace = GetGame().GetWorkspace();
		if (workspace && workspace.GetFocusedWidget() == m_Input)
			workspace.SetFocusedWidget(null);
		m_Input.RemoveFromHierarchy();
		m_Input = null;
		m_sMirror = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected void Reflect(string text)
	{
		m_sMirror = text;
		m_Input.SetText(text);
	}

	//------------------------------------------------------------------------------------------------
	//! Take only free workspace focus. A menu, chat or another text field always wins.
	void Sync(GRAY_MWSession session)
	{
		if (!m_Glass || !session.CanType())
		{
			Close();
			return;
		}

		InputManager input = GetGame().GetInputManager();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!input || !input.IsUsingMouseAndKeyboard() || !workspace || workspace.GetModal() || GetGame().GetMenuManager().GetTopMenu())
		{
			Close();
			return;
		}
		Widget focused = workspace.GetFocusedWidget();
		if (focused && focused != m_Input)
		{
			Close();
			return;
		}
		if (!m_Input)
		{
			int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NO_LOCALIZATION | WidgetFlags.WRAP_TEXT;
			Color ink = Color.FromInt(GRAY_MWCanvas.DisplayColor(GRAY_MWCanvas.WHITE));
			ink.LinearToSRGB();
			m_Input = MultilineEditBoxWidget.Cast(workspace.CreateWidget(WidgetType.MultilineEditBoxWidgetTypeID, flags, ink, 0, m_Glass));
			if (!m_Input)
				return;
			m_Session = session;
			session.m_bRedraw = true;
			m_Glass.SetEnabled(true);
			m_Input.SetFont("{E2CBA6F76AAA42AF}UI/Fonts/Roboto/Roboto_Regular.fnt");
			m_Input.SetTextWrapping(true);
			Reflect(session.m_sDraft);
		}
		else if (m_sMirror != session.m_sDraft)
			Reflect(session.m_sDraft);

		if (focused != m_Input)
		{
			workspace.SetFocusedWidget(m_Input);
			if (workspace.GetFocusedWidget() != m_Input)
			{
				Close();
				return;
			}
		}
		input.ActivateContext("GRAY_MWTypingContext", 1);
		if (!m_Input.IsInWriteMode())
			m_Input.ActivateWriteMode();
	}

	//------------------------------------------------------------------------------------------------
	//! Flush pending input before a tap can edit or confirm the same field.
	void Read(GRAY_MWSession session)
	{
		if (!m_Input || m_sMirror != session.m_sDraft)
			return;
		WorkspaceWidget work = GetGame().GetWorkspace();
		if (!work || work.GetFocusedWidget() != m_Input)
			return;
		string typed = m_Input.GetText();
		if (typed == m_sMirror)
			return;
		session.TypeText(typed);
		if (typed != session.m_sDraft)
			Reflect(session.m_sDraft);
		else
			m_sMirror = typed;
	}

	//------------------------------------------------------------------------------------------------
	//! Preserve native layout, repeat, selection and paste. Enter only completes the field.
	void Update(GRAY_MWSession session)
	{
		bool wasActive = Active();
		Sync(session);
		if (!wasActive || !m_Input)
			return;
		Read(session);
		InputManager input = GetGame().GetInputManager();
		bool cancel = input.GetActionTriggered("MenuBackKeybind");
		if (!cancel && !input.GetActionTriggered("DialogConfirm"))
			return;
		Close();
		session.FinishText(!cancel);
	}
}

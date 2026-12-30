//! Native keyboard/IME capture only. The text and caret are drawn on the actual phone.
class GRAY_PhoneKeyboard
{
	protected Widget m_Root;
	protected Widget m_Previous;
	protected EditBoxWidget m_Input;
	protected GRAY_PhoneEditor m_Edit;
	protected float m_fStarted;

	//------------------------------------------------------------------------------------------------
	bool Open(GRAY_PhoneEditor editor, string title)
	{
		Close();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return false;
		m_Root = workspace.CreateWidgets("{C0D6F60A12B70040}UI/layouts/Radio/V60Text.layout");
		if (!m_Root)
			return false;
		m_Input = EditBoxWidget.Cast(m_Root.FindAnyWidget("TextInput"));
		if (!m_Input)
		{
			Close();
			return false;
		}
		m_Previous = workspace.GetFocusedWidget();
		m_Edit = editor;
		editor.Commit();
		m_Input.SetText(editor.Value);
		m_Input.SetVirtualKeyboardTitle(title);
		workspace.SetFocusedWidget(m_Input);
		m_Input.ActivateWriteMode();
		m_fStarted = GetGame().GetWorld().GetWorldTime();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Active()
	{
		return m_Input != null;
	}

	//------------------------------------------------------------------------------------------------
	void Tick(float now)
	{
		if (!m_Input || !m_Edit)
			return;

		if (GetGame().GetMenuManager().GetTopMenu() || GetGame().GetWorkspace().GetFocusedWidget() != m_Input)
		{
			Close();
			return;
		}
		GetGame().GetInputManager().ActivateContext("ChatContext", 1);
		string typed = m_Input.GetText();
		if (m_Edit.Limit == GRAY_PhoneText.MAX_SMS)
			m_Edit.Value = GRAY_PhoneText.Message(typed);
		else
			m_Edit.Value = GRAY_PhoneText.Clean(typed, m_Edit.Limit);
		if (typed.Length() > m_Edit.Limit)
			m_Input.SetText(m_Edit.Value);
		if (!m_Input.IsInWriteMode() && now - m_fStarted > 200)
			Close();
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_Root)
		{
			WorkspaceWidget workspace = GetGame().GetWorkspace();
			if (workspace && m_Input && workspace.GetFocusedWidget() == m_Input)
				workspace.SetFocusedWidget(m_Previous);
			m_Root.RemoveFromHierarchy();
		}
		m_Root = null;
		m_Input = null;
		m_Previous = null;
		m_Edit = null;
	}
}

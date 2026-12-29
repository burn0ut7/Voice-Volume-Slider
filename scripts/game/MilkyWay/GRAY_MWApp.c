//! One instance per running app on one locally held phone. Use OnResume/OnPause
//! for subscriptions, camera leases and other resources that require a visible view.
//! No application work runs from a server, another player's phone or a hidden page.
class GRAY_MWApp
{
	protected GRAY_MWAppHost m_Host;
	protected int m_iViewport = -1;

	//------------------------------------------------------------------------------------------------
	void Attach(GRAY_MWAppHost host)
	{
		m_Host = host;
	}

	//------------------------------------------------------------------------------------------------
	bool IsActive()
	{
		return m_Host && m_Host.Current == this;
	}

	//------------------------------------------------------------------------------------------------
	IEntity User()
	{
		if (m_Host)
			return m_Host.Body;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	IEntity Handset()
	{
		if (m_Host)
			return m_Host.Device;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	string Callsign()
	{
		if (m_Host && m_Host.Session)
			return m_Host.Session.m_sName;
		return "";
	}

	//------------------------------------------------------------------------------------------------
	bool LocationEnabled()
	{
		return m_Host && m_Host.Session && m_Host.Session.m_bGPS;
	}

	//------------------------------------------------------------------------------------------------
	void Redraw()
	{
		if (IsActive())
			m_Host.Session.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void Notify(string text)
	{
		if (IsActive())
			m_Host.Session.Notify(text);
	}

	//------------------------------------------------------------------------------------------------
	bool OpenApp(string id)
	{
		if (!IsActive())
			return false;
		return m_Host.QueueApp(id);
	}

	//------------------------------------------------------------------------------------------------
	bool EditText(int field, string title, string initial = "", int maxLength = 72)
	{
		if (!IsActive())
			return false;
		return m_Host.QueueText(field, title, initial, maxLength);
	}

	//------------------------------------------------------------------------------------------------
	// Existing providers keep their portrait drawing and touch units.
	// A responsive provider opts into full width with GRAY_MWAdaptiveApp.
	bool SupportsLandscape()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	bool SupportsGlance()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void DrawApp(GRAY_MWCanvas ui)
	{
		GRAY_MWViewport view = ui.View();
		if (m_iViewport != view.Quarter())
		{
			m_iViewport = view.Quarter();
			OnViewportChanged(view);
		}
		OnDraw(ui);
	}

	//------------------------------------------------------------------------------------------------
	void OnViewportChanged(GRAY_MWViewport view) {}
	void OnGlance(GRAY_MWCanvas ui) {}
	void OnCreate() {}
	void OnResume() {}
	void OnPause() {}
	void OnClose() {}
	void OnUpdate(float dt) {}
	void OnDraw(GRAY_MWCanvas ui) {}
	void OnAction(int control) {}
	void OnTouch(int control, GRAY_EPanelEvent phase, vector position, int wheel) {}
	void OnText(int field, string text, bool saved) {}

	//------------------------------------------------------------------------------------------------
	bool OnBack()
	{
		return false;
	}
}

//! Override OnDraw for a custom layout, or implement the two panes once.
//! A provider chooses its split ratio and controls. No extra launcher entry.
class GRAY_MWAdaptiveApp : GRAY_MWApp
{
	override bool SupportsLandscape()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	float SplitRatio()
	{
		return 0.5;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDraw(GRAY_MWCanvas ui)
	{
		GRAY_MWViewport view = ui.View();
		float split = Math.Clamp(SplitRatio(), 0.1, 0.9);
		DrawPanes(ui, view.Pane(0, split), view.Pane(1, split));
	}

	//------------------------------------------------------------------------------------------------
	void DrawPanes(GRAY_MWCanvas ui, GRAY_MWRect first, GRAY_MWRect second) {}
}

// Keep a canceled keyboard result with the app that requested it, even if
// Home or Recents launches a different provider before the first app resumes.
class GRAY_MWAppResult
{
	int Field;
	string Text;
	bool Saved;
}

//! Private controller. Only the foreground app receives updates and glass events.
//! Navigation requests are deferred until the callback and its touch have finished.
class GRAY_MWAppHost
{
	GRAY_MWSession Session;
	IEntity Body;
	IEntity Device;
	GRAY_MWApp Current;
	string TextTitle;
	int TextLimit;
	protected int m_iApp;
	protected int m_iNext;
	protected bool m_bRequestText;
	protected ref map<int, ref GRAY_MWAppResult> m_Results = new map<int, ref GRAY_MWAppResult>();
	protected int m_iField;
	protected string m_sText;
	protected ref map<int, ref GRAY_MWApp> m_Running = new map<int, ref GRAY_MWApp>();
	protected ref map<int, float> m_ListPositions = new map<int, float>();

	//------------------------------------------------------------------------------------------------
	void GRAY_MWAppHost(GRAY_MWSession session)
	{
		Session = session;
	}

	//------------------------------------------------------------------------------------------------
	bool QueueApp(string id)
	{
		if (m_bRequestText || m_iNext)
			return false;
		if (id == "slider.home")
			m_iNext = -1;
		else
			m_iNext = Session.m_Catalog.Find(id);
		return m_iNext != 0;
	}

	//------------------------------------------------------------------------------------------------
	bool QueueText(int field, string title, string initial, int limit)
	{
		if (m_bRequestText || m_iNext)
			return false;
		m_iField = field;
		TextTitle = title;
		TextLimit = Math.ClampInt(limit, 1, 72);
		m_sText = initial;
		if (m_sText.Length() > TextLimit)
			m_sText = m_sText.Substring(0, TextLimit);
		m_bRequestText = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Reply(bool saved)
	{
		GRAY_MWAppResult reply = new GRAY_MWAppResult();
		reply.Saved = saved;
		reply.Field = m_iField;
		reply.Text = m_sText;
		if (saved)
			reply.Text = Session.m_sDraft;
		m_Results.Set(m_iApp, reply);
	}

	//------------------------------------------------------------------------------------------------
	void Pause()
	{
		if (!Current)
			return;
		if (Session.m_Scroll.m_eList == GRAY_EMWList.APP)
			m_ListPositions.Set(m_iApp, Session.m_Scroll.m_fOffset);
		GRAY_MWApp app = Current;
		Current = null;
		m_iNext = 0;
		m_bRequestText = false;
		app.OnPause();
		Session.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Only return a previously opened, explicitly opted-in app. A glance
	//! never constructs, resumes, or sends input to a stowed app.
	GRAY_MWApp Glance()
	{
		if (!Session || Current || Session.m_eEdit || Session.m_eApp != m_iApp || m_iApp < GRAY_EMWApp.ADDON)
			return null;
		GRAY_MWApp app = m_Running.Get(m_iApp);
		if (app && app.SupportsGlance())
			return app;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	void Dismiss(int index)
	{
		if (index == m_iApp)
		{
			Pause();
			m_iApp = 0;
		}
		GRAY_MWApp app = m_Running.Get(index);
		if (app)
		{
			app.OnClose();
			app.Attach(null);
			m_Running.Remove(index);
		}
		m_Results.Remove(index);
		m_ListPositions.Remove(index);
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		Pause();
		foreach (int key, GRAY_MWApp app : m_Running)
		{
			app.OnClose();
			app.Attach(null);
		}
		m_Running.Clear();
		m_Results.Clear();
		m_ListPositions.Clear();
		Body = null;
		Device = null;
		Session = null;
	}

	//------------------------------------------------------------------------------------------------
	void Sync(bool raised)
	{
		int index = Session.m_eApp;
		bool active = raised && index >= GRAY_EMWApp.ADDON && !Session.m_bLocked && !Session.m_bShade && !Session.m_eEdit && Session.m_bScreen;
		if (Current && (!active || index != m_iApp))
			Pause();
		if (!active || Current || !Body || !Device || Body != SCR_PlayerController.GetLocalControlledEntity())
			return;

		GRAY_MWAppInfo info = Session.m_Catalog.Info(index);
		if (!info || !info.AppType)
			return;
		GRAY_MWApp app = m_Running.Get(index);
		bool create = !app;
		if (create)
		{
			app = GRAY_MWApp.Cast(info.AppType.Spawn());
			if (!app)
				return;
			m_Running.Set(index, app);
			app.Attach(this);
		}
		m_iApp = index;
		Current = app;
		Session.m_Scroll.Restore(GRAY_EMWList.APP, m_ListPositions.Get(index));
		if (create)
			app.OnCreate();
		app.OnResume();
		GRAY_MWAppResult reply = m_Results.Get(index);
		if (reply)
		{
			app.OnText(reply.Field, reply.Text, reply.Saved);
			m_Results.Remove(index);
		}
		Session.m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void Update(float dt, bool pressed)
	{
		if (!Current)
			return;
		if (!pressed && m_bRequestText)
		{
			m_bRequestText = false;
			Session.m_sDraft = m_sText;
			Session.m_eEdit = GRAY_EMWEdit.APP;
			Pause();
		}
		else if (!pressed && m_iNext)
		{
			int next = Math.Max(0, m_iNext);
			m_iNext = 0;
			Session.Launch(next);
		}
		else
			Current.OnUpdate(dt);
	}
}

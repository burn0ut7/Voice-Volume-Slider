//! Private session owned by one in-hand computer. No voice channel is opened by a map.
class GRAY_MWSession
{
	static const int NOTE_LIMIT = 24;
	static const string KEYS = "1234567890QWERTYUIOPASDFGHJKLZXCVBNM.-/";
	GRAY_MWAppCatalog m_Catalog;
	ref GRAY_MWHome m_Home;
	ref GRAY_MWOrientation m_Orientation = new GRAY_MWOrientation();
	ref GRAY_MWAppHost m_Apps;
	ref GRAY_MWComms m_Tak;
	ref GRAY_MWKeyboard m_Keyboard = new GRAY_MWKeyboard();
	protected bool m_bRaised;
	ref GRAY_MWScroll m_Scroll = new GRAY_MWScroll();
	ref GRAY_MWMap m_Map = new GRAY_MWMap();
	ref array<string> m_aNotes = {};
	ref array<int> m_aRecent = {};
	int m_eApp;
	GRAY_EMWEdit m_eEdit;
	protected bool m_bNumberSeed;
	int m_ePrevious;
	string m_sTime;
	string m_sDate;
	string m_sName;
	string m_sDraft;
	string m_sToast;
	bool m_bScreen = true;
	bool m_bLocked = true;
	bool m_bShade;
	bool m_bNight;
	bool m_bGuide;
	bool m_bShowControls;
	bool m_bClock12;
	bool m_bSeconds;
	bool m_bKeepAwake;
	bool m_bGPS = true;
	bool m_bRedraw = true;
	int m_iVolume = 4;
	int m_iBrightness = 9;
	int m_iTimeout = 60;
	int m_iNote = -1;
	float m_fNavigation;
	float m_fVolume;
	float m_fToast;
	float m_fSwipe;
	protected float m_fIdle;
	protected float m_fSample;
	protected float m_fClock;
	protected float m_fHold;
	protected float m_fDouble;
	protected vector m_vFirst;
	protected vector m_vLastTap;
	protected vector m_vRangeStart;
	protected vector m_vPan;
	protected vector m_vLastPan;
	protected int m_iDraftStart;
	protected bool m_bDrag;
	protected bool m_bHorizontal;
	protected int m_iOriginal;
	protected bool m_bFollow;
	protected ref GRAY_MWTarget m_Pressed;
	int m_iRingHover;
	protected float m_fRingHover;

	//------------------------------------------------------------------------------------------------
	void GRAY_MWSession()
	{
		m_Catalog = GRAY_MWAppCatalog.Get();
		m_Home = new GRAY_MWHome();
		m_Map.m_bToolList = m_Home.Layout.ToolList;
		m_Apps = new GRAY_MWAppHost(this);
		m_Tak = new GRAY_MWComms(this);
		PlayerController controller = GetGame().GetPlayerController();
		if (controller)
			m_sName = GetGame().GetPlayerManager().GetPlayerName(controller.GetPlayerId());
		m_sName = GRAY_MWTak.ShortName(m_sName);
		if (m_sName.IsEmpty() || !GRAY_MWTak.ValidText(m_sName, 16))
			m_sName = "SELF";
		SyncClock();
	}

	//------------------------------------------------------------------------------------------------
	void SyncClock()
	{
		int h, m, second, day, month, year;
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity weather;
		if (world)
			weather = world.GetTimeAndWeatherManager();
		if (weather)
		{
			TimeContainer current = weather.GetTime();
			h = current.m_iHours;
			m = current.m_iMinutes;
			second = current.m_iSeconds;
			weather.GetDate(year, month, day);
		}
		else
		{
			System.GetHourMinuteSecond(h, m, second);
			System.GetYearMonthDay(year, month, day);
		}
		string suffix;
		if (m_bClock12)
		{
			suffix = " AM";
			if (h >= 12)
				suffix = " PM";
			h = ((h + 11) % 12) + 1;
		}
		string now = h.ToString(2) + ":" + m.ToString(2);
		if (m_bSeconds)
			now += ":" + second.ToString(2);
		now += suffix;
		if (m_sTime == now)
			return;

		array<string> months = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
		m_sDate = day.ToString() + "  " + months[Math.ClampInt(month - 1, 0, 11)] + "  " + year.ToString();
		m_sTime = now;
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void Notify(string msg)
	{
		m_sToast = msg;
		m_fToast = 1.8;
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void Resume(IEntity body, IEntity phone)
	{
		m_Apps.Body = body;
		m_Tak.CheckSide(body);
		m_Tak.Refresh();
		m_Apps.Device = phone;
		m_Home.End(true);
		m_Map.Locate(body, m_bGPS);
		m_Map.Orient(phone, 0, m_Orientation.Roll);
		SyncClock();
		m_fIdle = 0;
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		Pause();
		m_Apps.Close();
	}

	//------------------------------------------------------------------------------------------------
	// Only public, read-only views can be shown once the holder stows
	// the item. Keep the app's draft, keyboard and hand angle private.
	bool CanMount()
	{
		if (!m_bScreen || m_bLocked || m_Home.Layout.Mount == GRAY_EMWMount.OFF)
			return false;
		return m_Tak.Started || m_eApp == GRAY_EMWApp.COMPASS || m_Apps.Glance() != null;
	}

	//------------------------------------------------------------------------------------------------
	void Reflow()
	{
		CancelTouch();
		m_fDouble = 0;
		m_fNavigation = 0;
		m_Map.Resize(m_Orientation.View);
		m_Home.Wide = m_Orientation.View.Landscape();
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void SyncApp()
	{
		m_Apps.Sync(m_bRaised);
	}

	//------------------------------------------------------------------------------------------------
	void Pause()
	{
		m_Keyboard.Close();
		CancelTouch();
		m_bRaised = false;
		m_Apps.Pause();
		m_bGuide = false;
		m_fNavigation = 0;
		m_fVolume = 0;
		m_fToast = 0;
		m_fDouble = 0;
		m_bShade = false;
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void Power()
	{
		Pause();
		m_bLocked = true;
		m_bScreen = !m_bScreen;
		m_fIdle = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Update(float dt, IEntity body, bool raised)
	{
		m_bRaised = raised;
		if (m_fRingHover > 0)
		{
			m_fRingHover -= dt;
			if (m_fRingHover <= 0 || !raised || !m_Map.Ring())
			{
				m_iRingHover = 0;
				m_fRingHover = 0;
				m_bRedraw = true;
			}
		}
		m_Tak.Update(dt, raised);
		if (m_Pressed)
		{
			m_fHold += dt;
			if (!raised)
				CancelTouch();
			else if (m_Pressed.m_eExpand && !m_bDrag && !m_Pressed.m_bExpanded && m_fHold >= 0.52)
				ExpandMarkerMenu();
			else if (!m_bDrag && !m_Home.Moving && m_fHold >= GRAY_MWHome.HOLD && m_Pressed.m_eAction == GRAY_EMWAction.LAUNCH && (m_eApp == GRAY_EMWApp.HOME || m_eApp == GRAY_EMWApp.DRAWER) && !m_bShade)
			{
				if (m_Home.Start(m_Pressed.m_iValue, m_vFirst, m_eApp == GRAY_EMWApp.DRAWER))
				{
					m_bDrag = true;
					m_bRedraw = true;
					Feedback();
				}
			}
		}
		if (m_Home.Update(dt))
			m_bRedraw = true;
		SyncApp();
		m_Apps.Update(dt, m_Pressed != null);
		m_Keyboard.Update(this);
		if (!m_bScreen)
			return;

		if (raised && m_bKeepAwake && m_eApp == GRAY_EMWApp.TAK && !m_bLocked)
			m_fIdle = 0;
		else
			m_fIdle += dt;
		if (m_iTimeout && m_fIdle >= m_iTimeout && !m_Pressed)
		{
			Power();
			return;
		}
		// Never withdraw a key while the finger that pressed it is still down.
		if (m_fNavigation > 0 && !m_Pressed)
		{
			m_fNavigation = Math.Max(0, m_fNavigation - dt);
			if (!m_fNavigation)
				m_bRedraw = true;
		}
		if (m_fVolume > 0)
		{
			m_fVolume -= dt;
			if (m_fVolume <= 0)
				m_bRedraw = true;
		}
		if (m_fToast > 0)
		{
			m_fToast -= dt;
			if (m_fToast <= 0)
				m_bRedraw = true;
		}
		if (m_fDouble > 0)
			m_fDouble -= dt;
		m_fClock -= dt;
		if (m_fClock <= 0)
		{
			SyncClock();
			m_fClock = 0.5;
		}
		m_fSample -= dt;
		if (m_bLocked || m_bShade || m_eEdit || (m_eApp != GRAY_EMWApp.TAK && m_eApp != GRAY_EMWApp.COMPASS))
			return;
		bool visible = m_eApp == GRAY_EMWApp.COMPASS || m_Tak.UsesMap();
		if (visible && (raised || m_fSample <= 0) && !(m_Pressed && m_Pressed.m_eAction == GRAY_EMWAction.MAP))
		{
			float step = dt;
			if (!raised)
				step = 0;
			if (m_Map.Orient(m_Apps.Device, step, m_Orientation.Roll))
				m_bRedraw = true;
		}
		if (m_fSample > 0)
			return;

		m_fSample = 0.12;
		if (!raised)
			m_fSample = 0.5;
		vector old = m_Map.m_vFix;
		float speed = m_Map.m_fSpeed;
		int leg = m_Map.m_iLeg;
		m_Map.Locate(body, m_bGPS);
		if (vector.DistanceSq(old, m_Map.m_vFix) > 0.01 || Math.AbsFloat(speed - m_Map.m_fSpeed) > 0.1 || leg != m_Map.m_iLeg)
			m_bRedraw = true;
		if (!m_Map.m_sNotice.IsEmpty())
		{
			Notify(m_Map.m_sNotice);
			m_Map.m_sNotice = "";
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Feedback()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || m_iVolume <= 0)
			return;
		Gray_VoiceSlider mixer = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (mixer)
			mixer.GRAY_HandsetClick(m_iVolume);
	}

	//------------------------------------------------------------------------------------------------
	void Key(int key)
	{
		m_fIdle = 0;
		if (key == GRAY_MilkyWayComponent.SIDE)
		{
			Power();
			return;
		}
		if (key == GRAY_MilkyWayComponent.BACK || key == GRAY_MilkyWayComponent.HOME)
		{
			if (!m_bScreen || m_bLocked)
				return;
			CancelTouch();
			if (key == GRAY_MilkyWayComponent.BACK)
				Back();
			else
				Launch(GRAY_EMWApp.HOME);
			Feedback();
			return;
		}
		if (key == GRAY_MilkyWayComponent.LOUDER)
			m_iVolume = Math.Min(10, m_iVolume + 1);
		else if (key == GRAY_MilkyWayComponent.QUIETER)
			m_iVolume = Math.Max(0, m_iVolume - 1);
		else
			return;
		m_fVolume = 1.75;
		m_bRedraw = true;
		Feedback();
	}

	//------------------------------------------------------------------------------------------------
	void Launch(int app)
	{
		m_Keyboard.Close();
		m_fNavigation = 0;
		if (app >= GRAY_EMWApp.ADDON && !m_Catalog.Info(app))
			app = GRAY_EMWApp.HOME;
		if (m_eEdit == GRAY_EMWEdit.APP)
			StopEditing();
		if (m_eApp != app)
			m_Apps.Pause();
		m_bRedraw = true;
		m_eEdit = GRAY_EMWEdit.NONE;
		m_bShade = false;
		m_fVolume = 0;
		m_fToast = 0;
		m_fSample = 0;
		m_eApp = app;
		if (app == GRAY_EMWApp.TAK)
			m_Tak.Start();
		if (!m_Catalog.Info(app))
			return;
		m_aRecent.RemoveItemOrdered(app);
		m_aRecent.InsertAt(app, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Back()
	{
		m_fNavigation = 0;
		if (m_bShade)
			m_bShade = false;
		else if (m_eEdit)
			StopEditing();
		else if (m_Apps.Current && m_Apps.Current.OnBack())
			m_bRedraw = true;
		else if (m_eApp == GRAY_EMWApp.ABOUT)
			Launch(GRAY_EMWApp.SETTINGS);
		else if (m_eApp == GRAY_EMWApp.RECENT)
			Launch(m_ePrevious);
		else if (m_eApp != GRAY_EMWApp.TAK || (!m_Tak.Back() && !m_Map.Back()))
			Launch(GRAY_EMWApp.HOME);
	}

	//------------------------------------------------------------------------------------------------
	protected void StopEditing()
	{
		m_Keyboard.Close();
		if (m_eEdit == GRAY_EMWEdit.APP)
			m_Apps.Reply(false);
		m_eEdit = GRAY_EMWEdit.NONE;
	}

	//------------------------------------------------------------------------------------------------
	bool CanType()
	{
		return m_bRaised && m_bScreen && !m_bLocked && !m_bShade && m_eEdit != GRAY_EMWEdit.NONE
			&& m_Apps.Body && m_Apps.Body == SCR_PlayerController.GetLocalControlledEntity();
	}

	//------------------------------------------------------------------------------------------------
	protected void StartGrid(vector point)
	{
		StartNumber(GRAY_EMWEdit.GRID, GRAY_MWMap.Grid(point));
	}

	//------------------------------------------------------------------------------------------------
	protected void StartNumber(GRAY_EMWEdit edit, string seed)
	{
		m_eEdit = edit;
		m_sDraft = seed;
		m_bNumberSeed = true;
	}

	//------------------------------------------------------------------------------------------------
	void TypeText(string text)
	{
		if (!CanType())
			return;

		m_fIdle = 0;
		bool grid = m_eEdit == GRAY_EMWEdit.GRID;
		// Enter accepts the suggested number. Starting a new value
		// replaces it, while Backspace or a mid-field edit keeps the rest.
		bool seeded = grid || m_eEdit == GRAY_EMWEdit.POLAR || m_eEdit == GRAY_EMWEdit.POINT_HEIGHT;
		bool replace = seeded && m_bNumberSeed && text.Length() > m_sDraft.Length() && text.StartsWith(m_sDraft);
		if (replace)
			text = text.Substring(m_sDraft.Length(), text.Length() - m_sDraft.Length());
		string draft = GRAY_MWText.Filter(text, TextLimit(), grid);
		if (replace && draft.Trim().IsEmpty())
			return;
		if (m_sDraft == draft)
			return;
		m_bNumberSeed = false;
		if (m_sToast == "Invalid map grid" || m_sToast == "Invalid number" || m_sToast == "Empty entry")
			m_fToast = 0;
		m_sDraft = draft;
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	void FinishText(bool save)
	{
		if (!CanType())
			return;
		CancelTouch();
		m_fIdle = 0;
		m_fNavigation = 0;
		m_bRedraw = true;
		if (save)
			SaveText();
		else
			StopEditing();
	}

	//------------------------------------------------------------------------------------------------
	int TextLimit()
	{
		if (m_eEdit == GRAY_EMWEdit.TAK)
			return m_Tak.Limit();
		if (m_eEdit == GRAY_EMWEdit.APP)
			return m_Apps.TextLimit;
		if (m_eEdit == GRAY_EMWEdit.PREFIX)
			return 8;
		if (m_eEdit == GRAY_EMWEdit.POLAR || m_eEdit == GRAY_EMWEdit.POINT_HEIGHT)
			return 10;
		if (m_eEdit == GRAY_EMWEdit.NOTE || m_eEdit == GRAY_EMWEdit.ROUTE_REMARKS || m_eEdit == GRAY_EMWEdit.POINT_REMARKS)
			return 72;
		return 14;
	}

	//------------------------------------------------------------------------------------------------
	protected void SaveText()
	{
		m_sDraft.TrimInPlace();
		if (m_eEdit == GRAY_EMWEdit.PREF_SEARCH)
		{
			m_Map.m_iPreferencePage = 0;
			m_Map.m_sPreferenceFilter = m_sDraft;
			m_Map.m_sPreferenceFilter.ToUpper();
			m_Scroll.Restore(GRAY_EMWList.PREFERENCES, 0);
			m_eEdit = GRAY_EMWEdit.NONE;
			return;
		}
		if (m_bNumberSeed && ((m_eEdit == GRAY_EMWEdit.GRID && m_Map.EditPoint()) || m_eEdit == GRAY_EMWEdit.POINT_HEIGHT || m_eEdit == GRAY_EMWEdit.POLAR))
		{
			// The suggested text is rounded for the display. Enter alone
			// must not move a fix or overwrite its precise elevation.
			m_eEdit = GRAY_EMWEdit.NONE;
			return;
		}
		if (m_eEdit == GRAY_EMWEdit.GRID)
		{
			if (!m_Map.EnterGrid(m_sDraft))
			{
				Notify("Invalid map grid");
				return;
			}
			m_eEdit = GRAY_EMWEdit.NONE;
			return;
		}
		if (m_eEdit == GRAY_EMWEdit.POLAR)
		{
			if (m_Map.m_Polar && !m_Map.m_Polar.Enter(m_sDraft))
			{
				Notify("Invalid number");
				return;
			}
			m_eEdit = GRAY_EMWEdit.NONE;
			return;
		}
		if (m_eEdit == GRAY_EMWEdit.POINT_HEIGHT || m_eEdit == GRAY_EMWEdit.POINT_REMARKS)
		{
			GRAY_MWPoint point = m_Map.EditPoint();
			if (point && point != m_Map.m_RedX)
			{
				if (m_eEdit == GRAY_EMWEdit.POINT_REMARKS)
					point.m_sRemarks = m_sDraft;
				else
				{
					float height;
					if (!GRAY_MWPolar.ReadNumber(m_sDraft, true, height) || Math.AbsFloat(height) > 100000)
					{
						Notify("Invalid number");
						return;
					}
					if (!m_Home.Layout.MetricAltitude)
						height /= 3.28084;
					m_Map.SetPointHeight(height);
				}
			}
			m_eEdit = GRAY_EMWEdit.NONE;
			return;
		}
		if (m_eEdit == GRAY_EMWEdit.PREFIX)
		{
			m_Map.m_sPrefix = m_sDraft;
			m_eEdit = GRAY_EMWEdit.NONE;
			return;
		}
		if (m_eEdit == GRAY_EMWEdit.TAK)
		{
			m_eEdit = GRAY_EMWEdit.NONE;
			m_Tak.Commit(m_sDraft);
			return;
		}
		if (m_sDraft.IsEmpty() && m_eEdit != GRAY_EMWEdit.APP && m_eEdit != GRAY_EMWEdit.ROUTE_REMARKS)
		{
			Notify("Empty entry");
			return;
		}
		if (m_eEdit == GRAY_EMWEdit.APP)
			m_Apps.Reply(true);
		else if (m_eEdit == GRAY_EMWEdit.BOOKMARK)
		{
			m_Map.SaveView(m_sDraft);
			if (m_Map.m_iViewEdit < 0)
				m_Scroll.Restore(GRAY_EMWList.FAVORITES, 0);
		}
		else if (m_eEdit == GRAY_EMWEdit.DRAW_NAME && m_Map.m_Graphics.Current)
			m_Map.m_Graphics.Current.Name = m_sDraft;
		else if (m_eEdit == GRAY_EMWEdit.ROUTE_NAME && !m_Map.m_aRoute.IsEmpty())
			m_Map.m_Route.Name = m_sDraft;
		else if (m_eEdit == GRAY_EMWEdit.ROUTE_REMARKS && !m_Map.m_aRoute.IsEmpty())
			m_Map.m_Route.Remarks = m_sDraft;
		else if (m_eEdit == GRAY_EMWEdit.CALLSIGN)
			m_sName = m_sDraft;
		else if (m_eEdit == GRAY_EMWEdit.POINT && m_Map.m_Selected)
			m_Map.m_Selected.m_sName = m_sDraft;
		else if (m_eEdit == GRAY_EMWEdit.NOTE)
		{
			if (m_iNote < 0 && m_aNotes.Count() < NOTE_LIMIT)
				m_aNotes.InsertAt(m_sDraft, 0);
			else if (m_aNotes.IsIndexValid(m_iNote))
				m_aNotes[m_iNote] = m_sDraft;
		}
		m_eEdit = GRAY_EMWEdit.NONE;
	}

	//------------------------------------------------------------------------------------------------
	protected void FocusItem(int id)
	{
		if (id == GRAY_MWMap.RED_CONTACT && m_Map.m_bRedActive && m_Map.m_RedX)
			m_Map.Focus(m_Map.m_RedX.m_vPosition, true);
		else if (id == -1 && m_Map.m_bLocated)
			m_Map.Focus(m_Map.m_vFix, true);
		else if (id > 0 && m_Map.m_aPoints.IsIndexValid(id - 1))
			m_Map.Focus(m_Map.m_aPoints[id - 1].m_vPosition, true);
		else if (id < -1)
		{
			GRAY_MWContact peer = m_Tak.Peers.Get(-id - 1);
			if (peer && peer.Located(GRAY_MWTak.Now()))
				m_Map.Focus(peer.Position, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void MapSetting(GRAY_EMWAction action, int value)
	{
		GRAY_MWLayout profile = m_Home.Layout;
		switch (action)
		{
			case GRAY_EMWAction.SET_CHOICE:
				if (value < 0 || value > 3 || m_Map.m_eSheet != GRAY_EMWSheet.PREFERENCES)
					return;
				switch (m_Map.m_eChoice)
				{
					case GRAY_EMWChoice.ALTITUDE: profile.MetricAltitude = value == 1; break;
					case GRAY_EMWChoice.SPEED: profile.SpeedUnits = value; break;
					case GRAY_EMWChoice.HEADING: profile.Cardinal = value == 1; break;
					case GRAY_EMWChoice.BEARING: profile.Mils = value == 1; break;
					case GRAY_EMWChoice.HOLD: profile.HoldAction = value; break;
					default: return;
				}
				m_Map.m_eChoice = GRAY_EMWChoice.NONE;
				break;
			case GRAY_EMWAction.MAP_RETICLE: profile.CenterReticle = !profile.CenterReticle; break;
			case GRAY_EMWAction.MAP_SCALE: profile.HideScale = !profile.HideScale; break;
			case GRAY_EMWAction.ZOOM_KEYS: profile.HideZoom = !profile.HideZoom; break;
			case GRAY_EMWAction.GRID_LIST:
				m_Map.Choose(action, value);
				profile.ToolList = m_Map.m_bToolList;
				break;
			case GRAY_EMWAction.EDIT_TOOLS:
				m_Map.Choose(action, value);
				if (m_Map.m_bEditTools)
					return;
				profile.ToolOrder.Copy(m_Map.m_aToolOrder);
				break;
			case GRAY_EMWAction.TOOLBARS:
				m_Map.Choose(action, value);
				if (!value)
					return;
				profile.ToolOrder.Clear();
				break;
		}
		if (!profile.Save())
			Notify("Map preferences not saved");
	}

	//------------------------------------------------------------------------------------------------
	protected void Activate(GRAY_EMWAction action, int value, vector pos)
	{
		bool held = m_fHold >= 0.52;
		if (m_eApp == GRAY_EMWApp.TAK && !m_eEdit)
		{
			if (action == GRAY_EMWAction.TAK && value == GRAY_EMWTakCommand.CONTACTS && m_Tak.View == GRAY_EMWTakView.CONTACTS)
			{
				m_Tak.Map();
				return;
			}
			if (action == GRAY_EMWAction.TOOLS || action == GRAY_EMWAction.PIN || action == GRAY_EMWAction.OBJECTS || action == GRAY_EMWAction.LAYERS || action == GRAY_EMWAction.HOUND || action == GRAY_EMWAction.QUICK || action == GRAY_EMWAction.SELF || (action == GRAY_EMWAction.COMPASS && held))
				m_Tak.Map();
		}
		if (action >= GRAY_EMWAction.TAK && action <= GRAY_EMWAction.WAVE)
		{
			m_Tak.Activate(action, value, m_fHold);
			return;
		}
		if (action == GRAY_EMWAction.MARK_GRID || action == GRAY_EMWAction.POINT_HEIGHT || action == GRAY_EMWAction.POINT_REMARKS)
		{
			GRAY_MWPoint anchor = m_Map.EditPoint();
			if (!anchor)
				return;
			m_Map.m_eBranch = GRAY_EMWBranch.NONE;
			if (action == GRAY_EMWAction.MARK_GRID)
				StartGrid(anchor.m_vPosition);
			else if (action == GRAY_EMWAction.POINT_HEIGHT)
			{
				float elevation = anchor.m_vPosition[1];
				if (!m_Home.Layout.MetricAltitude)
					elevation *= 3.28084;
				StartNumber(GRAY_EMWEdit.POINT_HEIGHT, elevation.ToString(0, 2));
			}
			else
			{
				m_eEdit = GRAY_EMWEdit.POINT_REMARKS;
				m_sDraft = anchor.m_sRemarks;
			}
			return;
		}
		if (action >= GRAY_EMWAction.MARK_MORE && action <= GRAY_EMWAction.RED_NAV)
		{
			m_Map.MarkAction(action, value);
			return;
		}
		if (action >= GRAY_EMWAction.POLAR_FIELD && action <= GRAY_EMWAction.POLAR_APPLY)
		{
			GRAY_MWPolar polar = m_Map.m_Polar;
			if (!polar || m_Map.m_eSheet != GRAY_EMWSheet.POLAR)
				return;
			switch (action)
			{
				case GRAY_EMWAction.POLAR_FIELD:
					polar.Field = value;
					StartNumber(GRAY_EMWEdit.POLAR, polar.Value(value));
					break;
				case GRAY_EMWAction.POLAR_UNIT:
					if (value == 0)
						polar.Mils = !polar.Mils;
					else
						polar.Kilometres = !polar.Kilometres;
					break;
				case GRAY_EMWAction.POLAR_MODE: polar.Output = value; break;
				case GRAY_EMWAction.POLAR_KIND: polar.Kind = value; break;
				case GRAY_EMWAction.POLAR_APPLY: m_Map.ApplyPolar(); break;
			}
			return;
		}
		switch (action)
		{
			case GRAY_EMWAction.WAKE: Power(); break;
			case GRAY_EMWAction.ROTATE: m_Orientation.Step(); break;
			case GRAY_EMWAction.POWER: Power(); break;
			case GRAY_EMWAction.UNLOCK: m_bLocked = false; break;
			case GRAY_EMWAction.HOME: Launch(GRAY_EMWApp.HOME); break;
			case GRAY_EMWAction.BACK: Back(); break;
			case GRAY_EMWAction.DRAWER: Launch(GRAY_EMWApp.DRAWER); break;
			case GRAY_EMWAction.DESK_PAGE: m_Home.Go(value); break;
			case GRAY_EMWAction.APP_BUTTON:
				if (m_Apps.Current)
					m_Apps.Current.OnAction(value);
				break;
			case GRAY_EMWAction.RECENTS:
				if (m_eApp == GRAY_EMWApp.RECENT)
					Launch(m_ePrevious);
				else
				{
					m_ePrevious = m_eApp;
					Launch(GRAY_EMWApp.RECENT);
				}
				break;
			case GRAY_EMWAction.LAUNCH:
				if ((m_eApp == GRAY_EMWApp.TAK && m_Map.m_eSheet == GRAY_EMWSheet.TOOLS) || (m_eApp == GRAY_EMWApp.COMPASS && value == GRAY_EMWApp.TAK))
					m_Map.m_eSheet = GRAY_EMWSheet.NONE;
				Launch(value);
				break;
			case GRAY_EMWAction.GUIDES: m_bShowControls = !m_bShowControls; break;
			case GRAY_EMWAction.DISMISS:
				m_Apps.Dismiss(value);
				m_aRecent.RemoveItemOrdered(value);
				if (value == m_ePrevious)
					m_ePrevious = GRAY_EMWApp.HOME;
				if (value == GRAY_EMWApp.TAK)
				{
					m_Map.Cancel();
					m_Map.ClearRed(true);
					m_Tak.Leave();
					m_Tak.Logbook.Stop();
					m_Tak.Map();
				}
				if (m_eApp == value || m_aRecent.IsEmpty())
					Launch(GRAY_EMWApp.HOME);
				break;
			case GRAY_EMWAction.SHADE: m_bShade = !m_bShade; break;
			case GRAY_EMWAction.SOUND:
				if (m_iVolume)
					m_iVolume = 0;
				else
					m_iVolume = 5;
				break;
			case GRAY_EMWAction.GPS:
				m_bGPS = !m_bGPS;
				// The shade can restore GPS over a wheel pinned to a distant fix.
				m_Map.m_bFollow = m_bGPS && !m_Map.RingPoint();
				m_Map.Locate(SCR_PlayerController.GetLocalControlledEntity(), m_bGPS);
				m_Tak.PublishProfile();
				break;
			case GRAY_EMWAction.TIMEOUT:
				if (!m_iTimeout)
					m_iTimeout = 30;
				else if (m_iTimeout == 30)
					m_iTimeout = 60;
				else if (m_iTimeout == 60)
					m_iTimeout = 180;
				else
					m_iTimeout = 0;
				break;
			case GRAY_EMWAction.PAGE:
				if (value == 0)
					m_Scroll.Set(0);
				else
					m_Scroll.Set(m_Scroll.m_fOffset + value * (m_Scroll.m_fBottom - m_Scroll.m_fTop - 116));
				break;
			case GRAY_EMWAction.CLOCK: m_bClock12 = !m_bClock12; SyncClock(); break;
			case GRAY_EMWAction.SECONDS: m_bSeconds = !m_bSeconds; SyncClock(); break;
			case GRAY_EMWAction.MOUNT:
				m_Home.Layout.Mount = (m_Home.Layout.Mount + 1) % 3;
				if (!m_Home.Layout.Save())
					Notify("Mount setting not saved");
				else if (m_Home.Layout.Mount == GRAY_EMWMount.FREELOOK)
					Notify("Stow and use freelook");
				else if (m_Home.Layout.Mount == GRAY_EMWMount.AUTO)
					Notify("Stow and look down");
				break;
			case GRAY_EMWAction.AWAKE: m_bKeepAwake = !m_bKeepAwake; break;
			case GRAY_EMWAction.HEADING:
				if (m_bGPS)
					m_Map.m_bTrackUp = !m_Map.m_bTrackUp;
				else
					Notify("Location off");
				break;
			case GRAY_EMWAction.NIGHT: m_bNight = !m_bNight; break;
			case GRAY_EMWAction.DEVICE: Launch(GRAY_EMWApp.ABOUT); break;
			case GRAY_EMWAction.CALLSIGN:
				m_eEdit = GRAY_EMWEdit.CALLSIGN;
				m_sDraft = m_sName;
				break;
			case GRAY_EMWAction.RENAME:
				if (m_Map.m_Selected)
				{
					m_eEdit = GRAY_EMWEdit.POINT;
					m_sDraft = m_Map.m_Selected.m_sName;
				}
				break;
			case GRAY_EMWAction.EDIT_NOTE:
				m_iNote = value;
				m_sDraft = "";
				if (m_aNotes.IsIndexValid(value))
					m_sDraft = m_aNotes[value];
				m_eEdit = GRAY_EMWEdit.NOTE;
				break;
			case GRAY_EMWAction.ERASE_NOTE:
				if (m_aNotes.IsIndexValid(m_iNote))
					m_aNotes.RemoveOrdered(m_iNote);
				m_eEdit = GRAY_EMWEdit.NONE;
				break;
			case GRAY_EMWAction.TYPE:
				if (m_sDraft.Length() < TextLimit() && value >= 0 && value < KEYS.Length())
					TypeText(m_sDraft + KEYS[value]);
				break;
			case GRAY_EMWAction.SPACE:
				if (m_sDraft.Length() < TextLimit())
					TypeText(m_sDraft + " ");
				break;
			case GRAY_EMWAction.BACKSPACE:
				if (m_fHold >= 0.55)
					TypeText("");
				else if (!m_sDraft.IsEmpty())
					TypeText(GRAY_MWText.Clip(m_sDraft, m_sDraft.Length() - 1));
				break;
			case GRAY_EMWAction.ABORT: StopEditing(); break;
			case GRAY_EMWAction.SAVE: SaveText(); break;
			case GRAY_EMWAction.DRAW_NAME:
				if (m_Map.m_Graphics.Current)
				{
					m_sDraft = m_Map.m_Graphics.Current.Name;
					m_eEdit = GRAY_EMWEdit.DRAW_NAME;
				}
				break;
			case GRAY_EMWAction.ROUTE_NAME:
				m_sDraft = m_Map.m_Route.Name;
				m_eEdit = GRAY_EMWEdit.ROUTE_NAME;
				break;
			case GRAY_EMWAction.ROUTE_REMARKS:
				m_sDraft = m_Map.m_Route.Remarks;
				m_eEdit = GRAY_EMWEdit.ROUTE_REMARKS;
				break;
			case GRAY_EMWAction.PREFIX:
				m_sDraft = m_Map.m_sPrefix;
				m_eEdit = GRAY_EMWEdit.PREFIX;
				break;
			case GRAY_EMWAction.GRID_ENTRY:
				StartGrid(m_Map.m_vCenter);
				break;
			case GRAY_EMWAction.SAVE_VIEW:
				if (m_Map.m_aViews.Count() >= 24)
					break;
				m_Map.m_iViewEdit = -1;
				m_sDraft = "";
				m_eEdit = GRAY_EMWEdit.BOOKMARK;
				break;
			case GRAY_EMWAction.EDIT_VIEW:
				if (!m_Map.m_aViews.IsIndexValid(value))
					break;
				m_Map.m_iViewEdit = value;
				m_sDraft = m_Map.m_aViews[value].Name;
				m_eEdit = GRAY_EMWEdit.BOOKMARK;
				break;
			case GRAY_EMWAction.PREF_SEARCH:
				m_sDraft = m_Map.m_sPreferenceFilter;
				m_eEdit = GRAY_EMWEdit.PREF_SEARCH;
				break;
			case GRAY_EMWAction.PREFERENCES:
				m_Scroll.Restore(GRAY_EMWList.PREFERENCES, 0);
				m_Map.Choose(action, value);
				break;
			case GRAY_EMWAction.MAP_CHOICE:
				m_Map.m_eChoice = value;
				break;
			case GRAY_EMWAction.SET_CHOICE:
			case GRAY_EMWAction.MAP_RETICLE:
			case GRAY_EMWAction.MAP_SCALE:
			case GRAY_EMWAction.ZOOM_KEYS:
			case GRAY_EMWAction.EDIT_TOOLS:
			case GRAY_EMWAction.GRID_LIST:
			case GRAY_EMWAction.TOOLBARS:
				MapSetting(action, value);
				break;
			case GRAY_EMWAction.FOCUS: FocusItem(value); break;
			case GRAY_EMWAction.FIX_MODE:
				m_Map.m_bTrackUp = m_Map.m_bLocated && value == 1;
				m_Map.Cancel();
				break;
			case GRAY_EMWAction.MAP:
				if (value && ((!m_bDrag && !held) || m_Map.CanLinkRange()))
				{
					m_fDouble = 0;
					if (m_Tak.Nearby.Count() > 1)
						m_Tak.Open(GRAY_EMWTakView.NEARBY);
					else
					{
						if (value >= -1)
							m_Tak.Map();
						m_Tak.Pick(value);
					}
				}
				else if (value == GRAY_MWMap.RED_CONTACT && held && m_Map.m_bRedActive)
				{
					m_Tak.Map();
					m_Map.FineAdjust(m_Map.m_RedX);
					m_fDouble = 0;
				}
				else if (value > 0 && held && m_Map.m_aPoints.IsIndexValid(value - 1))
				{
					m_Tak.Map();
					m_Map.m_Selected = m_Map.m_aPoints[value - 1];
					m_Map.Tool(GRAY_EMWTool.MOVE);
					m_fDouble = 0;
				}
				else if (held && (m_Map.m_eTool == GRAY_EMWTool.PIN || m_Map.m_eTool == GRAY_EMWTool.CASEVAC || m_Map.m_eTool == GRAY_EMWTool.QUICK_NAV))
				{
					StartGrid(m_Map.Ground(pos));
				}
				else if (m_fDouble > 0 && vector.Distance(pos, m_vLastTap) < 55 && m_Map.m_eTool == GRAY_EMWTool.PAN && m_fHold < 0.45)
				{
					m_Map.Zoom(1, pos);
					m_fDouble = 0;
				}
				else
				{
					bool ordinary = m_Map.m_eTool == GRAY_EMWTool.PAN && m_fHold < 0.52;
					if (m_Tak.View == GRAY_EMWTakView.NEARBY && m_Map.CanLinkRange())
						m_Tak.Map();
					m_Map.Touch(pos, held, m_Home.Layout.HoldAction);
					if (ordinary && m_Map.m_eSheet == GRAY_EMWSheet.NONE)
					{
						m_vLastTap = pos;
						m_fDouble = 0.32;
					}
				}
				break;
			default:
				if (m_eApp == GRAY_EMWApp.TAK)
					m_Map.Choose(action, value, held);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Guide(bool visible)
	{
		if (m_bGuide == visible)
			return;
		m_bGuide = visible;
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWTarget Focus(GRAY_MWCanvas display, vector pos)
	{
		if (m_Home.Moving || (m_bDrag && m_eApp == GRAY_EMWApp.HOME))
			return null;
		if (m_Pressed && m_bDrag && (m_Pressed.m_bRow || m_Pressed.m_eAction == GRAY_EMWAction.MAP))
			return null;
		GRAY_MWTarget target = m_Pressed;
		if (!target || target.m_bExpanded)
			target = display.Hit(pos);
		// The equipment HUD only supports rectangular bounds. Paint curved
		// controls on the glass and expire focus if the cursor leaves it.
		int hover;
		if (target && m_Map.Ring())
		{
			hover = target.RingIndex();
			if (hover)
				target = null;
		}
		if (hover != m_iRingHover)
		{
			m_iRingHover = hover;
			m_bRedraw = true;
		}
		if (hover)
			m_fRingHover = 0.15;
		else
			m_fRingHover = 0;
		return target;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWTarget Pressed()
	{
		if (m_bDrag)
			return null;
		return m_Pressed;
	}

	//------------------------------------------------------------------------------------------------
	void CancelTouch()
	{
		if (m_Pressed)
		{
			if (m_Pressed.m_eAction == GRAY_EMWAction.APP_TOUCH && m_Apps.Current)
				m_Apps.Current.OnTouch(m_Pressed.m_iValue, GRAY_EPanelEvent.CANCEL, m_Pressed.Local(m_vFirst), 0);
			if (m_Home.Moving || m_eApp == GRAY_EMWApp.HOME)
				m_Home.End(true);
			if (m_Pressed.m_bRow || m_Pressed.m_eAction == GRAY_EMWAction.SCROLL)
				m_Scroll.Cancel();
			if (m_Pressed.m_eAction == GRAY_EMWAction.RANGE_END && m_Map.m_aMeasure.IsIndexValid(m_Pressed.m_iValue))
				m_Map.m_aMeasure[m_Pressed.m_iValue] = m_vRangeStart;
			RestoreLevel();
		}
		if (m_Pressed && m_bDrag && m_Pressed.m_eAction == GRAY_EMWAction.MAP)
		{
			if (m_Map.Sketching() && m_iDraftStart < m_Map.m_aDraft.Count())
				m_Map.m_aDraft.Resize(m_iDraftStart);
			m_Map.m_vCenter = m_vPan;
			m_Map.m_bFollow = m_bFollow;
		}
		m_Pressed = null;
		m_bDrag = false;
		m_fSwipe = 0;
		m_bRedraw = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreLevel()
	{
		if (m_Pressed.m_eAction == GRAY_EMWAction.LIGHT)
			m_iBrightness = m_iOriginal;
		if (m_Pressed.m_eAction == GRAY_EMWAction.LEVEL)
			m_iVolume = m_iOriginal;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Slide(vector pos)
	{
		if (m_Pressed.m_eAction != GRAY_EMWAction.LEVEL && m_Pressed.m_eAction != GRAY_EMWAction.LIGHT)
			return false;

		float level = (pos[0] - m_Pressed.m_fX - 24) / (m_Pressed.m_fWidth - 48);
		if (m_Pressed.m_iValue)
		{
			level = 1 - (pos[1] - m_Pressed.m_fY - 24) / (m_Pressed.m_fHeight - 48);
			m_fVolume = 2;
		}
		int amount = Math.Round(10 * Math.Clamp(level, 0, 1));
		if (m_Pressed.m_eAction == GRAY_EMWAction.LIGHT)
			m_iBrightness = Math.Max(1, amount);
		else
			m_iVolume = amount;
		m_bRedraw = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void DropApp()
	{
		int slot = m_Home.Target;
		bool cancel = slot < 0;
		if (!cancel)
		{
			if (!m_Home.Layout.Move(m_Home.Moving, slot))
				Notify("Layout not saved");
			if (m_Home.FromDrawer)
				Launch(GRAY_EMWApp.HOME);
			Feedback();
		}
		m_Home.End(cancel);
		m_Pressed = null;
		m_bDrag = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ExpandMarkerMenu()
	{
		if (!m_Map.RingPoint())
			return;
		m_Pressed.m_bExpanded = true;
		m_Map.m_eBranch = m_Pressed.m_eExpand;
		m_bRedraw = true;
		Feedback();
	}

	//------------------------------------------------------------------------------------------------
	void Input(GRAY_MWCanvas display, GRAY_EPanelEvent phase, vector pos, int delta)
	{
		if (phase == GRAY_EPanelEvent.CANCEL)
		{
			CancelTouch();
			return;
		}

		m_fIdle = 0;
		GRAY_MWTarget hit = display.Hit(pos);
		if (phase == GRAY_EPanelEvent.TURN)
		{
			if (m_Pressed)
				return;
			if (hit && hit.m_eAction == GRAY_EMWAction.APP_TOUCH && m_Apps.Current)
			{
				m_Apps.Current.OnTouch(hit.m_iValue, phase, hit.Local(pos), delta);
				m_bRedraw = true;
			}
			else if (m_eApp == GRAY_EMWApp.HOME && !m_bLocked && !m_bShade && m_bScreen && m_Orientation.View.InApp(pos))
			{
				m_Home.Go(m_Home.Page - delta);
				m_bRedraw = true;
			}
			else if (hit && hit.m_eAction == GRAY_EMWAction.MAP)
			{
				m_Map.Zoom(delta, pos);
				m_bRedraw = true;
			}
			else if (m_Scroll.m_eList && m_Scroll.m_fLimit && !m_bShade && !m_Pressed && m_Orientation.View.InApp(pos))
			{
				m_Scroll.Set(m_Scroll.m_fOffset - delta * 132);
				m_bRedraw = true;
			}
			return;
		}
		if (phase == GRAY_EPanelEvent.PRESS)
		{
			CancelTouch();
			if (m_fNavigation > 0 && pos[1] < m_Orientation.View.Bottom())
			{
				m_fNavigation = 0;
				m_bRedraw = true;
			}
			if (!hit)
				return;
			m_fToast = 0;
			m_Pressed = hit;
			hit.m_bExpanded = false;
			m_vFirst = pos;
			m_fHold = 0;
			m_vPan = m_Map.m_vCenter;
			m_vLastPan = vector.Zero;
			m_iDraftStart = m_Map.m_aDraft.Count();
			if (hit.m_eAction == GRAY_EMWAction.RANGE_END && m_Map.m_aMeasure.IsIndexValid(hit.m_iValue))
				m_vRangeStart = m_Map.m_aMeasure[hit.m_iValue];
			m_bFollow = m_Map.m_bFollow;
			m_bHorizontal = false;
			if (hit.m_eAction == GRAY_EMWAction.APP_TOUCH && m_Apps.Current)
			{
				m_Apps.Current.OnTouch(hit.m_iValue, phase, hit.Local(pos), delta);
				return;
			}
			if (hit.m_bRow || hit.m_eAction == GRAY_EMWAction.SCROLL)
				m_Scroll.Press(hit.Local(pos)[1], hit.m_eAction == GRAY_EMWAction.SCROLL);
			m_iOriginal = m_iVolume;
			if (hit.m_eAction == GRAY_EMWAction.LIGHT)
				m_iOriginal = m_iBrightness;
			if (!hit.m_bRow)
				Slide(pos);
			return;
		}
		if (!m_Pressed)
			return;

		vector motion = pos - m_vFirst;
		GRAY_EMWAction action = m_Pressed.m_eAction;
		// A projected fingertip can drift several pixels as the hand moves.
		// Only map contacts get this allowance. Blank map drags start immediately.
		float dragLimit = 1225;
		if (action == GRAY_EMWAction.MAP || action == GRAY_EMWAction.RANGE_END)
			dragLimit = 25;
		if (action == GRAY_EMWAction.MAP && m_Pressed.m_iValue)
			dragLimit = 18 * 18;
		if (motion.LengthSq() > dragLimit)
			m_bDrag = true;
		int value = m_Pressed.m_iValue;
		if (action == GRAY_EMWAction.APP_TOUCH)
		{
			vector localTouch = m_Pressed.Local(pos);
			if (phase == GRAY_EPanelEvent.RELEASE)
			{
				m_Pressed = null;
				m_bDrag = false;
			}
			if (m_Apps.Current)
				m_Apps.Current.OnTouch(value, phase, localTouch, delta);
			m_bRedraw = true;
			return;
		}
		if (m_Home.Moving)
		{
			m_Home.Move(pos);
			if (phase == GRAY_EPanelEvent.RELEASE)
				DropApp();
			m_bRedraw = true;
			return;
		}
		if (m_eApp == GRAY_EMWApp.HOME && !m_bShade && (action == GRAY_EMWAction.DESKTOP || action == GRAY_EMWAction.LAUNCH || action == GRAY_EMWAction.DESK_PAGE || action == GRAY_EMWAction.DRAWER) && m_bDrag)
		{
			bool release = phase == GRAY_EPanelEvent.RELEASE;
			if (Math.AbsFloat(motion[0]) >= Math.AbsFloat(motion[1]))
				m_Home.Swipe(motion[0], release);
			else
			{
				m_Home.End(false);
				if (release && motion[1] < -125)
					Launch(GRAY_EMWApp.DRAWER);
				else if (release && motion[1] > 125)
					m_bShade = true;
			}
			if (release)
			{
				m_Pressed = null;
				m_bDrag = false;
			}
			m_bRedraw = true;
			return;
		}
		if (m_Pressed.m_bRow || action == GRAY_EMWAction.SCROLL)
		{
			if (m_Pressed.m_bRow && Math.AbsFloat(motion[0]) > 8 && Math.AbsFloat(motion[0]) > Math.AbsFloat(motion[1]) && !m_Scroll.m_bDragging)
				m_bHorizontal = true;
			if (!m_bHorizontal && m_Scroll.Drag(motion / m_Pressed.m_fScale))
			{
				RestoreLevel();
				m_bDrag = true;
				m_bRedraw = true;
				if (phase == GRAY_EPanelEvent.RELEASE)
				{
					m_Pressed = null;
					m_bDrag = false;
				}
				return;
			}
		}
		bool slider = (!m_Pressed.m_bRow || m_bHorizontal || phase == GRAY_EPanelEvent.RELEASE) && Slide(pos);
		if (m_bDrag && !slider)
		{
			if (action == GRAY_EMWAction.MAP)
			{
				if (m_Map.Sketching())
				{
					if (m_vLastPan == vector.Zero)
						m_Map.TracePoint(m_vFirst);
					m_Map.TracePoint(pos);
				}
				else
					m_Map.Pan(m_Map.m_vCenter, motion - m_vLastPan);
				m_vLastPan = motion;
				m_fDouble = 0;
			}
			else if (action == GRAY_EMWAction.RANGE_END && m_Map.m_aMeasure.Count() == 2 && m_Map.m_aMeasure.IsIndexValid(value))
			{
				vector location = m_Map.Ground(pos);
				if (m_Map.InBounds(location) && vector.DistanceXZ(location, m_Map.m_aMeasure[1 - value]) > 0.05)
					m_Map.m_aMeasure[value] = location;
			}
			else if (action == GRAY_EMWAction.UNLOCK)
				m_fSwipe = Math.Clamp(-motion[1], 0, 350);
			m_bRedraw = true;
		}
		if (phase != GRAY_EPanelEvent.RELEASE)
			return;

		bool same = hit && hit.m_eAction == action && hit.m_iValue == value && m_Pressed.Contains(pos);
		// A hold reveals the outer choices before release. Sliding to one
		// selects it without also executing the original, inner button.
		if (m_Pressed.m_eExpand && (m_Pressed.m_bExpanded || (same && !m_bDrag && m_fHold >= 0.52)))
		{
			if (!m_Pressed.m_bExpanded)
				ExpandMarkerMenu();
			bool choose = hit && hit.m_bOuter && m_Pressed.m_eExpand == m_Map.m_eBranch;
			m_Pressed = null;
			m_bDrag = false;
			m_bRedraw = true;
			if (choose)
			{
				m_fHold = 0;
				Activate(hit.m_eAction, hit.m_iValue, pos);
				Feedback();
			}
			return;
		}
		bool tap = same && (!m_bDrag || (!m_Pressed.m_bRow && action != GRAY_EMWAction.MAP && motion.LengthSq() < 8100));
		// A brief release just across a boundary belongs to the key pressed.
		if (!tap && !m_bDrag && (action != GRAY_EMWAction.MAP || value) && motion.LengthSq() < 324)
		{
			tap = true;
			if (action == GRAY_EMWAction.MAP)
				pos = m_vFirst;
		}
		m_Pressed = null;
		m_bRedraw = true;
		m_fSwipe = 0;
		if (action == GRAY_EMWAction.NAV_BAR)
		{
			// A pan crossing this strip stays with the app that captured it.
			if (motion[1] < -38 && -motion[1] > Math.AbsFloat(motion[0]))
				m_fNavigation = 3.5;
			else if (tap && !m_bDrag && m_fNavigation <= 0)
				m_fNavigation = 3.5;
			else
				m_fNavigation = 0;
			m_bDrag = false;
			return;
		}
		m_fNavigation = 0;
		if (action == GRAY_EMWAction.MAP && m_bDrag && m_Map.m_eTool == GRAY_EMWTool.LASSO)
			m_Map.FinishLasso();
		else if (slider)
			Feedback();
		else if (action == GRAY_EMWAction.TAK && value == GRAY_EMWTakCommand.NOTIFICATION && motion[1] < -90 && !m_bShade)
			m_Tak.Banner = 0;
		else if (action == GRAY_EMWAction.UNLOCK && motion[1] < -125)
			m_bLocked = false;
		else if (action == GRAY_EMWAction.SHADE && motion[1] > 70 && !m_bShade)
			m_bShade = true;
		else if (m_bShade && motion[1] < -100)
			m_bShade = false;
		else if (action == GRAY_EMWAction.LAUNCH && m_eApp == GRAY_EMWApp.RECENT && Math.AbsFloat(motion[0]) > 175)
			Activate(GRAY_EMWAction.DISMISS, value, pos);
		else if (tap && (action != GRAY_EMWAction.UNLOCK || value == 1 || pos[1] > m_Orientation.View.Height() - 340))
		{
			if (action == GRAY_EMWAction.MAP && value)
				display.MapHits(pos, m_Tak.Nearby);
			Activate(action, value, pos);
			if (action != GRAY_EMWAction.NONE && action != GRAY_EMWAction.MAP)
				Feedback();
		}
		m_bDrag = false;
	}
}

//! Reuse Slider's private equipment feedback mix without creating a radio channel.
modded class Gray_VoiceSlider
{
	//------------------------------------------------------------------------------------------------
	void GRAY_HandsetClick(int level)
	{
		float gain = Math.Clamp(level * 0.1, 0, 1);
		if (gain > 0)
			PlayFeedback("FR50_BUTTON", GRAY_EarRouting.CENTER, 0.26 * gain * gain, GRAY_FR50Audio.PROJECT);
	}
}

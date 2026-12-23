#ifdef ENABLE_DIAG
modded enum SCR_DebugMenuID
{
	GRAY_RADIO_LAB,
	GRAY_RADIO_MODE,
	GRAY_RADIO_AHEAD,
	GRAY_RADIO_HOLD,
	GRAY_RADIO_MODEL,
	GRAY_RADIO_MHZ,
	GRAY_RADIO_BUDGET,
	GRAY_RADIO_TX,
	GRAY_RADIO_RX,
	GRAY_RADIO_DETAIL,
	GRAY_RADIO_PANEL,
	GRAY_RADIO_DRAW
}

// One diagnostic link on the local listener. No audio, radio or network writes.
class GRAY_RadioDiagnostics
{
	protected ref GRAY_RadioPath m_Path = new GRAY_RadioPath();
	protected ref GRAY_RadioPlot m_Plot = new GRAY_RadioPlot();
	protected int m_iMode;
	protected int m_iSender;
	protected int m_iKHz;
	protected float m_fQuality;
	protected float m_fExpires;
	protected float m_fNext;
	protected vector m_vPin;
	protected vector m_vStart;
	protected vector m_vEnd;
	protected string m_sSource;
	protected bool m_bOpen;
	protected bool m_bValid;
	protected bool m_bHeld;
	protected bool m_bDirty;
	protected float m_fMHz;
	protected int m_iBudget;
	protected int m_iModel;
	protected int m_iPanel;
	protected int m_iLastMs;
	protected int m_iReads;

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioDiagnostics()
	{
		string menu = "Radio propagation";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_LAB, menu, "GameCode");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MODE, "", "Source", menu, "Off,Pin here,Last receive,Look ahead");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_AHEAD, "", "Look ahead (m)", menu, "1000,250,500,2000,5000");
		DiagMenu.RegisterBool(SCR_DebugMenuID.GRAY_RADIO_HOLD, "", "Hold path", menu);
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MODEL, "", "Active model", menu, "Hybrid,Single edge,Free space");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MHZ, "", "Test MHz", menu, "Auto,32,38,46,46.2,54,68");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_BUDGET, "", "Link budget (dB)", menu, "82,92,102");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_TX, "", "TX antenna (m)", menu, "1.5,0.5,3,10,30");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_RX, "", "RX antenna (m)", menu, "1.5,0.5,3,10,30");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_DETAIL, "", "Terrain segments", menu, "128,64,256");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_PANEL, "", "Panel", menu, "Compare,Compact,Hidden");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_DRAW, "", "World trace", menu, "Path and edges,Path only,Hidden,Horizons");
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		m_Plot.Close();
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_DRAW);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_PANEL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_DETAIL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_RX);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_TX);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_BUDGET);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MHZ);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MODEL);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_HOLD);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_AHEAD);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MODE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_LAB);
	}

	//------------------------------------------------------------------------------------------------
	void Observe(int sender, BaseTransceiver dial, int frequency, float quality)
	{
		if (m_iMode != 2 || m_bHeld || sender <= 0 || frequency <= 0 || !dial || !dial.GetRadio())
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if ((endpoint && !endpoint.m_bRack) || dial.GetRadio().GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		if (m_iSender != sender || m_iKHz != frequency || now >= m_fExpires)
			m_bOpen = false;
		if (m_iSender != sender || m_iKHz != frequency || m_fQuality != quality)
			m_bDirty = true;
		m_iSender = sender;
		m_iKHz = frequency;
		m_fQuality = quality;
		m_fExpires = now + 1500;
	}

	//------------------------------------------------------------------------------------------------
	void Update(IEntity body, float now)
	{
		int mode = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MODE);
		if (mode != m_iMode)
		{
			m_iMode = mode;
			m_iSender = 0;
			m_iKHz = 0;
			m_bValid = false;
			m_bOpen = false;
			if (m_bHeld || !mode)
				DiagMenu.SetValue(SCR_DebugMenuID.GRAY_RADIO_HOLD, 0);
			m_bHeld = false;
			m_bDirty = true;
			m_fNext = 0;
			m_vPin = body.GetOrigin();
			if (!mode)
				m_Plot.Close();
		}
		if (!mode)
			return;

		if (now >= m_fNext)
		{
			m_fNext = now + 250;
			Measure(body, now);
		}
		if (m_bValid)
			Draw(DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DRAW));
	}

	//------------------------------------------------------------------------------------------------
	protected bool Locate(IEntity body, float now)
	{
		m_vEnd = body.GetOrigin();
		m_vStart = m_vPin;
		m_sSource = "PIN";
		if (m_iMode == 2)
		{
			if (!m_iSender || now >= m_fExpires)
			{
				m_sSource = "Waiting for radio";
				return false;
			}
			m_sSource = string.Format("RX #%1    %2 MHz    Native Q %3", m_iSender, m_iKHz * 0.001, m_fQuality.ToString(-1, 3));
			IEntity sender = GetGame().GetPlayerManager().GetPlayerControlledEntity(m_iSender);
			if (!sender)
			{
				m_sSource += "    No body";
				return false;
			}
			m_vStart = sender.GetOrigin();
		}
		else if (m_iMode == 3)
		{
			m_sSource = "LOOK AHEAD";
			CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
			if (!camera)
				return false;
			vector forward = camera.GetWorldTransformAxis(2);
			forward[1] = 0;
			if (forward.Length() < 0.01)
			{
				m_sSource = "Aim toward the horizon";
				return false;
			}
			int ranges[5] = {1000, 250, 500, 2000, 5000};
			float distance = ranges[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_AHEAD)];
			m_vStart = m_vEnd + forward.Normalized() * distance;
		}
		vector delta = m_vEnd - m_vStart;
		delta[1] = 0;
		if (delta.Length() >= 2)
			return true;

		m_sSource += "    Under 2 m";
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Measure(IEntity body, float now)
	{
		int panel = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_PANEL);
		bool hold = DiagMenu.GetBool(SCR_DebugMenuID.GRAY_RADIO_HOLD);
		if (hold != m_bHeld || panel != m_iPanel)
			m_bDirty = true;
		m_iPanel = panel;
		if (!hold || !m_bValid)
		{
			string previous = m_sSource;
			if (!Locate(body, now))
			{
				if (previous != m_sSource || m_bValid || m_bDirty)
					m_Plot.Status(m_sSource, panel);
				m_bValid = false;
				m_bDirty = false;
				m_bOpen = false;
				m_bHeld = false;
				return;
			}
		}
		m_bHeld = hold;
		float bands[7] = {46, 32, 38, 46, 46.2, 54, 68};
		int band = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MHZ);
		float mhz = bands[band];
		if (band == 0 && m_iMode == 2)
			mhz = m_iKHz * 0.001;
		int budget = 82 + 10 * DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_BUDGET);
		int model = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MODEL);
		int limits[3] = {128, 64, 256};
		int limit = limits[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DETAIL)];
		float heights[5] = {1.5, 0.5, 3, 10, 30};
		int start = System.GetTickCount();
		bool sampled = m_Path.NeedsTerrain(m_vStart, m_vEnd, limit);
		if (sampled)
		{
			m_Path.Sample(GetGame().GetWorld(), m_vStart, m_vEnd, limit);
			m_iReads++;
		}
		float tx = m_vStart[1];
		if (m_iMode == 3)
			tx = m_Path.Ground[0];
		tx += heights[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TX)];
		float rx = m_vEnd[1] + heights[DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RX)];
		bool moved = sampled || Math.AbsFloat(tx - m_Path.Source[1]) > 0.1 || Math.AbsFloat(rx - m_Path.Listener[1]) > 0.1;
		if (moved)
			m_Path.Analyze(tx, rx);

		bool changed = mhz != m_fMHz || budget != m_iBudget || model != m_iModel;
		if (moved || mhz != m_fMHz)
			m_Path.Tune(mhz);
		if (sampled)
			m_iLastMs = System.GetTickCount(start);
		if (changed || !m_bValid)
			m_bOpen = false;
		else if (!moved && !m_bDirty)
			return;

		m_bValid = true;
		m_bDirty = false;
		m_fMHz = mhz;
		m_iBudget = budget;
		m_iModel = model;
		float margin = budget - m_Path.Loss(model);
		if (m_bOpen)
			m_bOpen = margin >= 0;
		else
			m_bOpen = margin >= 3;

		m_Plot.Show(m_Path, m_sSource, mhz, budget, model, m_bOpen, hold, panel, m_iLastMs, m_iReads);
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(int mode)
	{
		if (mode == 2)
			return;
		int color = GRAY_RadioPlot.CLOSED;
		if (m_bOpen)
			color = GRAY_RadioPlot.OPEN;
		vector points[4];
		points[0] = m_Path.Source;
		points[1] = m_Path.Listener;
		Shape.CreateLines(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, points, 2, 2);
		Marker(points[0], color);
		if (mode == 1 || (mode == 0 && m_Path.Single <= 0))
			return;

		int first = m_Path.Primary;
		int second = m_Path.Secondary;
		if (mode == 3)
		{
			first = m_Path.TxHorizon;
			second = m_Path.RxHorizon;
			if (first == m_Path.Segments)
				return;
		}
		points[1] = m_Path.Point(first);
		Marker(points[1], GRAY_RadioPlot.GOLD);
		int count = 2;
		if (second && second != first)
		{
			points[2] = m_Path.Point(second);
			Marker(points[2], GRAY_RadioPlot.BLUE);
			if (second < first)
			{
				vector swap = points[1];
				points[1] = points[2];
				points[2] = swap;
			}
			count++;
		}
		points[count] = m_Path.Listener;
		Shape.CreateLines(GRAY_RadioPlot.GOLD, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, points, count + 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void Marker(vector point, int color)
	{
		float radius = Math.Clamp(vector.Distance(point, m_Path.Listener) * 0.004, 0.25, 6.0);
		Shape.CreateSphere(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER | ShapeFlags.WIREFRAME, point, radius);
	}
}
#endif

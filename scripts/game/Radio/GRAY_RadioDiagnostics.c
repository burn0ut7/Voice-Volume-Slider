#ifdef ENABLE_DIAG
modded enum SCR_DebugMenuID
{
	GRAY_RADIO_LAB,
	GRAY_RADIO_MODE,
	GRAY_RADIO_MHZ,
	GRAY_RADIO_BUDGET,
	GRAY_RADIO_DRAW
}

// Listener-only experiment. Never writes back to the radio, graph or network.
class GRAY_RadioDiagnostics
{
	protected ref GRAY_RadioPath m_Path = new GRAY_RadioPath();
	protected int m_iMode;
	protected vector m_vPin;
	protected int m_iSender;
	protected int m_iKHz;
	protected float m_fQuality;
	protected float m_fExpires;
	protected float m_fNext;
	protected bool m_bOpen;
	protected bool m_bValid;
	protected string m_sSource;
	protected string m_sLoss;
	protected string m_sResult;
	protected string m_sTerrain;
	protected int m_iLastBand = -1;
	protected int m_iLastBudget = -1;

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioDiagnostics()
	{
		string menu = "Radio propagation";
		DiagMenu.RegisterMenu(SCR_DebugMenuID.GRAY_RADIO_LAB, menu, "GameCode");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MODE, "", "Source", menu, "Off,Pin here,Last receive");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_MHZ, "", "Test MHz", menu, "Auto,32,38,46,46.2,54,68");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_BUDGET, "", "Link budget (dB)", menu, "82,92,102");
		DiagMenu.RegisterItem(SCR_DebugMenuID.GRAY_RADIO_DRAW, "", "Trace", menu, "Path and edge,Path only,Hidden");
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_DRAW);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_BUDGET);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MHZ);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_MODE);
		DiagMenu.Unregister(SCR_DebugMenuID.GRAY_RADIO_LAB);
	}

	//------------------------------------------------------------------------------------------------
	void Observe(int sender, BaseTransceiver dial, int frequency, float quality)
	{
		if (m_iMode != 2 || sender <= 0 || frequency <= 0 || !dial || !dial.GetRadio())
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if ((endpoint && !endpoint.m_bRack) || dial.GetRadio().GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		if (m_iSender != sender || m_iKHz != frequency || now >= m_fExpires)
		{
			m_bOpen = false;
			m_bValid = false;
		}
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
			m_fNext = 0;
			m_vPin = body.GetOrigin() + "0 1.5 0";
		}
		if (!mode)
			return;

		int band = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_MHZ);
		int budget = 82 + 10 * DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_BUDGET);
		if (band != m_iLastBand || budget != m_iLastBudget)
		{
			m_bOpen = false;
			m_fNext = 0;
			m_iLastBand = band;
			m_iLastBudget = budget;
		}
		if (now >= m_fNext)
		{
			m_fNext = now + 250;
			Measure(body, now, band, budget);
		}
		Row(m_sSource, 0);
		if (!m_bValid)
			return;

		Row(m_sLoss, 1);
		Row(m_sResult, 2);
		Row(m_sTerrain, 3);
		Draw(DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DRAW));
	}

	//------------------------------------------------------------------------------------------------
	protected void Measure(IEntity body, float now, int band, int budget)
	{
		m_bValid = false;
		vector source = m_vPin;
		float mhz = 46;
		m_sSource = "PIN   |   1.5 m antenna";
		if (m_iMode == 2)
		{
			if (!m_iSender || now >= m_fExpires)
			{
				m_sSource = "RX   |   Waiting for radio";
				m_bOpen = false;
				return;
			}
			mhz = m_iKHz * 0.001;
			m_sSource = string.Format("RX #%1   |   %2 MHz   |   Native Q %3", m_iSender, mhz, m_fQuality.ToString(-1, 3));
			IEntity sender = GetGame().GetPlayerManager().GetPlayerControlledEntity(m_iSender);
			if (!sender)
			{
				m_sSource += "   |   No sender body";
				m_bOpen = false;
				return;
			}
			source = sender.GetOrigin() + "0 1.5 0";
		}
		vector listener = body.GetOrigin() + "0 1.5 0";
		if (vector.Distance(source, listener) < 2)
		{
			m_sSource += "   |   Under 2 m";
			m_bOpen = false;
			return;
		}

		if (band > 0)
		{
			float bands[6] = {32, 38, 46, 46.2, 54, 68};
			mhz = bands[band - 1];
		}
		if (m_Path.Source != source || m_Path.Listener != listener)
			m_Path.Sample(GetGame().GetWorld(), source, listener);

		float freeLoss = m_Path.FreeLoss(mhz);
		float ridge = m_Path.EdgeLoss(mhz);
		float margin = budget - freeLoss - ridge;
		if (m_bOpen)
			m_bOpen = margin >= 0;
		else
			m_bOpen = margin >= 3;

		string state = "CLOSED";
		if (m_bOpen)
			state = "OPEN   Q " + Math.Clamp(margin / 18.0, 0, 1).ToString(-1, 2);
		m_sLoss = string.Format("MODEL   %1 MHz   |   %2 m   |   Loss %3 dB", mhz, Math.Round(m_Path.Distance), (freeLoss + ridge).ToString(-1, 1));
		m_sResult = string.Format("Budget %1 dB   |   Margin %2 dB   |   %3", budget, margin.ToString(-1, 1), state);
		m_sTerrain = string.Format("Free %1 dB   |   Edge %2 dB   |   %3 samples", freeLoss.ToString(-1, 1), ridge.ToString(-1, 1), m_Path.Samples);
		if (m_Path.Samples)
			m_sTerrain += "   |   Clearance " + m_Path.Clearance.ToString(-1, 1) + " m";
		m_bValid = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Row(string label, int index)
	{
		DebugTextScreenSpace.Create(GetGame().GetWorld(), label, DebugTextFlags.ONCE, 32, 300 + 23 * index, 16, 0xFFFFFFFF, 0xCC16191C);
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(int mode)
	{
		if (mode == 2)
			return;

		int color = 0xFFFF6050;
		if (m_bOpen)
			color = 0xFF52DEAA;
		vector points[3];
		points[0] = m_Path.Source;
		points[1] = m_Path.Listener;
		Shape.CreateLines(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, points, 2, 2);
		Shape.CreateSphere(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER | ShapeFlags.WIREFRAME, m_Path.Source, 0.4);
		if (mode == 0 && m_Path.Samples)
		{
			points[1] = m_Path.Edge;
			points[2] = m_Path.Listener;
			Shape.CreateLines(0xFFFFCE50, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, points, 3);
			Shape.CreateSphere(0xFFFFCE50, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER | ShapeFlags.WIREFRAME, m_Path.Edge, 0.6);
		}
	}
}
#endif

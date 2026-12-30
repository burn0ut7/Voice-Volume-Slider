//! Settings persist with a real compartment. A jack, a key press and the
//! spring-loaded override belong to the current operator, never the next one.
modded class GRAY_VehicleStation
{
	protected ref map<BaseCompartmentSlot, int> m_mBoxes;
	protected GRAY_VehicleEndpoint m_Priority;
	protected float m_fPriorityEnd;
	protected int m_iCommonLevel = GRAY_CrewBox.NORMAL;


	// BTR-70 technical description (1988), section 14.2.1. The A-1 at
	// the commander is the amplifier for this installation. The driver's
	// A-4 has no radio selector. Other seats use auxiliary sockets.
	int ModelForSeat(BaseCompartmentSlot seat)
	{
		if (LimitedPanels() && (!seat || !Cabin.CrewControlSeats.Contains(seat.GetCompartmentName())))
			return GRAY_ECrewModel.GENERIC;
		if (CrewBox != GRAY_ECrewModel.R124_A1)
			return CrewBox;
		if (!seat)
			return GRAY_ECrewModel.GENERIC;
		if (IsCommander(seat))
			return GRAY_ECrewModel.R124_A1;
		if (seat.GetType() == ECompartmentType.PILOT)
			return GRAY_ECrewModel.R124_A4;
		if (seat.GetType() == ECompartmentType.TURRET)
			return GRAY_ECrewModel.R124_A2;
		return GRAY_ECrewModel.GENERIC;
	}


	bool LimitedPanels()
	{
		return Cabin && Cabin.CrewControlSeats && !Cabin.CrewControlSeats.IsEmpty();
	}

	bool CanReachRackPhone(BaseCompartmentSlot seat)
	{
		return Cabin && Cabin.RackHandset && seat && (!Cabin.RackHandsetSeats || Cabin.RackHandsetSeats.IsEmpty()
			|| Cabin.RackHandsetSeats.Contains(seat.GetCompartmentName()));
	}

	bool CircularCall()
	{
		return GRAY_CrewBox.IsR124(CrewBox) && Priority() != null;
	}


	int WireLevel(int settings)
	{
		if (GRAY_CrewBox.IsR124(CrewBox))
			return m_iCommonLevel;
		return GRAY_CrewBox.Value(settings, GRAY_ECrewControl.VOLUME);
	}

	//------------------------------------------------------------------------------------------------
	int Settings(BaseCompartmentSlot seat)
	{
		int settings;
		if (!seat || !m_mBoxes || !m_mBoxes.Find(seat, settings))
			settings = GRAY_CrewBox.Defaults(ModelForSeat(seat));
		if (Cabin && Cabin.PhoneAt(seat))
			settings = GRAY_CrewBox.Set(settings, GRAY_ECrewControl.JACK, Cabin.FreeJack());
		return settings;
	}

	//------------------------------------------------------------------------------------------------
	void Remember(BaseCompartmentSlot seat, int settings)
	{
		if (!seat || !Replication.IsServer())
			return;
		if (!m_mBoxes)
			m_mBoxes = new map<BaseCompartmentSlot, int>();
		settings = GRAY_CrewBox.Set(settings, GRAY_ECrewControl.JACK, 0);
		if (GRAY_CrewBox.Value(settings, GRAY_ECrewControl.MODE) == GRAY_EIntercomMode.OVERRIDE)
			settings = GRAY_CrewBox.Set(settings, GRAY_ECrewControl.MODE, GRAY_EIntercomMode.VOX);
		if (ModelForSeat(seat) == GRAY_ECrewModel.R124_A1)
			m_iCommonLevel = GRAY_CrewBox.Value(settings, GRAY_ECrewControl.VOLUME);
		m_mBoxes.Set(seat, settings);
		if (Cabin && (Cabin.PhoneAt(seat) || Cabin.IsBoxPhone(GRAY_CrewMount.SeatContext(seat))))
			Cabin.ShowRearSettings(settings);
	}

	//------------------------------------------------------------------------------------------------
	bool OverrideWire(GRAY_VehicleEndpoint panel)
	{
		if (!panel || !Replication.IsServer() || (Priority() && panel != m_Priority))
			return false;
		m_Priority = panel;
		// A release missed during camera or input changes cannot lock the circuit.
		m_fPriorityEnd = GetGame().GetWorld().GetWorldTime() + 15000;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void DropPriority(GRAY_VehicleEndpoint panel)
	{
		if (panel && panel == m_Priority)
		{
			m_Priority = null;
			panel.ReleasePriority();
		}
	}

	//------------------------------------------------------------------------------------------------
	GRAY_VehicleEndpoint Priority()
	{
		if (m_Priority && GetGame().GetWorld().GetWorldTime() >= m_fPriorityEnd)
			DropPriority(m_Priority);
		return m_Priority;
	}
}

modded class GRAY_VehicleEndpoint
{
	[RplProp(onRplName: "CrewChanged")]
	protected int m_iCrewSettings;

	// Bits 0..7 are the connected receive dials, 8..15 are transmit dials.
	// Bits 16..20 hold the gain and bit 21 enables intercom speech accent.
	// Bits 22..26 carry an independent primary handset volume plus one.
	[RplProp(onRplName: "CrewChanged")]
	protected int m_iCrewRoute;

	// An override changes only the private return. The occupant's dial never retunes.
	[RplProp(onRplName: "CrewChanged")]
	protected int m_iPriorityLine;

	//------------------------------------------------------------------------------------------------
	int CrewSettings()
	{
		return m_iCrewSettings;
	}

	//------------------------------------------------------------------------------------------------
	//! A handset borrowed from the next seat follows that box. The
	//! borrower's own jack, monitor and volume remain on their endpoint.
	int HandsetModel(IEntity body)
	{
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Connected(body, cargo);
		if (station && station.Cabin && station.Cabin.HasPhoneBox())
			return GRAY_ECrewModel.C2298;
		return GRAY_CrewBox.Model(body);
	}

	int HandsetSettings(IEntity body)
	{
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
		if (station && station.Cabin && station.Cabin.HasPhoneBox())
		{
			if (station.Cabin.LocalPort(body) >= 0)
				return CrewSettings();
			return station.Cabin.PhoneSettings();
		}
		return CrewSettings();
	}

	//------------------------------------------------------------------------------------------------
	void SetCrewSettings(int settings)
	{
		if (!Replication.IsServer() || m_bRack || m_iCrewSettings == settings)
			return;
		m_iCrewSettings = settings;
		Replication.BumpMe();
		CrewChanged();
	}

	//------------------------------------------------------------------------------------------------
	void ReleasePriority()
	{
		if (GRAY_CrewBox.Value(m_iCrewSettings, GRAY_ECrewControl.MODE) == GRAY_EIntercomMode.OVERRIDE)
			SetCrewSettings(GRAY_CrewBox.Set(m_iCrewSettings, GRAY_ECrewControl.MODE, GRAY_EIntercomMode.VOX));
	}

	//------------------------------------------------------------------------------------------------
	bool Accent()
	{
		return (m_iCrewRoute & (1 << 21)) != 0;
	}

	//------------------------------------------------------------------------------------------------
	void SetCrewRoute(int paths, int master, int priority = 0, bool accent = false, int primary = -1)
	{
		int route = paths | (master << 16) | ((primary + 1) << 22);
		if (accent)
			route |= 1 << 21;
		if (!Replication.IsServer() || (m_iCrewRoute == route && m_iPriorityLine == priority))
			return;
		m_iCrewRoute = route;
		m_iPriorityLine = priority;
		Replication.BumpMe();
		CrewChanged();
	}

	//------------------------------------------------------------------------------------------------
	int ListenLine(int original)
	{
		if (m_iPriorityLine)
			return m_iPriorityLine;
		return original;
	}

	//------------------------------------------------------------------------------------------------
	int Master(int index = 0)
	{
		int primary = (m_iCrewRoute >> 22) & 31;
		if (!index && primary)
			return primary - 1;
		return (m_iCrewRoute >> 16) & 31;
	}

	//------------------------------------------------------------------------------------------------
	int ListeningMaster(BaseTransceiver dial)
	{
		int index = DialIndex(dial);
		if (!Connected(index))
			return 0;
		return Master(index);
	}

	//------------------------------------------------------------------------------------------------
	bool Connected(int index, bool transmit = false)
	{
		if (index < 0 || index >= 8)
			return false;
		if (transmit)
			index += 8;
		return (m_iCrewRoute & (1 << index)) != 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Routes(BaseTransceiver dial, bool transmit = false)
	{
		if (transmit && m_bRack && Replication.IsServer() && (!m_Wearer || !m_Wearer.GRAY_RackAuthorized()))
			return false;
		return Connected(DialIndex(dial), transmit);
	}

	//------------------------------------------------------------------------------------------------
	//! Revoke a held key immediately if a knob, plug or another operator takes the path away.
	protected void CrewChanged()
	{
		IEntity item = GetOwner();
		if (!item || !item.GetParent())
			return;
		SCR_VoNComponent wearer = GRAY_AudioLead.Wearer(item.GetParent());
		if (wearer && wearer.GRAY_NearbyDials)
			wearer.GRAY_NearbyDials.RecheckCrew();

		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || item.GetParent() != pc.GetControlledEntity())
			return;
		SCR_VONController control = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		if (control)
			control.GRAY_StationChanged(this);
	}
}

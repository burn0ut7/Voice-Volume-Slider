// The installation sets power and antenna. RackRadio supplies the tuning
// plan. The host controls packet delivery separately from RF quality.
enum GRAY_ERackInstallation
{
	ENDPOINT,
	SWITCHABLE_LOW_5W,
	SWITCHABLE_HIGH_35W,
	GROUND_20W,
	MOBILE_5W,
	AIR_FM_10W
}

// Only external antennas appear in the vehicle inspector. Share the catalog
// codes so a choice resolves identically on an endpoint and its vehicle.
enum GRAY_ERackAntenna
{
	STANDARD,
	WHIP_320CM = GRAY_EAntenna.VEHICLE_320CM,
	SECTIONAL_4M = GRAY_EAntenna.VEHICLE_4M,
	WHIP_3M = GRAY_EAntenna.VEHICLE_WHIP,
	AIRCRAFT_BLADE_37CM = GRAY_EAntenna.AIRCRAFT_BLADE,
	AIRCRAFT_WHIP_147CM = GRAY_EAntenna.AIRCRAFT_WHIP,
	WHIP_240CM = GRAY_EAntenna.VEHICLE_240CM
}

// Local crew station. Wired intercom has no RF power, antenna or propagation.
enum GRAY_EIntercomSet
{
	GENERIC,
	VEHICLE,
	AIRCRAFT,
	DRIVER_INTERCOM_ONLY
}

[ComponentEditorProps(category: "Voice Slider", description: "Vehicle intercom and faction radio rack")]
class GRAY_VehicleCommsClass : ScriptComponentClass
{
}

class GRAY_VehicleComms : ScriptComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Issue an intercom headset to eligible occupants")]
	bool Intercom;

	[Attribute("0", UIWidgets.ComboBox, "All headsets have six selectable channels. Driver intercom only reserves rack access for the rest of the crew.", "", ParamEnumArray.FromEnum(GRAY_EIntercomSet))]
	int IntercomSet;

	[Attribute("", UIWidgets.Auto, "Exact compartment object names for cargo seats serving as crew, e.g. Passenger_r01 or Commander. Applies to both services.")]
	ref array<string> AdditionalCrewSeats;

	[Attribute("0", UIWidgets.ComboBox, "Physical crew station. Generic uses the installed headset socket.", "", ParamEnumArray.FromEnum(GRAY_ECrewModel))]
	int CrewBox;

	[Attribute("", UIWidgets.Auto, "Full crew panels at these seat names. Other seats get a shared type of audio socket. Empty fits every seat.")]
	ref array<string> CrewControlSeats;

	[Attribute("0", UIWidgets.EditBox, "Distance below the mounting point for fixed crew action prompts, in panel metres")]
	float CrewPromptDrop;

	[Attribute("", UIWidgets.Auto, "Seats with physical access to the rack handset. Empty allows every rack seat.")]
	ref array<string> RackHandsetSeats;

	[Attribute("Commander", UIWidgets.EditBox, "Compartment name of the vehicle commander for the C-2298 C position")]
	string CommanderSeat;

	[Attribute("1", UIWidgets.CheckBox, "Let passengers plug into the intercom. Only crew connect automatically.")]
	bool PassengerIntercom;

	[Attribute("{832B3141D5C522A9}Prefabs/Radio_VoiceIntercom.et", UIWidgets.ResourcePickerThumbnail, "Intercom prefab with one transceiver and six channels", "et")]
	ResourceName IntercomRadio;

	[Attribute("0", UIWidgets.EditBox, "Intercom range override in metres. Zero uses the selected radio.")]
	int IntercomRange;

	[Attribute("1", UIWidgets.Slider, "Starting channel for a newly connected headset", "1 6 1")]
	int InitialChannel;

	[Attribute("1", UIWidgets.CheckBox, "Issue access to the vehicle faction radio")]
	bool Rack;

	[Attribute("1", UIWidgets.CheckBox, "Let passengers borrow the rack handset or plug in. Only crew connect automatically.")]
	bool PassengerRack;

	[Attribute("0", UIWidgets.EditBox, "Initial rack frequency in kHz. Zero uses the faction frequency.")]
	int RackFrequency;

	[Attribute("0", UIWidgets.EditBox, "Second rack frequency in kHz. Zero chooses a distinct model preset.")]
	int RackSecondFrequency;

	[Attribute("{AF764BDE995E8727}Prefabs/Radio_VoiceRack.et", UIWidgets.ResourcePickerThumbnail, "Hidden rack endpoint. Choose USSet or EastSet for one dial, ANPRC68 or R148 for two.", "et")]
	ResourceName RackRadio;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Optional second independent set. Uses the same installation unless its prefab specifies a rack kit.", "et")]
	ResourceName SecondRackRadio;

	[Attribute("0", UIWidgets.EditBox, "Optional shorter rack delivery limit in metres. Zero follows the server. This does not change RF power.")]
	int RackRange;

	[Attribute("0", UIWidgets.ComboBox, "Installed radio and external antenna. An explicit kit on the rack endpoint takes priority.", "", ParamEnumArray.FromEnum(GRAY_ERackInstallation))]
	int RackInstallation;

	[Attribute("0", UIWidgets.ComboBox, "Optional replacement on this installation. Ground and aircraft mounts take different antennas. Unsupported choices keep the standard antenna.", "", ParamEnumArray.FromEnum(GRAY_ERackAntenna))]
	int RackAntenna;

	[Attribute("260", UIWidgets.EditBox, "Antenna base in cm above the vehicle origin (1 to 1000). Exclude the whip itself.")]
	int RackMountCm;

	[Attribute("0", UIWidgets.EditBox, "Antenna base offset in cm along local X. Positive toward the right side of the vehicle.")]
	int RackRightCm;

	[Attribute("0", UIWidgets.EditBox, "Antenna base offset in cm along local Z. Negative toward the rear.")]
	int RackForwardCm;

	[Attribute("0", UIWidgets.CheckBox, "Allow an exterior intercom connection at assigned interaction points")]
	bool ExternalIntercom;

	[Attribute("0", UIWidgets.CheckBox, "Allow exterior rack access at assigned interaction points")]
	bool ExternalRack;

	[Attribute("", UIWidgets.EditBox, "Named exterior action point serving the physical audio socket")]
	string ExteriorSocket;

	[Attribute("", UIWidgets.EditBox, "Dedicated infantry phone context, fixed to the hull with +Z outwards")]
	string ExteriorPhone;

	[Attribute("-0.10 0.075 0.055", UIWidgets.Coords, "Resting receiver offset in the exterior phone's local axes")]
	vector ExteriorCradle;

	[Attribute("3", UIWidgets.Slider, "Flexible lead length from the installed plug, in metres", "1 10 0.05")]
	float CableLength;

	[Attribute("", UIWidgets.Auto, "Open-door pickup actions and their native latches")]
	ref array<ref GRAY_CabinRoute> HandsetDoors;

	[Attribute("0", UIWidgets.CheckBox, "Native door placeholders are open sides on this vehicle")]
	bool OpenHandsetBays;

	[Attribute("0 0 0", UIWidgets.Coords, "Installed handset plug cable exit in vehicle metres")]
	vector HandsetTail;

	[Attribute("0", UIWidgets.CheckBox, "Add automatic remote seat jacks to an ASIP installation. Explicit seat outlets still take priority.", category: "ASIP installation")]
	bool GRAY_ASIPRemoteJacks;

	[Attribute("", UIWidgets.Auto, "Cabin outlets by exact compartment name. Empty seat name matches any seat. Local +Z points out of the jack.")]
	ref array<ref GRAY_LeadOutlet> Outlets;
}

// Runtime state is shared by all operators of a single vehicle.
class GRAY_VehicleStation
{
	static const int DEFAULT_MOUNT_CM = 260;
	protected IEntity m_Owner;
	protected SCR_PowerComponent m_Supply;
	protected SCR_DamageManagerComponent m_Damage;
	protected ref array<HitZone> m_Batteries;
	protected int m_iMountCm = DEFAULT_MOUNT_CM;
	protected vector m_vRackFeed;
	protected int m_iInstallation;
	protected int m_iRackAntenna;
	GRAY_VehicleComms Amplifier;
	GRAY_VehicleComms Loudspeaker;
	GRAY_VehicleComms Cabin;
	bool Automatic;
	bool Intercom;
	int IntercomSet;
	int CrewBox;
	string CommanderSeat;
	ref array<string> AdditionalCrewSeats;
	bool PassengerIntercom;
	ResourceName IntercomRadio;
	int IntercomRange;
	int InitialChannel;
	bool Rack;
	bool PassengerRack;
	int RackFrequency;
	int RackSecondFrequency;
	ResourceName RackRadio;
	ResourceName SecondRackRadio;
	int RackRange;
	bool ExternalIntercom;
	bool ExternalRack;
	float CableLength;

	//------------------------------------------------------------------------------------------------
	// The stock vehicle base disables SCR_PowerComponent. Some derived
	// vehicles still have real battery hit zones. Resolve those once on
	// first use, after vehicle initialization. The engine can remain off.
	protected void SetVehicle(IEntity owner)
	{
		m_Owner = owner;
		m_vRackFeed = vector.Zero;
		if (!owner)
			return;
		m_Supply = SCR_PowerComponent.Cast(owner.FindComponent(SCR_PowerComponent));
		m_Damage = SCR_DamageManagerComponent.Cast(owner.FindComponent(SCR_DamageManagerComponent));
	}

	//------------------------------------------------------------------------------------------------
	bool Wrecked()
	{
		return !m_Owner || (m_Damage && m_Damage.GetState() == EDamageState.DESTROYED);
	}

	//------------------------------------------------------------------------------------------------
	bool HasSupply()
	{
		if (Wrecked())
			return false;
		if (m_Supply)
			return m_Supply.HasPower();
		if (!m_Damage)
			return true;
		if (!m_Batteries)
		{
			m_Batteries = {};
			array<HitZone> zones = {};
			m_Damage.GetAllHitZones(zones);
			foreach (HitZone zone : zones)
			{
				if (SCR_BatteryHitZone.Cast(zone))
					m_Batteries.Insert(zone);
			}
		}
		// Same rule as SCR_PowerComponent.UpdatePowerState.
		foreach (HitZone battery : m_Batteries)
		{
			if (battery && battery.GetDamageState() != EDamageState.DESTROYED)
				return true;
		}
		return m_Batteries.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	void Configure(IEntity owner, notnull GRAY_VehicleComms settings)
	{
		SetVehicle(owner);
		Cabin = settings;
		Intercom = settings.Intercom;
		IntercomSet = settings.IntercomSet;
		CrewBox = settings.CrewBox;
		if (settings.MasterControl && CrewBox == GRAY_ECrewModel.C2298)
			Amplifier = settings;
		if (settings.LS671 && settings.Rack)
			Loudspeaker = settings;
		CommanderSeat = settings.CommanderSeat;
		AdditionalCrewSeats = settings.AdditionalCrewSeats;
		PassengerIntercom = settings.PassengerIntercom;
		IntercomRadio = settings.IntercomRadio;
		IntercomRange = settings.IntercomRange;
		InitialChannel = settings.InitialChannel;
		Rack = settings.Rack;
		PassengerRack = settings.PassengerRack;
		RackFrequency = settings.RackFrequency;
		RackSecondFrequency = settings.RackSecondFrequency;
		RackRadio = settings.RackRadio;
		SecondRackRadio = settings.SecondRackRadio;
		RackRange = settings.RackRange;
		m_iInstallation = settings.RackInstallation;
		m_iRackAntenna = settings.RackAntenna;
		m_iMountCm = MountCm(settings.RackMountCm);
		if (settings.RackRightCm || settings.RackForwardCm)
			m_vRackFeed = Vector(settings.RackRightCm, m_iMountCm, settings.RackForwardCm) * 0.01;
		ExternalIntercom = settings.ExternalIntercom;
		ExternalRack = settings.ExternalRack;
		CableLength = settings.CableLength;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureProfile(IEntity owner, string profile)
	{
		Automatic = true;
		PassengerIntercom = true;
		Rack = profile != "INTERCOM_ONLY";
		PassengerRack = Rack;
		CommanderSeat = "Commander";
		if (profile == "ARMOR_WEST" || profile == "JLTV")
			CrewBox = GRAY_ECrewModel.FFCS;
		SetVehicle(owner);
		Intercom = profile != "LIGHT" && profile != "BOAT" && profile != "GRAD";
		if (Intercom)
			IntercomSet = GRAY_EIntercomSet.VEHICLE;
		IntercomRadio = "{832B3141D5C522A9}Prefabs/Radio_VoiceIntercom.et";
		InitialChannel = 1;
		if (Rack)
			RackRadio = "{AF764BDE995E8727}Prefabs/Radio_VoiceRack.et";
		m_iInstallation = GRAY_ERackInstallation.MOBILE_5W;
		if (profile == "AIR_WEST" || profile == "ARMOR_WEST")
			RackRadio = "{96BD2D219F010201}Prefabs/Radio_VoiceANPRC68.et";
		if (profile == "AIR_EAST" || profile == "ARMOR_EAST")
			RackRadio = "{96BD2D219F010202}Prefabs/Radio_VoiceR148.et";
		if (profile == "AIR_WEST" || profile == "AIR_EAST")
		{
			IntercomSet = GRAY_EIntercomSet.AIRCRAFT;
			m_iInstallation = GRAY_ERackInstallation.AIR_FM_10W;
		}
		else if (profile == "ARMOR_WEST" || profile == "ARMOR_EAST")
		{
			m_iInstallation = GRAY_ERackInstallation.SWITCHABLE_HIGH_35W;
			if (profile == "ARMOR_EAST")
				m_iInstallation = GRAY_ERackInstallation.GROUND_20W;
		}

		AdditionalCrewSeats = {};
		if (profile == "TRUCK" || profile == "LIGHT" || profile == "TYPHOON" || profile == "GRAD")
			AdditionalCrewSeats.Insert("Passenger_r01");
		if (profile == "JLTV")
			AdditionalCrewSeats.Insert("Passenger_R01");
		if (profile == "TIGR")
			AdditionalCrewSeats.Insert("CoDriverCompartment");
		if (profile == "GRAD")
			AdditionalCrewSeats.Insert("Passenger_m01");
		if (Intercom)
			AdditionalCrewSeats.Insert("Commander");
	}

	//------------------------------------------------------------------------------------------------
	IEntity GetOwner()
	{
		return m_Owner;
	}

	//------------------------------------------------------------------------------------------------
	// The installation specifies the initial position of the power switch.
	bool TwoPowerPositions()
	{
		return m_iInstallation == GRAY_ERackInstallation.SWITCHABLE_LOW_5W || m_iInstallation == GRAY_ERackInstallation.SWITCHABLE_HIGH_35W;
	}

	//------------------------------------------------------------------------------------------------
	protected int Installed(int mw, int standard)
	{
		int feed = GRAY_ERadioSocket.VEHICLE;
		if (m_iInstallation == GRAY_ERackInstallation.AIR_FM_10W)
			feed = GRAY_ERadioSocket.AIRCRAFT;
		if (GRAY_Antenna.Fits(feed, m_iRackAntenna))
			return GRAY_RadioKit.Pack(mw, m_iRackAntenna);
		return GRAY_RadioKit.Pack(mw, standard);
	}

	//------------------------------------------------------------------------------------------------
	//! Use the closest existing receiver for each installation. The actual RF
	//! output and antenna travel in the same fit as a carried radio.
	int RackFit(BaseTransceiver dial, out int model)
	{
		switch (m_iInstallation)
		{
			case GRAY_ERackInstallation.SWITCHABLE_LOW_5W:
			case GRAY_ERackInstallation.SWITCHABLE_HIGH_35W:
				model = GRAY_RadioHardware.PRC77;
				if (m_iInstallation == GRAY_ERackInstallation.SWITCHABLE_LOW_5W)
					return Installed(5000, GRAY_EAntenna.VEHICLE_320CM);
				return Installed(35000, GRAY_EAntenna.VEHICLE_320CM);
			case GRAY_ERackInstallation.GROUND_20W:
				model = GRAY_RadioHardware.R107M;
				return Installed(20000, GRAY_EAntenna.VEHICLE_4M);
		}
		model = GRAY_RadioHardware.Resolve(dial);
		if (m_iInstallation == GRAY_ERackInstallation.AIR_FM_10W)
			return Installed(10000, GRAY_EAntenna.AIRCRAFT_BLADE);
		if (m_iInstallation == GRAY_ERackInstallation.MOBILE_5W)
			return Installed(5000, GRAY_EAntenna.VEHICLE_WHIP);
		return Installed(GRAY_RadioHardware.Milliwatts(model), GRAY_EAntenna.VEHICLE_WHIP);
	}

	//------------------------------------------------------------------------------------------------
	// Ten bits on the wire. A missing setting retains the original rack height.
	static int MountCm(int cm)
	{
		if (cm < 1 || cm > 1000)
			return DEFAULT_MOUNT_CM;
		return cm;
	}

	//------------------------------------------------------------------------------------------------
	// All seats and exterior operators share one mast. Resolve only for rack
	// traffic, never for a portable merely carried inside the same vehicle.
	static IEntity RackBase(IEntity body, out int cm = 0, out vector feed = "0 0 0")
	{
		feed = vector.Zero;
		bool cargo;
		// A panel loudspeaker follows the hull even with no operator aboard.
		GRAY_VehicleStation station = Resolve(body);
		if (!station)
			station = Connected(body, cargo);
		if (station && station.m_Owner)
		{
			cm = station.m_iMountCm;
			feed = station.m_vRackFeed;
			return station.m_Owner;
		}
		if (body)
		{
			SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
			if (mic)
			{
				IEntity mast = mic.GRAY_MastEntity();
				GRAY_GroundAntenna antenna = GRAY_GroundAntenna.Of(mast);
				if (antenna)
				{
					cm = antenna.HeightCm();
					return mast;
				}
			}
		}
		cm = DEFAULT_MOUNT_CM;
		return body;
	}

	//------------------------------------------------------------------------------------------------
	// Existing links and remote reports add the nominal height separately.
	// Rotate a surveyed feed with its hull, then leave that addition to the
	// caller. Unsurveyed installations and stationary masts stay upright.
	static vector RackOrigin(notnull IEntity mount, vector feed)
	{
		if (feed == vector.Zero)
			return mount.GetOrigin();
		vector position = mount.CoordToParent(feed);
		position[1] = position[1] - feed[1];
		return position;
	}

	//------------------------------------------------------------------------------------------------
	static vector RackPosition(IEntity body, out int cm, out IEntity mount = null, out vector feed = "0 0 0")
	{
		mount = RackBase(body, cm, feed);
		if (!mount)
			return vector.Zero;
		return RackOrigin(mount, feed);
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_VehicleStation Resolve(IEntity owner)
	{
		Vehicle vehicle = Vehicle.Cast(owner);
		if (vehicle)
			return vehicle.GRAY_GetStation();
		if (!owner)
			return null;
		GRAY_HandsetRack rack = GRAY_HandsetRack.Cast(owner.FindComponent(GRAY_HandsetRack));
		if (rack)
			return rack.Station();
		return null;
	}

	protected ref GRAY_RackUnit m_Primary;
	protected ref GRAY_RackUnit m_Secondary;

	//------------------------------------------------------------------------------------------------
	// Allocate only for stations that have issued a radio.
	GRAY_RackUnit Unit(int slot = 0)
	{
		if (slot == 1 && !SecondRackRadio.IsEmpty())
		{
			if (!m_Secondary)
				m_Secondary = new GRAY_RackUnit(this, 1);
			return m_Secondary;
		}
		if (slot)
			return null;
		if (!m_Primary)
			m_Primary = new GRAY_RackUnit(this, 0);
		return m_Primary;
	}

	string IntercomKey()
	{
		RplComponent node = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return string.Empty;
		return string.Format("GRAY_IC_%1", node.Id());
	}

	SCR_Faction RackFaction(IEntity body)
	{
		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(GetOwner().FindComponent(FactionAffiliationComponent));
		if (affiliation && affiliation.GetAffiliatedFaction())
			return SCR_Faction.Cast(affiliation.GetAffiliatedFaction());
		if (!body)
			return null;
		affiliation = FactionAffiliationComponent.Cast(body.FindComponent(FactionAffiliationComponent));
		if (affiliation)
			return SCR_Faction.Cast(affiliation.GetAffiliatedFaction());
		return null;
	}

	//------------------------------------------------------------------------------------------------
	int CrewFrequency()
	{
		return GRAY_VehicleEndpoint.BASE + Math.ClampInt(InitialChannel, 1, GRAY_VehicleEndpoint.CHANNELS) - 1;
	}

	//------------------------------------------------------------------------------------------------
	// The R-124 driver's A-4 box is internal only. The commander and gunner
	// use A-1 and A-2. Exterior jacks have their own authorization.
	bool SeatRack(IEntity body, bool cargo)
	{
		if (!AllowsRack() || (cargo && !PassengerRack))
			return false;
		if (IntercomSet != GRAY_EIntercomSet.DRIVER_INTERCOM_ONLY)
			return true;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access)
			return false;
		BaseCompartmentSlot seat = access.GetCompartment();
		return seat && seat.GetOccupant() == body && seat.GetVehicle() == m_Owner && seat.GetType() != ECompartmentType.PILOT;
	}

	//------------------------------------------------------------------------------------------------
	bool AllowsIntercom()
	{
		return Intercom && GRAY_Features.Enabled(GRAY_Features.VEHICLE_INTERCOM);
	}

	bool AllowsRack()
	{
		return Rack && GRAY_Features.Enabled(GRAY_Features.VEHICLE_RACKS);
	}

	bool AllowsExternalIntercom()
	{
		return ExternalIntercom && AllowsIntercom() && GRAY_Features.Enabled(GRAY_Features.EXTERNAL_INTERCOM) && HasSupply();
	}

	bool AllowsExternalRack()
	{
		return ExternalRack && AllowsRack() && GRAY_Features.Enabled(GRAY_Features.EXTERNAL_RACKS) && HasSupply();
	}

	static GRAY_VehicleStation Connected(IEntity body, out bool cargo)
	{
		GRAY_VehicleStation station = Find(body, cargo);
		if (station || !body)
			return station;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (mic)
			return mic.GRAY_ExternalStation();
		return null;
	}

	// Use prefab names, not localized labels or seat order. Both endpoint
	// issuance and transmit authorization resolve the same current seat.
	bool IsCommander(BaseCompartmentSlot seat)
	{
		return seat && !CommanderSeat.IsEmpty() && (seat.GetCompartmentName(true) == CommanderSeat || seat.GetCompartmentName() == CommanderSeat);
	}

	//------------------------------------------------------------------------------------------------
	bool IsCrew(notnull BaseCompartmentSlot seat)
	{
		if (seat.GetType() != ECompartmentType.CARGO)
			return true;
		return AdditionalCrewSeats && AdditionalCrewSeats.Contains(seat.GetCompartmentName());
	}

	static GRAY_VehicleStation Find(IEntity body, out bool cargo)
	{
		if (!body)
			return null;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access)
			return null;
		BaseCompartmentSlot seat = access.GetCompartment();
		if (!seat || seat.GetOccupant() != body)
			return null;
		IEntity vehicle = seat.GetVehicle();
		if (!vehicle)
			return null;
		GRAY_VehicleStation station = Resolve(vehicle);
		if (station)
			cargo = !station.IsCrew(seat);
		return station;
	}
}

[ComponentEditorProps(category: "Voice Slider", description: "Identifies temporary vehicle radio equipment")]
class GRAY_VehicleEndpointClass : ScriptComponentClass
{
}

class GRAY_VehicleEndpoint : ScriptComponent
{
	static const int BASE = 710000;
	static const int CHANNELS = 6;

	[Attribute("0", UIWidgets.CheckBox, "Rack instead of intercom")]
	bool m_bRack;

	protected int m_iCrewSet = -1;
	protected bool m_bResumeOnRepair;

	// Presentation only. The exterior action can have multiple sockets. Retain its actual
	// context even if the operator walks closer to a different one.
	[RplProp()]
	protected string m_sOutlet;

	[RplProp()]
	protected int m_iHandset;

	[RplProp()]
	protected vector m_vTurn;

	//------------------------------------------------------------------------------------------------
	void SetTurn(vector turn)
	{
		if (!Replication.IsServer() || turn == m_vTurn)
			return;
		m_vTurn = turn;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	vector Turn()
	{
		return m_vTurn;
	}

	//------------------------------------------------------------------------------------------------
	void SetOutlet(UserActionContext point)
	{
		if (!point || !Replication.IsServer())
			return;
		m_sOutlet = point.GetContextName();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	string Outlet()
	{
		return m_sOutlet;
	}

	//------------------------------------------------------------------------------------------------
	void PresentHandset(int pose)
	{
		if (!Replication.IsServer() || m_iHandset == pose)
			return;
		m_iHandset = pose;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	int Handset()
	{
		return m_iHandset;
	}

	// One state on each crew terminal. Bit 0 selects the physical set,
	// 1..5 are level, 6..12 select speaker dial + 1 (zero off). Keep
	// transmitter power separate to preserve all 20 milliwatt bits.
	[RplProp()]
	protected int m_iPanel;
	[RplProp()]
	protected int m_iPanelPowerMW;

	//------------------------------------------------------------------------------------------------
	void SetPanel(int slot, int channel, int level, int mw)
	{
		int state = slot | (level << 1) | ((channel + 1) << 6);
		if (m_iPanel == state && m_iPanelPowerMW == mw)
			return;
		m_iPanel = state;
		m_iPanelPowerMW = mw;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	int Slot()
	{
		return m_iPanel & 1;
	}

	//------------------------------------------------------------------------------------------------
	int PowerSetting()
	{
		return m_iPanelPowerMW;
	}

	//------------------------------------------------------------------------------------------------
	int DialIndex(BaseTransceiver dial)
	{
		if (!dial)
			return -1;
		BaseRadioComponent radio = dial.GetRadio();
		if (!radio || radio.GetOwner() != GetOwner())
			return -1;
		int count = radio.TransceiversCount();
		for (int i = 0; i < count; i++)
		{
			if (radio.GetTransceiver(i) == dial)
				return i;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	int SpeakerLevel(BaseTransceiver dial)
	{
		int dialNumber = (m_iPanel >> 6) & 127;
		if (!m_bRack || !dialNumber || DialIndex(dial) != dialNumber - 1)
			return -1;
		return (m_iPanel >> 1) & 31;
	}

	protected GRAY_RackUnit m_RackUnit;
	protected BaseRadioComponent m_Device;
	protected SCR_PlayerController m_Wearer;

	//------------------------------------------------------------------------------------------------
	GRAY_RackUnit RackUnit()
	{
		return m_RackUnit;
	}

	//------------------------------------------------------------------------------------------------
	BaseRadioComponent Device()
	{
		return m_Device;
	}

	//------------------------------------------------------------------------------------------------
	SCR_PlayerController Crew()
	{
		return m_Wearer;
	}

	//------------------------------------------------------------------------------------------------
	void JoinRack(GRAY_RackUnit unit, BaseRadioComponent device, SCR_PlayerController operatorPC)
	{
		m_RackUnit = unit;
		m_Device = device;
		m_Wearer = operatorPC;
		unit.Join(this);
		device.m_OnPowerChanged.Insert(PowerChanged);
		device.m_OnTansceiverFrequencyChangedInvoker.Insert(FrequencyChanged);
	}

	//------------------------------------------------------------------------------------------------
	void LeaveRack()
	{
		if (m_Device)
		{
			m_Device.m_OnPowerChanged.Remove(PowerChanged);
			m_Device.m_OnTansceiverFrequencyChangedInvoker.Remove(FrequencyChanged);
		}
		if (m_RackUnit)
			m_RackUnit.Leave(this);
		m_RackUnit = null;
		m_Device = null;
		m_Wearer = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void PowerChanged(bool powered)
	{
		if (m_RackUnit)
			m_RackUnit.Switched(this, powered);
	}

	//------------------------------------------------------------------------------------------------
	protected void FrequencyChanged(BaseTransceiver tx, int before, int after)
	{
		if (m_RackUnit)
			m_RackUnit.Tuned(this, tx, after);
	}

	//------------------------------------------------------------------------------------------------
	// The power switch is also available on a switched-off radio. All other
	// controls require an energized set. Never trust a requested vehicle ID.
	bool Controls(GRAY_RackUnit unit)
	{
		if (!Replication.IsServer() || !unit || unit != m_RackUnit || !m_bRack || !m_Device || !m_Wearer)
			return false;
		IEntity body = m_Wearer.GetControlledEntity();
		if (!body || !Attached(body) || !GRAY_RadioSpeaker.Alive(body) || m_Wearer.GRAY_RackAt(unit.Slot()) != m_Device)
			return false;
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Connected(body, cargo);
		if (!station || station.GetOwner() != unit.VehicleOwner() || !station.HasSupply() || !station.AllowsRack() || station.SupplySwitch() != GRAY_EIntercomPower.NORMAL)
			return false;
		SCR_Faction faction = station.RackFaction(body);
		if (!faction || faction.GetFactionRadioEncryptionKey() != unit.Network() || m_Device.GetEncryptionKey() != unit.Network())
			return false;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (!mic)
			return false;
		if (mic.GRAY_ExternalStation() == station)
			return station.AllowsExternalRack() && mic.GRAY_ExternalRack() && m_Wearer.GRAY_OnRackCable(body);
		return station.SeatRack(body, cargo);
	}

	//------------------------------------------------------------------------------------------------
	// An interrupted supply silences the existing terminal. Preserve its
	// dials and leave a deliberately switched-off radio off after repair.
	static bool Maintain(BaseRadioComponent radio, IEntity body, bool supplied)
	{
		GRAY_VehicleEndpoint endpoint = From(radio.GetTransceiver(0));
		if (!endpoint || !endpoint.Attached(body))
			return false;
		if (!supplied && radio.IsPowered())
		{
			endpoint.m_bResumeOnRepair = true;
			radio.SetPower(false);
		}
		else if (supplied && endpoint.m_bResumeOnRepair)
		{
			endpoint.m_bResumeOnRepair = false;
			radio.SetPower(true);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The endpoint is destroyed on station change. Do not remember a
	// placeholder if the parent arrives before the seat or exterior cable.
	int CrewSet()
	{
		if (m_iCrewSet >= 0)
			return m_iCrewSet;
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Connected(GetOwner().GetParent(), cargo);
		if (!station)
			return GRAY_EIntercomSet.GENERIC;
		m_iCrewSet = station.IntercomSet;
		return m_iCrewSet;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsChannel(int frequency)
	{
		return frequency >= BASE && frequency < BASE + CHANNELS;
	}

	// Server spawns and replica arrivals both carry world coordinates.
	// Anchor to the wearer before parenting, then convert to local once.
	void AttachTo(IEntity body)
	{
		IEntity device = GetOwner();
		if (!body || !device || device.GetParent())
			return;
		vector anchor[4];
		body.GetWorldTransform(anchor);
		device.SetWorldTransform(anchor);
		body.AddChild(device, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
	}

	static string ChannelName(int frequency)
	{
		if (!IsChannel(frequency))
			return "Intercom";
		return "CH " + (frequency - BASE + 1).ToString();
	}

	static GRAY_VehicleEndpoint From(BaseTransceiver tx)
	{
		if (!tx || !tx.GetRadio())
			return null;
		return GRAY_VehicleEndpoint.Cast(tx.GetRadio().GetOwner().FindComponent(GRAY_VehicleEndpoint));
	}

	bool Attached(IEntity body)
	{
		IEntity parent = GetOwner().GetParent();
		while (parent && parent != body)
			parent = parent.GetParent();
		return body && parent == body;
	}

	bool Allowed(IEntity body)
	{
		bool cargo;
		GRAY_VehicleStation vehicle = GRAY_VehicleStation.Connected(body, cargo);
		if (!vehicle || !vehicle.HasSupply() || !Attached(body) || GRAY_SpectatorVoice.Active(body))
			return false;
		int power = vehicle.SupplySwitch();
		if (power == GRAY_EIntercomPower.OFF || (m_bRack && power != GRAY_EIntercomPower.NORMAL))
			return false;
		BaseRadioComponent radio = BaseRadioComponent.Cast(GetOwner().FindComponent(BaseRadioComponent));
		if (!radio || !radio.IsPowered())
			return false;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (!mic)
			return false;
		if (mic.GRAY_ExternalStation() == vehicle)
		{
			if (m_bRack)
				return vehicle.AllowsExternalRack() && mic.GRAY_ExternalRack();
			if (!vehicle.AllowsExternalIntercom())
				return false;
		}
		if (m_bRack)
			return vehicle.SeatRack(body, cargo);
		BaseTransceiver line = radio.GetTransceiver(0);
		if (!line || !IsChannel(line.GetFrequency()))
			return false;
		return mic.GRAY_OnIntercom() && vehicle.AllowsIntercom() && (!cargo || vehicle.PassengerIntercom) && radio.GetEncryptionKey() == vehicle.IntercomKey();
	}
}

// Bind to the controlled character's native seat events. Only connected
// occupants need a periodic check for retuning, cable distance or lost seats.
modded class SCR_PlayerController
{
	protected GRAY_VehicleStation m_GRAYStation;
	protected BaseRadioComponent m_GRAYHeadset;
	protected ref GRAY_CrewReturn m_aGRAYReturns[5];
	[RplProp(condition: RplCondition.OwnerOnly)]
	protected ref array<RplId> m_aGRAYReturnIds = {};
	protected BaseRadioComponent m_GRAYRack;
	protected BaseRadioComponent m_GRAYAuxRack;
	protected UserActionContext m_GRAYExternalIC;
	protected UserActionContext m_GRAYExternalRack;
	protected ref GRAY_LeadTether m_GRAYExternalICLead;
	protected ref GRAY_LeadTether m_GRAYExternalRackLead;
	protected bool m_GRAYOutside;
	protected BaseCompartmentSlot m_GRAYSeat;
	protected bool m_bGRAYAutoConnect;
	protected int m_iGRAYHand;
	// A missing headset or broken prefab must not delay a working radio.
	// Index 0 is the intercom, 1 and 2 are the installed sets.
	protected float m_GRAYRetry[3];

	//------------------------------------------------------------------------------------------------
	// A crew member can have both a portable and a rack. Match the actual
	// receiving radio before using the external mount for the rival path.
	float GRAY_RivalHeight(RplId radio, IEntity listener, out vector position, out bool flat = false,
		out GRAY_VerticalCut cut = null, int index = 0, out IEntity mount = null)
	{
		flat = false;
		cut = null;
		mount = null;
		if (m_GRAYReceiver && radio == m_GRAYListenerId)
		{
			int model;
			bool rack;
			int fit = m_GRAYReceiver.Fit(model, rack);
			flat = fit < 0;
			cut = GRAY_Antenna.Cut(GRAY_RadioKit.Aerial(fit, model, rack));
			return m_GRAYReceiver.Antenna(position);
		}
		for (int slot = 0; slot < 2; slot++)
		{
			BaseRadioComponent device = GRAY_RackAt(slot);
			if (!device || !device.GetOwner())
				continue;
			RplComponent node = RplComponent.Cast(device.GetOwner().FindComponent(RplComponent));
			if (node && node.Id() == radio)
			{
				if (index >= 0 && index < device.TransceiversCount())
				{
					int rackModel;
					bool mounted;
					int rackFit = GRAY_RadioKit.Read(device.GetTransceiver(index), rackModel, mounted);
					cut = GRAY_Antenna.Cut(GRAY_RadioKit.Aerial(rackFit, rackModel, mounted));
				}
				int mountCm;
				position = GRAY_VehicleStation.RackPosition(listener, mountCm, mount);
				return mountCm * 0.01;
			}
		}
		RplComponent carried = RplComponent.Cast(Replication.FindItem(radio));
		if (carried && carried.GetEntity())
		{
			SCR_RadioComponent gadget = SCR_RadioComponent.Cast(carried.GetEntity().FindComponent(SCR_RadioComponent));
			if (gadget && gadget.GRAY_Mast())
			{
				cut = GRAY_Antenna.Cut(gadget.GRAY_Mast());
				int mastCm;
				position = GRAY_VehicleStation.RackPosition(listener, mastCm, mount);
				return mastCm * 0.01;
			}
			if (gadget)
			{
				flat = gadget.GRAY_IsFlat();
				cut = gadget.GRAY_CarriedPattern(index);
			}
		}
		position = listener.GetOrigin();
		return GRAY_FieldLink.Height(listener);
	}

	//------------------------------------------------------------------------------------------------
	//! A single socket changes hands. A second socket accepts an independent lead.
	protected void GRAY_MovePlug(SCR_VoNComponent mic, BaseRadioComponent radio, int fit)
	{
		bool intercom = mic.GRAY_PluggedInto(m_GRAYHeadset);
		bool rack = mic.GRAY_PluggedInto(m_GRAYRack) || mic.GRAY_PluggedInto(m_GRAYAuxRack);
		if (m_GRAYMonitorTx && mic.GRAY_PluggedInto(m_GRAYMonitorTx.GetRadio()) && (fit & GRAY_AudioLead.LISTEN_ONLY))
			GRAY_ReportRelease();
		SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
		if (radio && m_iGRAYHand && m_GRAYStation)
		{
			bool onRack = wearer.GRAY_HasRackHandset();
			if (onRack && (radio == m_GRAYRack || radio == m_GRAYAuxRack))
			{
				if (m_GRAYOutside || !GRAY_HullPhone.Managed(m_GRAYStation.GetOwner(), true))
					wearer.GRAY_ReturnPhone();
			}
			else if (!onRack && radio == m_GRAYHeadset && (m_GRAYOutside || m_GRAYStation.CrewBox != GRAY_ECrewModel.C2298))
				wearer.GRAY_ReturnPhone();
		}
		mic.GRAY_SetAudioLead(radio, fit);
		if (!radio && mic.GRAY_Kit)
			mic.GRAY_Kit.RecheckKit();
		if (!m_GRAYStation)
			return;

		// A person outside who unplugs also leaves that station. Moving between
		// two sets on the same installation keeps the existing tether and winding.
		if (m_GRAYOutside)
		{
			if (intercom && radio != m_GRAYHeadset)
			{
				m_GRAYExternalIC = null;
				m_GRAYExternalICLead = null;
			}
			if (rack && (!radio || (radio != m_GRAYRack && radio != m_GRAYAuxRack)))
			{
				m_GRAYExternalRack = null;
				m_GRAYExternalRackLead = null;
			}
		}
		GRAY_CheckStation();
		GRAY_RefreshPlug(m_GRAYRack);
		GRAY_RefreshPlug(m_GRAYAuxRack);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RefreshPlug(BaseRadioComponent radio)
	{
		if (!radio)
			return;
		GRAY_VehicleEndpoint port = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
		if (port && port.RackUnit() && port.RackUnit().RackPTT)
			port.RackUnit().RackPTT.Refresh(GetGame().GetWorld().GetWorldTime());
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_ConnectOutside(GRAY_VehicleStation station, UserActionContext point, bool rack, bool handsFree = false)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !station || !point || !GRAY_RadioSpeaker.Alive(body) || CompartmentAccessComponent.GetVehicleIn(body))
			return;
		ChimeraCharacter user = ChimeraCharacter.Cast(body);
		if (user.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return;
		if ((rack && !station.AllowsExternalRack()) || (!rack && !station.AllowsExternalIntercom()))
			return;
		if (GRAY_SpectatorVoice.Active(body) || vector.Distance(body.GetOrigin(), point.GetOrigin()) > Math.Min(2.5, station.CableLength))
			return;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic)
			return;
		GRAY_HandsetRack pickup;
		int carried = mic.GRAY_Headgear();
		if (handsFree && !rack)
		{
			if (!mic.GRAY_Kit)
				return;
			carried = mic.GRAY_Kit.CarriedFit();
			if (!carried && !(m_GRAYStation == station && m_GRAYExternalIC))
				return;
		}
		else if (!carried)
			carried = GRAY_EHeadset.FIELD;
		bool already = m_GRAYStation == station && m_GRAYExternalRack;
		bool installed = Vehicle.Cast(station.GetOwner()) != null;
		bool taking = !handsFree && installed && (m_GRAYStation != station || (rack && !m_GRAYExternalRack) || (!rack && !m_GRAYExternalIC));
		if (taking)
		{
			GRAY_VehicleComms hardware = GRAY_VehicleComms.Cast(station.GetOwner().FindComponent(GRAY_VehicleComms));
			if (!hardware || hardware.Occupied(rack) || !GRAY_HandsetRack.CanTake(body))
				return;
			if (rack && !hardware.RackHandset)
				return;
			if (rack && hardware.HandsetDoors && !hardware.HandsetDoors.IsEmpty())
			{
				ActionsManagerComponent actions = ActionsManagerComponent.Cast(station.GetOwner().FindComponent(ActionsManagerComponent));
				if (GRAY_CabinRoute.Nearby(station.GetOwner(), SCR_ChimeraCharacter.Cast(user), actions, point.GetContextName()) != point)
					return;
			}
			else if (hardware.ExteriorPhone.IsEmpty() || point.GetContextName() != hardware.ExteriorPhone)
				return;
			if (!rack && GRAY_LavPanel.DoorPhone(station.GetOwner(), point.GetContextName()) && !GRAY_LavPanel.Reach(station.GetOwner(), body))
				return;
			if (m_GRAYStation == station && m_iGRAYHand)
				return;
		}
		if (rack && !already)
		{
			pickup = GRAY_HandsetRack.Cast(station.GetOwner().FindComponent(GRAY_HandsetRack));
			if (!station.Unit().RackPTT.CanPlug(this, !handsFree))
				return;
			if (pickup && (!pickup.CanShare(body) || (!handsFree && !GRAY_HandsetRack.CanTake(body))))
				return;
		}
		if (handsFree && rack && already && !mic.GRAY_PluggedInto(m_GRAYRack))
		{
			if (m_GRAYRack && station.Unit().RackPTT.CanPlug(this))
				GRAY_MovePlug(mic, m_GRAYRack, carried);
			return;
		}
		if (m_GRAYStation != station)
			GRAY_LeaveStation(body);
		SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
		if (taking && !wearer.GRAY_BorrowPhone(body, station, rack))
			return;
		if (!taking && m_iGRAYHand && wearer.GRAY_HasRackHandset() == rack)
			wearer.GRAY_ReturnPhone();
		m_GRAYStation = station;
		m_GRAYOutside = true;
		if (rack)
		{
			m_GRAYExternalRackLead = null;
			m_GRAYRetry[1] = 0;
			m_GRAYRetry[2] = 0;
			if (m_GRAYExternalRack)
				m_GRAYExternalRack = null;
			else
				m_GRAYExternalRack = point;
		}
		else
		{
			m_GRAYExternalICLead = null;
			m_GRAYRetry[0] = 0;
			if (m_GRAYExternalIC)
				m_GRAYExternalIC = null;
			else
				m_GRAYExternalIC = point;
		}
		GetGame().GetCallqueue().Remove(GRAY_CheckStation);
		GetGame().GetCallqueue().CallLater(GRAY_CheckStation, 250, true);
		GRAY_CheckStation();

		if (handsFree && rack && m_GRAYExternalRack == point && m_GRAYRack)
		{
			GRAY_MovePlug(mic, m_GRAYRack, carried);
			return;
		}

		if (handsFree && !rack && m_GRAYExternalIC == point && m_GRAYHeadset)
		{
			GRAY_MovePlug(mic, m_GRAYHeadset, carried);
			return;
		}

		// Lower the weapon only after a successful exterior pickup.
		bool connected = (rack && m_GRAYExternalRack == point && m_GRAYRack) || (!rack && m_GRAYExternalIC == point && m_GRAYHeadset);
		if (taking && !connected)
		{
			GRAY_LeaveStation(body);
			return;
		}
		if ((pickup || taking) && connected)
			GRAY_FreePhoneHand(body);
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the weapon equipped while freeing the support hand.
	protected void GRAY_FreePhoneHand(IEntity body)
	{
		if (this == GetGame().GetPlayerController())
			GRAY_HandsetRack.FreeHand(body);
		else
			Rpc(RpcDo_GRAYTakeHandset, GRAY_SpeakerReceiver.DeviceId(body));
	}

	//------------------------------------------------------------------------------------------------
	// The owner drives equipment changes. A delayed pickup must never
	// lower the weapon of a newly spawned or newly controlled character.
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYTakeHandset(RplId wearer)
	{
		IEntity body = GetControlledEntity();
		if (this == GetGame().GetPlayerController() && body && body == GRAY_SpeakerReceiver.Resolve(wearer))
			GRAY_HandsetRack.FreeHand(body);
	}

	override void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		super.OnControlledEntityChanged(from, to);
		if (this == GetGame().GetPlayerController())
		{
			GRAY_HeadsetSlot.RefreshWearer(from);
			GRAY_HeadsetSlot.RefreshWearer(to);
		}
		if (!Replication.IsServer())
			return;
		SCR_CompartmentAccessComponent access;
		if (from)
		{
			SCR_VoNComponent former = GRAY_AudioLead.Wearer(from);
			if (former)
			{
				former.GRAY_WatchKit(null);
				former.GRAY_DetachAudio();
			}
			access = SCR_CompartmentAccessComponent.Cast(from.FindComponent(SCR_CompartmentAccessComponent));
			if (access)
			{
				access.GetOnCompartmentEntered().Remove(GRAY_SeatEntered);
				access.GetOnCompartmentLeft().Remove(GRAY_SeatLeft);
			}
		}
		GRAY_LeaveStation(from);
		SCR_VoNComponent wearer = GRAY_AudioLead.Wearer(to);
		if (wearer)
			wearer.GRAY_WatchKit(this);
		if (!to || (!GRAY_Features.Enabled(GRAY_Features.VEHICLE_INTERCOM) && !GRAY_Features.Enabled(GRAY_Features.VEHICLE_RACKS)))
			return;
		access = SCR_CompartmentAccessComponent.Cast(to.FindComponent(SCR_CompartmentAccessComponent));
		if (!access)
			return;
		access.GetOnCompartmentEntered().Insert(GRAY_SeatEntered);
		access.GetOnCompartmentLeft().Insert(GRAY_SeatLeft);
		if (access.GetCompartment())
			GRAY_JoinStation();
	}

	protected void GRAY_SeatEntered(IEntity target, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		if (m_GRAYOutside)
			GRAY_LeaveStation(GetControlledEntity());
		GetGame().GetCallqueue().Remove(GRAY_JoinStation);
		GetGame().GetCallqueue().CallLater(GRAY_JoinStation, 50);
	}

	protected void GRAY_SeatLeft(IEntity target, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		GRAY_LeaveStation(GetControlledEntity());
		if (move)
			GetGame().GetCallqueue().CallLater(GRAY_JoinStation, 100);
	}

	protected void GRAY_JoinStation()
	{
		bool cargo;
		IEntity body = GetControlledEntity();
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
		if (!station || (!station.AllowsIntercom() && !station.AllowsRack()) || GRAY_SpectatorVoice.Active(body))
			return;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access || !access.GetCompartment())
			return;
		if (station != m_GRAYStation || m_GRAYSeat != access.GetCompartment())
		{
			GRAY_LeaveStation(body);
			m_GRAYSeat = access.GetCompartment();
			m_GRAYStation = station;
			GRAY_AudioStorage equipment = GRAY_AudioStorage.Find(station.GetOwner());
			m_bGRAYAutoConnect = !cargo && (!station.Cabin || !station.Cabin.SpeakerPTT || (equipment && equipment.Shared() && equipment.KitPort() >= 0));
			if (equipment && !equipment.Shared() && (!cargo || station.PassengerIntercom) && station.AllowsIntercom())
			{
				int port = equipment.DeviceAt(m_GRAYSeat, false);
				// Wearing the installed set is independent of intercom power.
				SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
				m_bGRAYAutoConnect = port >= 0 && wearer.GRAY_WearSet(equipment, port, equipment.Get(port), true);
			}
		}
		GetGame().GetCallqueue().Remove(GRAY_CheckStation);
		GetGame().GetCallqueue().CallLater(GRAY_CheckStation, 250, true);
		GRAY_CheckStation();
	}

	protected BaseRadioComponent GRAY_IssueRadio(IEntity body, ResourceName prefab, string key, int frequency, int range, bool rack, int slot = 0)
	{
		if (key.IsEmpty())
			return null;
		int service;
		if (rack)
			service = slot + 1;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = body.GetOrigin();
		// Use the light vehicle version for supported stock radio selections.
		if (rack && prefab == "{73950FBA2D7DB5C5}Prefabs/Items/Equipment/Radios/Radio_ANPRC68.et")
			prefab = "{96BD2D219F010201}Prefabs/Radio_VoiceANPRC68.et";
		if (rack && prefab == "{E1A5D4B878AA8980}Prefabs/Items/Equipment/Radios/Radio_R148.et")
			prefab = "{96BD2D219F010202}Prefabs/Radio_VoiceR148.et";
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
		{
			GRAY_VoiceLog.Warn("vehicle.load", prefab, GetPlayerId());
			m_GRAYRetry[service] = GetGame().GetWorld().GetWorldTime() + 3000;
			return null;
		}
		IEntity item = GetGame().SpawnEntityPrefab(resource, body.GetWorld(), params);
		if (!item)
		{
			GRAY_VoiceLog.Warn("vehicle.spawn", prefab, GetPlayerId());
			m_GRAYRetry[service] = GetGame().GetWorld().GetWorldTime() + 3000;
			return null;
		}
		BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint));
		bool valid = radio && !item.FindComponent(InventoryItemComponent) && item.FindComponent(RplComponent) && endpoint && endpoint.m_bRack == rack && radio.TransceiversCount() > 0;
		if (valid && !rack)
		{
			BaseTransceiver headset = radio.GetTransceiver(0);
			valid = radio.TransceiversCount() == 1 && headset && headset.GetMinFrequency() == GRAY_VehicleEndpoint.BASE
				&& headset.GetMaxFrequency() == GRAY_VehicleEndpoint.BASE + GRAY_VehicleEndpoint.CHANNELS - 1 && headset.GetFrequencyResolution() == 1;
		}
		if (!valid)
		{
			GRAY_VoiceLog.Warn("vehicle.invalid-endpoint", prefab, GetPlayerId());
			m_GRAYRetry[service] = GetGame().GetWorld().GetWorldTime() + 30000;
			SCR_EntityHelper.DeleteEntityAndChildren(item);
			return null;
		}
		radio.SetEncryptionKey(key);
		radio.SetPower(true);
		if (rack)
		{
			m_GRAYStation.Unit(slot).Initialize(key, frequency, radio);
			range = GRAY_RadioReach.RackMetres(body.GetWorld(), range);
		}
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			BaseTransceiver tx = radio.GetTransceiver(i);
			if (!rack)
				tx.SetFrequency(frequency);
			if (range > 0)
				tx.SetRange(Math.ClampInt(range, 1, GRAY_RadioReach.MOST));
			tx.SetMuteState(false);
		}
		if (m_GRAYOutside)
		{
			if (rack)
				endpoint.SetOutlet(m_GRAYExternalRack);
			else
				endpoint.SetOutlet(m_GRAYExternalIC);
		}
		endpoint.AttachTo(body);
		if (item.GetParent() == body)
		{
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.EndpointsIssued++;
			return radio;
		}
		GRAY_VoiceLog.Warn("vehicle.attach", prefab, GetPlayerId());
		m_GRAYRetry[service] = GetGame().GetWorld().GetWorldTime() + 3000;
		SCR_EntityHelper.DeleteEntityAndChildren(item);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Recheck position on a control change between cable maintenance ticks.
	protected bool GRAY_RearHandset()
	{
		return m_GRAYOutside && m_iGRAYHand == GRAY_ECabinPhone.INTERCOM && m_GRAYExternalIC
			&& m_GRAYStation && m_GRAYStation.Cabin && m_GRAYStation.Cabin.IsBoxPhone(m_GRAYExternalIC.GetContextName());
	}

	bool GRAY_OnRackCable(IEntity body)
	{
		if (GRAY_RearHandset())
			return body && m_GRAYStation.AllowsExternalRack() && GRAY_LeadHolds(body, m_GRAYExternalIC, false);
		return body && m_GRAYOutside && m_GRAYStation && m_GRAYExternalRack && GRAY_LeadHolds(body, m_GRAYExternalRack, true);
	}

	//------------------------------------------------------------------------------------------------
	BaseRadioComponent GRAY_RackAt(int slot)
	{
		if (!slot)
			return m_GRAYRack;
		if (slot == 1)
			return m_GRAYAuxRack;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// A person can use another set while this radio loses power or access.
	void GRAY_ReleaseRackKey(BaseRadioComponent radio)
	{
		if (radio && m_GRAYMonitorTx && m_GRAYMonitorTx.GetRadio() == radio)
			GRAY_ReportRelease();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_DropRack(BaseRadioComponent radio)
	{
		if (!radio)
			return;
		GRAY_DetachTerminal(radio);
		GRAY_ReleaseRackKey(radio);
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
		if (terminal)
			terminal.LeaveRack();
		GRAY_RevokeStationRadio(radio);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RevokeStationRadio(BaseRadioComponent radio)
	{
		if (radio && GRAY_RadioWindow.Active)
			GRAY_RadioWindow.Active.EndpointsRevoked++;
		GRAY_Revoke(radio);
	}

	//------------------------------------------------------------------------------------------------
	protected BaseRadioComponent GRAY_CheckRack(IEntity body, SCR_Faction faction, float now, bool supplied, int slot)
	{
		BaseRadioComponent radio = GRAY_RackAt(slot);
		if (radio)
		{
			GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
			if (faction && radio.GetEncryptionKey() == faction.GetFactionRadioEncryptionKey()
				&& terminal && terminal.Attached(body) && terminal.RackUnit())
			{
				terminal.RackUnit().Maintain(terminal, supplied, now);
				return radio;
			}
			GRAY_DropRack(radio);
		}

		if (!faction || !supplied || now < m_GRAYRetry[slot + 1])
			return null;
		ResourceName prefab = m_GRAYStation.RackRadio;
		if (slot)
			prefab = m_GRAYStation.SecondRackRadio;
		if (prefab == GRAY_VehicleStation.ASIP_ENDPOINT && !m_GRAYStation.Unit(slot).HasManpack())
			return null;
		if (prefab.IsEmpty() || !m_GRAYStation.Unit(slot).Available(faction.GetFactionRadioEncryptionKey()))
			return null;
		radio = GRAY_IssueRadio(body, prefab, faction.GetFactionRadioEncryptionKey(), faction.GetFactionRadioFrequency(), m_GRAYStation.RackRange, true, slot);
		if (!radio)
			return null;
		// Connect may immediately tell the new user that the set is keyed.
		if (slot)
			m_GRAYAuxRack = radio;
		else
			m_GRAYRack = radio;
		GRAY_VehicleEndpoint.From(radio.GetTransceiver(0)).JoinRack(m_GRAYStation.Unit(slot), radio, this);
		return radio;
	}

	//------------------------------------------------------------------------------------------------
	//! Never detach a personal radio just because the player leaves a seat.
	protected void GRAY_DetachTerminal(BaseRadioComponent radio)
	{
		if (!radio || !radio.GetOwner())
			return;
		SCR_VoNComponent voice = GRAY_AudioLead.Wearer(radio.GetOwner().GetParent());
		if (voice && voice.GRAY_PluggedInto(radio))
			voice.GRAY_DetachAudio();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_LeaveStation(IEntity body)
	{
		GetGame().GetCallqueue().Remove(GRAY_JoinStation);
		GetGame().GetCallqueue().Remove(GRAY_CheckStation);
		if (body && (m_GRAYOutside || m_GRAYStation || m_GRAYHeadset || m_GRAYRack || m_GRAYAuxRack))
		{
			SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
			if (mic)
			{
				mic.GRAY_PublishRadios(null, null);
				mic.GRAY_SetIntercom(false);
				mic.GRAY_SetExternal(null, false);
				if (mic.GRAY_Kit)
					mic.GRAY_Kit.RecheckKit();
			}
		}
		SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
		wearer.GRAY_ReleaseSet(false);
		wearer.GRAY_ReturnPhone();
		if (m_GRAYStation && m_GRAYHeadset)
			m_GRAYStation.DropPriority(GRAY_VehicleEndpoint.From(m_GRAYHeadset.GetTransceiver(0)));
		wearer.GRAY_StopReturns();
		GRAY_DetachTerminal(m_GRAYHeadset);
		GRAY_RevokeStationRadio(m_GRAYHeadset);
		GRAY_DropRack(m_GRAYRack);
		GRAY_DropRack(m_GRAYAuxRack);
		m_GRAYHeadset = null;
		m_GRAYRack = null;
		m_GRAYAuxRack = null;
		m_GRAYStation = null;
		m_GRAYSeat = null;
		m_bGRAYAutoConnect = false;
		m_GRAYOutside = false;
		m_GRAYExternalIC = null;
		m_GRAYExternalRack = null;
		m_GRAYExternalICLead = null;
		m_GRAYExternalRackLead = null;
		for (int i = 0; i < 3; i++)
			m_GRAYRetry[i] = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the normal service, ownership and range checks. A wrap can use up
	//! the remaining cable while the player is still close to the action.
	protected bool GRAY_LeadHolds(IEntity body, UserActionContext point, bool rack)
	{
		vector start = point.GetOrigin();
		float limit = m_GRAYStation.CableLength;
		IEntity mount = m_GRAYStation.GetOwner();
		bool rear = !rack && GRAY_LavPanel.DoorPhone(mount, point.GetContextName());
		if (rear && !GRAY_LavPanel.Open(mount))
			return false;
		GRAY_CabinRoute route = GRAY_CabinRoute.Find(mount, point.GetContextName());
		if (route)
		{
			// Opening the door grants reach. Nothing ties the lead to the door.
			if (!rack || !route.Open(mount))
				return false;
			limit = GRAY_CabinRoute.Source(mount, start);
			if (limit <= 0)
				return false;
		}
		else if (vector.Distance(body.GetOrigin(), start) > limit)
			return false;
		ChimeraCharacter wearer = ChimeraCharacter.Cast(body);
		if (!wearer)
			return false;
		GRAY_LeadTether tether = m_GRAYExternalICLead;
		vector end = wearer.EyePosition();
		if (!rack && m_iGRAYHand == GRAY_ECabinPhone.INTERCOM)
			end = GRAY_LeadGrip.CableExit(wearer);
		if (rack)
		{
			tether = m_GRAYExternalRackLead;
			SCR_VoNComponent voice = GRAY_AudioLead.Wearer(body);
			if (m_iGRAYHand == GRAY_ECabinPhone.RACK || !voice || (!voice.GRAY_PluggedInto(m_GRAYRack) && !voice.GRAY_PluggedInto(m_GRAYAuxRack)))
				end = GRAY_LeadGrip.CableExit(wearer);
		}
		if (!tether)
		{
			tether = new GRAY_LeadTether(mount, body);
			// Seed the first sweep at the handoff. Later contacts come from physics.
			if (route)
				tether.Pickup(point.GetOrigin());
			else if (rear)
				tether.Pickup(mount.CoordToParent(GRAY_LavPanel.PASSAGE));
			if (rack)
				m_GRAYExternalRackLead = tether;
			else
				m_GRAYExternalICLead = tether;
		}
		return tether.Measure(body.GetWorld(), start, end) <= limit;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_PublishTurn(BaseRadioComponent radio, GRAY_LeadTether tether)
	{
		if (!radio || !tether)
			return;
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
		if (terminal)
			terminal.SetTurn(tether.State());
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckStation()
	{
		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		// A seat transfer can immediately rejoin and check the new seat.
		// Count the enclosing maintenance pass only once.
		if (!window || window.CheckingStation)
		{
			GRAY_MaintainStation();
			return;
		}
		int started = System.GetTickCount();
		window.CheckingStation = true;
		GRAY_MaintainStation();
		window.CheckingStation = false;
		window.StationChecks++;
		window.StationMs += window.Measure(started);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_MaintainStation()
	{
		IEntity body = GetControlledEntity();
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
		if (body && m_GRAYOutside && m_GRAYStation && !CompartmentAccessComponent.GetVehicleIn(body))
		{
			station = m_GRAYStation;
			if (m_GRAYExternalIC && (!station.AllowsExternalIntercom() || !GRAY_LeadHolds(body, m_GRAYExternalIC, false)))
			{
				m_GRAYExternalIC = null;
				m_GRAYExternalICLead = null;
			}
			if (m_GRAYExternalRack && (!station.AllowsExternalRack() || !GRAY_LeadHolds(body, m_GRAYExternalRack, true)))
			{
				m_GRAYExternalRack = null;
				m_GRAYExternalRackLead = null;
			}
			if (!m_GRAYExternalIC && !m_GRAYExternalRack)
				station = null;
		}
		ChimeraCharacter character = ChimeraCharacter.Cast(body);
		if (!station || station != m_GRAYStation || GRAY_SpectatorVoice.Active(body) || !character || !character.GetCharacterController() || character.GetCharacterController().GetLifeState() == ECharacterLifeState.DEAD)
		{
			GRAY_LeaveStation(body);
			return;
		}
		if (!m_GRAYOutside && (!m_GRAYSeat || m_GRAYSeat.GetOccupant() != body))
		{
			GRAY_LeaveStation(body);
			GRAY_JoinStation();
			return;
		}
		SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
		wearer.GRAY_CheckSpeakerPTT();
		if (!m_GRAYStation)
			return;
		if (m_iGRAYHand && (character.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE || !wearer.GRAY_PhoneHandFree(character)))
		{
			if (m_GRAYOutside)
			{
				GRAY_LeaveStation(body);
				return;
			}
			wearer.GRAY_ReturnPhone();
		}
		bool headset = station.AllowsIntercom() && (!cargo || station.PassengerIntercom);
		bool rack = station.SeatRack(body, cargo);
		if (m_GRAYOutside)
		{
			headset = m_GRAYExternalIC != null;
			rack = m_GRAYExternalRack != null || (GRAY_RearHandset() && station.AllowsExternalRack());
		}
		// Keep the normal seat check through a repairable battery outage.
		if ((wearer.GRAY_HasRackHandset() && !rack) || (!headset && (m_iGRAYHand == GRAY_ECabinPhone.INTERCOM || wearer.GRAY_PhoneAtStation())))
			wearer.GRAY_ReturnPhone();
		bool supplied = station.HasSupply();
		if ((!headset && !rack) || (!supplied && station.Wrecked()))
		{
			GRAY_LeaveStation(body);
			return;
		}
		float now = GetGame().GetWorld().GetWorldTime();
		bool wirePower = supplied && station.SupplySwitch() != GRAY_EIntercomPower.OFF;
		if (m_GRAYHeadset && (!headset || !GRAY_VehicleEndpoint.Maintain(m_GRAYHeadset, body, wirePower)))
		{
			station.DropPriority(GRAY_VehicleEndpoint.From(m_GRAYHeadset.GetTransceiver(0)));
			wearer.GRAY_EndReturn(0);
			GRAY_DetachTerminal(m_GRAYHeadset);
			GRAY_RevokeStationRadio(m_GRAYHeadset);
			m_GRAYHeadset = null;
		}
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (supplied && headset && !m_GRAYHeadset && now >= m_GRAYRetry[0])
		{
			wearer.GRAY_EndReturn(0);
			m_GRAYHeadset = GRAY_IssueRadio(body, station.IntercomRadio, station.IntercomKey(), station.CrewFrequency(), station.IntercomRange, false);
			if (m_GRAYHeadset)
			{
				GRAY_VehicleEndpoint.From(m_GRAYHeadset.GetTransceiver(0)).SetCrewSettings(station.Settings(m_GRAYSeat));
				GRAY_VehicleEndpoint.Maintain(m_GRAYHeadset, body, wirePower);
			}
		}
		if (mic && m_GRAYOutside)
			mic.GRAY_SetExternal(station, rack);

		SCR_Faction faction;
		if (rack)
			faction = station.RackFaction(body);
		m_GRAYRack = GRAY_CheckRack(body, faction, now, supplied, 0);
		if (m_GRAYAuxRack || !station.SecondRackRadio.IsEmpty())
			m_GRAYAuxRack = GRAY_CheckRack(body, faction, now, supplied, 1);
		if (m_GRAYOutside)
		{
			GRAY_PublishTurn(m_GRAYHeadset, m_GRAYExternalICLead);
			GRAY_PublishTurn(m_GRAYRack, m_GRAYExternalRackLead);
			GRAY_PublishTurn(m_GRAYAuxRack, m_GRAYExternalRackLead);
		}
		if (!mic)
			return;
		if (supplied && m_bGRAYAutoConnect)
		{
			wearer.GRAY_AutoConnect(mic, cargo, headset);
			GRAY_RefreshPlug(m_GRAYRack);
			GRAY_RefreshPlug(m_GRAYAuxRack);
		}
		wearer.GRAY_CrewRoutes(body, mic, supplied);
		wearer.GRAY_UpdateReturns(body);
		if (supplied)
			mic.GRAY_PublishRadios(m_GRAYHeadset, m_GRAYRack, m_GRAYAuxRack);
		else
			mic.GRAY_PublishRadios(null, null);
	}
}

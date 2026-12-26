// Prefab capabilities are immutable. A physical set has one selection across all dials.
// Zero selection means the issued configuration, including on a new or unmodified set.
enum GRAY_ERadioModel
{
	AUTO,
	PRC68,
	PRC77,
	R148,
	R107M,
	RF10,
	FM_25_KHZ,
	FM_12_5_KHZ,
	// Authoring presets only. Resolve to a three-bit receiver before use.
	PRC148_FM,
	PRC117F_FM
}

// Local listening equipment only. This is independent of the transmitted
// model ID and never occupies any of the packed power or antenna bits.
enum GRAY_ERadioOutput
{
	RADIO,
	HANDSET,
	HEADSET,
	PANEL_SPEAKER
}

// Listening only. This cannot change native tuning, compatibility or delivery.
enum GRAY_ERadioSpeech
{
	INHERIT,
	ANALOG_FM,
	DIGITAL_VOICE
}

[BaseContainerProps()]
class GRAY_SpareAntenna
{
	[Attribute("0", UIWidgets.ComboBox, "Spare matched to the radio feed. Auto and incompatible entries are ignored.", "", ParamEnumArray.FromEnum(GRAY_EAntenna))]
	int Antenna;

	[Attribute("0", UIWidgets.EditBox, "WHIP_CM uses deployed length (1 to 1000 cm). INSTALLED_DBI uses net gain (-40 to +10 dBi).")]
	float AntennaValue;
}

[BaseContainerProps()]
class GRAY_RadioKit
{
	[Attribute("0", UIWidgets.ComboBox, "Equipment preset. Auto follows prefab ancestry. PRC148 and PRC117F use analog FM, preset power steps and matching antennas.", "", ParamEnumArray.FromEnum(GRAY_ERadioModel))]
	int Model;

	[Attribute("0", UIWidgets.ComboBox, "Local listening equipment. Does not route sound to nearby players.", "", ParamEnumArray.FromEnum(GRAY_ERadioOutput))]
	int Output;

	[Attribute("0", UIWidgets.ComboBox, "Receiver processing for field radio. Inherit follows the listener. Digital voice simulates decoding on the same radio link.", "", ParamEnumArray.FromEnum(GRAY_ERadioSpeech))]
	int Speech;

	[Attribute("0", UIWidgets.EditBox, "Full transmitter output in mW (1 to 1000000). Zero uses model power.")]
	int PowerMW;

	[Attribute("0", UIWidgets.EditBox, "Optional lower output in mW. Zero uses preset steps below full power. A positive override gives two positions. -1 locks full power.")]
	int LowMW;

	[Attribute("0", UIWidgets.ComboBox, "Compatible antenna family. Auto follows the set or external rack.", "", ParamEnumArray.FromEnum(GRAY_ERadioSocket))]
	int Socket;

	[Attribute("0", UIWidgets.ComboBox, "Issued antenna. Choose WHIP_CM or INSTALLED_DBI to use AntennaValue on this socket.", "", ParamEnumArray.FromEnum(GRAY_EAntenna))]
	int Antenna;

	[Attribute("0", UIWidgets.EditBox, "WHIP_CM uses deployed length in cm (1 to 1000), excluding the mount. INSTALLED_DBI uses net gain from -40 to +10 dBi including cable losses, replacing the whip estimate.")]
	float AntennaValue;

	[Attribute("0", UIWidgets.CheckBox, "Keep the issued antenna installed")]
	bool FixedAntenna;

	[Attribute("", UIWidgets.Object, "Optional carried spares, in cycling order. A list replaces the standard choices. The issued antenna is always included.")]
	ref array<ref GRAY_SpareAntenna> SpareAntennas;

	protected static ref GRAY_RadioKit s_Default;

	//------------------------------------------------------------------------------------------------
	static GRAY_RadioKit Default()
	{
		if (!s_Default)
			s_Default = new GRAY_RadioKit();
		return s_Default;
	}

	//------------------------------------------------------------------------------------------------
	int Resolve(BaseTransceiver dial)
	{
		if (Model == GRAY_ERadioModel.PRC148_FM || Model == GRAY_ERadioModel.PRC117F_FM)
			return GRAY_RadioHardware.FM25;
		if (Model > 0 && Model < GRAY_RadioHardware.COUNT)
			return Model;
		return GRAY_RadioHardware.Resolve(dial);
	}

	//------------------------------------------------------------------------------------------------
	int Feed(int model, bool rack)
	{
		if (Socket > 0 && Socket <= GRAY_ERadioSocket.AIRCRAFT)
		{
			// A portable connector alone cannot provide a hull or airframe.
			if (rack || (Socket != GRAY_ERadioSocket.VEHICLE && Socket != GRAY_ERadioSocket.AIRCRAFT))
				return Socket;
		}
		if (rack && GRAY_Antenna.Fits(GRAY_ERadioSocket.AIRCRAFT, Antenna))
			return GRAY_ERadioSocket.AIRCRAFT;
		if (!rack)
		{
			if (Model == GRAY_ERadioModel.PRC148_FM)
				return GRAY_ERadioSocket.MBITR_TNC;
			if (Model == GRAY_ERadioModel.PRC117F_FM)
				return GRAY_ERadioSocket.PRC117F_VHF;
		}
		return GRAY_Antenna.Socket(model, rack);
	}

	//------------------------------------------------------------------------------------------------
	int Full(int model)
	{
		if (PowerMW >= 1 && PowerMW <= 1000000)
			return PowerMW;
		if (Model == GRAY_ERadioModel.PRC148_FM)
			return 5000;
		if (Model == GRAY_ERadioModel.PRC117F_FM)
			return 10000;
		return GRAY_RadioHardware.Milliwatts(model);
	}

	//------------------------------------------------------------------------------------------------
	int Low(int model)
	{
		int low = LowMW;
		if (!low && Model == GRAY_ERadioModel.PRC148_FM)
			low = 100;
		if (!low && (model == GRAY_RadioHardware.R107M || Model == GRAY_ERadioModel.PRC117F_FM))
			low = 1000;
		if (low < 1 || low >= Full(model))
			return Full(model);
		return low;
	}

	//------------------------------------------------------------------------------------------------
	// Full -> lowest -> intermediate steps -> full. Respect an author's
	// lower ceiling, a two-position override, or a locked power switch.
	protected int NextPower(int model, int current)
	{
		int full = Full(model);
		if (current >= full)
			return Low(model);
		if (LowMW)
			return full;
		if (Model == GRAY_ERadioModel.PRC148_FM)
		{
			if (current < 500)
				return Math.Min(500, full);
			if (current < 1000)
				return Math.Min(1000, full);
			if (current < 3000)
				return Math.Min(3000, full);
		}
		else if (Model == GRAY_ERadioModel.PRC117F_FM && current < 5000)
			return Math.Min(5000, full);
		return full;
	}

	//------------------------------------------------------------------------------------------------
	// Keep the original low byte and bits 8..27 for exact milliwatts. Custom
	// antenna codes also use bits 28..30. Stock packets stay byte-for-byte equal.
	// The sign bit marks a whip laid flat.
	static int Pack(int mw, int antenna)
	{
		return (mw << 8) | (antenna & 255) | ((antenna >> 8) << 28);
	}

	//------------------------------------------------------------------------------------------------
	static int Power(int fit, int model)
	{
		if (fit)
			return (fit >> 8) & 0xFFFFF;
		return GRAY_RadioHardware.Milliwatts(model);
	}

	//------------------------------------------------------------------------------------------------
	// Keep fractional watts exact, including radios below 50 mW.
	static string PowerLabel(int mw)
	{
		if (mw % 1000 == 0)
			return (mw / 1000).ToString() + " W";
		if (mw >= 1000 && mw % 100 == 0)
			return (mw * 0.001).ToString(-1, 1) + " W";
		return mw.ToString() + " mW";
	}

	//------------------------------------------------------------------------------------------------
	static int Aerial(int fit, int model, bool rack)
	{
		if (fit)
		{
			int high = (fit >> 28) & 7;
			int id = (fit & 255) | (high << 8);
			if (fit < 0)
				id += GRAY_Antenna.FLAT;
			return id;
		}
		return GRAY_Antenna.Next(GRAY_Antenna.Socket(model, rack), 0);
	}

	//------------------------------------------------------------------------------------------------
	static int Lay(int fit, bool flat)
	{
		if (flat == (fit < 0))
			return fit;
		return fit ^ (1 << 31);
	}

	//------------------------------------------------------------------------------------------------
	int Issued(int model, bool rack)
	{
		int socket = Feed(model, rack);
		int id = GRAY_Antenna.Option(socket, Antenna, AntennaValue);
		if (!id)
			id = GRAY_Antenna.Next(socket, 0);
		return Pack(Full(model), id);
	}

	//------------------------------------------------------------------------------------------------
	// Resolve the supplied list on a server step only. The receiver needs
	// only the selected code, even beyond inventory replication.
	protected int NextAntenna(int model, int current)
	{
		int socket = Feed(model, false);
		if (!SpareAntennas || SpareAntennas.IsEmpty())
			return GRAY_Antenna.Next(socket, current, GRAY_Antenna.Custom(Antenna, AntennaValue));

		int first = Aerial(Issued(model, false), model, false);
		array<int> available = {first};
		foreach (GRAY_SpareAntenna spare : SpareAntennas)
		{
			if (!spare)
				continue;
			int code = GRAY_Antenna.Option(socket, spare.Antenna, spare.AntennaValue);
			if (code && !available.Contains(code))
				available.Insert(code);
		}
		int next = available.Find(current) + 1;
		if (next >= available.Count())
			return first;
		return available[next];
	}

	//------------------------------------------------------------------------------------------------
	int Cycle(int model, int fit, bool changePower)
	{
		bool flat = fit < 0;
		int id = Aerial(Lay(fit, false), model, false);
		int mw = Power(fit, model);
		if (changePower)
			mw = NextPower(model, mw);
		else if (!FixedAntenna)
			id = NextAntenna(model, id);

		return Lay(Pack(mw, id), flat);
	}

	//------------------------------------------------------------------------------------------------
	// The wired system is local to the listener. Never infer it from a
	// frequency, an RF model or the last vehicle the player occupied.
	static int Intercom(BaseTransceiver dial)
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (!endpoint || endpoint.m_bRack)
			return GRAY_EIntercomSet.GENERIC;
		int crew = endpoint.CrewSet();
		if (crew == GRAY_EIntercomSet.R124)
			return GRAY_EIntercomSet.VEHICLE;
		return crew;
	}

	//------------------------------------------------------------------------------------------------
	protected static GRAY_RadioKit LocalKit(IEntity item, GRAY_VehicleEndpoint endpoint)
	{
		if (endpoint)
		{
			if (endpoint.m_bRack)
				return endpoint.m_GRAYRackKit;
			return null;
		}
		SCR_RadioComponent gadget = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
		if (gadget)
			return gadget.m_GRAYRadioKit;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Resolve a caller once. For a loudspeaker use its physical radio, when
	// replicated, without adding fields to the network equipment report.
	static int SpeechMode(BaseTransceiver dial, GRAY_SpeakerReceiver speaker)
	{
		if (!dial || !dial.GetRadio())
			return GRAY_ERadioSpeech.INHERIT;
		if (speaker && speaker.Kind() == GRAY_SpeakerReceiver.RACK)
			return speaker.PanelSpeech();
		IEntity item = dial.GetRadio().GetOwner();
		if (speaker)
			item = speaker.RadioItem();
		if (!item)
			return GRAY_ERadioSpeech.INHERIT;
		GRAY_RadioKit kit = LocalKit(item, GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint)));
		if (kit)
			return kit.Speech;
		return GRAY_ERadioSpeech.INHERIT;
	}

	//------------------------------------------------------------------------------------------------
	// Resolve once at call start. The diagnostic menu can force any output,
	// including plain radio tone on a prefab with an explicit headset.
	static int Listen(BaseTransceiver dial, int choice)
	{
		if (choice > 0 && choice <= GRAY_ERadioOutput.PANEL_SPEAKER + 1)
			return choice - 1;
		if (!dial || !dial.GetRadio() || !dial.GetRadio().GetOwner())
			return GRAY_ERadioOutput.RADIO;

		IEntity item = dial.GetRadio().GetOwner();
		GRAY_SpeakerReceiver speaker = GRAY_SpeakerReceiver.Cast(item.FindComponent(GRAY_SpeakerReceiver));
		if (speaker)
		{
			if (speaker.Kind() != GRAY_SpeakerReceiver.PORTABLE)
				return GRAY_ERadioOutput.PANEL_SPEAKER;
			return speaker.Output();
		}
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint));
		GRAY_RadioKit kit = LocalKit(item, endpoint);
		if (endpoint && !kit)
		{
			IEntity body = item.GetParent();
			bool cargo;
			GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
			if (station && (!endpoint.m_bRack || (station.AllowsIntercom() && (!cargo || station.PassengerIntercom))))
				return GRAY_ERadioOutput.HEADSET;
			return GRAY_ERadioOutput.HANDSET;
		}
		if (kit && kit.Output >= 0 && kit.Output <= GRAY_ERadioOutput.PANEL_SPEAKER)
			return kit.Output;
		return GRAY_ERadioOutput.RADIO;
	}

	//------------------------------------------------------------------------------------------------
	// Only resolve ancestry once per physical set. A temporary rack endpoint
	// shares its installation with the other operators of this vehicle.
	static int Read(BaseTransceiver dial, out int model, out bool rack)
	{
		model = 0;
		rack = false;
		if (!dial || !dial.GetRadio() || !dial.GetRadio().GetOwner())
			return 0;
		IEntity item = dial.GetRadio().GetOwner();
		GRAY_SpeakerReceiver speaker = GRAY_SpeakerReceiver.Cast(item.FindComponent(GRAY_SpeakerReceiver));
		if (speaker)
			return speaker.Fit(model, rack);
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint));
		if (endpoint)
		{
			rack = endpoint.m_bRack;
			if (!rack)
				return 0;
			return endpoint.GRAY_RackFit(dial, model);
		}

		SCR_RadioComponent gadget = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
		if (gadget)
		{
			int fit = gadget.GRAY_Fit(dial, model);
			int mast = gadget.GRAY_Mast();
			if (!mast)
				return fit;
			// Plugged into a ground antenna. It is mounted outside like a vehicle rack.
			rack = true;
			return Pack(Power(fit, model), mast);
		}
		model = GRAY_RadioHardware.Resolve(dial);
		return 0;
	}
}

modded class GRAY_VehicleEndpoint
{
	[Attribute("", UIWidgets.Auto, "Fixed radio equipment for rack endpoints only", category: "Radio hardware")]
	ref GRAY_RadioKit m_GRAYRackKit;

	protected int m_iGRAYRackModel;
	protected int m_iGRAYRackFit;

	//------------------------------------------------------------------------------------------------
	int GRAY_RackFit(BaseTransceiver dial, out int model)
	{
		if (!m_iGRAYRackFit)
		{
			if (m_GRAYRackKit)
			{
				m_iGRAYRackModel = m_GRAYRackKit.Resolve(dial);
				m_iGRAYRackFit = m_GRAYRackKit.Issued(m_iGRAYRackModel, true);
			}
			else
			{
				bool cargo;
				GRAY_VehicleStation station = GRAY_VehicleStation.Connected(GetOwner().GetParent(), cargo);
				// On a proxy the parent/seat or exterior cable can arrive after the
				// dial. Never cache the fallback before the station is available.
				if (!station)
				{
					model = GRAY_RadioHardware.Resolve(dial);
					return GRAY_RadioKit.Default().Issued(model, true);
				}
				m_iGRAYRackFit = station.RackFit(dial, m_iGRAYRackModel);
			}
		}
		model = m_iGRAYRackModel;
		int setting = PowerSetting();
		if (setting)
			return GRAY_RadioKit.Pack(setting, GRAY_RadioKit.Aerial(m_iGRAYRackFit, model, true));
		return m_iGRAYRackFit;
	}
}

modded class SCR_RadioComponent
{
	[Attribute("", UIWidgets.Auto, "Transmitter power, receiver model and antenna choices", category: "Radio hardware")]
	ref GRAY_RadioKit m_GRAYRadioKit;

	[RplProp()]
	protected int m_iGRAYSelected;
	protected int m_iGRAYIssued;
	protected int m_iGRAYModel;

	//------------------------------------------------------------------------------------------------
	int GRAY_Fit(BaseTransceiver dial, out int model)
	{
		if (!m_iGRAYIssued)
		{
			GRAY_RadioKit kit = m_GRAYRadioKit;
			if (!kit)
				kit = GRAY_RadioKit.Default();
			m_iGRAYModel = kit.Resolve(dial);
			m_iGRAYIssued = kit.Issued(m_iGRAYModel, false);
		}
		model = m_iGRAYModel;
		if (m_iGRAYSelected)
			return m_iGRAYSelected;
		return m_iGRAYIssued;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_IsFlat(BaseTransceiver dial = null)
	{
		// Issued whips are upright. The pose is shared by all dials.
		return m_iGRAYSelected < 0 && !GRAY_Mast();
	}

	//------------------------------------------------------------------------------------------------
	//! A fixed integral antenna cannot be unplugged. Auto on a mast supplies an adapter.
	bool GRAY_AcceptsMast(int model, int socket)
	{
		GRAY_RadioKit kit = m_GRAYRadioKit;
		if (!kit)
			kit = GRAY_RadioKit.Default();
		if (kit.FixedAntenna)
			return false;
		return !socket || kit.Feed(model, false) == socket;
	}

	//------------------------------------------------------------------------------------------------
	// Server only. Lays the whip flat or stands it up again. Nothing in the mod calls this yet.
	bool GRAY_LayFlat(BaseTransceiver dial, bool flat)
	{
		if (!Replication.IsServer() || !dial || !dial.GetRadio() || dial.GetRadio().GetOwner() != GetOwner())
			return false;
		int model;
		int fit = GRAY_Fit(dial, model);
		if (GRAY_Mast())
			return false;
		int next = GRAY_RadioKit.Lay(fit, flat);
		if (next == fit)
			return false;
		m_iGRAYSelected = next;
		if (GRAY_ActiveSpeaker)
			GRAY_ActiveSpeaker.ReadHardware();
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_Cycle(BaseTransceiver dial, bool changePower)
	{
		if (!Replication.IsServer() || !dial || !dial.GetRadio() || dial.GetRadio().GetOwner() != GetOwner())
			return false;
		if (!changePower && GRAY_Mast())
			return false;
		int model;
		int fit = GRAY_Fit(dial, model);
		GRAY_RadioKit kit = m_GRAYRadioKit;
		if (!kit)
			kit = GRAY_RadioKit.Default();
		int next = kit.Cycle(model, fit, changePower);
		if (next == fit)
			return false;
		m_iGRAYSelected = next;
		if (GRAY_ActiveSpeaker)
			GRAY_ActiveSpeaker.ReadHardware();
		Replication.BumpMe();
		return true;
	}
}

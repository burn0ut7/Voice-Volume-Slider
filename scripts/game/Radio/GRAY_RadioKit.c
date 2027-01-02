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
	RT_1523F
}

// The modulation on the air is independent of the player's choice of
// analog or digital listening effects. Only fixed-channel voice FM can
// be demodulated by the paired analog station.
enum GRAY_ERadioWaveform
{
	FM_VOICE,
	AM_VOICE,
	DIGITAL,
	HOPPING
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
	[Attribute("", UIWidgets.Object, "Optional wearable audio connection. The RF socket stays separate.")]
	ref GRAY_AudioSocket Audio;

	[Attribute("0", UIWidgets.ComboBox, "Receiver electronics. Auto follows the base radio.", "", ParamEnumArray.FromEnum(GRAY_ERadioModel))]
	int Model;

	[Attribute("0", UIWidgets.ComboBox, "On-air waveform for a fixed-mode set. Only FM voice is compatible with an analog retransmission cable.", "", ParamEnumArray.FromEnum(GRAY_ERadioWaveform))]
	int Waveform;

	[Attribute("0", UIWidgets.ComboBox, "Local listening equipment. Does not route sound to nearby players.", "", ParamEnumArray.FromEnum(GRAY_ERadioOutput))]
	int Output;

	[Attribute("0", UIWidgets.ComboBox, "Receiver processing for field radio. Inherit uses analog FM on stock equipment. Digital voice simulates decoding on the same radio link.", "", ParamEnumArray.FromEnum(GRAY_ERadioSpeech))]
	int Speech;

	[Attribute("0", UIWidgets.EditBox, "Full transmitter output in mW (1 to 1000000). Zero uses model power.")]
	int PowerMW;

	[Attribute("0", UIWidgets.EditBox, "Optional lower output in mW. Zero follows the set. Set a lower value for two positions. -1 locks full power.")]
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
	protected static ref GRAY_RadioKit s_R187;

	//------------------------------------------------------------------------------------------------
	static GRAY_RadioKit Default()
	{
		if (!s_Default)
			s_Default = new GRAY_RadioKit();
		return s_Default;
	}

	//------------------------------------------------------------------------------------------------
	// Published figures for sets from other packs that carry no kit of their own.
	// Resource IDs only, so nothing here needs those packs. An authored kit wins.
	// Sources are in RADIO-PROPAGATION.md#sets-from-other-packs.
	protected static GRAY_RadioKit Match(ResourceName prefab)
	{
		if (prefab.Length() <= 18)
			return null;
		string id = prefab.Substring(1, 16);
		switch (id)
		{
			// R-187-P1.
			case "B343AB76B0725657":
				if (!s_R187)
					s_R187 = Whip(GRAY_ERadioModel.FM_25_KHZ, 4000, 1000, 133);
				return s_R187;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static GRAY_RadioKit Whip(int model, int full, int low, float cm)
	{
		GRAY_RadioKit kit = new GRAY_RadioKit();
		kit.Model = model;
		kit.PowerMW = full;
		kit.LowMW = low;
		kit.Antenna = GRAY_EAntenna.WHIP_CM;
		kit.AntennaValue = cm;
		return kit;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_RadioKit Known(IEntity item)
	{
		if (!item || !item.GetPrefabData())
			return Default();
		GRAY_RadioKit kit = Match(item.GetPrefabData().GetPrefabName());
		BaseContainer source = item.GetPrefabData().GetPrefab();
		while (!kit && source)
		{
			source = source.GetAncestor();
			if (source)
				kit = Match(source.GetResourceName());
		}
		if (kit)
			return kit;
		return Default();
	}

	//------------------------------------------------------------------------------------------------
	int Resolve(BaseTransceiver dial)
	{
		if (Model > 0 && Model < GRAY_RadioHardware.COUNT)
			return Model;
		return GRAY_RadioHardware.Resolve(dial);
	}

	//------------------------------------------------------------------------------------------------
	int Feed(int model, bool rack)
	{
		// Mounts supply a ground plane. A connector alone cannot change the installation.
		if (rack)
		{
			if (Socket == GRAY_ERadioSocket.AIRCRAFT || (Socket != GRAY_ERadioSocket.VEHICLE && GRAY_Antenna.Fits(GRAY_ERadioSocket.AIRCRAFT, Antenna)))
				return GRAY_ERadioSocket.AIRCRAFT;
			return GRAY_ERadioSocket.VEHICLE;
		}
		if (Socket > 0 && Socket <= GRAY_ERadioSocket.TNC && Socket != GRAY_ERadioSocket.VEHICLE)
			return Socket;
		return GRAY_Antenna.Socket(model, false);
	}

	//------------------------------------------------------------------------------------------------
	int Full(int model)
	{
		if (PowerMW >= 1 && PowerMW <= 1000000)
			return PowerMW;
		return GRAY_RadioHardware.Milliwatts(model);
	}

	//------------------------------------------------------------------------------------------------
	int Low(int model)
	{
		int low = LowMW;
		if (!low && model == GRAY_RadioHardware.R107M)
			low = 1000;
		if (low < 1 || low >= Full(model))
			return Full(model);
		return low;
	}

	//------------------------------------------------------------------------------------------------
	// Power is a single switch shared by all dials.
	protected int NextPower(int model, int current)
	{
		if (current == Full(model))
			return Low(model);
		return Full(model);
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
		if (crew == GRAY_EIntercomSet.DRIVER_INTERCOM_ONLY)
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
	// Called only for a potential retransmission, never from the audio loop.
	// Check this dial, since a multi-channel set need not share one waveform.
	static bool FMChannel(BaseTransceiver dial, int khz)
	{
		if (!dial || !dial.GetRadio() || dial.GetFrequency() != khz || khz <= 0
			|| khz < dial.GetMinFrequency() || khz > dial.GetMaxFrequency() || GRAY_VehicleEndpoint.IsChannel(khz))
			return false;
		IEntity item = dial.GetRadio().GetOwner();
		if (!item)
			return false;
		GRAY_ASIPConsole panel = GRAY_ASIPConsole.Find(item);
		if (panel && panel.AmplitudeModulated())
			return false;
		SCR_RadioComponent gadget = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
		if (gadget)
			return gadget.GRAY_Waveform(dial) == GRAY_ERadioWaveform.FM_VOICE && gadget.GRAY_MastCovers(khz);
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (!endpoint || !endpoint.m_bRack)
			return false;
		return !endpoint.m_GRAYRackKit || endpoint.m_GRAYRackKit.Waveform == GRAY_ERadioWaveform.FM_VOICE;
	}

	// Resolve a caller once. For a loudspeaker use its physical radio, when
	// replicated, without adding fields to the network equipment report.
	static int SpeechMode(BaseTransceiver dial, GRAY_SpeakerReceiver speaker)
	{
		if (!dial || !dial.GetRadio())
			return GRAY_ERadioSpeech.INHERIT;
		if (speaker && (speaker.Kind() == GRAY_SpeakerReceiver.RACK || GRAY_MonitorReceiver.Cast(speaker)))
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
		if (GRAY_AudioLead.LocalFit(dial.GetRadio()))
			return GRAY_ERadioOutput.HEADSET;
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
		if (kit && !endpoint)
		{
			GRAY_HandheldRadioComponent panel = GRAY_HandheldRadioComponent.FromDial(dial);
			if (panel && panel.AudioPath() >= 0)
				return panel.AudioPath();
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
			if (!mast || !gadget.GRAY_MastCovers(dial.GetFrequency()))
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
		{
			if (model == GRAY_RadioHardware.PRC77)
			{
				GRAY_ASIPConsole panel = GRAY_ASIPConsole.From(dial);
				if (panel && panel.Kind() == GRAY_EPackType.RT841)
					return GRAY_RadioKit.Pack(setting, GRAY_RT841Machine.VehicleAerial(panel.Circuit(), dial.GetFrequency()));
			}
			return GRAY_RadioKit.Pack(setting, GRAY_RadioKit.Aerial(m_iGRAYRackFit, model, true));
		}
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
	protected GRAY_RadioKit GRAY_Kit()
	{
		if (m_GRAYRadioKit)
			return m_GRAYRadioKit;
		return GRAY_RadioKit.Known(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	// Multimode sets can override this for the currently selected preset.
	int GRAY_Waveform(BaseTransceiver dial)
	{
		if (m_GRAYRadioKit)
			return m_GRAYRadioKit.Waveform;
		return GRAY_ERadioWaveform.FM_VOICE;
	}

	int GRAY_Fit(BaseTransceiver dial, out int model)
	{
		if (!m_iGRAYIssued)
		{
			GRAY_RadioKit kit = GRAY_Kit();
			m_iGRAYModel = kit.Resolve(dial);
			m_iGRAYIssued = kit.Issued(m_iGRAYModel, false);
		}
		model = m_iGRAYModel;
		if (m_iGRAYSelected)
			return m_iGRAYSelected;
		return m_iGRAYIssued;
	}

	//------------------------------------------------------------------------------------------------
	// A carried receiver uses its fitted pattern for rival power too.
	// Resolve the dial only before the first fit. Operators share one
	// selection across the set. A plugged-in mast is handled separately.
	GRAY_VerticalCut GRAY_CarriedPattern(int index)
	{
		BaseTransceiver dial;
		if (!m_iGRAYIssued)
		{
			BaseRadioComponent radio = GetRadioComponent();
			if (!radio || index < 0 || index >= radio.TransceiversCount())
				return null;
			dial = radio.GetTransceiver(index);
			if (!dial)
				return null;
		}
		int model;
		int fit = GRAY_Fit(dial, model);
		return GRAY_Antenna.Cut(GRAY_RadioKit.Aerial(fit, model, false));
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
		GRAY_RadioKit kit = GRAY_Kit();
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
		GRAY_RadioKit kit = GRAY_Kit();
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

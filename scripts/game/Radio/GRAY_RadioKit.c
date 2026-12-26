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
	FM_12_5_KHZ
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

[BaseContainerProps()]
class GRAY_RadioKit
{
	[Attribute("0", UIWidgets.ComboBox, "Radio specifications and voice family. Auto follows the prefab ancestry.", "", ParamEnumArray.FromEnum(GRAY_ERadioModel))]
	int Model;

	[Attribute("0", UIWidgets.ComboBox, "Hardware voice trial. Local receiver tone only. Does not route sound to nearby players.", "", ParamEnumArray.FromEnum(GRAY_ERadioOutput))]
	int Output;

	[Attribute("0", UIWidgets.EditBox, "Full transmitter output in mW (1 to 1000000). Zero uses model power.")]
	int PowerMW;

	[Attribute("0", UIWidgets.EditBox, "Optional lower output in mW. Zero uses model steps. -1 locks full power.")]
	int LowMW;

	[Attribute("0", UIWidgets.ComboBox, "Compatible antenna family. Auto follows the set or external rack.", "", ParamEnumArray.FromEnum(GRAY_ERadioSocket))]
	int Socket;

	[Attribute("0", UIWidgets.ComboBox, "Issued antenna. Choose WHIP_CM or INSTALLED_DBI to use AntennaValue on this socket.", "", ParamEnumArray.FromEnum(GRAY_EAntenna))]
	int Antenna;

	[Attribute("0", UIWidgets.EditBox, "WHIP_CM uses deployed length in cm (1 to 1000), excluding the mount. INSTALLED_DBI uses net gain from -40 to +10 dBi including cable losses, replacing the whip estimate.")]
	float AntennaValue;

	[Attribute("0", UIWidgets.CheckBox, "Keep the issued antenna installed")]
	bool FixedAntenna;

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
		if (Model > 0 && Model < GRAY_RadioHardware.COUNT)
			return Model;
		return GRAY_RadioHardware.Resolve(dial);
	}

	//------------------------------------------------------------------------------------------------
	int Feed(int model, bool rack)
	{
		if (Socket > 0 && Socket <= GRAY_ERadioSocket.TNC)
			return Socket;
		return GRAY_Antenna.Socket(model, rack);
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
		int custom = GRAY_Antenna.Custom(Antenna, AntennaValue);
		if (custom)
			return Pack(Full(model), custom);
		int socket = Feed(model, rack);
		int id = Antenna;
		if (!GRAY_Antenna.Fits(socket, id))
			id = GRAY_Antenna.Next(socket, 0);
		return Pack(Full(model), id);
	}

	//------------------------------------------------------------------------------------------------
	int Cycle(int model, int fit, bool changePower)
	{
		bool flat = fit < 0;
		int id = Aerial(Lay(fit, false), model, false);
		int mw = Power(fit, model);
		if (changePower)
		{
			if (mw == Full(model))
				mw = Low(model);
			else
				mw = Full(model);
		}
		else if (!FixedAntenna)
			id = GRAY_Antenna.Next(Feed(model, false), id, GRAY_Antenna.Custom(Antenna, AntennaValue));

		return Lay(Pack(mw, id), flat);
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
			return speaker.Output();
		GRAY_RadioKit kit;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint));
		if (endpoint && endpoint.m_bRack)
			kit = endpoint.m_GRAYRackKit;
		else if (!endpoint)
		{
			SCR_RadioComponent gadget = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
			if (gadget)
				kit = gadget.m_GRAYRadioKit;
		}
		if (kit && kit.Output >= 0 && kit.Output <= GRAY_ERadioOutput.PANEL_SPEAKER)
			return kit.Output;
		return GRAY_ERadioOutput.RADIO;
	}

	//------------------------------------------------------------------------------------------------
	// Only resolve ancestry once per physical set. A rack endpoint is temporary
	// per occupant, so it always uses the shared rack prefab's fixed configuration.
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
			GRAY_RadioKit kit = m_GRAYRackKit;
			if (!kit)
				kit = GRAY_RadioKit.Default();
			m_iGRAYRackModel = kit.Resolve(dial);
			m_iGRAYRackFit = kit.Issued(m_iGRAYRackModel, true);
		}
		model = m_iGRAYRackModel;
		return m_iGRAYRackFit;
	}
}

modded class SCR_RadioComponent
{
	// Weak, authority only. The active source list owns the speaker.
	GRAY_RadioSpeaker GRAY_ActiveSpeaker;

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
	bool GRAY_IsFlat(BaseTransceiver dial)
	{
		int model;
		return GRAY_Fit(dial, model) < 0;
	}

	//------------------------------------------------------------------------------------------------
	// Server only. Lays the whip flat or stands it up again. Nothing in the mod calls this yet.
	bool GRAY_LayFlat(BaseTransceiver dial, bool flat)
	{
		if (!Replication.IsServer() || !dial || !dial.GetRadio() || dial.GetRadio().GetOwner() != GetOwner())
			return false;
		int model;
		int fit = GRAY_Fit(dial, model);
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

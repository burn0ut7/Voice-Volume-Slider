//! The physical crew station is separate from radio tuning and from the user's ear mix.
enum GRAY_ECrewModel
{
	GENERIC,
	C2298,
	FFCS,
	R124_A1,
	R124_A2,
	R124_A4
}

enum GRAY_ECrewControl
{
	WORK,
	MONITOR,
	VOLUME,
	MODE,
	JACK,
	POWER,
	ACCENT,
	TRANSMIT,
	BREAKER
}

enum GRAY_EIntercomMode
{
	PTT,
	LIVE,
	VOX,
	OVERRIDE
}

enum GRAY_ECabinPhone
{
	NONE,
	INTERCOM,
	RACK,
	// The same rack borrower has moved the handset plug to the seat's FFCS.
	STATION
}

class GRAY_CrewBox
{
	// WORK 0..6, MONITOR 0..7, VOLUME 0..20, MODE 0..3, JACK 0..1.
	// Zero is a valid combination. The state travels on the issued crew endpoint.
	static const int WORK = 0;
	static const int MONITOR = 3;
	static const int VOLUME = 6;
	static const int MODE = 11;
	static const int JACK = 13;
	static const int NORMAL = 10;
	static const int MAX_VOLUME = 20;
	static const int ALL = 7;

	//------------------------------------------------------------------------------------------------
	static int Defaults(int model)
	{
		// C-2298 ALL. FFCS A + WK. No setting opens microphone capture on entry.
		int settings = (NORMAL << VOLUME) | (GRAY_EIntercomMode.VOX << MODE);
		if (model == GRAY_ECrewModel.FFCS)
			settings |= 1;
		return settings;
	}

	//------------------------------------------------------------------------------------------------
	static int Value(int settings, int control)
	{
		switch (control)
		{
			case GRAY_ECrewControl.WORK: return settings & 7;
			case GRAY_ECrewControl.MONITOR: return (settings >> MONITOR) & 7;
			case GRAY_ECrewControl.VOLUME: return (settings >> VOLUME) & 31;
			case GRAY_ECrewControl.MODE: return (settings >> MODE) & 3;
			case GRAY_ECrewControl.JACK: return (settings >> JACK) & 1;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	static int Set(int settings, int control, int value)
	{
		switch (control)
		{
			case GRAY_ECrewControl.WORK: return (settings & ~7) | value;
			case GRAY_ECrewControl.MONITOR: return (settings & ~(7 << MONITOR)) | (value << MONITOR);
			case GRAY_ECrewControl.VOLUME: return (settings & ~(31 << VOLUME)) | (value << VOLUME);
			case GRAY_ECrewControl.MODE: return (settings & ~(3 << MODE)) | (value << MODE);
			case GRAY_ECrewControl.JACK: return (settings & ~(1 << JACK)) | (value << JACK);
		}
		return settings;
	}

	//------------------------------------------------------------------------------------------------
	//! Mechanical limits for wheel turns. O/R is a momentary press,
	//! never a fourth stable detent on the FFCS mode selector.
	static int LastDetent(int model, int control)
	{
		if (control == GRAY_ECrewControl.POWER || control == GRAY_ECrewControl.TRANSMIT)
			return 2;
		if (control == GRAY_ECrewControl.ACCENT || control == GRAY_ECrewControl.BREAKER)
			return 1;
		if (IsR124(model))
		{
			if (control == GRAY_ECrewControl.WORK && model != GRAY_ECrewModel.R124_A4)
				return 1;
			if (control == GRAY_ECrewControl.VOLUME && model == GRAY_ECrewModel.R124_A1)
				return MAX_VOLUME;
			return -1;
		}
		if (model == GRAY_ECrewModel.FFCS)
		{
			switch (control)
			{
				case GRAY_ECrewControl.WORK: return 6;
				case GRAY_ECrewControl.MONITOR: return ALL;
				case GRAY_ECrewControl.MODE: return GRAY_EIntercomMode.VOX;
			}
		}
		if (model == GRAY_ECrewModel.C2298 && control == GRAY_ECrewControl.MONITOR)
			return 4;
		if ((model == GRAY_ECrewModel.C2298 || model == GRAY_ECrewModel.FFCS) && control == GRAY_ECrewControl.VOLUME)
			return MAX_VOLUME;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	static bool ValidSwitch(int control, int value)
	{
		return control >= GRAY_ECrewControl.POWER && value >= 0 && value <= LastDetent(GRAY_ECrewModel.GENERIC, control);
	}

	//------------------------------------------------------------------------------------------------
	static bool HasMaster(IEntity body)
	{
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
		if (!station || !station.Amplifier || !station.AllowsIntercom())
			return false;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		return access && station.IsCommander(access.GetCompartment());
	}

	//------------------------------------------------------------------------------------------------
	static bool IsR124(int model)
	{
		return model == GRAY_ECrewModel.R124_A1 || model == GRAY_ECrewModel.R124_A2 || model == GRAY_ECrewModel.R124_A4;
	}


	static bool Valid(int model, int control, int value)
	{
		if (value < 0 || control >= GRAY_ECrewControl.POWER)
			return false;
		if (control == GRAY_ECrewControl.JACK)
		{
			if (model == GRAY_ECrewModel.C2298)
				return value <= 1;
			return value == 0 && (model == GRAY_ECrewModel.FFCS || IsR124(model));
		}
		if (control == GRAY_ECrewControl.MODE)
		{
			if (IsR124(model))
				return value == GRAY_EIntercomMode.VOX || value == GRAY_EIntercomMode.OVERRIDE;
			return model == GRAY_ECrewModel.FFCS && value <= GRAY_EIntercomMode.OVERRIDE;
		}
		return value <= LastDetent(model, control);
	}

	//------------------------------------------------------------------------------------------------
	//! SINCGARS wiring, TM 11-5820-890-10-8, 5-27. The B detent is spare.
	//! ALL keys A and hears A+B. C keys radio B. J803 is the single INT lead.
	//! FFCS WORK grants TX. The independent MONITOR selector only adds audio.
	static int Working(int model, int settings)
	{
		if (model == GRAY_ECrewModel.FFCS || model == GRAY_ECrewModel.R124_A1 || model == GRAY_ECrewModel.R124_A2)
			return Value(settings, GRAY_ECrewControl.WORK);
		if (model == GRAY_ECrewModel.C2298)
		{
			int selector = Value(settings, GRAY_ECrewControl.MONITOR);
			if (selector <= 1)
				return 1;
			if (selector == 4)
				return 2;
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! A single-switch handset closes pin C. JACK stores the wearable
	//! socket, so a one here puts the handset on J802. Only INT ONLY
	//! connects that key to the crew circuit (TM 11-5820-401-20-2).
	static int HandsetLine(int model, int settings)
	{
		if (model == GRAY_ECrewModel.C2298)
		{
			if (!Value(settings, GRAY_ECrewControl.JACK))
				return 0;
			if (Value(settings, GRAY_ECrewControl.MONITOR) == 3)
				return -1; // spare B detent on the SINCGARS installation
		}
		return Working(model, settings);
	}

	//------------------------------------------------------------------------------------------------
	static bool Radio(int model, int settings, int line, bool transmit)
	{
		if (line < 1 || line > 6)
			return false;
		if (model == GRAY_ECrewModel.GENERIC)
			return true;

		int work = Working(model, settings);
		int watch = Value(settings, GRAY_ECrewControl.MONITOR);
		if (transmit)
			return line == work && !Value(settings, GRAY_ECrewControl.JACK);

		if (model == GRAY_ECrewModel.C2298)
			return line == work || (!watch && line == 2);
		return line == work || watch == ALL || watch == line;
	}

	//------------------------------------------------------------------------------------------------
	static bool Wire(int model, int settings, bool commander)
	{
		// In PTT, the single key follows WORK. VOX and LIVE have a separate intercom path.
		if (model == GRAY_ECrewModel.FFCS && Value(settings, GRAY_ECrewControl.MODE) == GRAY_EIntercomMode.PTT)
			return !Working(model, settings);
		// C on the SINCGARS crew box leaves ordinary crew listening to INT.
		return model != GRAY_ECrewModel.C2298 || commander || Value(settings, GRAY_ECrewControl.MONITOR) != 4;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_VehicleEndpoint Panel(IEntity body)
	{
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic || !mic.GRAY_HasVehicleRadios())
			return null;
		BaseRadioComponent radio = mic.GRAY_ResolveVehicleRadio(false, body);
		if (!radio)
			return null;
		return GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
	}

	//------------------------------------------------------------------------------------------------
	static int Model(IEntity body)
	{
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
		if (!station && body)
		{
			GRAY_VehicleEndpoint phone = Panel(body);
			SCR_VoNComponent voice = GRAY_AudioLead.Wearer(body);
			GRAY_VehicleStation outsideStation;
			if (voice)
				outsideStation = voice.GRAY_ExternalStation();
			if (phone && outsideStation && outsideStation.Cabin && outsideStation.Cabin.IsBoxPhone(phone.Outlet()))
				return GRAY_ECrewModel.C2298;
		}
		if (!station || !station.AllowsIntercom() || (cargo && !station.PassengerIntercom))
			return GRAY_ECrewModel.GENERIC;
		if (station.CrewBox != GRAY_ECrewModel.R124_A1 && !station.LimitedPanels())
			return station.CrewBox;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		return station.ModelForSeat(access.GetCompartment());
	}

	//------------------------------------------------------------------------------------------------
	static int Settings(IEntity body)
	{
		GRAY_VehicleEndpoint panel = Panel(body);
		if (panel)
			return panel.CrewSettings();
		return Defaults(Model(body));
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_VehicleComms Amplifier(IEntity body)
	{
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
		if (!station)
			return null;
		return station.Amplifier;
	}

	//------------------------------------------------------------------------------------------------
	static int Read(IEntity body, int control)
	{
		if (control < GRAY_ECrewControl.POWER)
			return Value(Settings(body), control);
		GRAY_VehicleComms amplifier = Amplifier(body);
		if (!amplifier)
			return -1;
		return amplifier.SwitchPosition(control);
	}

	//------------------------------------------------------------------------------------------------
	//! A true result acknowledges dispatch. Knobs and labels follow replicated state.
	static bool Change(IEntity body, int control, int value, int steps = 0)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !body || body != pc.GetControlledEntity() || control == GRAY_ECrewControl.JACK)
			return false;
		if (control >= GRAY_ECrewControl.POWER)
		{
			if (!HasMaster(body) || !ValidSwitch(control, value))
				return false;
		}
		else if (!Valid(Model(body), control, value))
			return false;
		GRAY_VehicleEndpoint panel = Panel(body);
		if (!panel)
			return false;
		return pc.GRAY_RequestCrewControl(body, panel, control, value, steps);
	}

	//------------------------------------------------------------------------------------------------
	//! Only called by the authority after the physical plug gesture has been authorized.
	static bool SetJack(IEntity body, int value)
	{
		if (!Replication.IsServer() || !body)
			return false;
		PlayerManager players = GetGame().GetPlayerManager();
		SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(players.GetPlayerIdFromControlledEntity(body)));
		if (!pc || pc.GetControlledEntity() != body)
			return false;
		return pc.GRAY_CrewJack(body, value);
	}
}

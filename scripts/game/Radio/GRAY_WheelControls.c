//! One binding per live VON entry. The equipment owns positions, permissions
//! and replication. Never retain a vehicle, a seat or a phone borrower here.
class GRAY_WheelControls
{
	BaseTransceiver Dial;
	GRAY_VehicleEndpoint Endpoint;
	GRAY_ASIPConsole ASIP;
	GRAY_PresetRadioComponent Presets;
	GRAY_ChannelRadioComponent Plan;

	void GRAY_WheelControls(BaseTransceiver dial)
	{
		Dial = dial;
		Endpoint = GRAY_VehicleEndpoint.From(dial);
		if (Intercom())
			return;
		ASIP = GRAY_ASIPConsole.From(dial);
		GRAY_HandheldRadioComponent portable = GRAY_HandheldRadioComponent.FromDial(dial);
		Presets = GRAY_PresetRadioComponent.Cast(portable);
		Plan = GRAY_ChannelRadioComponent.Cast(portable);
	}

	bool Intercom()
	{
		return Endpoint && !Endpoint.m_bRack;
	}

	bool Groups()
	{
		return Presets && Presets.Grouped();
	}

	bool MHz()
	{
		return !Intercom() && !Plan && !Groups();
	}

	bool Channels()
	{
		return ASIP || Plan || (Presets && Presets.CanRecall());
	}

	// Resolve the handset's box before the wearer's own station. A passenger
	// can be patched to a different jack while borrowing the doorway phone.
	int Station(out int settings, out GRAY_VehicleComms shared = null)
	{
		shared = null;
		settings = Endpoint.CrewSettings();
		IEntity body = SCR_PlayerController.GetLocalControlledEntity();
		if (Endpoint.Handset() == GRAY_EHandsetPose.HELD)
		{
			bool cargo;
			GRAY_VehicleStation vehicle = GRAY_VehicleStation.Connected(body, cargo);
			if (vehicle && vehicle.Cabin && vehicle.Cabin.HasPhoneBox())
			{
				settings = vehicle.Cabin.PhoneSettings();
				CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
				if (!access || !access.GetCompartment() || !vehicle.Cabin.PhoneAt(access.GetCompartment()))
					shared = vehicle.Cabin;
				return GRAY_ECrewModel.C2298;
			}
		}
		return GRAY_CrewBox.Model(body);
	}

	int StationControl(int model, bool wheel)
	{
		if (model == GRAY_ECrewModel.C2298 || (model == GRAY_ECrewModel.FFCS && wheel))
			return GRAY_ECrewControl.MONITOR;
		return GRAY_ECrewControl.WORK;
	}

	void TurnStation(int step, bool wheel, bool volume = false)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !step || !Intercom())
			return;
		IEntity body = pc.GetControlledEntity();
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic || GRAY_CrewBox.Panel(body) != Endpoint || !Endpoint.Attached(body) || !Dial.GetRadio().IsPowered()
			|| (!mic.GRAY_PluggedInto(Dial.GetRadio()) && !Endpoint.Allowed(body)))
			return;
		int settings;
		GRAY_VehicleComms shared;
		int model = Station(settings, shared);
		int control = StationControl(model, wheel);
		if (volume)
			control = GRAY_ECrewControl.VOLUME;
		int last = GRAY_CrewBox.LastDetent(model, control);
		if (last < 0)
			return;
		step = Math.ClampInt(step, -1, 1);
		if (shared)
		{
			pc.GRAY_TurnRear(shared.GetOwner(), control, step);
			return;
		}
		int next = Math.ClampInt(GRAY_CrewBox.Value(settings, control) + step, 0, last);
		GRAY_CrewBox.Change(body, control, next, step);
	}

	protected static const string MONITOR[5] = {"ALL", "A", "INT ONLY", "B", "C"};
	protected static const string LINE[8] = {"WK", "A", "B", "C", "D", "E", "F", "ALL"};

	string StationLabel(int model, int settings)
	{
		int monitor = GRAY_CrewBox.Value(settings, GRAY_ECrewControl.MONITOR);
		int work = GRAY_CrewBox.Working(model, settings);
		if (model == GRAY_ECrewModel.C2298 && monitor < 5)
			return MONITOR[monitor];
		if (model == GRAY_ECrewModel.FFCS)
		{
			string line = "INT";
			if (work)
				line = LINE[work];
			return line + " / " + LINE[monitor];
		}
		if (work)
			return "R-123";
		return "INT";
	}

	// Each family owns its native selector. Fixed channel sets already
	// implement both wheel and cycle on the highlighted transceiver.
	void Recall(SCR_VONEntryRadio row, int step, bool modified = false)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !step || !row.IsUsable() || !pc.GRAY_CanTune(Dial))
			return;
		if (Presets && Presets.CanRecall())
			pc.GRAY_WheelStep(Presets, step, modified && Groups());
		else if (ASIP)
			ASIP.Request(GRAY_EASIPKey.CHANNEL, step);
		else if (Plan)
			row.AdjustEntryModif(step);
	}

	//! Return true if hardware consumed the step. Never also apply a
	//! personal trim to an amplifier or handset level.
	bool Volume(int step)
	{
		if (Intercom())
		{
			int settings;
			int model = Station(settings);
			if (GRAY_CrewBox.LastDetent(model, GRAY_ECrewControl.VOLUME) < 0)
				return false;
			TurnStation(step, true, true);
			return true;
		}
		if ((Endpoint && Endpoint.SpeakerLevel(Dial) >= 0) || (!Endpoint && SCR_RadioComponent.GRAY_PublicLevel(Dial) >= 0))
			return false;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !pc.GRAY_CanTune(Dial))
			return false;
		if (ASIP)
		{
			ASIP.Request(GRAY_EASIPKey.LEVEL, step);
			return true;
		}
		if (Plan && Plan.SharedVolume())
		{
			pc.GRAY_WheelStep(Plan, step);
			return true;
		}
		return false;
	}
}

//! Use the same equipment capabilities for the stock action strip as for input.
[BaseContainerProps()]
class GRAY_WheelHint : SCR_VONMenuActiveActionCondition
{
	[Attribute("0")]
	int Mode;

	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		if (!super.IsAvailable(data) || !m_RadialMenu)
			return false;
		SCR_VONEntryRadio row = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		if (!row || !row.GRAY_Controls())
			return Mode < 2;
		GRAY_WheelControls controls = row.GRAY_Controls();
		switch (Mode)
		{
			case 0: return controls.MHz();
			case 1: return !controls.Intercom();
			case 2: return controls.Groups();
			case 3: return controls.Channels() && !controls.Groups();
			case 4: return controls.Groups() || controls.Plan != null;
		}
		if (!controls.Intercom())
			return false;
		int settings;
		int model = controls.Station(settings);
		if (Mode == 5)
			return GRAY_CrewBox.LastDetent(model, GRAY_ECrewControl.MONITOR) >= 0;
		if (Mode == 6)
			return GRAY_CrewBox.LastDetent(model, GRAY_ECrewControl.WORK) >= 0;
		if (Mode == 7)
			return model == GRAY_ECrewModel.C2298;
		return model == GRAY_ECrewModel.R124_A1 || model == GRAY_ECrewModel.R124_A2;
	}
}

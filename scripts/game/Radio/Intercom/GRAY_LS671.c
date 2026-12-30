//! TM 11-5820-890-10-8, fig. 5-19 and TM 11-5820-890-30-4, §16-4.
//! Pushing or pulling R1 selects an amplifier. It does not mute the other one.
enum GRAY_ELSControl
{
	POWER = 16,
	PULL,
	VOLUME,
	LAMP
}

modded class GRAY_VehicleComms
{
	[Attribute("0", UIWidgets.CheckBox, "LS-671 at the front seats on the primary vehicular mount")]
	bool LS671;

	[Attribute("0", UIWidgets.CheckBox, "The shared handset is plugged into LS-671 J2 instead of the receiver audio jack")]
	bool LSHandset;

	// Switch, knob extension, handset volume, speaker volume. Leave the
	// public amplifier at minimum until an operator chooses to broadcast.
	[RplProp(onRplName: "LSChanged")]
	protected int m_iLS671 = 41;

	//------------------------------------------------------------------------------------------------
	// Update a nearby installation on replication. A vehicle streamed
	// in later reads the latest settings once when the housing appears.
	protected void LSChanged()
	{
		if (m_Parked)
			m_Parked.CheckPower();
	}

	//------------------------------------------------------------------------------------------------
	bool LSOn()
	{
		return (m_iLS671 & 1) != 0;
	}

	//------------------------------------------------------------------------------------------------
	int LSPull()
	{
		return (m_iLS671 >> 1) & 1;
	}

	//------------------------------------------------------------------------------------------------
	int LSLevel(bool speaker)
	{
		if (speaker)
			return (m_iLS671 >> 7) & 31;
		return (m_iLS671 >> 2) & 31;
	}

	//------------------------------------------------------------------------------------------------
	void LSSet(int control, int value, bool speaker)
	{
		if (!Replication.IsServer() || !LS671 || !GRAY_LS671.Valid(control, value))
			return;
		int before = m_iLS671;
		switch (control)
		{
			case GRAY_ELSControl.POWER: m_iLS671 = (before & ~1) | value; break;
			case GRAY_ELSControl.PULL: m_iLS671 = (before & ~2) | (value << 1); break;
			case GRAY_ELSControl.VOLUME:
				if (speaker)
					m_iLS671 = (before & ~(31 << 7)) | (value << 7);
				else
					m_iLS671 = (before & ~(31 << 2)) | (value << 2);
				break;
		}
		if (before != m_iLS671)
		{
			LSChanged();
			Replication.BumpMe();
		}
	}
}

class GRAY_LS671
{
	// Carry the selected shaft with a volume request. A delayed turn after
	// the other operator pulled R1 must not change a different amplifier.
	static const int OUTER = 32;

	//------------------------------------------------------------------------------------------------
	static bool Valid(int control, int value)
	{
		if (value < 0)
			return false;
		if (control == GRAY_ELSControl.VOLUME)
			return value <= GRAY_CrewBox.MAX_VOLUME;
		return (control == GRAY_ELSControl.POWER || control == GRAY_ELSControl.PULL) && value <= 1;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_VehicleStation Installation(IEntity body)
	{
		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
		if (!station || !station.Loudspeaker || !station.SeatRack(body, cargo) || station.Wrecked())
			return null;
		return station;
	}

	//------------------------------------------------------------------------------------------------
	static bool Available(IEntity body)
	{
		GRAY_VehicleStation station = Installation(body);
		if (!station)
			return false;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		BaseCompartmentSlot seat = access.GetCompartment();
		return seat.GetType() == ECompartmentType.PILOT || station.IsCommander(seat);
	}

	//------------------------------------------------------------------------------------------------
	static int Read(IEntity body, int control)
	{
		GRAY_VehicleStation station = Installation(body);
		if (!station)
			return -1;
		GRAY_VehicleComms fit = station.Loudspeaker;
		switch (control)
		{
			case GRAY_ELSControl.POWER: return fit.LSOn();
			case GRAY_ELSControl.PULL: return fit.LSPull();
			case GRAY_ELSControl.VOLUME: return fit.LSLevel(fit.LSPull() != 0);
			case GRAY_ELSControl.LAMP:
				// The lamp is on the mounting adapter feed, upstream of RT FCTN.
				return fit.LSOn() && station.HasSupply() && station.SupplySwitch() == GRAY_EIntercomPower.NORMAL;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	static bool Change(IEntity body, int control, int value, int steps = 0)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !body || body != pc.GetControlledEntity() || !Valid(control, value) || !Installation(body))
			return false;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic)
			return false;
		BaseRadioComponent radio = mic.GRAY_ResolveVehicleRadio(true, body);
		if (!radio)
			return false;
		if (control == GRAY_ELSControl.VOLUME)
		{
			if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
				return false;
			if (Read(body, GRAY_ELSControl.PULL))
			{
				if (!GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
					return false;
				value |= OUTER;
			}
		}
		return pc.GRAY_RequestCrewControl(body, GRAY_VehicleEndpoint.From(radio.GetTransceiver(0)), control, value, steps);
	}
}

modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	protected void GRAY_OperateLS(IEntity body, RplId box, int control, int value, int steps)
	{
		if (!m_GRAYRack || m_GRAYOutside || !m_GRAYStation || !m_GRAYStation.Loudspeaker || !m_GRAYSeat
			|| m_GRAYSeat.GetOccupant() != body || box != GRAY_SpeakerReceiver.DeviceId(m_GRAYRack.GetOwner())
			|| GRAY_LS671.Installation(body) != m_GRAYStation || GRAY_SpectatorVoice.Active(body))
			return;
		ChimeraCharacter soldier = ChimeraCharacter.Cast(body);
		if (!soldier || !soldier.GetCharacterController() || soldier.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return;
		GRAY_VehicleEndpoint panel = GRAY_VehicleEndpoint.From(m_GRAYRack.GetTransceiver(0));
		if (!panel || !panel.Controls(m_GRAYStation.Unit()))
			return;
		GRAY_VehicleComms fit = m_GRAYStation.Loudspeaker;
		bool speaker;
		if (control == GRAY_ELSControl.VOLUME)
		{
			speaker = (value & GRAY_LS671.OUTER) != 0;
			if (speaker != (fit.LSPull() != 0) || !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME)
				|| (speaker && !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS)))
				return;
			value &= ~GRAY_LS671.OUTER;
		}
		if (!GRAY_LS671.Valid(control, value))
			return;
		if (steps)
		{
			if (control != GRAY_ELSControl.VOLUME)
				return;
			int current = fit.LSLevel(speaker);
			value = Math.ClampInt(current + steps, 0, GRAY_CrewBox.MAX_VOLUME);
			if (value == current)
				return;
		}
		fit.LSSet(control, value, speaker);
		if (control == GRAY_ELSControl.POWER || speaker)
			m_GRAYStation.Unit().RefreshLS(panel);
		GRAY_CheckStation();
	}
}

//! AM-1780/VRC, TM 11-5820-401-20-2. Positions are stored on the
//! installation, so changing or leaving a seat cannot reset the amplifier.
enum GRAY_EIntercomPower
{
	NORMAL,
	INTERCOM_ONLY,
	OFF
}

enum GRAY_ERadioPermission
{
	CREW,
	COMMANDER,
	LISTENING_SILENCE
}

modded class GRAY_VehicleComms
{
	[Attribute("0", UIWidgets.CheckBox, "AM-1780 shared amplifier at the commander station")]
	bool MasterControl;

	// Power bits 0..1, accent bit 2, radio permissions bits 3..4, breaker bit 5.
	// Factory ready to operate with the breaker and speech accent on.
	[RplProp()]
	protected int m_iAmplifier = 36;

	//------------------------------------------------------------------------------------------------
	int SwitchPosition(int control)
	{
		switch (control)
		{
			case GRAY_ECrewControl.POWER: return m_iAmplifier & 3;
			case GRAY_ECrewControl.ACCENT: return (m_iAmplifier >> 2) & 1;
			case GRAY_ECrewControl.TRANSMIT: return (m_iAmplifier >> 3) & 3;
			case GRAY_ECrewControl.BREAKER: return (m_iAmplifier >> 5) & 1;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	void SetSwitch(int control, int value)
	{
		if (!Replication.IsServer() || !MasterControl || !GRAY_CrewBox.ValidSwitch(control, value) || SwitchPosition(control) == value)
			return;
		switch (control)
		{
			case GRAY_ECrewControl.POWER: m_iAmplifier = (m_iAmplifier & ~3) | value; break;
			case GRAY_ECrewControl.ACCENT: m_iAmplifier = (m_iAmplifier & ~4) | (value << 2); break;
			case GRAY_ECrewControl.TRANSMIT: m_iAmplifier = (m_iAmplifier & ~24) | (value << 3); break;
			case GRAY_ECrewControl.BREAKER: m_iAmplifier = (m_iAmplifier & ~32) | (value << 5); break;
		}
		Replication.BumpMe();
	}
}

modded class GRAY_VehicleStation
{
	//------------------------------------------------------------------------------------------------
	bool IsCommander(BaseCompartmentSlot seat)
	{
		return seat && !CommanderSeat.IsEmpty() && (seat.GetCompartmentName(true) == CommanderSeat || seat.GetCompartmentName() == CommanderSeat);
	}

	//------------------------------------------------------------------------------------------------
	int SupplySwitch()
	{
		if (!Amplifier)
			return GRAY_EIntercomPower.NORMAL;
		if (!Amplifier.SwitchPosition(GRAY_ECrewControl.BREAKER))
			return GRAY_EIntercomPower.OFF;
		return Amplifier.SwitchPosition(GRAY_ECrewControl.POWER);
	}

	//------------------------------------------------------------------------------------------------
	bool RadioKey(BaseCompartmentSlot seat)
	{
		if (!Amplifier)
			return true;
		if (SupplySwitch() != GRAY_EIntercomPower.NORMAL)
			return false;
		int allow = Amplifier.SwitchPosition(GRAY_ECrewControl.TRANSMIT);
		return allow == GRAY_ERadioPermission.CREW || (allow == GRAY_ERadioPermission.COMMANDER && IsCommander(seat));
	}

	//------------------------------------------------------------------------------------------------
	bool Accent()
	{
		return Amplifier && Amplifier.SwitchPosition(GRAY_ECrewControl.ACCENT);
	}
}

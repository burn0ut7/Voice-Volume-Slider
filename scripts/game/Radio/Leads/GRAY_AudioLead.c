//! A lead belongs to its wearer. All dials on one physical set use the same jack.
enum GRAY_EPlugAction
{
	LEAD,
	SWITCH,
	HEADSET,
	INTERCOM,
	// Acknowledgements for moving the telephone must be distinct from wearable flags.
	PHONE_BOX = 16,
	PHONE_RACK,
	PHONE_RAD,
	PHONE_INT
}

enum GRAY_EHeadset
{
	NONE,
	FIELD,
	CREW
}

class GRAY_AudioLead
{
	static const int STYLE = 3;
	static const int LISTEN_ONLY = 4;

	//------------------------------------------------------------------------------------------------
	static SCR_VoNComponent Wearer(IEntity body)
	{
		if (!body)
			return null;
		return SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Inventory slots can be inside clothing. A seated character's root is the vehicle.
	static bool Carried(IEntity body, IEntity device)
	{
		if (!body || !device)
			return false;
		SCR_RadioComponent gadget = SCR_RadioComponent.Cast(device.FindComponent(SCR_RadioComponent));
		if (!gadget || (gadget.GetType() != EGadgetType.RADIO && gadget.GetType() != EGadgetType.RADIO_BACKPACK))
			return false;
		GRAY_PRC343Component pack = GRAY_PRC343Component.Cast(gadget);
		if (pack && pack.Opened())
			return false;
		IEntity parent = device.GetParent();
		while (parent && parent != body && !ChimeraCharacter.Cast(parent))
			parent = parent.GetParent();
		return parent == body;
	}

	//------------------------------------------------------------------------------------------------
	static bool Eligible(IEntity body, BaseRadioComponent radio)
	{
		if (!radio || !radio.GetOwner() || radio.TransceiversCount() < 1 || !GRAY_RadioSpeaker.Alive(body))
			return false;
		IEntity item = radio.GetOwner();
		string network = radio.GetEncryptionKey();
		if (network == GRAY_SpectatorVoice.KEY || network.StartsWith("GRAY_V60_NET") || item.FindComponent(GRAY_SpeakerReceiver))
			return false;
		GRAY_VehicleEndpoint port = GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint));
		if (port)
			return port.Attached(body);
		return Carried(body, item);
	}

	//------------------------------------------------------------------------------------------------
	//! Only change the private listening path. The public loudspeaker is a different receiver.
	static int LocalFit(BaseRadioComponent radio)
	{
		SCR_VoNComponent mic = Wearer(SCR_PlayerController.GetLocalControlledEntity());
		if (mic && mic.GRAY_PluggedInto(radio))
			return mic.GRAY_Headgear();
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	static string Label(int fit)
	{
		if ((fit & STYLE) == GRAY_EHeadset.CREW)
			return "#VVS-CrewHeadset";
		return "#VVS-FieldHeadset";
	}
}

modded class SCR_VONController
{
	//------------------------------------------------------------------------------------------------
	//! Key-up might have been swallowed by the menu. Stop only the affected transmitter.
	void GRAY_CheckButton(SCR_VoNComponent mic)
	{
		if (!m_bIsActive || !mic || mic != m_VONComp)
			return;
		BaseTransceiver dial = mic.GetTransmitRadio();
		if (!dial || mic.GetCommMethod() != ECommMethod.SQUAD_RADIO)
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (mic.GRAY_ButtonMissing(dial) || (endpoint && !endpoint.m_bRack && !mic.GRAY_PluggedInto(dial.GetRadio()) && !mic.GRAY_HeldPhone(dial)))
		{
			if (!GRAY_KeepProximity(mic))
				DeactivateVON();
		}
	}
}

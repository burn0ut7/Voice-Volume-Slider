//! One physical telephone per service and vehicle. The two jack circuits
//! remain available while another operator has lifted the receiver.
modded class GRAY_VehicleComms
{
	[RplProp()]
	protected RplId m_RackBorrower = RplId.Invalid();
	[RplProp()]
	protected RplId m_CrewBorrower = RplId.Invalid();

	//------------------------------------------------------------------------------------------------
	bool Holding(IEntity body, bool rack)
	{
		RplId id = GRAY_SpeakerReceiver.DeviceId(body);
		if (!id.IsValid())
			return false;
		if (rack)
			return m_RackBorrower == id;
		return m_CrewBorrower == id;
	}

	//------------------------------------------------------------------------------------------------
	bool Occupied(bool rack)
	{
		RplId id = m_CrewBorrower;
		if (rack)
			id = m_RackBorrower;
		if (!id.IsValid())
			return false;
		if (!Replication.IsServer())
			return true;
		IEntity body = GRAY_SpeakerReceiver.Resolve(id);
		if (!body)
			return false;
		PlayerManager players = GetGame().GetPlayerManager();
		SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(players.GetPlayerIdFromControlledEntity(body)));
		return pc && pc.GRAY_HoldsPhone(GetOwner(), rack, body);
	}

	//------------------------------------------------------------------------------------------------
	bool Borrow(IEntity body, bool rack)
	{
		if (!Replication.IsServer() || !body || Occupied(rack))
			return false;
		RplId id = GRAY_SpeakerReceiver.DeviceId(body);
		if (!id.IsValid())
			return false;
		if (rack)
			m_RackBorrower = id;
		else
			m_CrewBorrower = id;
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void HangUp(RplId wearer, bool rack)
	{
		if (!Replication.IsServer() || !wearer.IsValid())
			return;
		if (rack && m_RackBorrower == wearer)
			m_RackBorrower = RplId.Invalid();
		else if (!rack && m_CrewBorrower == wearer)
			m_CrewBorrower = RplId.Invalid();
		else
			return;
		Replication.BumpMe();
	}
}

modded class SCR_PlayerController
{
	protected RplId m_GRAYPhoneWearer = RplId.Invalid();

	//------------------------------------------------------------------------------------------------
	bool GRAY_SeatedAtRack()
	{
		return m_GRAYSeat && !m_GRAYOutside && m_GRAYSeat.GetOccupant() == GetControlledEntity();
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_HasRackHandset()
	{
		return m_iGRAYHand == GRAY_ECabinPhone.RACK;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_HoldsPhone(IEntity mount, bool rack, IEntity body)
	{
		return m_iGRAYHand && m_GRAYStation && m_GRAYStation.GetOwner() == mount && GetControlledEntity() == body
			&& GRAY_HasRackHandset() == rack && GRAY_RadioSpeaker.Alive(body);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_ReturnPhone()
	{
		if (!m_iGRAYHand)
			return;
		if (m_GRAYStation && m_GRAYStation.GetOwner())
		{
			GRAY_VehicleComms hardware = GRAY_VehicleComms.Cast(m_GRAYStation.GetOwner().FindComponent(GRAY_VehicleComms));
			if (hardware)
				hardware.HangUp(m_GRAYPhoneWearer, GRAY_HasRackHandset());
		}
		m_GRAYPhoneWearer = RplId.Invalid();
		m_iGRAYHand = GRAY_ECabinPhone.NONE;
		GRAY_RefreshPlug(m_GRAYRack);
		GRAY_RefreshPlug(m_GRAYAuxRack);
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_BorrowPhone(IEntity body, GRAY_VehicleStation station, bool rack)
	{
		if (!Replication.IsServer() || !station || !station.GetOwner() || m_iGRAYHand || !body || body != GetControlledEntity())
			return false;
		GRAY_VehicleComms hardware = GRAY_VehicleComms.Cast(station.GetOwner().FindComponent(GRAY_VehicleComms));
		if (!hardware || !hardware.Borrow(body, rack))
			return false;
		m_GRAYPhoneWearer = GRAY_SpeakerReceiver.DeviceId(body);
		m_iGRAYHand = GRAY_ECabinPhone.INTERCOM;
		if (rack)
			m_iGRAYHand = GRAY_ECabinPhone.RACK;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_UseCabinPhone(GRAY_VehicleStation station, bool rack)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !body || !station || station != m_GRAYStation || !GRAY_SeatedAtRack() || !station.HasSupply()
			|| GRAY_SpectatorVoice.Active(body))
			return;
		ChimeraCharacter character = ChimeraCharacter.Cast(body);
		if (!character || !character.GetCharacterController() || character.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return;
		bool cargo;
		if (GRAY_VehicleStation.Find(body, cargo) != station)
			return;
		if (rack && (!m_GRAYRack || !station.SeatRack(body, cargo)))
			return;
		if (!rack && (!m_GRAYHeadset || !station.AllowsIntercom() || (cargo && !station.PassengerIntercom)))
			return;

		if (m_iGRAYHand)
		{
			if (rack != GRAY_HasRackHandset())
				return;
			GRAY_ReturnPhone();
		}
		else
		{
			SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
			if (!mic || (!rack && mic.GRAY_PluggedInto(m_GRAYHeadset)) || !GRAY_BorrowPhone(body, station, rack))
				return;
		}
		GRAY_RefreshPlug(m_GRAYRack);
		GRAY_RefreshPlug(m_GRAYAuxRack);
		GRAY_CheckStation();
	}
}

//! Use the stock action manager for the handset. Jacks and dials are handled
//! by the physical front panel. Only an exterior action may start a tether.
class GRAY_CabinHandsetAction : GRAY_HandsetAction
{
	[Attribute("0", UIWidgets.CheckBox, "Handset available from an occupied compartment only")]
	protected bool m_bCabin;
	protected GRAY_VehicleComms m_Equipment;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Equipment = GRAY_VehicleComms.Cast(pOwnerEntity.FindComponent(GRAY_VehicleComms));
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		bool returning = m_Equipment && m_Equipment.Holding(SCR_PlayerController.GetLocalControlledEntity(), m_bRack);
		outName = "#VVS-TakeCrewPhone";
		if (m_bRack)
			outName = "#VVS-TakeRackPhone";
		if (returning)
			outName = "#VVS-ReturnPhone";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !m_Station || !m_Equipment || !m_Station.HasSupply() || GRAY_SpectatorVoice.Active(user))
			return false;
		bool returning = m_Equipment.Holding(user, m_bRack);
		if (m_Equipment.Holding(user, !m_bRack))
			return false;
		if (!m_bCabin)
			return super.CanBeShownScript(user);
		if (user == SCR_PlayerController.GetLocalControlledEntity() && GRAY_FixedPanel.AtSocket(GetOwner()))
			return false;
		bool cargo;
		if (GRAY_VehicleStation.Find(user, cargo) != m_Station)
			return false;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(user);
		if (!mic || !mic.GRAY_ResolveVehicleRadio(m_bRack, user))
			return false;
		if (m_bRack)
			return m_Station.SeatRack(user, cargo);
		return (returning || !mic.GRAY_OnIntercom()) && m_Station.AllowsIntercom() && (!cargo || m_Station.PassengerIntercom);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!CanBeShownScript(user) || (!m_bCabin && !NearestPoint(user)))
			return false;
		if (m_Equipment.Holding(user, m_bRack))
			return true;
		if (m_Equipment.Occupied(m_bRack))
		{
			SetCannotPerformReason("#VVS-PhoneBusy");
			return false;
		}
		if (!m_bCabin && !GRAY_HandsetRack.CanTake(user))
		{
			SetCannotPerformReason("#VVS-FreeHand");
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		IEntity user = pUserEntity;
		if (!Replication.IsServer() || pOwnerEntity != GetOwner() || !CanBePerformedScript(user))
			return;
		if (!m_bCabin)
		{
			super.PerformAction(pOwnerEntity, user);
			return;
		}
		PlayerManager players = GetGame().GetPlayerManager();
		SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(players.GetPlayerIdFromControlledEntity(user)));
		if (pc && pc.GetControlledEntity() == user)
			pc.GRAY_UseCabinPhone(m_Station, m_bRack);
	}
}

//! One physical telephone per service and vehicle. The two jack circuits
//! remain available while another operator has lifted the receiver.
modded class GRAY_VehicleComms
{
	[RplProp(onRplName: "RackPhoneChanged")]
	protected RplId m_RackBorrower = RplId.Invalid();
	[RplProp()]
	protected RplId m_CrewBorrower = RplId.Invalid();

	protected ref GRAY_ParkedHandset m_Parked;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && !System.IsConsoleApp() && Rack && Vehicle.Cast(owner) && GRAY_HullPhone.Managed(owner, true))
			GetGame().GetCallqueue().CallLater(CheckCradle, 120);
	}

	//------------------------------------------------------------------------------------------------
	protected void DropCradle()
	{
		if (!m_Parked)
			return;
		m_Parked.Release();
		m_Parked = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCradle()
	{
		IEntity mount = GetOwner();
		if (!mount || mount.IsDeleted())
			return;
		vector camera[4];
		mount.GetWorld().GetCurrentCamera(camera);
		float distance = vector.DistanceSq(camera[3], mount.GetOrigin());
		int interval = 350;
		if (distance >= 324 || (!m_Parked && distance > 225) || !GRAY_Features.Enabled(GRAY_Features.VEHICLE_RACKS))
		{
			DropCradle();
			interval = 850;
			if (distance > 6400)
				interval = 1700;
		}
		else if (!m_Parked)
		{
			m_Parked = new GRAY_ParkedHandset();
			if (!m_Parked.Fit(mount, m_RackBorrower.IsValid()))
				DropCradle();
		}
		else
			m_Parked.CheckPower();
		GetGame().GetCallqueue().CallLater(CheckCradle, interval);
	}

	//------------------------------------------------------------------------------------------------
	protected void RestRackPhone()
	{
		IEntity mount = GetOwner();
		if (!m_Parked || m_RackBorrower.IsValid() || !mount || mount.IsDeleted())
			return;
		// A streamed-out housing must be eligible for the next distance check.
		if (!m_Parked.Fit(mount, false))
			DropCradle();
	}

	//------------------------------------------------------------------------------------------------
	protected void RackPhoneChanged()
	{
		if (!m_Parked)
			return;
		GetGame().GetCallqueue().Remove(RestRackPhone);
		if (m_RackBorrower.IsValid())
			m_Parked.Lift();
		else
			GetGame().GetCallqueue().CallLater(RestRackPhone, 460);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(CheckCradle);
		GetGame().GetCallqueue().Remove(RestRackPhone);
		DropCradle();
		super.OnDelete(owner);
	}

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
		{
			m_RackBorrower = id;
			RackPhoneChanged();
		}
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
		{
			m_RackBorrower = RplId.Invalid();
			RackPhoneChanged();
		}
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
	protected float m_fGRAYHandsetContact;
	protected float m_fGRAYHandFreeBy;

	//------------------------------------------------------------------------------------------------
	//! The owner needs time to holster a weapon. Drawing another item later
	//! releases the receiver so that it cannot keep a silent grip on the line.
	protected bool GRAY_PhoneHandFree(ChimeraCharacter wearer)
	{
		if (m_fGRAYHandFreeBy)
		{
			if (wearer.GetWorld().GetWorldTime() < m_fGRAYHandFreeBy)
				return true;
			m_fGRAYHandFreeBy = 0;
		}
		CharacterControllerComponent hands = wearer.GetCharacterController();
		return !hands.GetCurrentItemInHands() && !hands.IsGadgetInHands();
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CanReachHandset(IEntity mount, UserActionContext point)
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(this);
		IEntity body = GetControlledEntity();
		return body && controller.GRAY_ReachableJack(mount, body, point);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_SeatedAtRack()
	{
		return m_GRAYSeat && !m_GRAYOutside && m_GRAYSeat.GetOccupant() == GetControlledEntity();
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_HasRackHandset()
	{
		return m_iGRAYHand == GRAY_ECabinPhone.RACK || GRAY_PhoneAtStation();
	}

	bool GRAY_PhoneAtStation()
	{
		return m_iGRAYHand == GRAY_ECabinPhone.STATION;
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
		m_fGRAYHandsetContact = 0;
		m_fGRAYHandFreeBy = 0;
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
		if (!hardware || (rack && !hardware.RackHandset) || !GRAY_HandsetRack.CanTake(body) || !hardware.Borrow(body, rack))
			return false;
		m_GRAYPhoneWearer = GRAY_SpeakerReceiver.DeviceId(body);
		m_fGRAYHandFreeBy = body.GetWorld().GetWorldTime() + 1400;
		m_iGRAYHand = GRAY_ECabinPhone.INTERCOM;
		if (rack)
			m_iGRAYHand = GRAY_ECabinPhone.RACK;
		else if (!m_GRAYOutside && m_GRAYHeadset && station.CrewBox == GRAY_ECrewModel.C2298)
		{
			// JACK identifies the wearable side. Reserve the other one
			// for the phone. A free J802 keys both crew and radio.
			SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
			if (mic && !mic.GRAY_PluggedInto(m_GRAYHeadset))
				GRAY_CrewBox.SetJack(body, 1);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Moving a plug never creates another receiver or transfers its lease.
	//! Each request names a destination, so replaying a click cannot reverse it.
	protected int GRAY_MovePhone(IEntity body, SCR_VoNComponent mic, BaseRadioComponent radio, int action)
	{
		if (!radio || radio != m_GRAYHeadset || !m_iGRAYHand || !mic || mic.GRAY_PluggedInto(radio))
			return -1;
		SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
		GRAY_VehicleEndpoint panel = wearer.GRAY_CurrentBox(body, GRAY_ECrewControl.JACK, 0);
		if (!panel || !m_GRAYStation.GetOwner() || m_GRAYPhoneWearer != GRAY_SpeakerReceiver.DeviceId(body))
			return -1;
		GRAY_VehicleComms hardware = GRAY_VehicleComms.Cast(m_GRAYStation.GetOwner().FindComponent(GRAY_VehicleComms));
		if (!hardware || !hardware.Holding(body, GRAY_HasRackHandset()))
			return -1;
		if (m_iGRAYHand == GRAY_ECabinPhone.INTERCOM && m_GRAYStation.CrewBox == GRAY_ECrewModel.C2298)
		{
			int next;
			if (action == GRAY_EPlugAction.PHONE_RAD)
				next = 1;
			else if (action != GRAY_EPlugAction.PHONE_INT)
				return -1;
			if (GRAY_CrewBox.Value(panel.CrewSettings(), GRAY_ECrewControl.JACK) == next)
				return -1;
			panel.SetCrewSettings(GRAY_CrewBox.Set(panel.CrewSettings(), GRAY_ECrewControl.JACK, next));
		}
		else
		{
			if (m_GRAYStation.CrewBox != GRAY_ECrewModel.FFCS || !hardware.RackHandset || !hardware.LSHandset || !m_GRAYRack)
				return -1;
			if (action == GRAY_EPlugAction.PHONE_BOX && m_iGRAYHand == GRAY_ECabinPhone.RACK)
				m_iGRAYHand = GRAY_ECabinPhone.STATION;
			else if (action == GRAY_EPlugAction.PHONE_RACK && GRAY_PhoneAtStation())
				m_iGRAYHand = GRAY_ECabinPhone.RACK;
			else
				return -1;
			GRAY_RefreshPlug(m_GRAYRack);
		}
		// Break the old connection first. Pins meet ~670 ms into the stroke.
		// Allow a presentation update before making the new circuit on the
		// regular 250 ms station check. No timer is needed per handset.
		m_fGRAYHandsetContact = body.GetWorld().GetWorldTime() + 780;
		GRAY_CheckStation();
		return action;
	}

	void GRAY_UseCabinPhone(GRAY_VehicleStation station, bool rack)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !body || !station || station != m_GRAYStation || !GRAY_SeatedAtRack()
			|| GRAY_SpectatorVoice.Active(body))
			return;
		ChimeraCharacter character = ChimeraCharacter.Cast(body);
		if (!character || !character.GetCharacterController() || character.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return;
		bool cargo;
		if (GRAY_VehicleStation.Find(body, cargo) != station)
			return;

		if (m_iGRAYHand)
		{
			if (rack != GRAY_HasRackHandset())
				return;
			GRAY_ReturnPhone();
		}
		else
		{
			if (!station.HasSupply() || (rack && (!m_GRAYRack || !station.SeatRack(body, cargo) || !station.CanReachRackPhone(m_GRAYSeat))))
				return;
			if (!rack && (!m_GRAYHeadset || !station.AllowsIntercom() || (cargo && !station.PassengerIntercom)))
				return;
			if (!GRAY_AudioLead.Wearer(body) || !GRAY_BorrowPhone(body, station, rack))
				return;
			GRAY_FreePhoneHand(body);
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

	[Attribute("0", UIWidgets.CheckBox, "Only at the current seat's gray_audio_ outlet")]
	protected bool m_bSeatJack;

	[Attribute("", UIWidgets.EditBox, "Fixed opening for this exterior pickup. Leave empty on a dedicated exterior phone")]
	protected string m_sPassage;
	protected GRAY_CabinRoute m_Passage;
	protected IEntity m_ReachUser;
	protected float m_fReachUntil;
	protected bool m_bReach;
	protected GRAY_VehicleComms m_Equipment;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Equipment = GRAY_VehicleComms.Cast(pOwnerEntity.FindComponent(GRAY_VehicleComms));
		m_Passage = GRAY_CabinRoute.Find(pOwnerEntity, m_sPassage);
	}

	//------------------------------------------------------------------------------------------------
	// Each action belongs to exactly one opening. A closer, still-shut door
	// cannot steal a pickup or transfer an existing cord when the user moves.
	protected override UserActionContext NearestPoint(IEntity user)
	{
		if (m_sPassage.IsEmpty())
			return super.NearestPoint(user);
		if (!m_Passage || !user || !m_Passage.Ready(GetOwner()))
			return null;
		ActionsManagerComponent actions = GetActionsManager();
		if (!actions)
			return null;
		UserActionContext point = actions.GetContext(m_sPassage);
		if (!point || vector.DistanceSqXZ(point.GetOrigin(), user.GetOrigin()) > 2.56)
			return null;
		if (m_Equipment.Holding(user, m_bRack))
		{
			SCR_VoNComponent mic = GRAY_AudioLead.Wearer(user);
			if (!mic)
				return null;
			BaseRadioComponent radio = mic.GRAY_ResolveVehicleRadio(m_bRack, user);
			if (!radio)
				return null;
			GRAY_VehicleEndpoint port = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
			if (!port || port.Outlet() != m_sPassage)
				return null;
		}
		// A neighboring vehicle can obstruct the reach even through an open
		// door. Only the local prompt uses a short cache. Pickup rechecks it.
		else if (user == SCR_PlayerController.GetLocalControlledEntity())
		{
			float now = user.GetWorld().GetWorldTime();
			if (user != m_ReachUser || now >= m_fReachUntil)
			{
				m_ReachUser = user;
				m_fReachUntil = now + 100;
				SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
				m_bReach = pc && pc.GRAY_CanReachHandset(GetOwner(), point);
			}
			if (!m_bReach)
				return null;
		}
		return point;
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
	//! A turret owns its moving action context. Only its actual seated
	//! operator can borrow from the parent vehicle, including on the server.
	protected bool AtSeatJack(IEntity user)
	{
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(user.FindComponent(CompartmentAccessComponent));
		if (!access || !m_bCabin)
			return false;
		BaseCompartmentSlot seat = access.GetCompartment();
		if (!seat || seat.GetOccupant() != user || GetContextIndex(GRAY_CrewMount.SeatContext(seat)) < 0)
			return false;
		IEntity mount = seat.GetVehicle();
		if (!mount || (GetOwner() != mount && GetOwner() != seat.GetOwner()))
			return false;
		if (!m_Station || m_Station.GetOwner() != mount)
		{
			m_Station = GRAY_VehicleStation.Resolve(mount);
			m_Equipment = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || (m_bSeatJack && !AtSeatJack(user)))
			return false;
		if (!m_Station || !m_Equipment || (m_bRack && !m_Equipment.RackHandset) || GRAY_SpectatorVoice.Active(user))
			return false;
		if (user == SCR_PlayerController.GetLocalControlledEntity() && (GRAY_FixedPanel.WheelOpen() || GRAY_ASIPView.LensFor(user)))
			return false;
		bool returning = m_Equipment.Holding(user, m_bRack);
		if (m_Equipment.Holding(user, !m_bRack))
			return false;
		if (!m_bCabin)
		{
			if (m_sPassage.IsEmpty() && (m_Equipment.ExteriorPhone.IsEmpty() || GetContextIndex(m_Equipment.ExteriorPhone) < 0))
				return false;
			return super.CanBeShownScript(user) && (m_sPassage.IsEmpty() || NearestPoint(user) != null);
		}
		if (user == SCR_PlayerController.GetLocalControlledEntity() && GRAY_FixedPanel.AtSocket(m_Station.GetOwner()))
			return false;
		bool cargo;
		if (GRAY_VehicleStation.Find(user, cargo) != m_Station)
			return false;
		if (returning)
			return true;
		if (!m_Station.HasSupply())
			return false;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(user);
		if (!mic || !mic.GRAY_ResolveVehicleRadio(m_bRack, user))
			return false;
		if (m_bRack)
		{
			CompartmentAccessComponent access = CompartmentAccessComponent.Cast(user.FindComponent(CompartmentAccessComponent));
			return access && m_Station.CanReachRackPhone(access.GetCompartment()) && m_Station.SeatRack(user, cargo);
		}
		return m_Station.AllowsIntercom() && (!cargo || m_Station.PassengerIntercom);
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
		if (!GRAY_HandsetRack.CanTake(user))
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

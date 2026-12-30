//! The mounted speaker is the listening path. A channel press borrows
//! the same receiver as the F action and releases only its own loan.
modded class GRAY_VehicleComms
{
	[Attribute("0", UIWidgets.CheckBox, "Start the rack speaker at normal volume and borrow its handset on channel PTT")]
	bool SpeakerPTT;

	[Attribute("2.25", UIWidgets.EditBox, "Handset pickup reach from the speaker in metres")]
	float SpeakerReach;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer() && SpeakerPTT && LS671)
			LSSet(GRAY_ELSControl.VOLUME, 10, true);
	}

	bool InSpeakerReach(IEntity body)
	{
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(body);
		return SpeakerPTT && RackHandset && Rack && actor && SpeakerReach > 0 &&
			vector.DistanceSq(actor.EyePosition(), GetOwner().CoordToParent(SpeakerPosition)) <= SpeakerReach * SpeakerReach;
	}

	UserActionContext SpeakerDoor(IEntity body)
	{
		if (!ExternalRack || !HandsetDoors || HandsetDoors.IsEmpty())
			return null;
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(GetOwner().FindComponent(ActionsManagerComponent));
		return GRAY_CabinRoute.Nearby(GetOwner(), SCR_ChimeraCharacter.Cast(body), actions);
	}
}

modded class GRAY_MountedSet
{
	// Examine only already fitted local mounts, once on key down.
	static GRAY_VehicleComms NearbySpeaker(IEntity body)
	{
		float best = float.MAX;
		GRAY_VehicleComms found;
		foreach (GRAY_MountedSet item : s_Active)
		{
			if (!item || !item.m_Mount || item.m_iService != GRAY_ELead.RACK)
				continue;
			GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(item.m_Mount.FindComponent(GRAY_VehicleComms));
			if (!kit || !kit.InSpeakerReach(body) || !kit.SpeakerDoor(body))
				continue;
			float distance = vector.DistanceSq(body.GetOrigin(), item.m_Mount.CoordToParent(kit.SpeakerPosition));
			if (distance < best)
			{
				best = distance;
				found = kit;
			}
		}
		return found;
	}
}

enum GRAY_ESpeakerPress
{
	RELEASE,
	PICKUP,
	RENEW
}

modded class SCR_PlayerController
{
	[RplProp(condition: RplCondition.OwnerOnly)]
	protected int m_iGRAYSpeakerPress;
	protected float m_fGRAYSpeakerExpiry;

	bool GRAY_SpeakerGranted(int press)
	{
		return press && press == m_iGRAYSpeakerPress;
	}

	void GRAY_ClearSpeakerPTT()
	{
		if (!m_iGRAYSpeakerPress)
			return;
		m_iGRAYSpeakerPress = 0;
		Replication.BumpMe();
	}

	protected void GRAY_EndSpeakerPTT()
	{
		GRAY_ClearSpeakerPTT();
		if (m_GRAYOutside)
			GRAY_LeaveStation(GetControlledEntity());
		else
			GRAY_ReturnPhone();
	}

	void GRAY_CheckSpeakerPTT()
	{
		if (m_iGRAYSpeakerPress && (!m_GRAYRack || !m_GRAYRack.IsPowered() || !m_GRAYStation.HasSupply()
			|| GetGame().GetWorld().GetWorldTime() >= m_fGRAYSpeakerExpiry))
			GRAY_EndSpeakerPTT();
	}

	// A renewal cannot pick the handset back up after a manual hang-up.
	void GRAY_SpeakerPress(RplId actor, RplId mount, int press, int phase)
	{
		if (Replication.IsServer())
			RpcAsk_GRAYSpeakerPress(actor, mount, press, phase);
		else
			Rpc(RpcAsk_GRAYSpeakerPress, actor, mount, press, phase);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYSpeakerPress(RplId actor, RplId mount, int press, int phase)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !body || !press || !actor.IsValid() || actor != GRAY_SpeakerReceiver.DeviceId(body))
			return;
		float until = body.GetWorld().GetWorldTime() + 3000;
		if (phase != GRAY_ESpeakerPress.PICKUP)
		{
			if (!GRAY_SpeakerGranted(press))
				return;
			if (phase == GRAY_ESpeakerPress.RELEASE)
			{
				GRAY_EndSpeakerPTT();
				if (m_GRAYStation)
					GRAY_CheckStation();
			}
			else if (phase == GRAY_ESpeakerPress.RENEW)
				m_fGRAYSpeakerExpiry = until;
			return;
		}

		IEntity car = GRAY_SpeakerReceiver.Resolve(mount);
		if (!car || !mount.IsValid() || m_iGRAYHand || m_GRAYOutside || !GRAY_HandsetRack.CanTake(body) || GRAY_SpectatorVoice.Active(body))
			return;
		GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
		if (!kit || !kit.InSpeakerReach(body) || kit.Occupied(true))
			return;
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(car);
		if (!station || !station.AllowsRack() || !station.HasSupply() || !station.Unit().Live())
			return;
		if (CompartmentAccessComponent.GetVehicleIn(body))
		{
			if (station != m_GRAYStation || !m_GRAYRack || !m_GRAYRack.IsPowered() || !station.CanReachRackPhone(m_GRAYSeat))
				return;
			GRAY_UseCabinPhone(station, true);
		}
		else
		{
			UserActionContext door = kit.SpeakerDoor(body);
			if (!door || !station.AllowsExternalRack())
				return;
			GRAY_ConnectOutside(station, door, true);
		}
		if (m_GRAYStation != station || !GRAY_HasRackHandset() || !kit.Holding(body, true))
			return;
		m_iGRAYSpeakerPress = press;
		m_fGRAYSpeakerExpiry = until;
		Replication.BumpMe();
	}
}

modded class SCR_VONController
{
	protected int m_iGRAYPressSerial;
	protected int m_iGRAYPendingPress;
	protected RplId m_GRAYPressBody;
	protected RplId m_GRAYPressMount;
	protected float m_fGRAYPressRenew;
	protected bool m_bGRAYPressLive;
	protected bool m_bGRAYManualPhone;

	protected bool GRAY_RequestHandset()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (!pc || pc != GetGame().GetPlayerController() || !m_VONComp || m_VONComp.GRAY_IsSpectator()
			|| m_bIsActive || m_GRAYShortcut || m_bIsDisabled || m_bIsPauseDisabled || GRAY_SpeechBlocked()
			|| GRAY_RadioWheelOpen() || !GRAY_Features.Enabled(GRAY_Features.VEHICLE_RACKS))
			return false;
		IEntity body = pc.GetControlledEntity();
		if (!body || m_VONComp.GRAY_ExternalStation())
			return false;
		IEntity car = CompartmentAccessComponent.GetVehicleIn(body);
		GRAY_VehicleComms kit;
		if (car)
		{
			kit = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
			if (!kit || !kit.InSpeakerReach(body))
				return false;
			CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
			bool cargo;
			GRAY_VehicleStation station = GRAY_VehicleStation.Find(body, cargo);
			if (!access || !station || !station.SeatRack(body, cargo) || !station.CanReachRackPhone(access.GetCompartment()))
				return false;
			BaseRadioComponent rack = m_VONComp.GRAY_ResolveVehicleRadio(true, body);
			if (!rack || !rack.IsPowered() || m_VONComp.GRAY_PluggedInto(rack))
				return false;
		}
		else
		{
			kit = GRAY_MountedSet.NearbySpeaker(body);
			if (!kit)
				return false;
			car = kit.GetOwner();
		}
		if (kit.Holding(body, false))
			return false;
		bool held = kit.Holding(body, true);
		// A busy handset must not fall through to direct chat or another dial.
		if (!held && (kit.Occupied(true) || !GRAY_HandsetRack.CanTake(body)))
			return true;
		m_GRAYPressMount = GRAY_SpeakerReceiver.DeviceId(car);
		m_GRAYPressBody = GRAY_SpeakerReceiver.DeviceId(body);
		if (!m_GRAYPressBody.IsValid() || !m_GRAYPressMount.IsValid())
			return false;
		m_iGRAYPressSerial++;
		m_iGRAYPendingPress = m_iGRAYPressSerial;
		m_fGRAYPressRenew = body.GetWorld().GetWorldTime() + 1250;
		// A manually lifted H-250 uses the same momentary rack entry. Its
		// physical loan belongs to the F action across successive presses.
		m_bGRAYManualPhone = held;
		if (!held)
			pc.GRAY_SpeakerPress(m_GRAYPressBody, m_GRAYPressMount, m_iGRAYPendingPress, GRAY_ESpeakerPress.PICKUP);
		return true;
	}

	protected void GRAY_ReleaseHandset()
	{
		int press = m_iGRAYPendingPress;
		if (!press)
			return;
		m_iGRAYPendingPress = 0;
		if (m_bGRAYPressLive && m_GRAYShortcut && m_sActiveHoldAction == ACTION_CHANNEL)
			DeactivateVON();
		m_bGRAYPressLive = false;
		if (m_bGRAYManualPhone)
		{
			m_bGRAYManualPhone = false;
			return;
		}
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (pc)
			pc.GRAY_SpeakerPress(m_GRAYPressBody, m_GRAYPressMount, press, GRAY_ESpeakerPress.RELEASE);
	}

	override protected void ActionVONBroadcast(float value, EActionTrigger reason = EActionTrigger.UP)
	{
		if (m_iGRAYPendingPress)
		{
			if (reason == EActionTrigger.UP)
				GRAY_ReleaseHandset();
			return;
		}
		if (reason == EActionTrigger.DOWN && GRAY_RequestHandset())
			return;
		super.ActionVONBroadcast(value, reason);
	}

	override void Update(float timeSlice)
	{
		super.Update(timeSlice);
		if (!m_iGRAYPendingPress)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetOwner());
		if (!pc || !pc.GetControlledEntity() || !m_InputManager || !m_InputManager.GetActionTriggered(ACTION_CHANNEL)
			|| m_bIsDisabled || m_bIsPauseDisabled || GRAY_SpeechBlocked() || !m_VONComp || m_VONComp.GRAY_IsSpectator()
			|| GRAY_SpeakerReceiver.DeviceId(pc.GetControlledEntity()) != m_GRAYPressBody)
		{
			GRAY_ReleaseHandset();
			return;
		}
		float now = pc.GetControlledEntity().GetWorld().GetWorldTime();
		bool granted = pc.GRAY_SpeakerGranted(m_iGRAYPendingPress);
		if (m_bGRAYManualPhone)
		{
			IEntity mount = GRAY_SpeakerReceiver.Resolve(m_GRAYPressMount);
			GRAY_VehicleComms kit;
			if (mount)
				kit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
			granted = kit && kit.Holding(pc.GetControlledEntity(), true);
		}
		if (m_bGRAYPressLive)
		{
			if (!granted || !m_GRAYShortcut || !m_bIsActive)
				GRAY_ReleaseHandset();
			else if (!m_bGRAYManualPhone && now >= m_fGRAYPressRenew)
			{
				m_fGRAYPressRenew = now + 1000;
				pc.GRAY_SpeakerPress(m_GRAYPressBody, m_GRAYPressMount, m_iGRAYPendingPress, GRAY_ESpeakerPress.RENEW);
			}
			return;
		}
		if (now >= m_fGRAYPressRenew || m_bIsActive)
		{
			GRAY_ReleaseHandset();
			return;
		}
		if (!granted)
			return;
		GRAY_SyncVehicleEntries(m_VONComp, pc.GetControlledEntity());
		if (!m_GRAYMenuRack || !m_GRAYMenuSet || m_GRAYMenuSet.Handset() != GRAY_EHandsetPose.HELD || !m_GRAYMenuSet.Connected(0, true))
			return;
		BaseTransceiver dial = m_GRAYMenuRack.GetTransceiver(0);
		foreach (SCR_VONEntry row : m_aEntries)
		{
			GRAY_VehicleChannel channel = GRAY_VehicleChannel.Cast(row);
			if (channel && channel.GetTransceiver() == dial)
			{
				GRAY_BeginHold(channel, ACTION_CHANNEL);
				m_bGRAYPressLive = m_GRAYShortcut == channel;
				break;
			}
		}
	}
}

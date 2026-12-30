//! Commands go through the player's controller. A changed highlight never redirects a pending gesture.
modded class SCR_PlayerController
{
	protected float m_fGRAYNextPlug;

	//------------------------------------------------------------------------------------------------
	//! A click on the hardware belongs to its wearer. An installed exterior
	//! socket has no personal endpoint until the station accepts this request.
	void GRAY_RequestOutlet(IEntity mount, string context)
	{
		if (!mount || this != GetGame().GetPlayerController())
			return;
		IEntity body = GetControlledEntity();
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic)
			return;
		RplId user = GRAY_SpeakerReceiver.DeviceId(body);
		RplId device = GRAY_SpeakerReceiver.DeviceId(mount);
		if (user == RplId.Invalid() || device == RplId.Invalid())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYOutlet(user, device, context, mic.GRAY_AudioPort(), mic.GRAY_Headgear());
		else
			Rpc(RpcAsk_GRAYOutlet, user, device, context, mic.GRAY_AudioPort(), mic.GRAY_Headgear());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYOutlet(RplId wearer, RplId id, string context, RplId previous, int expected)
	{
		if (!Replication.IsServer() || !GRAY_CanPatch(wearer))
			return;
		IEntity mount = GRAY_SpeakerReceiver.Resolve(id);
		IEntity body = GetControlledEntity();
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mount || !mic || mic.GRAY_AudioPort() != previous || mic.GRAY_Headgear() != expected
			|| CompartmentAccessComponent.GetVehicleIn(body) || GRAY_SpectatorVoice.Active(body))
			return;
		GRAY_VehicleComms fitting = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (!fitting || fitting.ExteriorSocket.IsEmpty() || fitting.ExteriorSocket != context)
			return;
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(mount);
		ActionsManagerComponent am = ActionsManagerComponent.Cast(mount.FindComponent(ActionsManagerComponent));
		if (!am || !station || station.Wrecked())
			return;
		UserActionContext point = am.GetContext(context);
		if (!point || vector.DistanceSq(point.GetOrigin(), body.GetOrigin()) > 4.0)
			return;
		if (!GRAY_ReachableJack(mount, body, point))
			return;
		bool rack = station.AllowsExternalRack();
		if (!rack && !station.AllowsExternalIntercom())
			return;
		if (m_GRAYStation)
			GRAY_CheckStation();
		if (mic.GRAY_AudioPort() != previous || mic.GRAY_Headgear() != expected)
			return;
		GRAY_ConnectOutside(station, point, rack, true);
		if (previous == mic.GRAY_AudioPort() && expected == mic.GRAY_Headgear())
		{
			if (this == GetGame().GetPlayerController())
				RpcDo_GRAYPlug(wearer, -2);
			else
				Rpc(RpcDo_GRAYPlug, wearer, -2);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The local sight test is presentation. Do a fresh trace from the actual
	//! character at use time, including a player crouched behind a wall.
	protected bool GRAY_ReachableJack(IEntity mount, IEntity body, UserActionContext point)
	{
		vector head[4], socket[4];
		if (!GRAY_LeadOutlet.Bone(body, "Head", head))
			return false;
		TraceParam ray = new TraceParam();
		ray.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		ray.Exclude = body;
		ray.Start = body.CoordToParent(head[3]);
		ray.End = point.GetOrigin();
		if (mount.FindComponent(GRAY_HandsetRack) && GRAY_HandsetRack.UpperJack(mount, socket))
			ray.End = mount.CoordToParent(socket[3]);
		if (vector.DistanceSq(ray.Start, ray.End) > 3.24)
			return false;
		if (mount.GetWorld().TraceMove(ray, null) >= 1)
			return true;
		return ray.TraceEnt == mount && vector.DistanceSq(ray.ContactPoint, ray.End) < 0.0064;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_FitDevice(IEntity car, int port, IEntity item, bool remove, bool alternate = false)
	{
		if (!car || !item || this != GetGame().GetPlayerController())
			return;
		RplId user = GRAY_SpeakerReceiver.DeviceId(GetControlledEntity());
		RplId mount = GRAY_SpeakerReceiver.DeviceId(car);
		RplId device = GRAY_SpeakerReceiver.DeviceId(item);
		if (!device.IsValid() || !mount.IsValid())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYDevice(user, mount, port, device, remove, alternate);
		else
			Rpc(RpcAsk_GRAYDevice, user, mount, port, device, remove, alternate);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYDevice(RplId user, RplId mount, int port, RplId device, bool remove, bool alternate)
	{
		if (!Replication.IsServer() || !GRAY_CanPatch(user))
			return;
		IEntity body = GetControlledEntity();
		IEntity car = GRAY_SpeakerReceiver.Resolve(mount);
		GRAY_AudioStorage kit = GRAY_AudioStorage.Find(car);
		if (!kit || GRAY_SpeakerReceiver.DeviceId(car) != mount || port < 0 || port >= kit.GetSlotsCount()
			|| !GRAY_RadioSpeaker.Alive(body) || GRAY_SpectatorVoice.Active(body))
			return;
		IEntity part = GRAY_SpeakerReceiver.Resolve(device);
		if (!part)
			return;
		// Reach through an open rear door or from the adjacent seat. Never
		// take equipment from another character's ear slot.
		if (!kit.Shared() && kit.Port(GRAY_AudioChoice.Seat(body), alternate) != port)
		{
			BaseCompartmentSlot rear = GRAY_LavPanel.RearSeat(car);
			if (!rear || kit.Port(rear, alternate) != port || !GRAY_LavPanel.Controls(car, body))
				return;
			GRAY_VehicleComms rearBox = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
			if (!rearBox || (rearBox.Occupied(false) && rearBox.PhoneIndex() == port))
				return;
			if (!kit.Transfer(body, port, part, remove))
				GRAY_PlugFailed(user);
			return;
		}
		if (kit.Shared() && GRAY_AudioStorage.Phone(part))
		{
			if (alternate || !kit.CanHandlePhone(body))
				return;
			GRAY_VehicleComms cabin = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
			bool primary = port == kit.PhonePort();
			if (!cabin || (cabin.RackInUse() && primary && (!remove || !cabin.ExclusiveRackHandset || !cabin.Holding(body, true))))
				return;
			if (!kit.Transfer(body, port, part, remove))
			{
				GRAY_PlugFailed(user);
				return;
			}
			if (primary && remove && cabin.Holding(body, true))
			{
				if (m_GRAYOutside)
					GRAY_LeaveStation(body);
				else
					GRAY_ReturnPhone();
			}
			return;
		}
		if (kit.Shared() && !CompartmentAccessComponent.GetVehicleIn(body))
		{
			if (!kit.CanHandlePhone(body))
				return;
			GRAY_VehicleStation vehicle = GRAY_VehicleStation.Resolve(car);
			if (remove && kit.KitPort() == port && (!vehicle || !vehicle.Unit() || !vehicle.Unit().RackPTT || vehicle.Unit().RackPTT.OtherHeadset(this)))
				return;
			if (!kit.Transfer(body, port, part, remove))
				GRAY_PlugFailed(user);
			return;
		}
		if (CompartmentAccessComponent.GetVehicleIn(body) != car)
			return;
		GRAY_CheckStation();
		if (!m_GRAYStation || m_GRAYStation.GetOwner() != car || !GRAY_SeatedAtRack() || m_GRAYStation.Wrecked()
			|| !m_GRAYStation.Cabin || GRAY_AudioChoice.Seat(body) != m_GRAYSeat || (!kit.Shared() && kit.Port(m_GRAYSeat, alternate) != port))
			return;
		BaseRadioComponent target = m_GRAYHeadset;
		if (kit.Shared())
		{
			target = m_GRAYRack;
			if (alternate || !m_GRAYStation.CanReachRackPhone(m_GRAYSeat))
				return;
		}
		if (!target || !GRAY_AudioLead.Eligible(body, target))
			return;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic)
			return;
		if (kit.Shared())
		{
			int active = kit.KitPort();
			if (active >= 0 && port != active)
			{
				if (!kit.Transfer(body, port, part, remove))
					GRAY_PlugFailed(user);
				return;
			}
			GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(target.GetTransceiver(0));
			if (!endpoint || !endpoint.RackUnit() || !endpoint.RackUnit().RackPTT || endpoint.RackUnit().RackPTT.OtherHeadset(this)
				|| (!mic.GRAY_PluggedInto(target) && !endpoint.RackUnit().RackPTT.CanPlug(this)))
				return;
		}
		if (!kit.Shared() && GRAY_AudioStorage.Phone(part))
		{
			GRAY_VehicleComms hardware = m_GRAYStation.Cabin;
			if (hardware.AtHand(port) || (hardware.Occupied(false) && hardware.PhoneIndex() == port))
			{
				if ((hardware.AtHand(port) && hardware.LocalPort(body) != port) || (!hardware.AtHand(port) && (!hardware.Holding(body, false) || hardware.LocalPort(body) >= 0)))
					return;
				if (remove && kit.Get(port) == part)
					GRAY_ReturnPhone();
			}
			if (!kit.Transfer(body, port, part, remove))
				GRAY_PlugFailed(user);
			return;
		}
		// A second headset may stay on the other jack while one is worn.
		if (!kit.Shared() && (remove && kit.Get(port) == part || !remove && m_GRAYStationSet))
		{
			if (!kit.Transfer(body, port, part, remove))
				GRAY_PlugFailed(user);
			return;
		}
		bool changed;
		if (kit.Shared())
			changed = kit.Transfer(body, port, part, remove);
		else if (!remove)
			changed = GRAY_WearSet(kit, port, part, false);
		else if (part == m_GRAYStationSet && kit.Installed(port) == part && body == m_GRAYKitWearer)
		{
			GRAY_ReleaseSet(true);
			changed = true;
		}
		if (!changed)
		{
			GRAY_PlugFailed(user);
			return;
		}
		if (remove)
		{
			if (mic.GRAY_PluggedInto(target))
				GRAY_MovePlug(mic, null, 0);
			if (mic.GRAY_Kit)
				mic.GRAY_Kit.RecheckKit();
			return;
		}
		if (!kit.Shared())
			GRAY_CrewBox.SetJack(body, alternate);
		GRAY_MovePlug(mic, target, GRAY_AudioStorage.Style(part));
	}

	protected void GRAY_PlugFailed(RplId user)
	{
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYPlug(user, -1);
		else
			Rpc(RpcDo_GRAYPlug, user, -1);
	}

	protected bool GRAY_CanPatch(RplId wearer)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYNextPlug)
			return false;
		m_fGRAYNextPlug = now + 160;
		IEntity body = GetControlledEntity();
		return body && wearer != RplId.Invalid() && GRAY_SpeakerReceiver.DeviceId(body) == wearer;
	}


	//------------------------------------------------------------------------------------------------
	void GRAY_RequestPlug(BaseTransceiver dial, int action)
	{
		if (this != GetGame().GetPlayerController() || !dial)
			return;
		IEntity body = GetControlledEntity();
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic || !GRAY_AudioLead.Eligible(body, dial.GetRadio()))
			return;
		RplId id = GRAY_SpeakerReceiver.DeviceId(dial.GetRadio().GetOwner());
		RplId user = GRAY_SpeakerReceiver.DeviceId(body);
		if (id == RplId.Invalid() || user == RplId.Invalid())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYPlug(user, id, action, mic.GRAY_AudioPort(), mic.GRAY_Headgear());
		else
			Rpc(RpcAsk_GRAYPlug, user, id, action, mic.GRAY_AudioPort(), mic.GRAY_Headgear());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYPlug(RplId wearer, RplId id, int action, RplId previous, int expected)
	{
		if (!Replication.IsServer() || !GRAY_CanPatch(wearer))
			return;
		IEntity body = GetControlledEntity();

		int result = GRAY_ChangePlug(body, id, action, previous, expected);
		// A successful move is shown with its actual line when the circuit closes.
		if (result >= GRAY_EPlugAction.PHONE_BOX)
			return;
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYPlug(wearer, result);
		else
			Rpc(RpcDo_GRAYPlug, wearer, result);
	}

	//------------------------------------------------------------------------------------------------
	//! Recheck the real inventory, assigned terminal and cable range at use time.
	//! Plugging a physical socket must also work with its power switch off.
	protected int GRAY_ChangePlug(IEntity body, RplId id, int action, RplId previous, int expected)
	{
		bool phone = action >= GRAY_EPlugAction.PHONE_BOX && action <= GRAY_EPlugAction.PHONE_INT;
		if (!Replication.IsServer() || (!phone && (action < GRAY_EPlugAction.LEAD || action > GRAY_EPlugAction.INTERCOM)))
			return -1;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic || !GRAY_RadioSpeaker.Alive(body) || body != GetControlledEntity())
			return -1;
		ChimeraCharacter user = ChimeraCharacter.Cast(body);
		if (user.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return -1;
		if (m_GRAYStation)
			GRAY_CheckStation();
		if (previous != mic.GRAY_AudioPort() || expected != mic.GRAY_Headgear())
			return -1;

		IEntity device = GRAY_SpeakerReceiver.Resolve(id);
		if (!device)
			return -1;
		BaseRadioComponent radio = BaseRadioComponent.Cast(device.FindComponent(BaseRadioComponent));
		if (!GRAY_AudioLead.Eligible(body, radio))
			return -1;
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.Cast(device.FindComponent(GRAY_VehicleEndpoint));
		if (terminal)
		{
			if (!m_GRAYStation || m_GRAYStation.Wrecked())
				return -1;
			if (terminal.m_bRack)
			{
				GRAY_RackUnit unit = terminal.RackUnit();
				if (!terminal.Controls(unit) || !unit.RackPTT)
					return -1;
				if (id != previous && !unit.RackPTT.CanPlug(this))
					return -2;
			}
			else if (radio != m_GRAYHeadset)
				return -1;
		}

		if (phone)
			return GRAY_MovePhone(body, mic, radio, action);

		int headset;
		bool otherSocket;
		bool alt = action == GRAY_EPlugAction.INTERCOM;
		if (terminal && (alt || action == GRAY_EPlugAction.LEAD))
		{
			GRAY_AudioStorage ports = GRAY_AudioStorage.Find(m_GRAYStation.GetOwner());
			if (ports && ports.Shared() && radio == m_GRAYRack)
				return -1;
			if (!terminal.m_bRack)
			{
				bool same = alt == (GRAY_CrewBox.Read(body, GRAY_ECrewControl.JACK) == 1);
				// A managed port only accepts real inventory transfers. The
				// legacy gesture may move its installed lead to the other jack.
				if (ports && !ports.Shared() && ports.Port(m_GRAYSeat, 0) >= 0 && same)
					return -1;
				headset = GRAY_IntercomFit(mic);
				if (!headset && (!same || id != previous))
					return -1;
			}
		}
		if (terminal && !terminal.m_bRack && terminal.Handset() == GRAY_EHandsetPose.HELD && (alt || action == GRAY_EPlugAction.LEAD)
			&& (!m_GRAYStation || !m_GRAYStation.Cabin || !m_GRAYStation.Cabin.HasPhoneBox() || m_GRAYStation.Cabin.PhoneAt(m_GRAYSeat)))
		{
			if (GRAY_CrewBox.Model(body) != GRAY_ECrewModel.C2298 || alt != (GRAY_CrewBox.Read(body, GRAY_ECrewControl.JACK) == 1))
				return -1;
		}
		if (alt && (!terminal || terminal.m_bRack || GRAY_CrewBox.Model(body) != GRAY_ECrewModel.C2298))
			return -1;
		if (terminal && !terminal.m_bRack && GRAY_CrewBox.Model(body) == GRAY_ECrewModel.C2298 && (alt || action == GRAY_EPlugAction.LEAD))
		{
			int jack;
			if (alt)
				jack = 1;
			otherSocket = GRAY_CrewBox.Read(body, GRAY_ECrewControl.JACK) != jack;
			if (otherSocket && !GRAY_CrewBox.SetJack(body, jack))
				return -1;
		}
		if (action == GRAY_EPlugAction.LEAD && id != previous && mic.GRAY_PluggedInto(radio) && mic.GRAY_Kit)
		{
			mic.GRAY_Kit.ManualPlug(device, 0);
			return 0;
		}
		int fit = expected;
		if (action == GRAY_EPlugAction.LEAD || alt)
		{
			if (id == previous && !otherSocket)
			{
				radio = null;
				fit = 0;
			}
			else if (terminal && !terminal.m_bRack)
				fit = headset;
			else if (!fit)
			{
				fit = GRAY_EHeadset.FIELD;
				if (mic.GRAY_Kit)
					fit = mic.GRAY_Kit.DefaultFit();
			}
		}
		else if (id != previous)
			return -1;
		else if (action == GRAY_EPlugAction.SWITCH)
			fit = fit ^ GRAY_AudioLead.LISTEN_ONLY;
		else
			fit = fit ^ (GRAY_EHeadset.FIELD | GRAY_EHeadset.CREW);

		if (mic.GRAY_Kit && action != GRAY_EPlugAction.SWITCH)
			mic.GRAY_Kit.ManualPlug(device, fit);
		GRAY_MovePlug(mic, radio, fit);
		if (!fit && terminal && mic.GRAY_Kit)
			mic.GRAY_Kit.RecheckKit();
		return mic.GRAY_Headgear();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYPlug(RplId wearer, int result)
	{
		if (this != GetGame().GetPlayerController() || wearer != GRAY_SpeakerReceiver.DeviceId(GetControlledEntity()))
			return;
		GRAY_VoiceSliderDisplay hud = GRAY_VoiceSliderDisplay.GetInstance();
		if (!hud)
			return;
		string title = "#VVS-AudioJack";
		string value = "#VVS-Disconnected";
		if (result > 0)
		{
			title = GRAY_AudioLead.Label(result);
			value = "#VVS-PTTConnected";
			if (result & GRAY_AudioLead.LISTEN_ONLY)
				value = "#VVS-ListenOnly";
		}
		else if (result == -2)
			value = "#VVS-JackBusy";
		else if (result < 0)
			value = "#VVS-Unavailable";
		hud.ShowLevel(WidgetManager.Translate(title), 0, 0, WidgetManager.Translate(value));
	}
}

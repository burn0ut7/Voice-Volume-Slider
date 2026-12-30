//! Clients identify the specific issued station. A delayed click cannot turn
//! a different box after respawn, a seat switch or another vehicle entry.
modded class SCR_PlayerController
{
	protected ref GRAY_RelayBudget m_GRAYKnobBudget;

	//------------------------------------------------------------------------------------------------
	bool GRAY_RequestCrewControl(IEntity body, GRAY_VehicleEndpoint panel, int control, int value, int steps = 0)
	{
		if (!body || !panel || this != GetGame().GetPlayerController() || body != GetControlledEntity())
			return false;
		RplId user = GRAY_SpeakerReceiver.DeviceId(body);
		RplId box = GRAY_SpeakerReceiver.DeviceId(panel.GetOwner());
		if (!user.IsValid() || !box.IsValid())
			return false;
		if (Replication.IsServer())
			RpcAsk_GRAYCrewControl(user, box, control, value, steps);
		else
			Rpc(RpcAsk_GRAYCrewControl, user, box, control, value, steps);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_VehicleEndpoint GRAY_CurrentBox(IEntity body, int control, int value, bool movingPhone = false)
	{
		if (!Replication.IsServer() || !m_GRAYStation || !m_GRAYHeadset || !m_GRAYSeat || m_GRAYOutside || !body
			|| GetControlledEntity() != body || m_GRAYSeat.GetOccupant() != body || !m_GRAYStation.AllowsIntercom()
			|| m_GRAYStation.Wrecked() || GRAY_SpectatorVoice.Active(body))
			return null;
		ChimeraCharacter operatorBody = ChimeraCharacter.Cast(body);
		if (!operatorBody || !operatorBody.GetCharacterController() || operatorBody.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return null;
		bool cargo;
		if (GRAY_VehicleStation.Find(body, cargo) != m_GRAYStation || (cargo && !m_GRAYStation.PassengerIntercom))
			return null;
		if (control >= GRAY_ECrewControl.POWER)
		{
			if (!m_GRAYStation.Amplifier || !m_GRAYStation.IsCommander(m_GRAYSeat) || !GRAY_CrewBox.ValidSwitch(control, value))
				return null;
		}
		else
		{
			int model = m_GRAYStation.ModelForSeat(m_GRAYSeat);
			if (movingPhone && m_GRAYStation.Cabin && m_GRAYStation.Cabin.HasPhoneBox())
				model = m_GRAYStation.Cabin.CrewBox;
			if (!GRAY_CrewBox.Valid(model, control, value))
				return null;
		}
		GRAY_VehicleEndpoint panel = GRAY_VehicleEndpoint.From(m_GRAYHeadset.GetTransceiver(0));
		if (!panel || !panel.Attached(body))
			return null;
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CrewJack(IEntity body, int value)
	{
		GRAY_VehicleEndpoint panel = GRAY_CurrentBox(body, GRAY_ECrewControl.JACK, value);
		if (!panel)
			return false;
		GRAY_VehicleComms fit = m_GRAYStation.Cabin;
		if (m_GRAYStationSet && fit)
		{
			GRAY_AudioStorage ports = GRAY_AudioStorage.Find(fit.GetOwner());
			if (!ports)
				return false;
			int destination = ports.Port(m_GRAYSeat, value);
			if (destination != m_iGRAYSetPort)
			{
				if (destination < 0 || ports.Installed(destination) || fit.WornSet(m_iGRAYSetPort) != m_GRAYStationSet)
					return false;
				fit.SetWorn(m_iGRAYSetPort, RplId.Invalid());
				m_iGRAYSetPort = destination;
				fit.SetWorn(destination, GRAY_SpeakerReceiver.DeviceId(m_GRAYStationSet));
			}
		}
		panel.SetCrewSettings(GRAY_CrewBox.Set(panel.CrewSettings(), GRAY_ECrewControl.JACK, value));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYCrewControl(RplId user, RplId box, int control, int value, int steps)
	{
		if (!Replication.IsServer() || !user.IsValid() || !box.IsValid() || control == GRAY_ECrewControl.JACK
			|| steps < -GRAY_CrewBox.MAX_VOLUME || steps > GRAY_CrewBox.MAX_VOLUME)
			return;
		IEntity body = GetControlledEntity();
		if (!body || user != GRAY_SpeakerReceiver.DeviceId(body))
			return;
		if (control >= GRAY_ELSControl.POWER)
		{
			SCR_PlayerController operatorPC = SCR_PlayerController.Cast(this);
			if (GRAY_AdmitCrewKnob())
				operatorPC.GRAY_OperateLS(body, box, control, value, steps);
			return;
		}
		if (!m_GRAYHeadset || box != GRAY_SpeakerReceiver.DeviceId(m_GRAYHeadset.GetOwner()))
			return;

		GRAY_VehicleEndpoint panel = GRAY_CurrentBox(body, control, value);
		if (!panel)
			return;
		if (steps)
		{
			// The sender has identified an authorized dial, but its displayed
			// position can be a round trip old. Never take a step through O/R.
			int limit = GRAY_CrewBox.LastDetent(m_GRAYStation.ModelForSeat(m_GRAYSeat), control);
			int current = GRAY_CrewBox.Value(panel.CrewSettings(), control);
			if (control >= GRAY_ECrewControl.POWER)
				current = m_GRAYStation.Amplifier.SwitchPosition(control);
			if (current < 0 || current > limit)
				return;
			value = Math.ClampInt(current + steps, 0, limit);
			if (value == current)
				return;
		}
		bool release = control == GRAY_ECrewControl.MODE && value == GRAY_EIntercomMode.VOX && m_GRAYStation.Priority() == panel;
		if (!release && !GRAY_AdmitCrewKnob())
			return;

		if (control >= GRAY_ECrewControl.POWER)
		{
			m_GRAYStation.Amplifier.SetSwitch(control, value);
			GRAY_CheckStation();
			return;
		}
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (control == GRAY_ECrewControl.MODE)
		{
			if (value == GRAY_EIntercomMode.OVERRIDE)
			{
				// An R-124 subscriber can summon the crew even while selected to the R-123.
				bool eastern = GRAY_CrewBox.IsR124(m_GRAYStation.ModelForSeat(m_GRAYSeat));
				if (!mic || (!eastern && !mic.GRAY_OnIntercom()) || (!mic.GRAY_PluggedInto(m_GRAYHeadset) && m_iGRAYHand != GRAY_ECabinPhone.STATION)
					|| !m_GRAYStation.HasSupply() || !m_GRAYHeadset.IsPowered()
					|| mic.GRAY_ButtonMissing(m_GRAYHeadset.GetTransceiver(0)) || !m_GRAYStation.OverrideWire(panel))
					return;
			}
			else
				m_GRAYStation.DropPriority(panel);
		}

		int settings = GRAY_CrewBox.Set(panel.CrewSettings(), control, value);
		panel.SetCrewSettings(settings);
		m_GRAYStation.Remember(m_GRAYSeat, settings);
		GRAY_CheckStation();
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_AdmitCrewKnob()
	{
		if (!m_GRAYKnobBudget)
			m_GRAYKnobBudget = new GRAY_RelayBudget();
		return m_GRAYKnobBudget.Admit(GetGame().GetWorld().GetWorldTime(), 1, false, 40, 40);
	}

	//------------------------------------------------------------------------------------------------
	// Check the shared switches synchronously at each key request. The next
	// seat maintenance pass also clears the previous replicated routing bits.
	bool GRAY_RackAuthorized()
	{
		return m_GRAYStation && (m_GRAYOutside || (m_GRAYSeat && m_GRAYSeat.GetOccupant() == GetControlledEntity())) && m_GRAYStation.RadioKey(m_GRAYSeat);
	}


	// An empty managed socket stays empty until an actual item is installed.
	protected int m_iGRAYSetPort = -1;
	protected IEntity m_GRAYStationSet;
	protected IEntity m_GRAYPersonalSet;
	protected IEntity m_GRAYKitWearer;

	protected LoadoutSlotInfo GRAY_Ears(IEntity body)
	{
		if (!body)
			return null;
		SCR_CharacterInventoryStorageComponent suit = SCR_CharacterInventoryStorageComponent.Cast(body.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!suit)
			return null;
		return suit.GetSlotFromArea(GRAY_HeadsetArea);
	}

	protected bool GRAY_Stow(InventoryStorageManagerComponent inventory, IEntity item)
	{
		BaseInventoryStorageComponent bag = inventory.FindStorageForItem(item, EStoragePurpose.PURPOSE_DEPOSIT);
		return bag && inventory.TryMoveItemToStorage(item, bag);
	}

	protected bool GRAY_WearSet(GRAY_AudioStorage ports, int port, IEntity item, bool boarding)
	{
		IEntity body = GetControlledEntity();
		LoadoutSlotInfo ears = GRAY_Ears(body);
		if (!ears || !GRAY_AudioStorage.Style(item) || m_GRAYStationSet || !m_GRAYStation.Cabin)
			return false;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		RplId id = GRAY_SpeakerReceiver.DeviceId(item);
		if (!inventory || id == RplId.Invalid() || m_GRAYStation.Cabin.WornSet(port))
			return false;
		if (boarding)
		{
			if (ports.Get(port) != item)
				return false;
		}
		else if (!inventory.Contains(item) || !ports.CanStoreItem(item, port))
			return false;

		IEntity previous = ears.GetAttachedEntity();
		if (previous != item)
		{
			if (previous && !GRAY_Stow(inventory, previous))
				return false;
			if (!inventory.TryMoveItemToStorage(item, ears.GetStorage(), ears.GetID()))
			{
				if (previous)
					inventory.TryMoveItemToStorage(previous, ears.GetStorage(), ears.GetID());
				return false;
			}
			m_GRAYPersonalSet = previous;
		}
		m_GRAYKitWearer = body;
		m_GRAYStationSet = item;
		m_iGRAYSetPort = port;
		m_GRAYStation.Cabin.SetWorn(port, id);
		return true;
	}

	protected void GRAY_ReleaseSet(bool unplug)
	{
		IEntity body = m_GRAYKitWearer;
		IEntity item = m_GRAYStationSet;
		IEntity previous = m_GRAYPersonalSet;
		m_GRAYKitWearer = null;
		m_GRAYStationSet = null;
		int port = m_iGRAYSetPort;
		m_iGRAYSetPort = -1;
		m_GRAYPersonalSet = null;
		if (!body)
			return;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		GRAY_AudioStorage ports;
		if (m_GRAYStation)
			ports = GRAY_AudioStorage.Find(m_GRAYStation.GetOwner());
		if (ports && m_GRAYStation.Cabin)
		{
			if (port >= 0 && m_GRAYStation.Cabin.WornSet(port) == item)
			{
				if (!unplug && inventory && item && inventory.Contains(item))
					inventory.TryMoveItemToStorage(item, ports, port);
				m_GRAYStation.Cabin.SetWorn(port, RplId.Invalid());
			}
		}
		LoadoutSlotInfo ears = GRAY_Ears(body);
		if (!ears || !inventory)
			return;
		if (unplug && item && ears.GetAttachedEntity() == item)
			GRAY_Stow(inventory, item);
		if (previous && inventory.Contains(previous) && !ears.GetAttachedEntity())
			inventory.TryMoveItemToStorage(previous, ears.GetStorage(), ears.GetID());
	}

	protected int GRAY_IntercomFit(SCR_VoNComponent mic)
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(m_GRAYStation.GetOwner());
		if (ports && !ports.Shared())
		{
			int port = ports.Port(m_GRAYSeat, 0);
			if (port >= 0)
			{
				LoadoutSlotInfo ears = GRAY_Ears(GetControlledEntity());
				if (!ears || !m_GRAYStationSet || ears.GetAttachedEntity() != m_GRAYStationSet)
					return 0;
				return GRAY_AudioStorage.Style(m_GRAYStationSet);
			}
		}
		if (mic.GRAY_Kit)
			return mic.GRAY_Kit.CarriedFit();
		return 0;
	}

	void GRAY_CheckIntercomKit(SCR_VoNComponent mic)
	{
		if (!Replication.IsServer() || !m_GRAYStation)
			return;
		// Moving the set out of the ear slot ends the connection too.
		if (m_GRAYKitWearer && !GRAY_IntercomFit(mic))
			GRAY_ReleaseSet(false);
		if (m_GRAYHeadset && mic.GRAY_PluggedInto(m_GRAYHeadset) && !GRAY_IntercomFit(mic))
			GRAY_MovePlug(mic, null, 0);
	}

	//! One patch on entry. Ordinary maintenance must never reconnect a removed lead.
	protected void GRAY_AutoConnect(SCR_VoNComponent mic, bool cargo, bool intercom)
	{
		if (!m_bGRAYAutoConnect || !mic || m_GRAYOutside)
			return;
		BaseRadioComponent target = m_GRAYRack;
		if (intercom)
			target = m_GRAYHeadset;
		if (!target)
			return;
		m_bGRAYAutoConnect = false;
		GRAY_AudioStorage equipment = GRAY_AudioStorage.Find(m_GRAYStation.GetOwner());
		if (equipment && equipment.Shared() && !intercom)
		{
			int shared = equipment.KitPort();
			GRAY_RackPTT line = m_GRAYStation.Unit().RackPTT;
			SCR_PlayerController user = SCR_PlayerController.Cast(this);
			if (shared >= 0 && line && line.CanPlug(user) && !line.OtherHeadset(user) && m_GRAYStation.CanReachRackPhone(m_GRAYSeat))
				mic.GRAY_SetAudioLead(target, GRAY_AudioStorage.Style(equipment.Get(shared)));
			return;
		}
		int fit = mic.GRAY_Headgear();
		if (intercom)
		{
			fit = GRAY_IntercomFit(mic);
			if (!fit)
				return;
			int jack;
			if (equipment && !equipment.Shared() && m_iGRAYSetPort >= 0 && equipment.Port(m_GRAYSeat, 1) == m_iGRAYSetPort)
				jack = 1;
			if (m_GRAYStation.ModelForSeat(m_GRAYSeat) == GRAY_ECrewModel.C2298)
				GRAY_CrewBox.SetJack(GetControlledEntity(), jack);
		}
		else if (cargo)
			return;
		else if (!fit)
			fit = GRAY_EHeadset.CREW;
		mic.GRAY_SetAudioLead(target, fit);
	}

	//------------------------------------------------------------------------------------------------
	//! The circuit is common to all seats. The selector, volume and jack are personal.
	protected void GRAY_CrewRoutes(IEntity body, SCR_VoNComponent mic, bool supplied)
	{
		bool stationPhone = m_iGRAYHand == GRAY_ECabinPhone.STATION;
		bool holding = stationPhone || m_iGRAYHand == GRAY_ECabinPhone.INTERCOM;
		if (m_fGRAYHandsetContact && body.GetWorld().GetWorldTime() >= m_fGRAYHandsetContact)
			m_fGRAYHandsetContact = 0;
		bool handset = holding && !m_fGRAYHandsetContact;
		bool patched = m_GRAYHeadset && mic.GRAY_PluggedInto(m_GRAYHeadset);
		bool live = supplied && m_GRAYHeadset && m_GRAYHeadset.IsPowered();
		// Both C-2298 sockets hear the same monitor. A dedicated hull
		// telephone has no radio return.
		bool rear = GRAY_RearHandset();
		bool borrowed = holding && !m_GRAYOutside && m_GRAYStation.Cabin && m_GRAYStation.Cabin.HasPhoneBox()
			&& !m_GRAYStation.Cabin.PhoneAt(m_GRAYSeat) && m_GRAYStation.Cabin.LocalPort(body) < 0;
		bool localPhone = handset && (rear || (!m_GRAYOutside && (stationPhone || m_GRAYStation.CrewBox == GRAY_ECrewModel.C2298)));
		bool bus = live && (patched || localPhone) && (!m_GRAYOutside || rear);
		bool onWire = live && (patched || handset);
		bool recall = m_GRAYStation.CircularCall();

		int model;
		int settings = GRAY_CrewBox.Defaults(0);
		if (m_GRAYHeadset)
		{
			GRAY_VehicleEndpoint panel = GRAY_VehicleEndpoint.From(m_GRAYHeadset.GetTransceiver(0));
			if (panel)
			{
				if (borrowed)
				{
					model = GRAY_ECrewModel.C2298;
					settings = m_GRAYStation.Cabin.PhoneSettings();
				}
				else if (rear)
				{
					// Mirror the physical selector. Only this receiver uses the radio socket.
					model = GRAY_ECrewModel.C2298;
					settings = m_GRAYStation.Cabin.RearSettings();
					if (m_GRAYStation.Cabin.ExteriorBox())
						settings = m_GRAYStation.Cabin.PhoneSettings();
					else if (m_GRAYRack && m_GRAYStation.AllowsExternalRack())
						settings = GRAY_CrewBox.Set(settings, GRAY_ECrewControl.JACK, 1);
					panel.SetCrewSettings(settings);
				}
				else if ((patched || localPhone) && !m_GRAYOutside)
				{
					settings = panel.CrewSettings();
					model = m_GRAYStation.ModelForSeat(m_GRAYSeat);
					// R-123 selects the external set instead of the crew line.
					// Full depression of a chest switch temporarily recalls everyone.
					if (!handset && !recall && GRAY_CrewBox.IsR124(model) && GRAY_CrewBox.Working(model, settings))
						onWire = false;
				}
				if (handset && !rear && !borrowed && model == GRAY_ECrewModel.C2298)
					settings = panel.HandsetSettings(body);
				bool phoneKey = handset && (model != GRAY_ECrewModel.C2298 || GRAY_CrewBox.HandsetLine(model, settings) == 0);
				bool key = phoneKey || (patched && !(mic.GRAY_Headgear() & GRAY_AudioLead.LISTEN_ONLY));
				GRAY_WireRoute(panel, onWire, holding, model, settings, key);
			}
		}

		mic.GRAY_SetIntercom(onWire);
		bool rackPatch = supplied && mic.GRAY_PluggedInto(m_GRAYRack);
		bool desk = m_GRAYOutside && m_GRAYExternalRack && !Vehicle.Cast(m_GRAYStation.GetOwner());
		bool rackPhone = supplied && !m_fGRAYHandsetContact && (m_iGRAYHand == GRAY_ECabinPhone.RACK || (desk && !rackPatch));
		// Command-truck handsets and their common jack reach both independent sets.
		if (recall)
		{
			bus = false;
			rackPatch = false;
			rackPhone = false;
		}
		bool common = supplied && !m_GRAYHeadset && !m_GRAYStation.SecondRackRadio.IsEmpty() && (rackPatch || mic.GRAY_PluggedInto(m_GRAYAuxRack));
		bool leadKey = (mic.GRAY_Headgear() & GRAY_AudioLead.LISTEN_ONLY) == 0;
		bool workKey = (stationPhone && handset) || (patched && leadKey);
		// The C-2298 handset occupies the socket opposite the headset. Only
		// J802 RAD has the radio key contact. Use a temporary setting here
		// so hanging up never moves the actual lead or changes the selector.
		if (localPhone && model == GRAY_ECrewModel.C2298 && GRAY_CrewBox.Value(settings, GRAY_ECrewControl.JACK) == 1)
		{
			settings = GRAY_CrewBox.Set(settings, GRAY_ECrewControl.JACK, 0);
			workKey = true;
		}
		GRAY_RackRoute(m_GRAYRack, 0, bus, common || rackPatch, rackPhone, leadKey, workKey, model, settings);
		if (m_GRAYAuxRack)
		{
			int offset = 1;
			if (m_GRAYRack)
				offset = m_GRAYRack.TransceiversCount();
			bool other = supplied && mic.GRAY_PluggedInto(m_GRAYAuxRack);
			GRAY_RackRoute(m_GRAYAuxRack, offset, bus, common || other, rackPhone, leadKey, workKey, model, settings);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_WireRoute(GRAY_VehicleEndpoint panel, bool onWire, bool handset, int model, int settings, bool canKey)
	{
		int pose = GRAY_EHandsetPose.HIDDEN;
		if (handset)
			pose = GRAY_EHandsetPose.HELD;
		panel.PresentHandset(pose);
		if (!onWire)
			m_GRAYStation.DropPriority(panel);
		int paths;
		int priority;
		if (onWire)
		{
			paths = 1;
			bool commander = m_GRAYStation.IsCommander(m_GRAYSeat);
			GRAY_VehicleEndpoint source = m_GRAYStation.Priority();
			if (source && source != panel)
			{
				BaseRadioComponent radio = BaseRadioComponent.Cast(source.GetOwner().FindComponent(BaseRadioComponent));
				if (radio && radio.IsPowered())
					priority = radio.GetTransceiver(0).GetFrequency();
			}
			else if (canKey && GRAY_CrewBox.Wire(model, settings, commander))
				paths |= 1 << 8;
		}
		if (handset && model != GRAY_ECrewModel.C2298 && model != GRAY_ECrewModel.FFCS)
			settings = GRAY_CrewBox.Defaults(GRAY_ECrewModel.GENERIC);
		panel.SetCrewRoute(paths, m_GRAYStation.WireLevel(settings), priority);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RackRoute(BaseRadioComponent radio, int offset, bool bus, bool patch, bool phone, bool leadKey, bool workKey, int model, int settings)
	{
		if (!radio)
			return;
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
		if (!terminal)
			return;
		int master = GRAY_CrewBox.NORMAL;
		int paths;
		if (bus && !patch && !GRAY_CrewBox.IsR124(model))
			master = GRAY_CrewBox.Value(settings, GRAY_ECrewControl.VOLUME);
		// An LS-671 or a handset on the RT itself keys A, regardless of
		// what the operator is monitoring on a separate crew headset.
		bool single = phone && m_GRAYStation.Loudspeaker;
		int primary = -1;
		if (single && !offset)
		{
			primary = GRAY_CrewBox.NORMAL;
			if (m_GRAYStation.Loudspeaker.LSHandset && GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
				primary = m_GRAYStation.Loudspeaker.LSLevel(false);
		}
		if (radio.IsPowered() && (bus || patch || phone))
		{
			bool canKey = m_GRAYStation.RadioKey(m_GRAYSeat);
			int count = Math.Min(radio.TransceiversCount(), 8);
			for (int i = 0; i < count; i++)
			{
				int line = offset + i + 1;
				bool receiver = phone && (!single || line == 1);
				if (receiver || patch || (bus && GRAY_CrewBox.Radio(model, settings, line, false)))
					paths |= 1 << i;
				if (canKey && (receiver || (patch && leadKey) || (bus && workKey && GRAY_CrewBox.Radio(model, settings, line, true))))
					paths |= 1 << (8 + i);
			}
		}
		terminal.SetCrewRoute(paths, master, 0, bus && !phone && !patch && m_GRAYStation.Accent(), primary);
		if (m_GRAYMonitorTx && m_GRAYMonitorTx.GetRadio() == radio && !terminal.Routes(m_GRAYMonitorTx, true))
			GRAY_ReleaseRackKey(radio);
	}
}

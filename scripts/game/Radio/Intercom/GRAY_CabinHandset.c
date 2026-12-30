//! A single borrower per service by default. The two jack circuits
//! remain available while another operator has lifted the receiver.
modded class GRAY_VehicleComms
{
	[Attribute("1", UIWidgets.CheckBox, "Limit the rack handset to one operator")]
	bool ExclusiveRackHandset;

	[RplProp(onRplName: "RackPhoneChanged")]
	protected ref array<RplId> m_RackBorrowers = {};
	[RplProp(onRplName: "CrewPhoneChanged")]
	protected RplId m_CrewBorrower = RplId.Invalid();

	// While worn the physical item lives in the character loadout. Keep the
	// jack associated with that exact item until it is unplugged or returned.
	[RplProp()]
	protected ref array<RplId> m_WornSets = {};

	IEntity WornSet(int port)
	{
		if (!m_WornSets.IsIndexValid(port) || m_WornSets[port] == RplId.Invalid())
			return null;
		return GRAY_SpeakerReceiver.Resolve(m_WornSets[port]);
	}

	void SetWorn(int port, RplId device)
	{
		if (!Replication.IsServer() || port < 0)
			return;
		while (m_WornSets.Count() <= port)
			m_WornSets.Insert(RplId.Invalid());
		m_WornSets[port] = device;
		Replication.BumpMe();
	}

	// Keep an active plug stable when another unit of the same kind is added.
	[RplProp()]
	protected int m_iRackPhone = -1;
	[RplProp()]
	protected int m_iRackKit = -1;

	int RackPort(bool phone)
	{
		if (phone)
			return m_iRackPhone;
		return m_iRackKit;
	}

	void RackDevice(bool phone, int port)
	{
		if (!Replication.IsServer() || RackPort(phone) == port)
			return;
		if (phone)
			m_iRackPhone = port;
		else
			m_iRackKit = port;
		Replication.BumpMe();
	}

	protected ref GRAY_ParkedHandset m_Parked;
	protected bool m_bRackCradle;

	[Attribute("", UIWidgets.EditBox, "Fixed C-2298 compartment where the shared handset rests. Empty leaves it uninstalled.")]
	string HandsetSeat;

	[Attribute("0", UIWidgets.ComboBox, "Initial handset socket viewed from the front", "", ParamEnumArray.FromEnum(GRAY_EPhonePort))]
	int HandsetPort;

	[Attribute("-0.09 0 0.03", UIWidgets.Coords, "Fallback handset offset in panel metres. X is mirrored to the connected side")]
	vector HandsetRest;

	[RplProp(onRplName: "CrewPhoneChanged")]
	protected bool m_bSwapPhone;

	protected BaseCompartmentSlot m_PhoneSeat;
	protected ref GRAY_LavPanel m_PhoneBox;
	protected GRAY_LeadView m_CrewView;
	protected int m_iPhoneSource = -1;

	bool HasPhoneBox()
	{
		return Intercom && CrewBox == GRAY_ECrewModel.C2298 && !HandsetSeat.IsEmpty()
			&& (!CrewControlSeats || CrewControlSeats.IsEmpty() || CrewControlSeats.Contains(HandsetSeat));
	}

	bool PhoneAt(BaseCompartmentSlot seat)
	{
		return seat && HasPhoneBox() && seat.GetCompartmentName() == HandsetSeat && seat == PhoneSeat();
	}

	// The receiver and its controls are shared within arm's reach of the
	// bench. Use the occupant's eyes, never a zoomed or third-person camera.
	bool CanReachPhone(IEntity user, BaseCompartmentSlot seat)
	{
		IEntity car = GetOwner();
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(user);
		if (!actor || !car || !seat || seat.GetOccupant() != user || seat.GetVehicle() != car || !HasPhoneBox()
			|| !GRAY_RadioSpeaker.Alive(actor) || actor.GetCharacterController().IsUnconscious() || GRAY_SpectatorVoice.Active(actor))
			return false;
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(car);
		if (!station || !station.AllowsIntercom() || station.Wrecked() || (!station.IsCrew(seat) && !station.PassengerIntercom))
			return false;
		if (PhoneAt(seat))
			return true;
		BaseCompartmentSlot home = PhoneSeat();
		if (seat.GetOwner() != car || seat.GetType() != ECompartmentType.CARGO || !home || home.GetType() != ECompartmentType.CARGO)
			return false;
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(car.FindComponent(ActionsManagerComponent));
		if (!actions)
			return false;
		UserActionContext panel = actions.GetContext("gray_audio_" + HandsetSeat);
		return panel && vector.DistanceSq(actor.EyePosition(), panel.GetOrigin()) <= 1.45 * 1.45;
	}

	// Resolve the authored fixed station once on each peer. Only clients
	// near the vehicle need to build the case or its cord.
	protected BaseCompartmentSlot PhoneSeat()
	{
		if (m_PhoneSeat && m_PhoneSeat.GetCompartmentName() == HandsetSeat)
			return m_PhoneSeat;
		IEntity car = GetOwner();
		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(car.FindComponent(BaseCompartmentManagerComponent));
		if (!mgr)
			return null;
		array<BaseCompartmentSlot> seats = {};
		mgr.GetCompartments(seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (!seat || seat.GetOwner() != car || seat.GetCompartmentName() != HandsetSeat)
				continue;
			GRAY_LeadOutlet outlet = GRAY_LeadOutlet.Find(car, GRAY_ELead.HEADSET, seat);
			if (outlet && (outlet.Receiver != GRAY_CrewMount.LEGACY || !outlet.Socket || !outlet.Socket.GetBoneName().IsEmpty()))
				return null;
			m_PhoneSeat = seat;
			return seat;
		}
		return null;
	}

	bool ExteriorBox()
	{
		return HasPhoneBox() && ExteriorPhone == "gray_audio_" + HandsetSeat && PhoneSeat() != null;
	}

	bool IsBoxPhone(string context)
	{
		return context == ExteriorPhone && (ExteriorBox() || GRAY_LavPanel.DoorPhone(GetOwner(), context));
	}

	// Resolve the physical handset from stock, including a replacement
	// carried in from another vehicle. The box exists even when empty.
	[RplProp()]
	protected ref array<RplId> m_SeatPhones = {};

	int LocalPort(IEntity body)
	{
		if (!body || m_SeatPhones.IsEmpty())
			return -1;
		RplId id = GRAY_SpeakerReceiver.DeviceId(body);
		if (!id.IsValid())
			return -1;
		return m_SeatPhones.Find(id);
	}

	bool AtHand(int port)
	{
		return m_SeatPhones.IsIndexValid(port) && m_SeatPhones[port].IsValid();
	}

	bool BorrowLocal(IEntity body, int port)
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		BaseCompartmentSlot seat = GRAY_AudioChoice.Seat(body);
		if (!Replication.IsServer() || !ports || ports.Shared() || !seat || seat.GetOccupant() != body || seat.GetVehicle() != GetOwner()
			|| PhoneAt(seat) || port < 0 || (port != ports.Port(seat, 0) && port != ports.Port(seat, 1))
			|| !GRAY_AudioStorage.Phone(ports.Get(port)) || Holding(body, false))
			return false;
		RplId id = GRAY_SpeakerReceiver.DeviceId(body);
		if (!id.IsValid())
			return false;
		while (m_SeatPhones.Count() <= port)
			m_SeatPhones.Insert(RplId.Invalid());
		m_SeatPhones[port] = id;
		Replication.BumpMe();
		return true;
	}

	int PhoneIndex()
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		if (!ports || ports.Shared())
			return -1;
		BaseCompartmentSlot seat = PhoneSeat();
		int preferred = ports.Port(seat, (HandsetPort == GRAY_EPhonePort.LEFT_J803) != m_bSwapPhone);
		if (preferred >= 0 && GRAY_AudioStorage.Phone(ports.Get(preferred)))
			return preferred;
		return ports.DeviceAt(seat, true);
	}

	bool CrewReceiverPresent()
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		return !HasPhoneBox() || !ports || ports.Shared() || PhoneIndex() >= 0;
	}

	// The endpoint stores the wearable jack, opposite the handset.
	int FreeJack()
	{
		int index = PhoneIndex();
		if (index >= 0)
			return index == GRAY_AudioStorage.Find(GetOwner()).Port(PhoneSeat(), 0);
		if ((HandsetPort == GRAY_EPhonePort.RIGHT_J802) != m_bSwapPhone)
			return 1;
		return 0;
	}

	//! Only the free jack on the physical box can receive a handset plug.
	//! A borrower across the aisle may have a different headset of their own.
	bool PhoneJackFree(out GRAY_VehicleEndpoint panel)
	{
		BaseCompartmentSlot seat = PhoneSeat();
		if (!seat)
			return false;
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		if (ports && !ports.Shared())
		{
			int port = ports.Port(seat, FreeJack());
			if (port >= 0 && ports.Installed(port))
				return false;
		}
		IEntity body = seat.GetOccupant();
		if (!body)
			return true;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic)
			return false;
		BaseRadioComponent radio = mic.GRAY_ResolveVehicleRadio(false, body);
		if (!radio || mic.GRAY_PluggedInto(radio))
			return false;
		panel = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
		return panel && panel.Attached(body);
	}

	bool ShiftHandset(IEntity body, BaseCompartmentSlot seat, int free)
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		if (!Replication.IsServer() || !ports || ports.Shared() || !Holding(body, false))
			return false;
		int source = LocalPort(body);
		bool local = source >= 0;
		if (!local)
		{
			if (!CanReachPhone(body, seat))
				return false;
			source = PhoneIndex();
			seat = PhoneSeat();
		}
		int destination = ports.Port(seat, 1 - free);
		if (source < 0 || destination < 0 || ports.Installed(destination) || !GRAY_AudioStorage.Phone(ports.Get(source)))
			return false;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(GetOwner().FindComponent(InventoryStorageManagerComponent));
		if (!inventory || !inventory.TryMoveItemToStorage(ports.Get(source), ports, destination))
			return false;
		if (local)
		{
			while (m_SeatPhones.Count() <= destination)
				m_SeatPhones.Insert(RplId.Invalid());
			m_SeatPhones[destination] = m_SeatPhones[source];
			m_SeatPhones[source] = RplId.Invalid();
		}
		else
		{
			m_bSwapPhone = (HandsetPort == GRAY_EPhonePort.RIGHT_J802) != (free == 1);
			m_iPhoneSource = destination;
		}
		Replication.BumpMe();
		return true;
	}

	void MoveInstalledPhone(int free)
	{
		if (!Replication.IsServer() || free == FreeJack())
			return;
		m_bSwapPhone = !m_bSwapPhone;
		CrewPhoneChanged();
		Replication.BumpMe();
	}

	protected void CrewPhoneChanged()
	{
		// A loan can replicate before the wrist or the terminal. Keep the
		// installed receiver in place until the lead takes it from here.
		if (!m_CrewView || !m_CrewView.AtRest())
			return;
		vector socket[4], cradle[4];
		if (PhonePose(socket, cradle))
		{
			m_iPhoneSource = PhoneIndex();
			m_CrewView.Settle(socket, cradle);
		}
	}

	protected void DropPhoneBox()
	{
		if (m_CrewView)
		{
			m_CrewView.Release();
			delete m_CrewView;
		}
		m_PhoneBox = null;
	}

	string PhoneContext()
	{
		if (FreeJack())
			return "gray_handset_right";
		return "gray_handset_left";
	}

	// A single native point locates both the pickup and its resting model.
	// Keep the actual circuit and tether anchored on the intercom itself.
	UserActionContext PhonePoint()
	{
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(GetOwner().FindComponent(ActionsManagerComponent));
		if (!actions)
			return null;
		return actions.GetContext(PhoneContext());
	}

	bool HasReceiverAt(string context)
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		if (!ports || ports.Shared() || Occupied(false))
			return context == PhoneContext() && CrewReceiverPresent();
		int index = ports.Port(PhoneSeat(), context == "gray_handset_left");
		return index >= 0 && GRAY_AudioStorage.Phone(ports.Get(index));
	}

	bool SelectReceiver(string context)
	{
		if (!Replication.IsServer() || !HasReceiverAt(context))
			return false;
		if (context != PhoneContext())
		{
			m_bSwapPhone = !m_bSwapPhone;
			CrewPhoneChanged();
			Replication.BumpMe();
		}
		return true;
	}

	bool AimingAtPhone(IEntity user, string context = "")
	{
		if (user != SCR_PlayerController.GetLocalControlledEntity())
			return true;
		if (context.IsEmpty())
			context = PhoneContext();
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(GetOwner().FindComponent(ActionsManagerComponent));
		if (!manager)
			return false;
		UserActionContext point = manager.GetContext(context);
		if (!point)
			return false;
		vector eye[4];
		user.GetWorld().GetCurrentCamera(eye);
		vector delta = point.GetOrigin() - eye[3];
		float depth = vector.Dot(delta, eye[2]);
		if (depth <= 0)
			return false;
		float miss = delta.LengthSq() - depth * depth;
		float radius = point.GetRadius();
		if (miss > radius * radius)
			return false;
		// The stock action origin is low on the case, not on its face.
		// At an oblique angle the hook and the face can overlap. Prefer
		// the first physical hit, then the nearer centre in the gap.
		if (!m_PhoneBox || !m_PhoneBox.Plate)
			return false;
		IEntity face = m_PhoneBox.Plate;
		vector start = face.CoordToLocal(eye[3]);
		vector end = face.CoordToLocal(eye[3] + eye[2] * (depth + 0.25));
		vector hook = face.CoordToLocal(point.GetOrigin());
		vector low, high;
		face.GetBounds(low, high);
		float plate = Math3D.IntersectionRayBox(start, end, low, high);
		float phone = -1;
		if (m_CrewView)
			phone = m_CrewView.HookHit(start - hook, end - hook);
		if (phone >= 0 && phone <= 1 && (plate < 0 || phone < plate))
			return true;
		if ((plate >= 0 && plate <= 1) || miss > 0.08 * 0.08)
			return false;
		vector box = face.GetOrigin() - eye[3];
		float along = vector.Dot(box, eye[2]);
		return miss < box.LengthSq() - along * along;
	}

	bool PhonePose(out vector socket[4], out vector cradle[4])
	{
		IEntity car = GetOwner();
		if (!m_PhoneBox || !m_PhoneBox.Plate)
		{
			BaseCompartmentSlot seat = PhoneSeat();
			vector site[4];
			if (!seat || !GRAY_CrewMount.Location(car, seat, site))
				return false;
			GRAY_LeadOutlet outlet = GRAY_LeadOutlet.Find(car, GRAY_ELead.HEADSET, seat);
			bool full = outlet || !GRAY_LavPanel.BuiltIn(car, seat);
			if (full && !outlet && GRAY_CrewMount.Sloped(car, seat, -1))
				GRAY_CrewMount.RaiseOnTray(site);
			m_PhoneBox = GRAY_LavPanel.Fit(seat, -1, site, full);
		}
		if (!m_PhoneBox || !m_PhoneBox.Plate)
			return false;
		vector radJack[4], intJack[4];
		if (m_PhoneBox.FullCase)
		{
			if (!GRAY_LeadOutlet.Bone(m_PhoneBox.Plate, "i_headset", radJack) || !GRAY_LeadOutlet.Bone(m_PhoneBox.Plate, "i_intercom", intJack))
				return false;
		}
		else
			GRAY_LavPanel.Jacks(radJack, intJack);
		m_PhoneBox.Plate.GetLocalTransform(cradle);
		if (FreeJack())
			Math3D.MatrixMultiply4(cradle, radJack, socket);
		else
			Math3D.MatrixMultiply4(cradle, intJack, socket);
		UserActionContext point = PhonePoint();
		if (point)
			cradle[3] = car.CoordToLocal(point.GetOrigin());
		else
		{
			vector offset = HandsetRest;
			offset[0] = Math.AbsFloat(offset[0]);
			if (FreeJack())
				offset[0] = -offset[0];
			cradle[3] = cradle[3] + offset.Multiply3(cradle);
		}
		return true;
	}

	protected void CheckPhoneBox(bool lifting = false)
	{
		if (!CrewReceiverPresent())
			return;
		if (m_CrewView || (!lifting && m_CrewBorrower.IsValid()))
			return;
		vector socket[4], cradle[4];
		if (!PhonePose(socket, cradle))
			return;
		IEntity car = GetOwner();
		m_CrewView = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, car.GetWorld()));
		if (m_CrewView && !m_CrewView.ParkAt(car, socket, cradle, GRAY_ELead.HEADSET))
			DropPhoneBox();
	}

	//------------------------------------------------------------------------------------------------
	//! The hook and the active lead use one local handset, plug and coil.
	//! If a previous wearer is still releasing it, wait for that lead to
	//! detach. A reversed return can be picked up at its current pose.
	bool InstalledReceiver(int service, out GRAY_LeadView view)
	{
		if (service == GRAY_ELead.HEADSET && HasPhoneBox())
		{
			CheckPhoneBox(true);
			view = m_CrewView;
		}
		else if (service == GRAY_ELead.RACK && m_bRackCradle && ReceiverPresent())
		{
			if (!m_Parked)
				m_Parked = new GRAY_ParkedHandset();
			if (!m_Parked.Receiver() && !m_Parked.Fit(GetOwner(), false))
			{
				DropCradle();
				return false;
			}
			view = m_Parked.Receiver();
		}
		else
			return false;
		if (view && view.InUse())
		{
			view = null;
			return service != GRAY_ELead.RACK || ExclusiveRackHandset;
		}
		return view != null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode() || System.IsConsoleApp() || !Vehicle.Cast(owner))
			return;
		m_bRackCradle = Rack && GRAY_HullPhone.Managed(owner, true);
		if (HasPhoneBox() || m_bRackCradle)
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
	protected ref array<ref GRAY_StandbySet> m_Standby;

	protected void RestKits(bool nearby)
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		if (!nearby || !ports || ports.Shared())
		{
			if (m_Standby)
			{
				foreach (GRAY_StandbySet old : m_Standby)
					old.Clear();
				m_Standby = null;
			}
			return;
		}
		if (!m_Standby)
		{
			BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(GetOwner().FindComponent(BaseCompartmentManagerComponent));
			if (!mgr)
				return;
			array<BaseCompartmentSlot> seats = {};
			mgr.GetCompartments(seats);
			m_Standby = {};
			foreach (BaseCompartmentSlot seat : seats)
			{
				if (!GRAY_LavPanel.BuiltIn(GetOwner(), seat) || ports.Port(seat, 0) < 0)
					continue;
				for (int jack; jack < 2; jack++)
				{
					if (ports.Port(seat, jack) < 0)
						continue;
					GRAY_StandbySet rest = new GRAY_StandbySet();
					rest.Seat = seat;
					rest.Jack = jack;
					m_Standby.Insert(rest);
				}
			}
		}
		int primaryPhone = PhoneIndex();
		foreach (GRAY_StandbySet standby : m_Standby)
		{
			int slot = ports.Port(standby.Seat, standby.Jack);
			if (slot < 0 || slot == primaryPhone || AtHand(slot))
				standby.Clear();
			else
				standby.Refresh(GetOwner(), ports.Get(slot));
		}
	}

	// A local slot event wakes the parked view on the next game tick.
	// Wait until inventory callbacks have finished, including crew auto-wear.
	void SocketChanged(int port, bool unplug)
	{
		if (m_Standby || m_Parked || m_CrewView)
			GetGame().GetCallqueue().Call(UpdateSocket, port, unplug);
	}

	protected void UpdateSocket(int port, bool unplug)
	{
		IEntity car = GetOwner();
		if (!car || car.IsDeleted())
			return;
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(car);
		if (!ports || port < 0 || port >= ports.GetSlotsCount())
			return;
		if (unplug && ports.Installed(port))
			return;
		if (!unplug)
			CheckCradle();
		if (ports.Shared())
		{
			if (m_Parked)
				m_Parked.MovePlug(port, unplug);
		}
		else if (port == m_iPhoneSource && m_CrewView)
		{
			if (m_CrewView.MoveSocket(unplug, m_PhoneBox) && unplug)
				m_CrewView = null;
		}
		else if (m_Standby)
		{
			foreach (GRAY_StandbySet rest : m_Standby)
			{
				if (ports.Port(rest.Seat, rest.Jack) == port)
				{
					rest.MovePlug(unplug);
					break;
				}
			}
		}
		if (unplug)
			CheckCradle();
	}

	protected void CheckCradle()
	{
		GetGame().GetCallqueue().Remove(CheckCradle);
		IEntity mount = GetOwner();
		if (!mount || mount.IsDeleted())
			return;
		vector camera[4];
		mount.GetWorld().GetCurrentCamera(camera);
		float distance = vector.DistanceSq(camera[3], mount.GetOrigin());
		int interval = 350;
		RestKits(distance < 225 && GRAY_Features.Enabled(GRAY_Features.VEHICLE_INTERCOM));
		if (HasPhoneBox())
		{
			if (distance >= 324 || !GRAY_Features.Enabled(GRAY_Features.VEHICLE_INTERCOM) || !CrewReceiverPresent())
				DropPhoneBox();
			else if (distance <= 225 || m_PhoneBox)
			{
				int source = PhoneIndex();
				if (source != m_iPhoneSource && !m_CrewBorrower.IsValid() && (!m_CrewView || m_CrewView.AtRest()))
				{
					DropPhoneBox();
					m_iPhoneSource = source;
				}
				CheckPhoneBox();
			}
		}
		if (distance >= 324 || (!m_Parked && distance > 225) || !m_bRackCradle || !GRAY_Features.Enabled(GRAY_Features.VEHICLE_RACKS))
		{
			DropCradle();
			interval = 850;
			if (distance > 6400)
				interval = 1700;
		}
		else if (!m_Parked)
		{
			m_Parked = new GRAY_ParkedHandset();
			if (!m_Parked.Fit(mount, !ReceiverPresent() || !m_RackBorrowers.IsEmpty()))
				DropCradle();
		}
		else if (!ReceiverPresent() || m_Parked.SourceChanged(mount))
		{
			m_Parked.ClearPhone();
			if (ReceiverPresent() && !RackInUse())
				RackPhoneChanged();
		}
		else if (m_Parked.Receiver() || RackInUse())
			m_Parked.CheckPower();
		else
			RackPhoneChanged();
		if (m_Parked)
			m_Parked.RefreshSpares(mount);
		GetGame().GetCallqueue().CallLater(CheckCradle, interval);
	}

	//------------------------------------------------------------------------------------------------
	bool ReceiverPresent()
	{
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(GetOwner());
		return GRAY_VehicleComms.Cast(this).RackHandset && (!ports || !ports.Shared() || ports.PhonePort() >= 0);
	}

	bool RackInUse()
	{
		return !m_RackBorrowers.IsEmpty();
	}

	protected void RackPhoneChanged()
	{
		if (m_Parked && ReceiverPresent() && m_RackBorrowers.IsEmpty() && !m_Parked.Receiver() && !m_Parked.Fit(GetOwner(), false))
			DropCradle();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(CheckCradle);
		GetGame().GetCallqueue().Remove(UpdateSocket);
		RestKits(false);
		DropCradle();
		DropPhoneBox();
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	bool Holding(IEntity body, bool rack)
	{
		RplId id = GRAY_SpeakerReceiver.DeviceId(body);
		if (!id.IsValid())
			return false;
		if (rack)
			return m_RackBorrowers.Contains(id);
		return m_CrewBorrower == id || m_SeatPhones.Contains(id);
	}

	//------------------------------------------------------------------------------------------------
	bool Occupied(bool rack)
	{
		RplId id = m_CrewBorrower;
		if (rack)
		{
			if (!ExclusiveRackHandset || m_RackBorrowers.IsEmpty())
				return false;
			id = m_RackBorrowers[0];
		}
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
		if (!Replication.IsServer() || !body || Occupied(rack) || (rack && !ReceiverPresent()) || (!rack && !CrewReceiverPresent()))
			return false;
		RplId id = GRAY_SpeakerReceiver.DeviceId(body);
		if (!id.IsValid())
			return false;
		if (rack)
		{
			if (m_RackBorrowers.Contains(id))
				return false;
			if (ExclusiveRackHandset)
				m_RackBorrowers.Clear();
			m_RackBorrowers.Insert(id);
			RackPhoneChanged();
		}
		else
		{
			m_CrewBorrower = id;
			CrewPhoneChanged();
		}
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void HangUp(RplId wearer, bool rack)
	{
		if (!Replication.IsServer() || !wearer.IsValid())
			return;
		if (rack && m_RackBorrowers.Contains(wearer))
		{
			m_RackBorrowers.RemoveItem(wearer);
			RackPhoneChanged();
		}
		else if (!rack && m_SeatPhones.Contains(wearer))
			m_SeatPhones[m_SeatPhones.Find(wearer)] = RplId.Invalid();
		else if (!rack && m_CrewBorrower == wearer)
		{
			m_CrewBorrower = RplId.Invalid();
			CrewPhoneChanged();
		}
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
	//! Allow time for the owner's lowered stance to reach the server.
	protected bool GRAY_PhoneHandFree(ChimeraCharacter wearer)
	{
		CharacterControllerComponent hands = wearer.GetCharacterController();
		bool lowering = m_fGRAYHandFreeBy > wearer.GetWorld().GetWorldTime();
		if (!hands.IsWeaponRaised() && !hands.IsWeaponADS())
			m_fGRAYHandFreeBy = 0;
		return GRAY_HandsetRack.CanCarry(hands, lowering);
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

	bool GRAY_SharedRackPhone()
	{
		return GRAY_HasRackHandset() && m_GRAYStation && m_GRAYStation.Cabin && !m_GRAYStation.Cabin.ExclusiveRackHandset;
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
		SCR_PlayerController.Cast(this).GRAY_ClearSpeakerPTT();
		m_GRAYPhoneWearer = RplId.Invalid();
		m_fGRAYHandsetContact = 0;
		m_fGRAYHandFreeBy = 0;
		m_iGRAYHand = GRAY_ECabinPhone.NONE;
		GRAY_RefreshPlug(m_GRAYRack);
		GRAY_RefreshPlug(m_GRAYAuxRack);
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_BorrowPhone(IEntity body, GRAY_VehicleStation station, bool rack, int localPort = -1)
	{
		if (!Replication.IsServer() || !station || !station.GetOwner() || m_iGRAYHand || !body || body != GetControlledEntity())
			return false;
		GRAY_VehicleComms hardware = GRAY_VehicleComms.Cast(station.GetOwner().FindComponent(GRAY_VehicleComms));
		if (!hardware || (rack && !hardware.ReceiverPresent()) || !GRAY_HandsetRack.CanTake(body))
			return false;
		if (!rack && localPort >= 0)
		{
			if (!hardware.BorrowLocal(body, localPort))
				return false;
		}
		else if (!hardware.Borrow(body, rack))
			return false;
		m_GRAYPhoneWearer = GRAY_SpeakerReceiver.DeviceId(body);
		m_fGRAYHandFreeBy = body.GetWorld().GetWorldTime() + 1400;
		m_iGRAYHand = GRAY_ECabinPhone.INTERCOM;
		if (rack)
			m_iGRAYHand = GRAY_ECabinPhone.RACK;
		else if (!m_GRAYOutside && m_GRAYHeadset && station.CrewBox == GRAY_ECrewModel.C2298
			&& (!hardware.HasPhoneBox() || hardware.PhoneAt(m_GRAYSeat) || localPort >= 0))
		{
			// JACK identifies the wearable side. Reserve the other one
			// for the phone. A free J802 keys both crew and radio.
			SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
			if (mic && !mic.GRAY_PluggedInto(m_GRAYHeadset))
			{
				int free = 1;
				if (hardware.PhoneAt(m_GRAYSeat))
					free = hardware.FreeJack();
				else if (localPort >= 0)
					free = localPort == GRAY_AudioStorage.Find(hardware.GetOwner()).Port(m_GRAYSeat, 0);
				GRAY_CrewBox.SetJack(body, free);
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Moving a plug never creates another receiver or transfers its lease.
	//! Each request names a destination, so replaying a click cannot reverse it.
	protected int GRAY_MovePhone(IEntity body, SCR_VoNComponent mic, BaseRadioComponent radio, int action)
	{
		if (!radio || radio != m_GRAYHeadset || !m_iGRAYHand || !mic)
			return -1;
		SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
		GRAY_VehicleEndpoint panel = wearer.GRAY_CurrentBox(body, GRAY_ECrewControl.JACK, 0, true);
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
			if (hardware.HasPhoneBox() && GRAY_AudioStorage.Find(hardware.GetOwner()))
			{
				if (!hardware.ShiftHandset(body, m_GRAYSeat, next))
					return -1;
				if (hardware.PhoneAt(m_GRAYSeat) || hardware.LocalPort(body) >= 0)
					panel.SetCrewSettings(GRAY_CrewBox.Set(panel.CrewSettings(), GRAY_ECrewControl.JACK, next));
			}
			else if (hardware.HasPhoneBox())
			{
				GRAY_VehicleEndpoint home;
				if (hardware.FreeJack() == next || !hardware.CanReachPhone(body, m_GRAYSeat) || !hardware.PhoneJackFree(home))
					return -1;
				if (home)
					home.SetCrewSettings(GRAY_CrewBox.Set(home.CrewSettings(), GRAY_ECrewControl.JACK, next));
				hardware.MoveInstalledPhone(next);
			}
			else
			{
				if (mic.GRAY_PluggedInto(radio) || GRAY_CrewBox.Value(panel.CrewSettings(), GRAY_ECrewControl.JACK) == next)
					return -1;
				panel.SetCrewSettings(GRAY_CrewBox.Set(panel.CrewSettings(), GRAY_ECrewControl.JACK, next));
			}
		}
		else
		{
			if (mic.GRAY_PluggedInto(radio) || m_GRAYStation.CrewBox != GRAY_ECrewModel.FFCS || !hardware.ReceiverPresent() || !hardware.LSHandset || !m_GRAYRack)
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

	void GRAY_UseCabinPhone(GRAY_VehicleStation station, bool rack, int localPort = -1)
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
			if (!rack && (!m_GRAYHeadset || !station.AllowsIntercom() || (cargo && !station.PassengerIntercom)
				|| (localPort < 0 && station.Cabin && station.Cabin.HasPhoneBox() && !station.Cabin.CanReachPhone(body, m_GRAYSeat))))
				return;
			if (!GRAY_AudioLead.Wearer(body) || !GRAY_BorrowPhone(body, station, rack, localPort))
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

	[Attribute("-1", UIWidgets.EditBox, "Local crew jack, 0 RAD or 1 INT. Negative uses the shared handset.")]
	protected int m_iLocalJack;

	protected string ReceiverContext()
	{
		if (GetContextIndex("gray_handset_right") >= 0)
			return "gray_handset_right";
		return "gray_handset_left";
	}

	protected int LocalSocket(IEntity user)
	{
		if (m_iLocalJack < 0 || !m_Equipment)
			return -1;
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(m_Equipment.GetOwner());
		if (!ports)
			return -1;
		return ports.Port(GRAY_AudioChoice.Seat(user), m_iLocalJack);
	}

	[Attribute("0", UIWidgets.CheckBox, "Route the rack handset through the nearest open bay")]
	protected bool m_bThroughBay;
	protected GRAY_VehicleComms m_Equipment;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Equipment = GRAY_VehicleComms.Cast(pOwnerEntity.FindComponent(GRAY_VehicleComms));
	}

	//------------------------------------------------------------------------------------------------
	protected override UserActionContext NearestPoint(IEntity user)
	{
		if (!m_bRack && m_Equipment && m_Equipment.ExteriorBox())
			return GetActionsManager().GetContext(m_Equipment.ExteriorPhone);
		if (!m_bThroughBay)
			return super.NearestPoint(user);
		if (!user || !m_Equipment)
			return null;
		string tether;
		if (m_Equipment.Holding(user, m_bRack))
		{
			SCR_VoNComponent mic = GRAY_AudioLead.Wearer(user);
			if (!mic)
				return null;
			BaseRadioComponent radio = mic.GRAY_ResolveVehicleRadio(m_bRack, user);
			if (!radio)
				return null;
			GRAY_VehicleEndpoint port = GRAY_VehicleEndpoint.From(radio.GetTransceiver(0));
			if (!port || port.Outlet().IsEmpty())
				return null;
			tether = port.Outlet();
		}
		UserActionContext point = GRAY_CabinRoute.Nearby(GetOwner(), SCR_ChimeraCharacter.Cast(user), GetActionsManager(), tether);
		if (!point || user != SCR_PlayerController.GetLocalControlledEntity())
			return point;
		GRAY_CabinRoute route = GRAY_CabinRoute.Find(GetOwner(), point.GetContextName());
		if (!route || route.OverheadReach <= 0)
			return point;

		// The roof ring is only a discovery volume. Aim at the actual phone.
		vector camera[4];
		user.GetWorld().GetCurrentCamera(camera);
		vector delta = point.GetOrigin() - camera[3];
		float depth = vector.Dot(delta, camera[2]);
		if (depth <= 0 || (delta - camera[2] * depth).LengthSq() > 0.12 * 0.12)
			return null;
		return point;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		bool returning = m_Equipment && m_Equipment.Holding(SCR_PlayerController.GetLocalControlledEntity(), m_bRack);
		outName = "#VVS-TakeCrewPhone";
		if (m_iLocalJack >= 0)
		{
			outName = "Grab handset (RAD)";
			if (m_iLocalJack == 1)
				outName = "Grab handset (INT)";
		}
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
		if (!seat || seat.GetOccupant() != user || (m_bRack && GetContextIndex(GRAY_CrewMount.SeatContext(seat)) < 0))
			return false;
		IEntity mount = seat.GetVehicle();
		if (!mount || (GetOwner() != mount && GetOwner() != seat.GetOwner()))
			return false;
		if (!m_Station || m_Station.GetOwner() != mount)
		{
			m_Station = GRAY_VehicleStation.Resolve(mount);
			m_Equipment = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		}
		if (m_iLocalJack >= 0)
		{
			if (!m_Equipment || GetContextIndex("gray_audio_" + seat.GetCompartmentName()) < 0)
				return false;
			int port = LocalSocket(user);
			if (port < 0)
				return false;
			if (m_Equipment.Holding(user, false))
				return m_Equipment.LocalPort(user) == port;
			return GRAY_AudioStorage.Phone(GRAY_AudioStorage.Find(mount).Get(port));
		}
		return m_bRack || (m_Equipment && m_Equipment.CanReachPhone(user, seat));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || (m_bSeatJack && !AtSeatJack(user)))
			return false;
		if (!m_Station || !m_Equipment || (m_bRack && !m_Equipment.ReceiverPresent()) || GRAY_SpectatorVoice.Active(user))
			return false;
		if (user == SCR_PlayerController.GetLocalControlledEntity() && (GRAY_FixedPanel.WheelOpen() || GRAY_FixedPanel.OnCrewDial(m_Station.GetOwner())
			|| (GRAY_ASIPView.Viewing(user) && (!m_bRack || !GRAY_ASIPView.AtHandset(GetOwner())))))
			return false;
		if (!m_bRack && m_iLocalJack < 0 && m_Equipment.HasPhoneBox())
		{
			string context = ReceiverContext();
			if (!m_Equipment.HasReceiverAt(context) || !m_Equipment.AimingAtPhone(user, context))
				return false;
			if (!m_bCabin && !m_Equipment.ExteriorBox())
				return false;
		}
		bool returning = m_Equipment.Holding(user, m_bRack);
		if (m_Equipment.Holding(user, !m_bRack))
			return false;
		if (!m_bCabin)
		{
			if (!m_bRack && GRAY_LavPanel.DoorPhone(GetOwner(), m_Equipment.ExteriorPhone) && (m_Equipment.ExteriorBox() || GetContextIndex(GRAY_LavPanel.CONTEXT) >= 0))
				return GRAY_LavPanel.Reach(GetOwner(), user);
			if (m_bThroughBay && m_bRack)
				return !CompartmentAccessComponent.GetVehicleIn(user) && m_Station.AllowsExternalRack() && !UsingHeadset(user) && NearestPoint(user) != null;
			if (m_Equipment.ExteriorPhone.IsEmpty() || (!m_Equipment.ExteriorBox() && GetContextIndex(m_Equipment.ExteriorPhone) < 0))
				return false;
			return super.CanBeShownScript(user);
		}
		if (!m_bSeatJack && user == SCR_PlayerController.GetLocalControlledEntity() && GRAY_FixedPanel.AtSocket(m_Station.GetOwner()))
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
		if (m_iLocalJack < 0 && m_Equipment.Occupied(m_bRack))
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
		if (!m_bRack && m_iLocalJack < 0 && m_Equipment.HasPhoneBox() && !m_Equipment.SelectReceiver(ReceiverContext()))
			return;
		if (!m_bCabin)
		{
			super.PerformAction(pOwnerEntity, user);
			return;
		}
		PlayerManager players = GetGame().GetPlayerManager();
		SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(players.GetPlayerIdFromControlledEntity(user)));
		if (pc && pc.GetControlledEntity() == user)
			pc.GRAY_UseCabinPhone(m_Station, m_bRack, LocalSocket(user));
	}

	bool TargetingRoof(IEntity user)
	{
		UserActionContext point = NearestPoint(user);
		return point && point.GetContextName() == "gray_rack_phone" && CanBePerformedScript(user);
	}
}

// The turret has a separate actions manager. Its broad entry context wins
// even when the reticle is on the exposed H-250 below the ring.
modded class SCR_TurretGetInUserAction
{
	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user))
			return false;
		if (!user || user != SCR_PlayerController.GetLocalControlledEntity() || !GetOwner())
			return true;
		IEntity car = GetOwner().GetRootParent();
		if (!car || !GRAY_CabinRoute.Find(car, "gray_rack_phone"))
			return true;
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(car.FindComponent(ActionsManagerComponent));
		if (!manager)
			return true;
		UserActionContext phone = manager.GetContext("gray_roof_reach");
		if (!phone)
			return true;
		array<BaseUserAction> actions = {};
		phone.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			GRAY_CabinHandsetAction grab = GRAY_CabinHandsetAction.Cast(action);
			if (grab && grab.TargetingRoof(user))
				return false;
		}
		return true;
	}
}

class GRAY_HandsetItemClass : ScriptComponentClass {}
class GRAY_HandsetItem : ScriptComponent {}

// Inventory owns the real device. The lead renderer owns its moving model.
class GRAY_AudioSlot : SCR_EquipmentStorageSlot
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Factory equipment", "et")]
	ResourceName Stock;
}

class GRAY_AudioStorageClass : SCR_EquipmentStorageComponentClass {}

class GRAY_AudioStorage : SCR_EquipmentStorageComponent
{
	[Attribute("", UIWidgets.EditBox, "Individual crew stations in slot order. Empty for shared rack sockets.")]
	ref array<string> Stations;

	// The stored item sits at the vehicle origin. Only the fitted view
	// should render until inventory hands the device to another slot.
	protected override void OnAddedToSlot(IEntity item, int slotID)
	{
		super.OnAddedToSlot(item, slotID);
		InventoryItemComponent device = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (device)
			device.HideOwner();
		GRAY_VehicleComms cabin = GRAY_VehicleComms.Cast(GetOwner().FindComponent(GRAY_VehicleComms));
		if (cabin)
			cabin.SocketChanged(slotID, false);
		if (Shared() && Replication.IsServer())
		{
			bool phone = Phone(item);
			if (cabin && cabin.RackPort(phone) < 0)
				cabin.RackDevice(phone, slotID);
		}
	}

	override void OnRemovedFromSlot(IEntity item, int slotID)
	{
		super.OnRemovedFromSlot(item, slotID);
		InventoryItemComponent device = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (device)
			device.ShowOwner();
		GRAY_VehicleComms cabin = GRAY_VehicleComms.Cast(GetOwner().FindComponent(GRAY_VehicleComms));
		if (cabin)
			cabin.SocketChanged(slotID, true);
		if (Shared() && Replication.IsServer())
		{
			bool phone = Phone(item);
			if (cabin && cabin.RackPort(phone) == slotID)
				cabin.RackDevice(phone, FindDevice(phone, slotID));
		}
	}

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer())
			GetGame().GetCallqueue().Call(Provision);
	}

	protected void Provision()
	{
		if (!GetOwner() || GetOwner().IsDeleted())
			return;
		InventoryStorageManagerComponent manager = InventoryStorageManagerComponent.Cast(GetOwner().FindComponent(InventoryStorageManagerComponent));
		if (!manager)
			return;
		for (int i; i < GetSlotsCount(); i++)
		{
			GRAY_AudioSlot port = GRAY_AudioSlot.Cast(GetSlot(i));
			if (port && !port.Stock.IsEmpty() && !Get(i))
				manager.TrySpawnPrefabToStorage(port.Stock, this, i);
		}
	}

	static GRAY_AudioStorage Find(IEntity vehicle)
	{
		if (!vehicle)
			return null;
		return GRAY_AudioStorage.Cast(vehicle.FindComponent(GRAY_AudioStorage));
	}

	IEntity Installed(int port)
	{
		IEntity stored = Get(port);
		if (stored || Shared())
			return stored;
		GRAY_VehicleComms cabin = GRAY_VehicleComms.Cast(GetOwner().FindComponent(GRAY_VehicleComms));
		if (cabin)
			return cabin.WornSet(port);
		return null;
	}

	bool Shared()
	{
		return !Stations || Stations.IsEmpty();
	}

	int Port(BaseCompartmentSlot seat, int jack)
	{
		if (!seat)
			return -1;
		if (Shared())
			return jack;
		int index = Stations.Find(seat.GetCompartmentName());
		if (index < 0 || jack < 0 || jack > 1)
			return -1;
		// Socket banks use the same station order. J802 first, then J803.
		index += jack * Stations.Count();
		if (index >= GetSlotsCount())
			return -1;
		return index;
	}

	int DeviceAt(BaseCompartmentSlot seat, bool handset)
	{
		for (int jack; jack < 2; jack++)
		{
			int index = Port(seat, jack);
			if (index < 0)
				continue;
			IEntity item = Installed(index);
			if (item && Phone(item) == handset)
				return index;
		}
		return -1;
	}

	// Both banks have the same station order. Resolve the seat once, but
	// always read both live slots and their replicated worn replacements.
	bool StationDevices(BaseCompartmentSlot seat, out IEntity first, out IEntity second)
	{
		if (Shared())
			return false;
		int port = Port(seat, 1);
		if (port < 0)
			return false;
		first = Installed(port - Stations.Count());
		second = Installed(port);
		return true;
	}

	static bool Phone(IEntity item)
	{
		return item && item.FindComponent(GRAY_HandsetItem);
	}

	static int Style(IEntity item)
	{
		if (!item)
			return 0;
		GRAY_HeadsetItem kit = GRAY_HeadsetItem.Cast(item.FindComponent(GRAY_HeadsetItem));
		if (kit)
			return kit.Style;
		return 0;
	}

	static const int UPPER = 0;
	static const int LOWER = 1;
	static const int SPEAKER = 2;

	static bool JackPose(IEntity owner, int index, out vector pose[4])
	{
		if (index == SPEAKER)
			return GRAY_LeadOutlet.Bone(owner, "i_headset", pose);
		if (index == UPPER)
			return GRAY_HandsetRack.UpperJack(owner, pose);
		return GRAY_LeadOutlet.Bone(owner, "i_audio", pose);
	}

	// A physical handset can be removed without issuing a VoN receiver.
	// Use the operator's body for reach, never the inspection camera.
	bool CanHandlePhone(IEntity body)
	{
		IEntity car = GetOwner();
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(body);
		if (!car || !Shared() || !actor || !GRAY_RadioSpeaker.Alive(body) || actor.GetCharacterController().IsUnconscious() || GRAY_SpectatorVoice.Active(body))
			return false;
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(car);
		if (!station || station.Wrecked() || !station.Cabin || !station.Cabin.RackHandset || !station.AllowsRack())
			return false;
		if (CompartmentAccessComponent.GetVehicleIn(body))
		{
			bool cargo;
			return GRAY_VehicleStation.Find(body, cargo) == station && station.SeatRack(body, cargo) && station.CanReachRackPhone(GRAY_AudioChoice.Seat(body));
		}
		if (!station.AllowsExternalRack())
			return false;
		ActionsManagerComponent manager = ActionsManagerComponent.Cast(car.FindComponent(ActionsManagerComponent));
		return GRAY_CabinRoute.Nearby(car, actor, manager) != null;
	}

	protected int FindDevice(bool phone, int skip = -1)
	{
		if (Shared() && skip < 0)
		{
			GRAY_VehicleComms cabin = GRAY_VehicleComms.Cast(GetOwner().FindComponent(GRAY_VehicleComms));
			if (cabin)
			{
				int active = cabin.RackPort(phone);
				if (active >= 0 && active < GetSlotsCount() && Get(active) && Phone(Get(active)) == phone)
					return active;
			}
		}
		for (int i; i < GetSlotsCount(); i++)
		{
			if (i != skip && Get(i) && Phone(Get(i)) == phone)
				return i;
		}
		return -1;
	}

	int PhonePort() { return FindDevice(true); }
	int KitPort() { return FindDevice(false); }

	override bool OnOverrideCanStoreItem() { return true; }
	override bool OnOverrideCanStoreResource() { return true; }
	override bool OnOverrideCanReplaceItem() { return true; }
	override bool CanReplaceItem(IEntity nextItem, int slotID) { return false; }

	override bool CanStoreResource(ResourceName resourceName, int slotID)
	{
		// Only configured factory stock is spawned. Later attachments always
		// move an existing item through CanStoreItem.
		if (slotID < 0 || slotID >= GetSlotsCount())
			return false;
		GRAY_AudioSlot slot = GRAY_AudioSlot.Cast(GetSlot(slotID));
		return slot && !slot.Stock.IsEmpty() && slot.Stock == resourceName;
	}

	override bool CanStoreItem(IEntity item, int slotID)
	{
		if (!item || slotID < 0 || slotID >= GetSlotsCount() || Get(slotID))
			return false;
		IEntity installed = Installed(slotID);
		if (installed && installed != item)
			return false;
		return Phone(item) || Style(item) != 0;
	}

	protected bool InstalledAtAnotherJack(IEntity item)
	{
		for (int i; i < GetSlotsCount(); i++)
		{
			if (Installed(i) == item)
				return true;
		}
		return false;
	}

	void Choices(IEntity body, int port, out notnull array<IEntity> items)
	{
		if (port < 0 || port >= GetSlotsCount() || Installed(port))
			return;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		if (!inventory)
			return;
		array<IEntity> carried = {};
		inventory.FindItemsWithComponents(carried, {GRAY_HeadsetItem}, EStoragePurpose.PURPOSE_ANY);
		array<IEntity> phones = {};
		inventory.FindItemsWithComponents(phones, {GRAY_HandsetItem}, EStoragePurpose.PURPOSE_ANY);
		carried.InsertAll(phones);
		foreach (IEntity part : carried)
		{
			if (!inventory.Contains(part) || !CanStoreItem(part, port))
				continue;
			// A worn, still-plugged set isn't a spare.
			if (!Shared() && InstalledAtAnotherJack(part))
				continue;
			// Identical spare kits give one action per device type.
			bool listed = false;
			foreach (IEntity other : items)
			{
				if (other.GetPrefabData().GetPrefabName() == part.GetPrefabData().GetPrefabName())
					listed = true;
			}
			if (!listed)
				items.Insert(part);
		}
	}

	bool Transfer(IEntity body, int port, IEntity part, bool remove)
	{
		if (!Replication.IsServer() || !part || port < 0 || port >= GetSlotsCount())
			return false;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		if (!inventory)
			return false;
		BaseInventoryStorageComponent destination = this;
		int slot = port;
		if (remove)
		{
			if (Get(port) != part)
				return false;
			destination = inventory.FindStorageForItem(part, EStoragePurpose.PURPOSE_DEPOSIT);
			slot = -1;
			if (!destination || destination == this)
				return false;
		}
		else if (!inventory.Contains(part) || !CanStoreItem(part, port) || InstalledAtAnotherJack(part))
			return false;
		return inventory.CanMoveItemToStorage(part, destination, slot) && inventory.TryMoveItemToStorage(part, destination, slot);
	}
}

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
	}

	override void OnRemovedFromSlot(IEntity item, int slotID)
	{
		super.OnRemovedFromSlot(item, slotID);
		InventoryItemComponent device = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (device)
			device.ShowOwner();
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
		return Stations.Find(seat.GetCompartmentName());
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

	int PhonePort()
	{
		for (int i; i < GetSlotsCount(); i++)
		{
			if (Phone(Get(i)))
				return i;
		}
		return -1;
	}

	int KitPort()
	{
		for (int i; i < GetSlotsCount(); i++)
		{
			if (Style(Get(i)))
				return i;
		}
		return -1;
	}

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
		if (Phone(item))
			return Shared() && PhonePort() < 0;
		return Style(item) && (!Shared() || KitPort() < 0);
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
		else if (!inventory.Contains(part) || !CanStoreItem(part, port))
			return false;
		return inventory.CanMoveItemToStorage(part, destination, slot) && inventory.TryMoveItemToStorage(part, destination, slot);
	}
}

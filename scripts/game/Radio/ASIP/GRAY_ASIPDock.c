//! Cargo remains native inventory. The receiver is never cloned, placed in
//! a crew member's inventory as a second item, or exchanged for a new one.
class GRAY_ASIPDock : ScriptedInventoryOperationCallback
{
	protected GRAY_VehicleStation m_Station;
	protected GRAY_ASIPConsole m_Case;
	protected InventoryItemComponent m_Item;
	protected BaseInventoryStorageComponent m_Box;
	protected SCR_PlayerController m_User;
	protected bool m_bInstalled;
	protected bool m_bMoving;

	static bool Seat(SCR_PlayerController pc, GRAY_VehicleStation station)
	{
		if (!pc || !station || !station.HasSupply())
			return false;
		IEntity body = pc.GetControlledEntity();
		bool cargo;
		return body && GRAY_VehicleStation.Find(body, cargo) == station && station.SeatRack(body, cargo);
	}

	bool Install(GRAY_ASIPConsole radio, SCR_PlayerController pc, GRAY_VehicleStation station)
	{
		if (!radio || !radio.Dial() || radio.Mounted() || !radio.Machine() || !Seat(pc, station) || !station.AcceptsPack(radio.Kind()))
			return false;

		IEntity body = pc.GetControlledEntity();
		InventoryStorageManagerComponent mgr = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		if (!mgr || !mgr.Contains(radio.GetOwner()))
			return false;
		// A rack cannot silently give an enemy manpack access to a different net.
		SCR_Faction faction = station.RackFaction(body);
		if (!faction || faction.GetFactionRadioEncryptionKey() != radio.Dial().GetRadio().GetEncryptionKey())
			return false;

		m_Box = station.ASIPStorage();
		m_Item = InventoryItemComponent.Cast(radio.GetOwner().FindComponent(InventoryItemComponent));
		if (!m_Box || !m_Item || !mgr.CanMoveItemToStorage(radio.GetOwner(), m_Box) || !station.ASIPReserve(this))
			return false;

		m_Case = radio;
		m_User = pc;
		m_Station = station;
		m_bMoving = true;
		if (mgr.TryMoveItemToStorage(radio.GetOwner(), m_Box, -1, this))
			return true;

		Detach();
		return false;
	}

	bool Retrieve(SCR_PlayerController pc)
	{
		if (!m_bInstalled || m_bMoving || !m_Case || !Seat(pc, m_Station) || !Seated())
			return false;
		GRAY_RackUnit unit = m_Station.Unit(m_Station.ASIPSlot());
		if (!unit || unit.ASIPMachine() != m_Case.Machine() || unit.RackPTT.Keyed(GRAY_ASIPMachine.Now()))
			return false;

		InventoryStorageManagerComponent mgr = InventoryStorageManagerComponent.Cast(pc.GetControlledEntity().FindComponent(InventoryStorageManagerComponent));
		if (!mgr)
			return false;
		BaseInventoryStorageComponent bag = mgr.FindStorageForItem(m_Case.GetOwner());
		if (!bag || bag == m_Box || !mgr.CanMoveItemToStorage(m_Case.GetOwner(), bag))
			return false;

		m_bMoving = true;
		if (mgr.TryMoveItemToStorage(m_Case.GetOwner(), bag, -1, this))
			return true;
		m_bMoving = false;
		return false;
	}

	protected bool Seated()
	{
		return m_Station && m_Station.GetOwner() && m_Item && m_Box && m_Item.GetParentSlot() && m_Item.GetParentSlot().GetStorage() == m_Box;
	}

	//------------------------------------------------------------------------------------------------
	//! Native inventory has already authenticated and completed this move. No client can
	//! provide a target vehicle or create a second receiver through this path.
	bool FromCargo(GRAY_ASIPConsole radio, InventoryItemComponent part)
	{
		if (!Replication.IsServer() || !radio || !radio.Machine() || !radio.Dial() || radio.Mounted())
			return false;
		if (!part || part.GetOwner() != radio.GetOwner() || !part.GetParentSlot())
			return false;
		BaseInventoryStorageComponent box = part.GetParentSlot().GetStorage();
		if (!box || !box.GetOwner())
			return false;

		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(box.GetOwner());
		if (!station || !station.AcceptsPack(radio.Kind()) || station.ASIPStorage() != box)
			return false;
		SCR_Faction faction = station.RackFaction(null);
		// Unoccupied vehicles can have no affiliation until the first driver enters.
		// Permit mechanical attachment and keep the portable's network check on every join.
		string network = radio.Dial().GetRadio().GetEncryptionKey();
		if (network.IsEmpty() || (faction && faction.GetFactionRadioEncryptionKey() != network))
			return false;

		if (!station.ASIPReserve(this))
			return false;
		m_Station = station;
		m_Item = part;
		m_Box = box;
		m_Case = radio;
		if (!Seated() || !station.ASIPAttach(this, radio.Machine()))
		{
			Detach();
			return false;
		}
		m_bInstalled = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void ObserveStorage()
	{
		if (!m_bMoving && !Seated())
			Detach();
	}

	protected void Reconcile()
	{
		if (!m_Case || !Seated())
		{
			Detach();
			return;
		}
		if (m_bInstalled)
			return;
		if (!Seat(m_User, m_Station) || !m_Station.ASIPAttach(this, m_Case.Machine()))
		{
			Detach();
			return;
		}
		m_User = null;
		m_bInstalled = true;
	}

	override protected void OnComplete()
	{
		m_bMoving = false;
		Reconcile();
	}

	override protected void OnFailed()
	{
		m_bMoving = false;
		if (!m_bInstalled || !Seated())
			Detach();
	}

	void Detach()
	{
		if (m_Station)
			m_Station.ASIPRelease(this);
		m_Station = null;
		m_bMoving = false;
		m_bInstalled = false;
		if (m_Case)
			m_Case.Undocked(this);
	}
}

modded class GRAY_VehicleComms
{
	[Attribute("0", UIWidgets.CheckBox, "Accept a removable RT-1523 in direct vehicle cargo. Uses the free second position.", category: "Vehicle")]
	bool GRAY_ASIPCargoMount;
}

modded class GRAY_VehicleStation
{
	static const ResourceName ASIP_ENDPOINT = "{54E9EF007E06DE8A}prefabs/Radio_VoiceASIP.et";
	static const ResourceName FALCON_ENDPOINT = "{6B9592AAA4AED1D5}prefabs/Radio_Voice117F.et";
	static const ResourceName RT841_ENDPOINT = "{749BB19F2CA9E387}prefabs/Radio_Voice77.et";

	protected GRAY_ASIPDock m_ASIPDock;

	static bool PackEndpoint(ResourceName prefab)
	{
		return prefab == ASIP_ENDPOINT || prefab == FALCON_ENDPOINT || prefab == RT841_ENDPOINT;
	}

	// The optional cargo mount on an ordinary vehicle remains ASIP-only.
	bool AcceptsPack(GRAY_EPackType kind)
	{
		if (RackRadio == FALCON_ENDPOINT)
			return kind == GRAY_EPackType.RT1796;
		if (RackRadio == RT841_ENDPOINT)
			return kind == GRAY_EPackType.RT841;
		return kind == GRAY_EPackType.ASIP;
	}

	// The endpoint is only a crew connection to the inventory receiver.
	// A vehicle with a different primary can opt into a second position.
	int ASIPSlot()
	{
		if (PackEndpoint(RackRadio))
			return 0;
		return 1;
	}

	BaseInventoryStorageComponent ASIPStorage()
	{
		if (!m_Owner || Wrecked() || !AllowsRack())
			return null;
		if (ASIPSlot() && (!Cabin || !Cabin.GRAY_ASIPCargoMount || !SecondRackRadio.IsEmpty()))
			return null;
		// The equipment jacks are a second storage, never a manpack bay.
		if (m_Owner.FindComponent(GRAY_AudioStorage))
			return BaseInventoryStorageComponent.Cast(m_Owner.FindComponent(SCR_UniversalInventoryStorageComponent));
		return BaseInventoryStorageComponent.Cast(m_Owner.FindComponent(BaseInventoryStorageComponent));
	}

	bool ASIPReserve(GRAY_ASIPDock dock)
	{
		if (!Replication.IsServer() || !dock || m_ASIPDock || !ASIPStorage() || (ASIPSlot() && m_Secondary))
			return false;
		m_ASIPDock = dock;
		return true;
	}

	bool ASIPAttach(GRAY_ASIPDock dock, GRAY_ASIPMachine rt)
	{
		if (!rt || !rt.Portable() || !rt.Portable().Dial() || !AcceptsPack(rt.Portable().Kind()) || !dock || m_ASIPDock != dock || !ASIPStorage())
			return false;
		int slot = ASIPSlot();
		if (slot)
			SecondRackRadio = ASIP_ENDPOINT;
		Unit(slot).AttachManpack(rt);
		return true;
	}

	void ASIPRelease(GRAY_ASIPDock dock)
	{
		if (!dock || m_ASIPDock != dock)
			return;

		m_ASIPDock = null;
		if (!ASIPSlot())
		{
			if (m_Primary && m_Primary.HasManpack())
			{
				m_Primary.Unplug();
				m_Primary = null;
			}
			return;
		}
		if (m_Secondary && m_Secondary.HasManpack())
		{
			m_Secondary.Unplug();
			m_Secondary = null;
			SecondRackRadio = "";
		}
	}
}

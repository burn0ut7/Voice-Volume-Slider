//! Only the server watches the controlled character's inventory. A headset and
//! its PTT are a single kit. No polling and no new replicated inventory graph.
class GRAY_HeadsetPair
{
	protected SCR_VoNComponent m_Mic;
	protected IEntity m_Body;
	protected SCR_PlayerController m_Controller;
	protected SCR_InventoryStorageManagerComponent m_Inventory;
	protected IEntity m_Kit;
	protected ref array<IEntity> m_aChecked = {};
	protected bool m_bKitRequired;
	protected IEntity m_Preferred;
	protected ref array<IEntity> m_aOpen = {};

	//------------------------------------------------------------------------------------------------
	void Bind(SCR_PlayerController pc, SCR_VoNComponent mic)
	{
		if (m_Inventory)
		{
			m_Inventory.m_OnItemAddedInvoker.Remove(KitChanged);
			m_Inventory.m_OnItemRemovedInvoker.Remove(KitChanged);
		}
		GetGame().GetCallqueue().Remove(PairKit);
		m_Controller = null;
		m_Inventory = null;
		m_Kit = null;
		m_bKitRequired = false;
		m_Preferred = null;
		m_aOpen.Clear();
		m_aChecked.Clear();

		m_Mic = mic;
		m_Body = null;
		if (mic)
			m_Body = mic.GRAY_Wearer();
		if (!pc || !m_Body || !Replication.IsServer())
			return;
		m_Inventory = SCR_InventoryStorageManagerComponent.Cast(m_Body.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!m_Inventory)
			return;
		m_Controller = pc;
		m_Inventory.m_OnItemAddedInvoker.Insert(KitChanged);
		m_Inventory.m_OnItemRemovedInvoker.Insert(KitChanged);
		RecheckKit();
	}

	//------------------------------------------------------------------------------------------------
	protected void KitChanged(IEntity item, BaseInventoryStorageComponent storage)
	{
		if (!item)
			return;
		if (item.FindComponent(BaseInventoryStorageComponent) && !item.FindComponent(SCR_RadioComponent) && WornStorage(item))
			m_aChecked.Clear();
		if (item == m_Kit || item == m_Preferred
			|| item.FindComponent(GRAY_HeadsetItem) || item.FindComponent(SCR_RadioComponent)
			|| item.FindComponent(BaseInventoryStorageComponent) || GRAY_HeadsetItem.Integrated(item))
			RecheckKit();
	}

	//------------------------------------------------------------------------------------------------
	//! Coalesce transfers. A move between pockets removes the old slot first.
	void RecheckKit()
	{
		if (!m_Controller)
			return;
		GetGame().GetCallqueue().Remove(PairKit);
		GetGame().GetCallqueue().CallLater(PairKit, 60);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity EquippedCrew()
	{
		SCR_CharacterInventoryStorageComponent suit = SCR_CharacterInventoryStorageComponent.Cast(m_Body.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!suit)
			return null;
		InventoryItemComponent helmet = suit.GetItemFromLoadoutSlot(new LoadoutHeadCoverArea());
		if (helmet && GRAY_HeadsetItem.Integrated(helmet.GetOwner()))
			return helmet.GetOwner();
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasKit(IEntity item)
	{
		if (!item || !m_Inventory)
			return false;
		return item == EquippedCrew() || item == WornKit();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity WornKit()
	{
		SCR_CharacterInventoryStorageComponent suit = SCR_CharacterInventoryStorageComponent.Cast(m_Body.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!suit)
			return null;
		return suit.GetClothFromArea(GRAY_HeadsetArea);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SelectKit(int style)
	{
		if (!m_Inventory)
			return null;
		IEntity helmet = EquippedCrew();
		if (helmet && style != GRAY_EHeadset.FIELD)
			return helmet;
		IEntity item = WornKit();
		if (!item)
			return null;
		GRAY_HeadsetItem kit = GRAY_HeadsetItem.Cast(item.FindComponent(GRAY_HeadsetItem));
		if (kit && (!style || style == kit.Style))
			return item;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// A replicated lead or another station's headset is not personal equipment.
	int CarriedFit()
	{
		if (!m_Inventory || !m_Body)
			return 0;
		if (SelectKit(0))
			return DefaultFit();
		array<IEntity> kits = {};
		m_Inventory.FindItemsWithComponents(kits, {GRAY_HeadsetItem}, EStoragePurpose.PURPOSE_ANY);
		foreach (IEntity kit : kits)
		{
			if (kit && m_Inventory.Contains(kit) && GRAY_AudioStorage.Style(kit))
				return GRAY_AudioStorage.Style(kit);
		}
		return 0;
	}

	int DefaultFit()
	{
		IEntity item = SelectKit(0);
		if (!item)
			return GRAY_EHeadset.FIELD;
		GRAY_HeadsetItem kit = GRAY_HeadsetItem.Cast(item.FindComponent(GRAY_HeadsetItem));
		if (kit)
			return kit.Style;
		return GRAY_EHeadset.CREW;
	}

	//------------------------------------------------------------------------------------------------
	protected void Collect(array<SCR_GadgetComponent> devices, array<IEntity> radios)
	{
		if (!devices)
			return;
		foreach (SCR_GadgetComponent gadget : devices)
		{
			SCR_RadioComponent portable = SCR_RadioComponent.Cast(gadget);
			if (!portable)
				continue;
			IEntity item = portable.GetOwner();
			if (!item || m_aOpen.Contains(item) || !m_Inventory.Contains(item) || radios.Contains(item))
				continue;
			BaseRadioComponent radio = portable.GetRadioComponent();
			if (!GRAY_AudioLead.Eligible(m_Body, radio) || GRAY_SpeakerReceiver.DeviceId(item) == RplId.Invalid())
				continue;
			radios.Insert(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Unplug only this input. The other receiver and the wearer's PTT survive.
	//! Reordering gear in a vest does not reinsert a deliberately removed plug.
	void ManualPlug(IEntity device, int fit)
	{
		if (!m_Inventory || !Replication.IsServer() || !device || !device.FindComponent(SCR_RadioComponent))
			return;
		if (!fit)
		{
			if (!m_aOpen.Contains(device))
				m_aOpen.Insert(device);
			if (device == m_Preferred)
				m_Preferred = null;
		}
		else
		{
			m_aOpen.RemoveItem(device);
			m_Preferred = device;
			m_Kit = SelectKit(fit & GRAY_AudioLead.STYLE);
			m_bKitRequired = m_Kit != null;
		}
		RecheckKit();
	}

	//------------------------------------------------------------------------------------------------
	//! Follow equipped attachments to the character. A vest inside a bag is cargo.
	protected bool WornStorage(IEntity owner)
	{
		while (owner && owner != m_Body)
		{
			InventoryItemComponent item = InventoryItemComponent.Cast(owner.FindComponent(InventoryItemComponent));
			if (!item)
				return false;
			InventoryStorageSlot slot = item.GetParentSlot();
			if (!slot || !slot.GetStorage())
				return false;
			owner = slot.GetStorage().GetOwner();
			if (owner == m_Body)
				return LoadoutSlotInfo.Cast(slot) != null;
			if (!EquipmentStorageSlot.Cast(slot) && !LoadoutSlotInfo.Cast(slot))
				return false;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Only authored RADIO slots qualify. Leave occupancy, capacity and fit to the mod.
	protected bool Pocket(IEntity radio)
	{
		InventoryItemComponent item = InventoryItemComponent.Cast(radio.FindComponent(InventoryItemComponent));
		SCR_RadioComponent gadget = SCR_RadioComponent.Cast(radio.FindComponent(SCR_RadioComponent));
		if (!item || !gadget || gadget.GetType() != EGadgetType.RADIO || gadget.GetMode() == EGadgetMode.IN_HAND)
			return false;
		InventoryStorageSlot from = item.GetParentSlot();
		if (!from || from.IsLocked() || EquipmentStorageSlot.Cast(from) || LoadoutSlotInfo.Cast(from))
			return false;

		array<BaseInventoryStorageComponent> storages = {};
		m_Inventory.GetStorages(storages);
		foreach (BaseInventoryStorageComponent storage : storages)
		{
			if (!storage || !EquipmentStorageComponent.Cast(storage) || !WornStorage(storage.GetOwner()))
				continue;
			BaseContainer source = storage.GetComponentSource(storage.GetOwner());
			if (!source)
				continue;
			BaseContainerList slots = source.GetObjectArray("InitialStorageSlots");
			if (!slots)
				continue;
			for (int i; i < storage.GetSlotsCount(); i++)
			{
				EquipmentStorageSlot slot = EquipmentStorageSlot.Cast(storage.GetSlot(i));
				if (!slot || !slot.IsEnabled() || slot.IsLocked() || slot.GetAttachedEntity() || !slot.CanAttachItem(radio))
					continue;
				for (int j; j < slots.Count(); j++)
				{
					BaseContainer spec = slots.Get(j);
					array<string> types = {};
					if (spec.GetName() != slot.GetSourceName() || !spec.Get("AllowedItemTypes", types) || !types.Contains("RADIO"))
						continue;
					if (m_Inventory.CanMoveItemToStorage(radio, storage, slot.GetID()) && m_Inventory.TryMoveItemToStorage(radio, storage, slot.GetID()))
						return true;
				}
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Only one transmitter is ever selected by VoN. A second physical input
	//! represents the other carried receivers, including a radio on the back.
	protected void PairKit()
	{
		if (!Replication.IsServer() || !m_Mic || !m_Body || !m_Controller || m_Controller.GetControlledEntity() != m_Body
			|| !m_Inventory || !GRAY_RadioSpeaker.Alive(m_Body) || GRAY_SpectatorVoice.Active(m_Body))
			return;
		ChimeraCharacter user = ChimeraCharacter.Cast(m_Body);
		if (!user || !user.GetCharacterController() || user.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return;
		for (int i = m_aOpen.Count() - 1; i >= 0; i--)
		{
			IEntity unplugged = m_aOpen[i];
			if (!unplugged || !m_Inventory.Contains(unplugged))
				m_aOpen.RemoveOrdered(i);
		}

		SCR_GadgetManagerComponent bag = SCR_GadgetManagerComponent.GetGadgetManager(m_Body);
		if (!bag)
			return;
		array<IEntity> radios = {};
		Collect(bag.GetGadgetsByType(EGadgetType.RADIO), radios);
		Collect(bag.GetGadgetsByType(EGadgetType.RADIO_BACKPACK), radios);
		// Try once per radio or gear change. Respect subsequent manual moves.
		for (int k = m_aChecked.Count() - 1; k >= 0; k--)
		{
			if (!radios.Contains(m_aChecked[k]))
				m_aChecked.RemoveOrdered(k);
		}
		foreach (IEntity device : radios)
		{
			if (m_aChecked.Contains(device))
				continue;
			m_aChecked.Insert(device);
			if (Pocket(device))
			{
				RecheckKit();
				return;
			}
		}

		m_Controller.GRAY_CheckIntercomKit(m_Mic);
		int fit = m_Mic.GRAY_Headgear();
		bool onSet = m_Mic.GRAY_HasPortable();
		if (m_bKitRequired && !HasKit(m_Kit))
		{
			m_aOpen.Clear();
			m_Kit = null;
			m_bKitRequired = false;
			if (onSet)
			{
				m_Mic.GRAY_DetachAudio();
				fit = 0;
			}
		}
		// A crew station or borrowed rack has priority over personal gear.
		// Auto-return is requested by the station when its tether goes away.
		if (fit && !onSet)
			return;
		if (!m_Kit)
		{
			m_Kit = SelectKit(fit & GRAY_AudioLead.STYLE);
			m_bKitRequired = m_Kit != null;
		}
		if (!m_Kit && !fit)
		{
			m_aOpen.Clear();
			return;
		}

		if (radios.IsEmpty())
		{
			if (fit)
				m_Mic.GRAY_DetachAudio();
			return;
		}
		IEntity current = GRAY_SpeakerReceiver.Resolve(m_Mic.GRAY_AudioPort());
		if (!m_Preferred || !radios.Contains(m_Preferred))
		{
			m_Preferred = current;
			if (!m_Preferred || !radios.Contains(m_Preferred))
				m_Preferred = radios[0];
		}

		if (!fit)
		{
			fit = GRAY_EHeadset.CREW;
			GRAY_HeadsetItem equipment = GRAY_HeadsetItem.Cast(m_Kit.FindComponent(GRAY_HeadsetItem));
			if (equipment)
				fit = equipment.Style;
		}
		BaseRadioComponent primary = BaseRadioComponent.Cast(m_Preferred.FindComponent(BaseRadioComponent));
		m_Mic.GRAY_SetAudioLead(primary, fit);
		radios.RemoveItem(m_Preferred);
		m_Mic.GRAY_SetBranches(radios);
	}
}

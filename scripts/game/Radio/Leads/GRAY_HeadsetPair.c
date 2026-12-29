//! Only the server watches the controlled character's inventory. A headset and
//! its PTT are a single kit. No polling and no new replicated inventory graph.
class GRAY_HeadsetPair
{
	protected SCR_VoNComponent m_Mic;
	protected IEntity m_Body;
	protected SCR_PlayerController m_Controller;
	protected SCR_InventoryStorageManagerComponent m_Inventory;
	protected IEntity m_Kit;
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
		if (item.FindComponent(GRAY_HeadsetItem))
			return m_Inventory.Contains(item);
		return item == EquippedCrew();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SelectKit(int style)
	{
		if (!m_Inventory)
			return null;
		IEntity helmet = EquippedCrew();
		if (helmet && style != GRAY_EHeadset.FIELD)
			return helmet;
		array<IEntity> kits = {};
		m_Inventory.FindItemsWithComponents(kits, {GRAY_HeadsetItem}, EStoragePurpose.PURPOSE_ANY);
		IEntity crew;
		foreach (IEntity item : kits)
		{
			if (!item)
				continue;
			GRAY_HeadsetItem kit = GRAY_HeadsetItem.Cast(item.FindComponent(GRAY_HeadsetItem));
			if (!kit)
				continue;
			if (kit.Style == GRAY_EHeadset.FIELD && style != GRAY_EHeadset.CREW)
				return item;
			if (kit.Style == GRAY_EHeadset.CREW && style != GRAY_EHeadset.FIELD)
				crew = item;
		}
		return crew;
	}

	//------------------------------------------------------------------------------------------------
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

		SCR_GadgetManagerComponent bag = SCR_GadgetManagerComponent.GetGadgetManager(m_Body);
		if (!bag)
			return;
		array<IEntity> radios = {};
		Collect(bag.GetGadgetsByType(EGadgetType.RADIO), radios);
		Collect(bag.GetGadgetsByType(EGadgetType.RADIO_BACKPACK), radios);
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

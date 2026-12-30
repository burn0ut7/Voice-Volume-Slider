[ComponentEditorProps(category: "Voice Slider", description: "Headset kit with an inline push-to-talk switch")]
class GRAY_HeadsetItemClass : ScriptComponentClass
{
}

class GRAY_HeadsetItem : ScriptComponent
{
	[Attribute("1", UIWidgets.ComboBox, "Headset", "", ParamEnumArray.FromEnum(GRAY_EHeadset))]
	int Style;

	//------------------------------------------------------------------------------------------------
	//! The stock vehicle helmets include their own earphones. Match inherited loadouts too.
	static int Integrated(IEntity helmet)
	{
		if (!helmet || !helmet.GetPrefabData())
			return 0;
		ResourceName name = helmet.GetPrefabData().GetPrefabName();
		BaseContainer source = helmet.GetPrefabData().GetPrefab();
		while (source)
		{
			if (name.Contains("{C8EAB0985B66824A}"))
				return 1;
			if (name.Contains("{EB2F05A3751B905A}") || name.Contains("{D6B1ACA46036E9CE}"))
				return 2;
			source = source.GetAncestor();
			if (source)
				name = source.GetResourceName();
		}
		return 0;
	}
}

class GRAY_HeadsetArea : LoadoutAreaType
{
}

//! The ear slot owns personal ear protection even when there is no connected radio.
class GRAY_HeadsetSlot : LoadoutSlotInfo
{
	protected LoadoutSlotInfo m_Hat;
	protected SCR_CharacterCameraHandlerComponent m_Camera;

	//------------------------------------------------------------------------------------------------
	override void OnAttachedEntity(IEntity entity)
	{
		super.OnAttachedEntity(entity);
		if (!GetStorage() || System.IsConsoleApp())
			return;
		IEntity body = GetStorage().GetOwner();
		SCR_CharacterInventoryStorageComponent suit = SCR_CharacterInventoryStorageComponent.Cast(body.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (suit)
			m_Hat = suit.GetSlotFromArea(LoadoutHeadCoverArea);
		if (m_Hat)
		{
			m_Hat.GetAttachedEntityInvoker().Insert(HatChanged);
			m_Hat.GetDetachedEntityInvoker().Insert(HatChanged);
		}
		m_Camera = SCR_CharacterCameraHandlerComponent.Cast(body.FindComponent(SCR_CharacterCameraHandlerComponent));
		if (m_Camera)
			m_Camera.GetThirdPersonSwitchInvoker().Insert(Refresh);
		HatChanged(entity);
	}

	//------------------------------------------------------------------------------------------------
	protected void HatChanged(IEntity entity)
	{
		GetGame().GetCallqueue().Remove(Refresh);
		GetGame().GetCallqueue().Call(Refresh);
	}

	//------------------------------------------------------------------------------------------------
	static void RefreshWearer(IEntity body)
	{
		if (!body)
			return;
		SCR_CharacterInventoryStorageComponent suit = SCR_CharacterInventoryStorageComponent.Cast(body.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!suit)
			return;
		GRAY_HeadsetSlot slot = GRAY_HeadsetSlot.Cast(suit.GetSlotFromArea(GRAY_HeadsetArea));
		if (slot)
			slot.HatChanged(null);
	}

	//------------------------------------------------------------------------------------------------
	protected void Refresh()
	{
		IEntity kit = GetAttachedEntity();
		if (!kit || !GetStorage())
			return;
		IEntity hat;
		if (m_Hat)
			hat = m_Hat.GetAttachedEntity();
		GRAY_WornHeadset.Band(kit, hat != null);
		bool first = m_Camera && GetStorage().GetOwner() == SCR_PlayerController.GetLocalControlledEntity() && !m_Camera.IsInThirdPerson();
		if (first || GRAY_HeadsetItem.Integrated(hat))
			kit.ClearFlags(EntityFlags.VISIBLE);
		else
			kit.SetFlags(EntityFlags.VISIBLE);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDetachedEntity(IEntity entity)
	{
		GetGame().GetCallqueue().Remove(Refresh);
		if (m_Hat)
		{
			m_Hat.GetAttachedEntityInvoker().Remove(HatChanged);
			m_Hat.GetDetachedEntityInvoker().Remove(HatChanged);
			m_Hat = null;
		}
		if (m_Camera)
		{
			m_Camera.GetThirdPersonSwitchInvoker().Remove(Refresh);
			m_Camera = null;
		}
		if (entity && !entity.IsDeleted() && !System.IsConsoleApp())
		{
			GRAY_WornHeadset.Band(entity, false);
			entity.SetFlags(EntityFlags.VISIBLE);
		}
		super.OnDetachedEntity(entity);
	}
}

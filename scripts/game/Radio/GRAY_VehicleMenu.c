// Native VoN normally discovers portable radios through the gadget inventory.
// Vehicle endpoints have no physical item. Only the owning listener registers
// their transceivers with the native menu.
modded class SCR_VoNComponent
{
	[RplProp()]
	protected RplId m_GRAYICNode = RplId.Invalid();
	[RplProp()]
	protected RplId m_GRAYRackNode = RplId.Invalid();
	[RplProp()]
	protected RplId m_GRAYAuxNode = RplId.Invalid();

	protected RplId GRAY_Node(BaseRadioComponent radio)
	{
		if (radio)
		{
			RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
			if (node)
				return node.Id();
		}
		return RplId.Invalid();
	}

	void GRAY_PublishRadios(BaseRadioComponent ic, BaseRadioComponent rack, BaseRadioComponent aux = null)
	{
		if (!Replication.IsServer())
			return;
		RplId first = GRAY_Node(ic);
		RplId second = GRAY_Node(rack);
		RplId third = GRAY_Node(aux);
		if (first == m_GRAYICNode && second == m_GRAYRackNode && third == m_GRAYAuxNode)
			return;
		m_GRAYICNode = first;
		m_GRAYRackNode = second;
		m_GRAYAuxNode = third;
		if (GRAY_NearbyDials)
			GRAY_NearbyDials.SetVehicleRadios(ic, rack, aux);
		Replication.BumpMe();
	}

	BaseRadioComponent GRAY_ResolveVehicleRadio(bool rack, IEntity body, int slot = 0)
	{
		RplId id = m_GRAYICNode;
		if (rack)
			id = m_GRAYRackNode;
		if (rack && slot == 1)
			id = m_GRAYAuxNode;
		if (id == RplId.Invalid())
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (!node || !node.GetEntity())
			return null;
		IEntity device = node.GetEntity();
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.Cast(device.FindComponent(GRAY_VehicleEndpoint));
		if (!endpoint || endpoint.m_bRack != rack)
			return null;
		if (!device.GetParent() && !Replication.IsServer())
			endpoint.AttachTo(body);
		if (device.GetParent() != body)
			return null;
		return BaseRadioComponent.Cast(device.FindComponent(BaseRadioComponent));
	}
}

class GRAY_VehicleChannel : SCR_VONEntryRadio
{
	override bool IsLongRange()
	{
		return false;
	}

	override UIInfo GetUIInfo()
	{
		return null;
	}
}

modded class SCR_VONController
{
	protected BaseRadioComponent m_GRAYMenuIC;
	protected BaseRadioComponent m_GRAYMenuRack;
	protected BaseRadioComponent m_GRAYMenuAux;
	protected int m_GRAYMenuChannels;

	void GRAY_SyncVehicleEntries(SCR_VoNComponent mic, IEntity listener)
	{
		BaseRadioComponent ic, rack, aux;
		if (mic && listener && !mic.GRAY_IsSpectator())
		{
			ic = mic.GRAY_ResolveVehicleRadio(false, listener);
			rack = mic.GRAY_ResolveVehicleRadio(true, listener);
			aux = mic.GRAY_ResolveVehicleRadio(true, listener, 1);
		}
		int count;
		if (ic)
			count++;
		if (rack)
			count += rack.TransceiversCount();
		if (aux)
			count += aux.TransceiversCount();
		if (m_GRAYMenuIC == ic && m_GRAYMenuRack == rack && m_GRAYMenuAux == aux && m_GRAYMenuChannels == count)
			return;

		for (int i = m_aEntries.Count() - 1; i >= 0; i--)
		{
			GRAY_VehicleChannel entry = GRAY_VehicleChannel.Cast(m_aEntries[i]);
			if (!entry)
				continue;
			BaseTransceiver tx = entry.GetTransceiver();
			if (!tx || !tx.GetRadio() || (tx.GetRadio() != ic && tx.GetRadio() != rack && tx.GetRadio() != aux))
				RemoveEntry(entry);
		}
		if (ic && ic != m_GRAYMenuIC)
			GRAY_AddChannels(ic);
		if (rack && rack != m_GRAYMenuRack)
			GRAY_AddChannels(rack);
		if (aux && aux != m_GRAYMenuAux)
			GRAY_AddChannels(aux);
		m_GRAYMenuIC = ic;
		m_GRAYMenuRack = rack;
		m_GRAYMenuAux = aux;
		m_GRAYMenuChannels = count;
	}

	protected void GRAY_AddChannels(BaseRadioComponent radio)
	{
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			GRAY_VehicleChannel entry = new GRAY_VehicleChannel();
			entry.SetRadioEntry(radio.GetTransceiver(i), i + 1, null);
			AddEntry(entry);
		}
	}
}

[BaseContainerProps()]
modded class SCR_VONMenu
{
	protected bool m_GRAYBuildingVehicleMenu;

	override protected void OnInputOpenMenu(SCR_RadialMenuController controller, bool hasControl)
	{
		m_GRAYBuildingVehicleMenu = false;
		super.OnInputOpenMenu(controller, hasControl);
		m_GRAYBuildingVehicleMenu = false;
	}

	override void AddRadialEntry(notnull SCR_VONEntry entry, SCR_SelectionMenuCategoryEntry category = null)
	{
		if (GRAY_VehicleChannel.Cast(entry))
			m_GRAYBuildingVehicleMenu = true;
		// The base menu appends a disabled plain SCR_VONEntry to pad odd counts.
		if (m_GRAYBuildingVehicleMenu && !category && entry.Type() == SCR_VONEntry && m_RadialMenu.GetEntryCount() == m_VONController.GetVONEntryCount())
			return;
		super.AddRadialEntry(entry, category);
	}

	override protected void OnEntrySelected(SCR_SelectionMenu menu, SCR_SelectionMenuEntry entry, int id)
	{
		GRAY_VehicleChannel channel = GRAY_VehicleChannel.Cast(entry);
		if (!channel)
		{
			super.OnEntrySelected(menu, entry, id);
			return;
		}
		// Stock selection dereferences an inventory gadget for a 3D preview.
		if (m_SelectedEntry)
			m_SelectedEntry.SetSelected(false);
		m_SelectedEntry = channel;
		channel.SetSelected(true);
		m_Display.SetPreviewItem(null);
		m_Display.MarkSegmentBackground(GetGroupedRadioIndex(channel));
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(channel.GetTransceiver());
		if (endpoint && endpoint.m_bRack)
			m_Display.UpdateFrequencyList(channel);
		else
			m_Display.SetFrequenciesVisible(false);
		m_LastSelectedEntry = null;
		m_RadialMenu.UpdateEntries();
	}
}

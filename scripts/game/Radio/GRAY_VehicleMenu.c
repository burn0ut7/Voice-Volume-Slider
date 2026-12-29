// Native VoN normally discovers portable radios through the gadget inventory.
// Vehicle endpoints have no physical item. Only the owning listener registers
// their transceivers with the native menu.
modded class SCR_VoNComponent
{
	[RplProp(onRplName: "GRAY_TerminalsChanged")]
	protected RplId m_GRAYICNode = RplId.Invalid();
	[RplProp(onRplName: "GRAY_TerminalsChanged")]
	protected RplId m_GRAYRackNode = RplId.Invalid();
	[RplProp(onRplName: "GRAY_TerminalsChanged")]
	protected RplId m_GRAYAuxNode = RplId.Invalid();

	//------------------------------------------------------------------------------------------------
	protected void GRAY_TerminalsChanged()
	{
		SCR_VoNComponent.Cast(this).GRAY_LeadsChanged();
	}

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
		GRAY_TerminalsChanged();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	// An empty publication is common on foot. A valid ID still needs
	// resolving even when its attachment has not replicated yet.
	bool GRAY_HasVehicleRadios()
	{
		RplId invalidId = RplId.Invalid();
		return m_GRAYICNode != invalidId || m_GRAYRackNode != invalidId || m_GRAYAuxNode != invalidId;
	}

	//------------------------------------------------------------------------------------------------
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
	protected int m_iPanelShown = -1;
	protected int m_iTuningShown;
	protected bool m_bPowerShown;

	// The stock wheel left-aligns the MHz slot and icon strip. Center
	// both over the Intercom caption when the wheel creates this entry.
	override void SetEntryComponent(SCR_SelectionMenuEntryComponent entryComponent)
	{
		super.SetEntryComponent(entryComponent);
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (!entryComponent || !endpoint || endpoint.m_bRack)
			return;
		Widget root = entryComponent.GetRootWidget();
		if (!root)
			return;
		Widget frequency = root.FindAnyWidget("FrequencyText");
		Widget icons = root.FindAnyWidget("HorizontalLayout");
		if (frequency)
			LayoutSlot.SetHorizontalAlign(frequency, LayoutHorizontalAlign.Center);
		if (icons)
			LayoutSlot.SetHorizontalAlign(icons, LayoutHorizontalAlign.Center);
	}

	//------------------------------------------------------------------------------------------------
	// The native wheel refreshes on local input. A second operator can
	// change the set while this row stays highlighted or the wheel is shut.
	void RefreshControls(bool visible)
	{
		if (!m_RadioTransceiver || !m_RadioTransceiver.GetRadio())
			return;
		bool powered = m_RadioTransceiver.GetRadio().IsPowered();
		int khz = m_RadioTransceiver.GetFrequency();
		if (!visible)
		{
			m_iFrequency = khz;
			if (IsUsable() != powered)
				SetUsable(powered);
			return;
		}
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (endpoint && (m_bPowerShown != powered || khz != m_iTuningShown || m_iPanelShown != endpoint.SpeakerLevel(m_RadioTransceiver)))
			Update();
	}

	//------------------------------------------------------------------------------------------------
	override void AdjustEntry(int modifier)
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (endpoint && !endpoint.m_bRack)
			AdjustEntryModif(modifier);
		else
			super.AdjustEntry(modifier);
	}

	//------------------------------------------------------------------------------------------------
	override void AdjustEntryModif(int modifier)
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (!endpoint || endpoint.m_bRack)
		{
			if (endpoint && m_RadioTransceiver.GetFrequencyResolution() == 1)
				modifier *= 100;
			super.AdjustEntryModif(modifier);
			return;
		}
		if (!modifier || !IsUsable() || !endpoint.Allowed(GetGame().GetPlayerController().GetControlledEntity()))
			return;
		int index = m_iFrequency - GRAY_VehicleEndpoint.BASE;
		if (!GRAY_VehicleEndpoint.IsChannel(m_iFrequency))
			index = m_RadioTransceiver.GetFrequency() - GRAY_VehicleEndpoint.BASE;
		int count = GRAY_VehicleEndpoint.CHANNELS;
		index = (index + (modifier % count) + count) % count;
		m_iFrequency = GRAY_VehicleEndpoint.BASE + index;
		m_sText = GRAY_VehicleEndpoint.ChannelName(m_iFrequency);
		m_RadioTransceiver.SetFrequency(m_iFrequency);
	}

	//------------------------------------------------------------------------------------------------
	override void Update()
	{
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(m_RadioTransceiver);
		if (endpoint)
		{
			// The immediate redraw must not roll a highlighted rack back to
			// the previous tune. A changed shared frequency always takes priority.
			int tuned = m_RadioTransceiver.GetFrequency();
			if (!m_bIsSelected || tuned != m_iTuningShown)
				m_iFrequency = tuned;
			m_iTuningShown = tuned;
			m_bPowerShown = m_RadioTransceiver.GetRadio().IsPowered();
			if (IsUsable() != m_bPowerShown)
				SetUsable(m_bPowerShown);
			if (endpoint.m_bRack)
			{
				string rackName = "Rack " + (endpoint.Slot() + 1).ToString();
				int panel = endpoint.SpeakerLevel(m_RadioTransceiver);
				m_iPanelShown = panel;
				if (panel >= 0)
					rackName += "  SPK " + panel.ToString();
				SetChannelText(rackName);
				SetFrequencyTextOverwrite(GRAY_FrequencyEntry.TunedMHz(m_iFrequency) + " " + LABEL_FREQUENCY_UNITS);
			}
			else
			{
				SetChannelText("Intercom");
				SetFrequencyTextOverwrite(GRAY_VehicleEndpoint.ChannelName(m_iFrequency));
			}
		}
		super.Update();
		if (endpoint && !endpoint.m_bRack)
		{
			SCR_VONEntryComponent row = SCR_VONEntryComponent.Cast(m_EntryComponent);
			if (row && !GRAY_PTTSlot)
				row.SetTransceiverText(string.Empty);
		}
	}

	//------------------------------------------------------------------------------------------------
	override bool IsLongRange()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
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
		if (mic && listener && mic.GRAY_HasVehicleRadios() && !mic.GRAY_IsSpectator())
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
		{
			if (count)
				GRAY_RefreshControls();
			return;
		}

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

	//------------------------------------------------------------------------------------------------
	// Reuse the existing owner check. A closed menu needs only the
	// active channel. No polling of other players or extra RPCs.
	protected void GRAY_RefreshControls()
	{
		if (!m_VONMenu || !m_VONMenu.GetRadialMenu() || !m_VONMenu.GetRadialMenu().IsOpened())
		{
			GRAY_VehicleChannel active = GRAY_VehicleChannel.Cast(GetActiveEntry());
			if (active)
				active.RefreshControls(false);
			return;
		}
		foreach (SCR_VONEntry item : m_aEntries)
		{
			GRAY_VehicleChannel row = GRAY_VehicleChannel.Cast(item);
			if (row)
				row.RefreshControls(true);
		}
	}

	//------------------------------------------------------------------------------------------------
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

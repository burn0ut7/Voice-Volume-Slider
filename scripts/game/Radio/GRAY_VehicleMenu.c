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
	protected int m_iStationShown = -1;
	protected int m_iModelShown = -1;
	protected int m_iPanelShown = -1;
	protected int m_iRouteShown = -1;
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
	//! Read the same personal path bits as the transmitter, including
	//! monitor-only and disconnected jacks. A route is not a key press.
	protected int RouteState(GRAY_VehicleEndpoint endpoint)
	{
		int index = endpoint.DialIndex(m_RadioTransceiver);
		if (endpoint.Connected(index, true))
			return 2;
		if (endpoint.Connected(index))
			return 1;
		return 0;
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
		int settings = -1;
		int model = -1;
		if (endpoint && !endpoint.m_bRack)
			model = GRAY_Controls().Station(settings);
		if (endpoint && (m_bPowerShown != powered || khz != m_iTuningShown || m_iRouteShown != RouteState(endpoint)
			|| m_iStationShown != settings || m_iModelShown != model || m_iPanelShown != endpoint.SpeakerLevel(m_RadioTransceiver)))
			Update();
	}

	//------------------------------------------------------------------------------------------------
	override void AdjustEntry(int modifier)
	{
		GRAY_WheelControls controls = GRAY_Controls();
		if (controls && controls.Intercom())
		{
			if (modifier && IsUsable())
				controls.TurnStation(modifier, false);
			return;
		}
		super.AdjustEntry(modifier);
	}

	//------------------------------------------------------------------------------------------------
	override void AdjustEntryModif(int modifier)
	{
		GRAY_WheelControls controls = GRAY_Controls();
		if (!controls)
			return;
		if (controls.Intercom())
		{
			// The crew carrier identifies the wire. It is never a tunable dial.
			m_iFrequency = m_RadioTransceiver.GetFrequency();
			if (modifier && IsUsable())
				controls.TurnStation(modifier, true);
			return;
		}
		if (!controls.ASIP && m_RadioTransceiver.GetFrequencyResolution() == 1)
			modifier *= 100;
		super.AdjustEntryModif(modifier);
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
			m_iRouteShown = RouteState(endpoint);
			string route;
			if (!m_bPowerShown)
				route = " OFF";
			else if (!m_iRouteShown)
				route = " —";
			else if (m_iRouteShown == 1)
				route = " RX";
			if (endpoint.m_bRack)
			{
				string rackName = "Rack " + (endpoint.Slot() + 1).ToString();
				if (m_RadioTransceiver.GetRadio().TransceiversCount() == 2)
				{
					rackName = "Rack A";
					if (endpoint.DialIndex(m_RadioTransceiver) == 1)
						rackName = "Rack B";
				}
				rackName += route;
				int panel = endpoint.SpeakerLevel(m_RadioTransceiver);
				m_iPanelShown = panel;
				if (panel >= 0)
					rackName += "  SPK " + panel.ToString();
				SetChannelText(rackName);
				SetFrequencyTextOverwrite(GRAY_FrequencyEntry.TunedMHz(m_iFrequency) + " " + LABEL_FREQUENCY_UNITS);
			}
			else
			{
				GRAY_WheelControls controls = GRAY_Controls();
				m_iModelShown = controls.Station(m_iStationShown);
				m_iPanelShown = endpoint.SpeakerLevel(m_RadioTransceiver);
				string caption = "Intercom" + route;
				if (GRAY_CrewBox.LastDetent(m_iModelShown, GRAY_ECrewControl.VOLUME) >= 0)
					caption += "  V" + GRAY_CrewBox.Value(m_iStationShown, GRAY_ECrewControl.VOLUME).ToString();
				SetChannelText(caption);
				SetFrequencyTextOverwrite(controls.StationLabel(m_iModelShown, m_iStationShown));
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
	protected GRAY_VehicleEndpoint m_GRAYMenuBox;
	protected GRAY_VehicleEndpoint m_GRAYMenuSet;
	protected int m_iGRAYSelector = -1;
	protected int m_iGRAYModel;
	protected SCR_VONEntry m_GRAYBeforePhone;
	protected SCR_VONEntry m_GRAYPhoneEntry;
	protected int m_iGRAYPhoneLine = -1;
	protected int m_iGRAYPhonePending = -1;
	protected static const int GRAY_PHONE_RACK = 7;
	protected static const int GRAY_PHONE_PTT = 8;
	protected static const int GRAY_PHONE_INT = 16;
	protected static const int GRAY_PHONE_SPARE = 32;
	protected SCR_VONEntry m_GRAYBeforeWork;
	protected SCR_VONEntry m_GRAYWorkEntry;
	protected float m_fGRAYSelectorRetry;
	protected SCR_VONEntry m_GRAYPendingSelection;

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
				GRAY_FollowCrew(mic, listener);
			GRAY_RefreshControls();
			return;
		}

		if (m_GRAYMenuRack != rack || (m_GRAYMenuIC != ic && m_iGRAYPhoneLine != GRAY_PHONE_RACK))
			GRAY_EndBorrow();
		if (m_GRAYMenuIC != ic || !ic)
			GRAY_EndWork();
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
		m_GRAYMenuBox = null;
		m_GRAYMenuSet = null;
		m_iGRAYSelector = -1;
		if (ic)
			m_GRAYMenuBox = GRAY_VehicleEndpoint.From(ic.GetTransceiver(0));
		if (rack)
			m_GRAYMenuSet = GRAY_VehicleEndpoint.From(rack.GetTransceiver(0));
		if (count)
			GRAY_FollowCrew(mic, listener);
	}

	//------------------------------------------------------------------------------------------------
	//! Lifting the H-250 temporarily selects the physical rack. Do not undo a
	//! deliberate wheel selection, or restore an entry after its radio is gone.
	protected bool GRAY_Restorable(SCR_VONEntry item)
	{
		SCR_VONEntryRadio radio = SCR_VONEntryRadio.Cast(item);
		return radio && radio.GetTransceiver() && radio.GetTransceiver().GetRadio() && m_aEntries.Contains(item) && item.IsUsable();
	}

	protected void GRAY_EndBorrow()
	{
		if (m_GRAYPhoneEntry == GetActiveEntry() && !m_bIsActive
			&& GRAY_Restorable(m_GRAYPhoneEntry) && GRAY_Restorable(m_GRAYBeforePhone))
			SetEntryActive(m_GRAYBeforePhone, true);
		m_GRAYPhoneEntry = null;
		m_GRAYBeforePhone = null;
		m_iGRAYPhoneLine = -1;
		m_iGRAYPhonePending = -1;
		m_fGRAYSelectorRetry = 0;
		m_GRAYPendingSelection = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_EndWork()
	{
		if (m_GRAYWorkEntry == GetActiveEntry() && !m_bIsActive
			&& GRAY_Restorable(m_GRAYWorkEntry) && GRAY_Restorable(m_GRAYBeforeWork))
			SetEntryActive(m_GRAYBeforeWork, true);
		m_GRAYWorkEntry = null;
		m_GRAYBeforeWork = null;
		m_fGRAYSelectorRetry = 0;
		m_GRAYPendingSelection = null;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_VONEntry GRAY_SelectStationDial(BaseRadioComponent radio, int index)
	{
		if (!radio || !radio.IsPowered() || index < 0 || index >= radio.TransceiversCount() || m_bIsActive)
			return null;
		BaseTransceiver dial = radio.GetTransceiver(index);
		GRAY_VehicleEndpoint panel = GRAY_VehicleEndpoint.From(dial);
		if (!panel || !panel.Connected(index, true))
			return null;
		foreach (SCR_VONEntry row : m_aEntries)
		{
			GRAY_VehicleChannel channel = GRAY_VehicleChannel.Cast(row);
			if (!channel || channel.GetTransceiver() != dial)
				continue;
			channel.RefreshControls(false);
			if (!channel.IsUsable())
				return null;
			SetEntryActive(channel, true);
			if (GetActiveEntry() == channel)
				return channel;
			break;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseRadioComponent GRAY_WorkDial(int work, out int index)
	{
		index = 0;
		if (!work)
			return m_GRAYMenuIC;
		index = work - 1;
		if (!m_GRAYMenuRack || index < m_GRAYMenuRack.TransceiversCount())
			return m_GRAYMenuRack;
		index -= m_GRAYMenuRack.TransceiversCount();
		return m_GRAYMenuAux;
	}

	//! Report the acknowledged key destination once. A volume or receive-only
	//! adjustment does not repaint the display or reselect the handset.
	protected void GRAY_DescribeHandset(IEntity body, bool onBox, int work, bool available)
	{
		GRAY_VoiceSliderDisplay hud = GRAY_VoiceSliderDisplay.GetInstance();
		if (!hud)
			return;
		string label = "H-250";
		string value = "#VVS-PhoneCrew";
		string suffix;
		if (!onBox)
		{
			bool cargo;
			GRAY_VehicleStation station = GRAY_VehicleStation.Connected(body, cargo);
			if (station && station.Loudspeaker && station.Loudspeaker.LSHandset)
				label += " · LS-671 J2";
			else
				value = "#VVS-PhoneDirect";
		}
		else if (m_iGRAYModel == GRAY_ECrewModel.C2298)
		{
			if (GRAY_CrewBox.Value(m_GRAYMenuBox.HandsetSettings(body), GRAY_ECrewControl.JACK))
				label += " · J802 RAD";
			else
				label += " · J803 INT";
		}
		else if (m_iGRAYModel == GRAY_ECrewModel.FFCS)
			label += " · VIC-3 J2";

		if (work < 0)
			value = "#VVS-PhoneSpare";
		else if (!available)
			value = "#VVS-PhoneNoTx";
		else if (work > 0 && work <= 6 && value != "#VVS-PhoneDirect")
		{
			string names = "ABCDEF";
			value = "#VVS-PhoneLine";
			suffix = " " + names.Substring(work - 1, 1);
		}
		hud.ShowLevel(label, 0, 0, WidgetManager.Translate(value) + suffix);
	}

	//------------------------------------------------------------------------------------------------
	//! Follow the actual telephone plug and transmit contact. A crew phone
	//! can be the only connection. Never reselect it over a manual wheel
	//! choice until the user changes its route again.
	protected bool GRAY_FollowPhone(IEntity listener)
	{
		bool onBox = m_GRAYMenuBox && m_GRAYMenuBox.Handset() == GRAY_EHandsetPose.HELD;
		if (!onBox && (!m_GRAYMenuSet || m_GRAYMenuSet.Handset() != GRAY_EHandsetPose.HELD))
			return false;
		int work = 1;
		int line = GRAY_PHONE_RACK;
		if (onBox)
		{
			// The phone can belong to a different seat than the wearer.
			m_iGRAYModel = m_GRAYMenuBox.HandsetModel(listener);
			int settings = m_GRAYMenuBox.HandsetSettings(listener);
			work = GRAY_CrewBox.HandsetLine(m_iGRAYModel, settings);
			line = work;
			if (work < 0)
				line = GRAY_PHONE_SPARE;
			else if (m_iGRAYModel == GRAY_ECrewModel.C2298 && !GRAY_CrewBox.Value(settings, GRAY_ECrewControl.JACK))
			{
				line = GRAY_PHONE_INT;
				// C makes the ordinary crew station listen-only on INT.
				if (GRAY_CrewBox.Value(settings, GRAY_ECrewControl.MONITOR) == 4)
					line |= 4;
			}
			if (m_iGRAYModel == GRAY_ECrewModel.FFCS)
			{
				// Entering PTT puts the single switch on WORK. Leaving PTT
				// alone should preserve an intentional wheel choice.
				if (GRAY_CrewBox.Value(settings, GRAY_ECrewControl.MODE) == GRAY_EIntercomMode.PTT)
					line |= GRAY_PHONE_PTT;
				else if (m_iGRAYPhoneLine == (work | GRAY_PHONE_PTT))
					m_iGRAYPhoneLine = work;
			}
		}
		if (line == m_iGRAYPhoneLine)
		{
			m_iGRAYPhonePending = -1;
			m_fGRAYSelectorRetry = 0;
			m_GRAYPendingSelection = null;
			return true;
		}
		int index;
		BaseRadioComponent radio;
		if (work >= 0)
			radio = GRAY_WorkDial(work, index);
		float now = listener.GetWorld().GetWorldTime();
		// Let the new pins seat and the server publish transmit permission.
		// A wheel or shortcut choice during the stroke owns the next PTT.
		SCR_VONEntry previous = GetActiveEntry();
		if (m_iGRAYPhonePending != line)
		{
			m_iGRAYPhonePending = line;
			m_GRAYPendingSelection = previous;
			m_fGRAYSelectorRetry = now + 1250;
		}
		else if (previous && previous != m_GRAYPendingSelection && previous.IsUsable())
		{
			m_iGRAYPhoneLine = line;
			m_iGRAYPhonePending = -1;
			m_fGRAYSelectorRetry = 0;
			m_GRAYPendingSelection = null;
			return true;
		}
		SCR_VONEntry selected = GRAY_SelectStationDial(radio, index);
		if (selected)
		{
			if (previous != m_GRAYPhoneEntry)
				m_GRAYBeforePhone = previous;
			m_GRAYPhoneEntry = selected;
		}
		if (selected || !radio || !radio.IsPowered() || index >= radio.TransceiversCount() || now >= m_fGRAYSelectorRetry)
		{
			GRAY_DescribeHandset(listener, onBox, work, selected != null);
			m_fGRAYSelectorRetry = 0;
			m_GRAYPendingSelection = null;
			m_iGRAYPhoneLine = line;
			m_iGRAYPhonePending = -1;
		}
		return true;
	}

	//! Observe acknowledged detents. Merely boarding, changing volume or
	//! adding a monitor line must not redirect a personal radio's PTT.
	protected void GRAY_FollowCrew(SCR_VoNComponent mic, IEntity listener)
	{
		if (m_bIsActive || !mic || !listener)
			return;
		if (GRAY_FollowPhone(listener))
			return;
		if (m_iGRAYPhoneLine >= 0 || m_iGRAYPhonePending >= 0)
		{
			GRAY_EndBorrow();
			m_iGRAYSelector = -1;
		}
		if (!m_GRAYMenuBox || !mic.GRAY_PluggedInto(m_GRAYMenuIC))
		{
			if (m_GRAYWorkEntry || m_iGRAYSelector >= 0)
				GRAY_EndWork();
			m_iGRAYSelector = -1;
			return;
		}
		if (m_iGRAYSelector < 0)
			m_iGRAYModel = GRAY_CrewBox.Model(listener);
		int settings = m_GRAYMenuBox.CrewSettings();
		int work = GRAY_CrewBox.Working(m_iGRAYModel, settings);
		int selector = work;
		if (m_iGRAYModel == GRAY_ECrewModel.C2298)
			selector = GRAY_CrewBox.Value(settings, GRAY_ECrewControl.MONITOR);
		if (m_iGRAYModel == GRAY_ECrewModel.FFCS && GRAY_CrewBox.Value(settings, GRAY_ECrewControl.MODE) == GRAY_EIntercomMode.PTT)
			selector |= 8;
		// Moving to PTT puts the headset switch on WORK. Releasing PTT mode
		// alone should not pull a personal set out of an operator's hand.
		if (m_iGRAYModel == GRAY_ECrewModel.FFCS && m_iGRAYSelector == (work | 8) && selector == work)
			m_iGRAYSelector = selector;
		if (m_iGRAYSelector == selector)
		{
			m_fGRAYSelectorRetry = 0;
			m_GRAYPendingSelection = null;
			return;
		}
		if (m_iGRAYSelector < 0 || m_iGRAYModel == GRAY_ECrewModel.GENERIC || (m_iGRAYModel == GRAY_ECrewModel.C2298 && selector == 3))
		{
			m_iGRAYSelector = selector;
			return;
		}
		int index;
		BaseRadioComponent radio = GRAY_WorkDial(work, index);
		// A radio and its box can replicate a frame apart. Expire missing or
		// unavailable lines so restoring power later cannot change the active set.
		float now = listener.GetWorld().GetWorldTime();
		SCR_VONEntry previous = GetActiveEntry();
		if (!m_fGRAYSelectorRetry)
		{
			m_GRAYPendingSelection = previous;
			m_fGRAYSelectorRetry = now + 600;
		}
		else if (previous && previous != m_GRAYPendingSelection && previous.IsUsable())
		{
			m_iGRAYSelector = selector;
			m_fGRAYSelectorRetry = 0;
			m_GRAYPendingSelection = null;
			return;
		}
		SCR_VONEntry selected = GRAY_SelectStationDial(radio, index);
		if (selected)
		{
			if (previous != m_GRAYWorkEntry)
				m_GRAYBeforeWork = previous;
			m_GRAYWorkEntry = selected;
		}
		if (selected || !radio || !radio.IsPowered() || index >= radio.TransceiversCount() || now >= m_fGRAYSelectorRetry)
		{
			m_iGRAYSelector = selector;
			m_fGRAYSelectorRetry = 0;
			m_GRAYPendingSelection = null;
		}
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
			else
			{
				SCR_VONEntryRadio carried = SCR_VONEntryRadio.Cast(item);
				if (carried)
					carried.GRAY_RefreshDial();
			}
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

	// Hover, tuning, opening the menu and automatic PTT following are
	// deliberately separate from committing a new transmit destination.
	override protected void OnEntryPerformed(SCR_SelectionMenu menu, SCR_SelectionMenuEntry entry)
	{
		GRAY_VehicleChannel channel = GRAY_VehicleChannel.Cast(entry);
		if (channel && channel != m_GRAYTurnedBox && !m_bIsDisabled && channel.IsUsable()
			&& menu == m_RadialMenu && channel == m_SelectedEntry && m_VONController)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
				pc.GRAY_ChooseLine(channel.GetTransceiver());
		}
		super.OnEntryPerformed(menu, entry);
	}

	override protected void OnInputOpenMenu(SCR_RadialMenuController controller, bool hasControl)
	{
		m_GRAYBuildingVehicleMenu = false;
		m_GRAYTurnedBox = null;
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

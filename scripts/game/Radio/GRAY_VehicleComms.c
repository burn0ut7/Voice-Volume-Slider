[ComponentEditorProps(category: "Voice Slider", description: "Vehicle intercom and faction radio rack")]
class GRAY_VehicleCommsClass : ScriptComponentClass
{
}

class GRAY_VehicleComms : ScriptComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Issue an intercom headset to eligible occupants")]
	bool Intercom;

	[Attribute("0", UIWidgets.CheckBox, "Allow cargo seats on intercom as well as crew")]
	bool PassengerIntercom;

	[Attribute("6", UIWidgets.Slider, "Number of intercom channels", "1 6 1")]
	int Channels;

	[Attribute("1", UIWidgets.Slider, "Initial intercom channel", "1 6 1")]
	int InitialChannel;

	[Attribute("1", UIWidgets.CheckBox, "Issue access to the vehicle faction radio")]
	bool Rack;

	[Attribute("0", UIWidgets.CheckBox, "Allow cargo seats on the rack as well as crew")]
	bool PassengerRack;

	[Attribute("0", UIWidgets.EditBox, "Initial rack frequency in kHz. Zero uses the faction frequency.")]
	int RackFrequency;

	[Attribute("20000", UIWidgets.EditBox, "Rack transmit range in metres")]
	int RackRange;

	[Attribute("0", UIWidgets.CheckBox, "Allow an exterior intercom connection at assigned interaction points")]
	bool ExternalIntercom;

	[Attribute("0", UIWidgets.CheckBox, "Allow exterior rack access at assigned interaction points")]
	bool ExternalRack;

	[Attribute("3", UIWidgets.Slider, "Maximum distance from the connection point in metres", "1 10 0.5")]
	float CableLength;

	protected int m_Tuned;
	protected string m_Network;

	string IntercomKey()
	{
		RplComponent node = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return string.Empty;
		return string.Format("GRAY_IC_%1", node.Id());
	}

	SCR_Faction RackFaction(IEntity body)
	{
		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(GetOwner().FindComponent(FactionAffiliationComponent));
		if (affiliation && affiliation.GetAffiliatedFaction())
			return SCR_Faction.Cast(affiliation.GetAffiliatedFaction());
		affiliation = FactionAffiliationComponent.Cast(body.FindComponent(FactionAffiliationComponent));
		if (affiliation)
			return SCR_Faction.Cast(affiliation.GetAffiliatedFaction());
		return null;
	}

	// A rack has one dial. A newly connected seat reads the stored setting.
	int RackDial(SCR_Faction faction, int change = 0)
	{
		string key = faction.GetFactionRadioEncryptionKey();
		if (key != m_Network || !m_Tuned)
		{
			m_Network = key;
			m_Tuned = RackFrequency;
			if (m_Tuned <= 0)
				m_Tuned = faction.GetFactionRadioFrequency();
			if (m_Tuned <= 0)
				m_Tuned = 32000;
		}
		else if (change > 0)
			m_Tuned = change;
		return Math.ClampInt(m_Tuned, 1, 999999);
	}

	static GRAY_VehicleComms Connected(IEntity body, out bool cargo)
	{
		GRAY_VehicleComms station = Find(body, cargo);
		if (station || !body)
			return station;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (mic)
			return mic.GRAY_ExternalStation();
		return null;
	}

	static GRAY_VehicleComms Find(IEntity body, out bool cargo)
	{
		if (!body)
			return null;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (!access)
			return null;
		BaseCompartmentSlot seat = access.GetCompartment();
		if (!seat || seat.GetOccupant() != body)
			return null;
		cargo = seat.GetType() == ECompartmentType.CARGO;
		IEntity vehicle = seat.GetVehicle();
		if (!vehicle)
			return null;
		return GRAY_VehicleComms.Cast(vehicle.FindComponent(GRAY_VehicleComms));
	}
}

[ComponentEditorProps(category: "Voice Slider", description: "Identifies temporary vehicle radio equipment")]
class GRAY_VehicleEndpointClass : ScriptComponentClass
{
}

class GRAY_VehicleEndpoint : ScriptComponent
{
	static const int BASE = 710000;
	static const ResourceName HEADSET = "{832B3141D5C522A9}prefabs/Radio_VoiceIntercom.et";
	static const ResourceName RACK = "{AF764BDE995E8727}prefabs/Radio_VoiceRack.et";

	[Attribute("0", UIWidgets.CheckBox, "Rack instead of intercom")]
	bool m_bRack;

	static GRAY_VehicleEndpoint From(BaseTransceiver tx)
	{
		if (!tx || !tx.GetRadio())
			return null;
		return GRAY_VehicleEndpoint.Cast(tx.GetRadio().GetOwner().FindComponent(GRAY_VehicleEndpoint));
	}

	bool Attached(IEntity body)
	{
		IEntity parent = GetOwner().GetParent();
		while (parent && parent != body)
			parent = parent.GetParent();
		return body && parent == body;
	}

	bool Allowed(IEntity body)
	{
		bool cargo;
		GRAY_VehicleComms vehicle = GRAY_VehicleComms.Connected(body, cargo);
		if (!vehicle || !Attached(body) || GRAY_SpectatorVoice.Active(body))
			return false;
		BaseRadioComponent radio = BaseRadioComponent.Cast(GetOwner().FindComponent(BaseRadioComponent));
		if (!radio || !radio.IsPowered())
			return false;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (!mic)
			return false;
		if (mic.GRAY_ExternalStation() == vehicle)
		{
			if (m_bRack && (!vehicle.ExternalRack || !mic.GRAY_ExternalRack()))
				return false;
			if (!m_bRack && !vehicle.ExternalIntercom)
				return false;
		}
		if (m_bRack)
			return vehicle.Rack && (!cargo || vehicle.PassengerRack);
		return mic.GRAY_OnIntercom() && vehicle.Intercom && (!cargo || vehicle.PassengerIntercom) && radio.GetEncryptionKey() == vehicle.IntercomKey();
	}
}

// Bind to the controlled character's native seat events. Only connected
// occupants need a periodic check for dropped items, retuning or lost seats.
modded class SCR_PlayerController
{
	protected GRAY_VehicleComms m_GRAYStation;
	protected BaseRadioComponent m_GRAYHeadset;
	protected BaseRadioComponent m_GRAYRack;
	protected int m_GRAYLastDial;
	protected UserActionContext m_GRAYExternalIC;
	protected UserActionContext m_GRAYExternalRack;
	protected bool m_GRAYOutside;
	protected float m_GRAYRetry;

	void GRAY_ConnectOutside(GRAY_VehicleComms station, UserActionContext point, bool rack)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !body || !station || !point || GRAY_SpectatorVoice.Active(body) || CompartmentAccessComponent.GetVehicleIn(body))
			return;
		if ((rack && !station.ExternalRack) || (!rack && !station.ExternalIntercom))
			return;
		if (vector.Distance(body.GetOrigin(), point.GetOrigin()) > station.CableLength)
			return;
		if (m_GRAYStation != station)
			GRAY_LeaveStation(body);
		m_GRAYStation = station;
		m_GRAYOutside = true;
		m_GRAYRetry = 0;
		if (rack)
		{
			if (m_GRAYExternalRack)
				m_GRAYExternalRack = null;
			else
				m_GRAYExternalRack = point;
		}
		else
		{
			if (m_GRAYExternalIC)
				m_GRAYExternalIC = null;
			else
				m_GRAYExternalIC = point;
		}
		GetGame().GetCallqueue().Remove(GRAY_CheckStation);
		GetGame().GetCallqueue().CallLater(GRAY_CheckStation, 250, true);
		GRAY_CheckStation();
	}

	override void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		super.OnControlledEntityChanged(from, to);
		if (!Replication.IsServer())
			return;
		SCR_CompartmentAccessComponent access;
		if (from)
		{
			access = SCR_CompartmentAccessComponent.Cast(from.FindComponent(SCR_CompartmentAccessComponent));
			if (access)
			{
				access.GetOnCompartmentEntered().Remove(GRAY_SeatEntered);
				access.GetOnCompartmentLeft().Remove(GRAY_SeatLeft);
			}
		}
		GRAY_LeaveStation(from);
		if (!to)
			return;
		access = SCR_CompartmentAccessComponent.Cast(to.FindComponent(SCR_CompartmentAccessComponent));
		if (!access)
			return;
		access.GetOnCompartmentEntered().Insert(GRAY_SeatEntered);
		access.GetOnCompartmentLeft().Insert(GRAY_SeatLeft);
		if (access.GetCompartment())
			GRAY_JoinStation();
	}

	protected void GRAY_SeatEntered(IEntity target, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		if (m_GRAYOutside)
			GRAY_LeaveStation(GetControlledEntity());
		GetGame().GetCallqueue().Remove(GRAY_JoinStation);
		GetGame().GetCallqueue().CallLater(GRAY_JoinStation, 50);
	}

	protected void GRAY_SeatLeft(IEntity target, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		GRAY_LeaveStation(GetControlledEntity());
		if (move)
			GetGame().GetCallqueue().CallLater(GRAY_JoinStation, 100);
	}

	protected void GRAY_JoinStation()
	{
		bool cargo;
		IEntity body = GetControlledEntity();
		GRAY_VehicleComms station = GRAY_VehicleComms.Find(body, cargo);
		if (!station || GRAY_SpectatorVoice.Active(body))
			return;
		if (station != m_GRAYStation)
			GRAY_LeaveStation(body);
		m_GRAYStation = station;
		GetGame().GetCallqueue().Remove(GRAY_CheckStation);
		GetGame().GetCallqueue().CallLater(GRAY_CheckStation, 250, true);
		GRAY_CheckStation();
	}

	protected BaseRadioComponent GRAY_IssueRadio(IEntity body, ResourceName prefab, string key, int frequency, int range)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		if (!inventory || key.IsEmpty())
			return null;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = body.GetOrigin();
		IEntity item = GetGame().SpawnEntityPrefab(Resource.Load(prefab), body.GetWorld(), params);
		if (!item)
			return null;
		BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
		if (radio && radio.TransceiversCount() == 1)
		{
			radio.SetEncryptionKey(key);
			radio.SetPower(true);
			BaseTransceiver tx = radio.GetTransceiver(0);
			tx.SetFrequency(frequency);
			tx.SetRange(Math.ClampInt(range, 1, 65504));
			tx.SetMuteState(false);
			if (inventory.TryInsertItem(item))
				return radio;
		}
		m_GRAYRetry = GetGame().GetWorld().GetWorldTime() + 3000;
		SCR_EntityHelper.DeleteEntityAndChildren(item);
		return null;
	}

	protected void GRAY_Revoke(BaseRadioComponent radio)
	{
		if (!radio)
			return;
		radio.SetPower(false);
		SCR_EntityHelper.DeleteEntityAndChildren(radio.GetOwner());
	}

	protected void GRAY_LeaveStation(IEntity body)
	{
		GetGame().GetCallqueue().Remove(GRAY_JoinStation);
		GetGame().GetCallqueue().Remove(GRAY_CheckStation);
		if (body && (m_GRAYOutside || m_GRAYStation || m_GRAYHeadset || m_GRAYRack))
		{
			SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
			if (mic)
			{
				mic.GRAY_SetIntercom(false);
				mic.GRAY_SetExternal(null, false);
			}
		}
		GRAY_Revoke(m_GRAYHeadset);
		GRAY_Revoke(m_GRAYRack);
		m_GRAYHeadset = null;
		m_GRAYRack = null;
		m_GRAYStation = null;
		m_GRAYOutside = false;
		m_GRAYExternalIC = null;
		m_GRAYExternalRack = null;
		m_GRAYRetry = 0;
		m_GRAYLastDial = 0;
	}

	protected void GRAY_CheckStation()
	{
		IEntity body = GetControlledEntity();
		bool cargo;
		GRAY_VehicleComms station = GRAY_VehicleComms.Find(body, cargo);
		if (body && m_GRAYOutside && m_GRAYStation && !CompartmentAccessComponent.GetVehicleIn(body))
		{
			station = m_GRAYStation;
			if (m_GRAYExternalIC && (!station.Intercom || !station.ExternalIntercom || vector.Distance(body.GetOrigin(), m_GRAYExternalIC.GetOrigin()) > station.CableLength))
				m_GRAYExternalIC = null;
			if (m_GRAYExternalRack && (!station.Rack || !station.ExternalRack || vector.Distance(body.GetOrigin(), m_GRAYExternalRack.GetOrigin()) > station.CableLength))
				m_GRAYExternalRack = null;
			if (!m_GRAYExternalIC && !m_GRAYExternalRack)
				station = null;
		}
		ChimeraCharacter character = ChimeraCharacter.Cast(body);
		if (!station || station != m_GRAYStation || GRAY_SpectatorVoice.Active(body) || !character || !character.GetCharacterController() || character.GetCharacterController().GetLifeState() == ECharacterLifeState.DEAD)
		{
			GRAY_LeaveStation(body);
			return;
		}
		bool headset = station.Intercom && (!cargo || station.PassengerIntercom);
		bool rack = station.Rack && (!cargo || station.PassengerRack);
		if (m_GRAYOutside)
		{
			headset = m_GRAYExternalIC != null;
			rack = m_GRAYExternalRack != null;
		}
		float now = GetGame().GetWorld().GetWorldTime();
		if (m_GRAYHeadset && (!headset || !GRAY_VehicleEndpoint.From(m_GRAYHeadset.GetTransceiver(0)).Attached(body)))
		{
			GRAY_Revoke(m_GRAYHeadset);
			m_GRAYHeadset = null;
		}
		if (headset && !m_GRAYHeadset && now >= m_GRAYRetry)
		{
			int channel = Math.ClampInt(station.InitialChannel, 1, station.Channels);
			m_GRAYHeadset = GRAY_IssueRadio(body, GRAY_VehicleEndpoint.HEADSET, station.IntercomKey(), GRAY_VehicleEndpoint.BASE + channel - 1, 60);
		}
		if (m_GRAYHeadset)
		{
			BaseTransceiver ic = m_GRAYHeadset.GetTransceiver(0);
			int channelIndex = ic.GetFrequency() - GRAY_VehicleEndpoint.BASE;
			if (channelIndex < 0 || channelIndex >= station.Channels)
				ic.SetFrequency(GRAY_VehicleEndpoint.BASE);
		}
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (mic)
		{
			if (m_GRAYOutside)
				mic.GRAY_SetExternal(station, rack);
			mic.GRAY_SetIntercom(m_GRAYHeadset && m_GRAYHeadset.IsPowered());
		}

		SCR_Faction faction;
		if (rack)
			faction = station.RackFaction(body);
		if (m_GRAYRack && (!faction || m_GRAYRack.GetEncryptionKey() != faction.GetFactionRadioEncryptionKey() || !GRAY_VehicleEndpoint.From(m_GRAYRack.GetTransceiver(0)).Attached(body)))
		{
			GRAY_Revoke(m_GRAYRack);
			m_GRAYRack = null;
		}
		if (!faction)
			return;
		if (!m_GRAYRack)
		{
			if (now < m_GRAYRetry)
				return;
			m_GRAYLastDial = station.RackDial(faction);
			m_GRAYRack = GRAY_IssueRadio(body, GRAY_VehicleEndpoint.RACK, faction.GetFactionRadioEncryptionKey(), m_GRAYLastDial, station.RackRange);
			return;
		}
		BaseTransceiver tx = m_GRAYRack.GetTransceiver(0);
		int current = tx.GetFrequency();
		int changed;
		if (current != m_GRAYLastDial)
			changed = current;
		m_GRAYLastDial = station.RackDial(faction, changed);
		if (current != m_GRAYLastDial)
			tx.SetFrequency(m_GRAYLastDial);
	}
}

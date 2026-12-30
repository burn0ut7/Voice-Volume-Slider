//! The ordinary shelf has no ASIP memory bank. Its FREQ key steps the
//! primary native dial and the selector controls the existing rack switch.
class GRAY_ShelfTarget : GRAY_InstalledTarget
{
	int Slot;
	int DialIndex;

	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (phase != GRAY_EPanelEvent.TURN || !delta)
			return;
		if (Wearer)
		{
			if (!Endpoint || Endpoint != GRAY_ShelfPanel.SeatRadio(Station, Wearer, Slot, DialIndex))
				return;
			if (id == GRAY_EASIPKey.SELECTOR)
				Endpoint.SetPower(delta > 0);
			else if (id == GRAY_EASIPKey.FREQ && Endpoint.IsPowered())
			{
				BaseTransceiver dial = Endpoint.GetTransceiver(DialIndex);
				int next = dial.GetFrequency() + delta * dial.GetFrequencyResolution();
				dial.SetFrequency(Math.ClampInt(next, dial.GetMinFrequency(), dial.GetMaxFrequency()));
			}
			return;
		}
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && Station)
			pc.GRAY_StepShelf(Station, id, delta);
	}
}

class GRAY_ShelfPanel : GRAY_FixedPanel
{
	protected ref GRAY_ASIPLCD m_Display;
	protected GRAY_VehicleComms m_Fit;
	protected ref GRAY_MountedSet m_Set;

	//------------------------------------------------------------------------------------------------
	//! Private inspection only needs an issued dial. Automatic vehicle
	//! profiles need neither an authored outlet nor a vehicle component.
	static BaseRadioComponent SeatRadio(IEntity car, IEntity actor, int slot = 0, int dial = 0)
	{
		if (!car || !actor || CompartmentAccessComponent.GetVehicleIn(actor) != car)
			return null;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(actor);
		if (!mic)
			return null;
		BaseRadioComponent radio = mic.GRAY_ResolveVehicleRadio(true, actor, slot);
		if (!radio || radio.TransceiversCount() <= dial || !GRAY_AudioLead.Eligible(actor, radio))
			return null;
		return radio;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_ShelfPanel Installed(IEntity car)
	{
		GRAY_LeadOutlet port = GRAY_LeadOutlet.Find(car, GRAY_ELead.RACK, null);
		if (!port)
			return null;
		port.Init(car);
		GRAY_MountedSet housing = GRAY_MountedSet.Acquire(car, port, GRAY_ELead.RACK);
		if (!housing)
			return null;
		if (!housing.TwinJack || !housing.Radio || GRAY_ASIPHousing.Cast(housing.Radio.FindComponent(GRAY_ASIPHousing)))
		{
			housing.Release();
			return null;
		}
		GRAY_ShelfPanel panel = Create(car, housing.Radio);
		panel.m_Set = housing;
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	static bool Reachable(IEntity car, IEntity user)
	{
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(user);
		if (!car || !actor || !GRAY_RadioSpeaker.Alive(actor) || actor.GetCharacterController().IsUnconscious() || GRAY_SpectatorVoice.Active(actor))
			return false;
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(car);
		if (!station || !station.Loudspeaker || station.Wrecked() || !station.AllowsRack() || !station.HasSupply())
			return false;
		if (CompartmentAccessComponent.GetVehicleIn(user))
		{
			bool cargo;
			return GRAY_VehicleStation.Find(user, cargo) == station && station.SeatRack(user, cargo);
		}
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(car.FindComponent(ActionsManagerComponent));
		if (!actions)
			return false;
		UserActionContext point = actions.GetContext("ASIPPanel");
		if (!station.AllowsExternalRack() || !point || vector.DistanceSq(actor.EyePosition(), point.GetOrigin()) > 2.65 * 2.65)
			return false;
		return GRAY_CabinRoute.Nearby(car, actor, actions) != null;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_ShelfPanel Create(IEntity car, IEntity model, BaseRadioComponent endpoint = null, int slot = 0, int dial = 0)
	{
		GRAY_ShelfTarget target = new GRAY_ShelfTarget(model);
		target.Station = car;
		if (endpoint)
		{
			target.Slot = slot;
			target.DialIndex = dial;
			target.Endpoint = endpoint;
			target.Wearer = SCR_PlayerController.GetLocalControlledEntity();
		}
		GRAY_ShelfPanel panel = new GRAY_ShelfPanel(target);
		panel.m_Jack = target;
		panel.m_Fit = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
		panel.m_vCentre = "0 -0.005 0.014";
		panel.m_vOut = "0 0 1";
		panel.m_Highlight.Quiet = true;
		GRAY_ASIPFace.ShelfControls(panel);
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && !CompartmentAccessComponent.GetVehicleIn(pc.GetControlledEntity()))
			pc.GRAY_StepShelf(car, GRAY_EASIPKey.FREQ, 0);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanLean(IEntity user)
	{
		if (m_Set)
			return m_Fit && Plate() && Reachable(m_Jack.Station, user);
		GRAY_ShelfTarget target = GRAY_ShelfTarget.Cast(m_Jack);
		return Plate() && target.Wearer == user && target.Endpoint && target.Endpoint == SeatRadio(target.Station, user, target.Slot, target.DialIndex);
	}

	//------------------------------------------------------------------------------------------------
	override void RefreshPlate()
	{
		if (!m_Fit && !m_Jack.Endpoint)
			return;
		if (!m_Display)
		{
			m_Display = new GRAY_ASIPLCD();
			m_Display.Open(Plate());
		}
		if (m_Set)
			m_Display.Shelf(m_Fit.GRAY_ShelfKHz());
		else if (m_Jack.Endpoint && m_Jack.Endpoint.IsPowered())
			m_Display.Shelf(m_Jack.Endpoint.GetTransceiver(GRAY_ShelfTarget.Cast(m_Jack).DialIndex).GetFrequency());
		else
			m_Display.Shelf(0);
	}

	//------------------------------------------------------------------------------------------------
	override void EndLean()
	{
		super.EndLean();
		if (m_Display && Plate())
			m_Display.Close(Plate());
		m_Display = null;
	}

	void ~GRAY_ShelfPanel()
	{
		if (m_Set)
			m_Set.Release();
	}
}

modded class GRAY_VehicleComms
{
	[RplProp()]
	protected int m_iShelfKHz;

	int GRAY_ShelfKHz()
	{
		return m_iShelfKHz;
	}

	void GRAY_ShowShelf(int khz)
	{
		if (m_iShelfKHz == khz)
			return;
		m_iShelfKHz = khz;
		Replication.BumpMe();
	}
}

modded class GRAY_RackUnit
{
	protected int m_iShelfMin;
	protected int m_iShelfMax;
	protected int m_iShelfStep;

	//------------------------------------------------------------------------------------------------
	override void Initialize(string key, int first, BaseRadioComponent radio)
	{
		// A first seat can add a second native dial to a previously empty rack.
		if (m_LS && m_iShelfStep && m_Tuned.Count() == 1 && m_Network == key && radio && radio.TransceiversCount() > 1)
			first = Frequency(0);
		super.Initialize(key, first, radio);
		if (!m_LS || !radio || !radio.TransceiversCount() || ASIPMachine())
			return;
		BaseTransceiver dial = radio.GetTransceiver(0);
		m_iShelfMin = dial.GetMinFrequency();
		m_iShelfMax = dial.GetMaxFrequency();
		m_iShelfStep = dial.GetFrequencyResolution();
		ShowShelf();
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowShelf()
	{
		if (!m_LS || !m_iShelfStep)
			return;
		int khz;
		if (Live())
			khz = Frequency(0);
		m_LS.GRAY_ShowShelf(khz);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Publish()
	{
		super.Publish();
		ShowShelf();
	}

	//------------------------------------------------------------------------------------------------
	//! The first operator may be standing outside an empty truck. Read the
	//! installed dial limits without issuing a radio or granting voice access.
	protected void PrimeShelf(SCR_Faction faction)
	{
		if (!m_Tuned.IsEmpty() || !m_Network.IsEmpty() || m_Station.RackRadio.IsEmpty())
			return;
		Resource asset = Resource.Load(m_Station.RackRadio);
		if (!asset || !asset.IsValid())
			return;
		IEntitySource source = asset.GetResource().ToEntitySource();
		if (!source || SCR_BaseContainerTools.FindComponentSource(source, GRAY_ASIPConsole))
			return;
		IEntityComponentSource radio = SCR_BaseContainerTools.FindComponentSource(source, BaseRadioComponent);
		if (!radio)
			return;
		BaseContainerList dials = radio.GetObjectArray("Transceivers");
		if (!dials || !dials.Count())
			return;
		BaseContainer dial = dials.Get(0);
		int low, high, step, initial;
		if (!dial || !dial.Get("Min tunable frequency", low) || !dial.Get("Max tunable frequency", high)
			|| !dial.Get("Frequency resolution", step) || !dial.Get("ChannelFrequency", initial) || step <= 0 || high <= low)
			return;
		int khz = m_Station.RackFrequency;
		if (khz <= 0)
			khz = faction.GetFactionRadioFrequency();
		if (khz < low || khz > high)
			khz = initial;
		m_iShelfMin = low;
		m_iShelfMax = high;
		m_iShelfStep = step;
		m_Network = faction.GetFactionRadioEncryptionKey();
		m_Tuned.Insert(Math.ClampInt(low + Math.Round((khz - low) / (step * 1.0)) * step, low, high));
		ShowShelf();
	}

	//------------------------------------------------------------------------------------------------
	void StepShelf(IEntity actor, int id, int direction)
	{
		if (!Replication.IsServer() || !m_LS || ASIPMachine()
			|| m_Station.SupplySwitch() != GRAY_EIntercomPower.NORMAL)
			return;
		SCR_Faction faction = m_Station.RackFaction(actor);
		if (!faction || faction.GetFactionRadioEncryptionKey().IsEmpty())
			return;
		if (!direction)
		{
			PrimeShelf(faction);
			return;
		}
		if (!m_iShelfStep || m_Tuned.IsEmpty() || faction.GetFactionRadioEncryptionKey() != Network())
			return;
		if (id == GRAY_EASIPKey.SELECTOR)
			m_bKnobOn = direction > 0;
		else if (id == GRAY_EASIPKey.FREQ && Live())
			m_Tuned[0] = Math.ClampInt(Frequency(0) + direction * m_iShelfStep, m_iShelfMin, m_iShelfMax);
		else
			return;
		Publish();
	}
}

modded class SCR_PlayerController
{
	protected float m_fShelfNext;

	//------------------------------------------------------------------------------------------------
	void GRAY_StepShelf(IEntity car, int id, int delta)
	{
		RplId wearer = GRAY_SpeakerReceiver.DeviceId(GetControlledEntity());
		RplId vehicle = GRAY_SpeakerReceiver.DeviceId(car);
		int direction = 1;
		if (!delta)
			direction = 0;
		if (delta < 0)
			direction = -1;
		if (Replication.IsServer())
			RpcAsk_GRAYStepShelf(wearer, vehicle, id, direction);
		else
			Rpc(RpcAsk_GRAYStepShelf, wearer, vehicle, id, direction);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYStepShelf(RplId wearer, RplId vehicle, int id, int direction)
	{
		IEntity actor = GetControlledEntity();
		if (!Replication.IsServer() || !actor || wearer == RplId.Invalid() || wearer != GRAY_SpeakerReceiver.DeviceId(actor)
			|| (direction < -1 || direction > 1) || (id != GRAY_EASIPKey.SELECTOR && id != GRAY_EASIPKey.FREQ))
			return;
		float now = actor.GetWorld().GetWorldTime();
		if (now < m_fShelfNext)
			return;
		m_fShelfNext = now + 60;
		IEntity car = GRAY_SpeakerReceiver.Resolve(vehicle);
		if (!car || !car.FindComponent(GRAY_VehicleComms) || !GRAY_ShelfPanel.Reachable(car, actor) || GRAY_ASIPHousing.Station(car, 1))
			return;
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(car);
		if (station && station.Loudspeaker)
			station.Unit().StepShelf(actor, id, direction);
	}
}

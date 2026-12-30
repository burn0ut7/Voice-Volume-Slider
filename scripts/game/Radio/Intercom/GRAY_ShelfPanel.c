//! The ordinary shelf has no ASIP memory bank. Its FREQ key steps the
//! primary native dial and the selector controls the existing rack switch.
class GRAY_ShelfTarget : GRAY_InstalledTarget
{
	int Slot;
	int DialIndex;
	GRAY_MountedSet Housing;

	override bool Available(IEntity user)
	{
		if (Housing)
			return Owner && !Housing.Covered() && !CompartmentAccessComponent.GetVehicleIn(user) && GRAY_ShelfPanel.Reachable(Station, user);
		return super.Available(user);
	}

	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		bool toggle = id == GRAY_EASIPKey.SELECTOR && phase == GRAY_EPanelEvent.PRESS;
		if (!toggle && (phase != GRAY_EPanelEvent.TURN || !delta))
			return;
		if (Wearer)
		{
			if (!Endpoint || Endpoint != GRAY_ShelfPanel.SeatRadio(Station, Wearer, Slot, DialIndex))
				return;
			if (toggle)
				Endpoint.SetPower(!Endpoint.IsPowered());
			else if (id == GRAY_EASIPKey.SELECTOR)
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

// One render target per physical receiver. Leaving a control under the
// crosshair must never unbind the display the lean camera is looking at.
modded class GRAY_MountedSet
{
	protected ref GRAY_ASIPLCD m_ShelfDisplay;

	void PaintShelf(int khz)
	{
		if (!Radio || Covered())
			return;
		if (!m_ShelfDisplay)
		{
			m_ShelfDisplay = new GRAY_ASIPLCD();
			if (!m_ShelfDisplay.Open(Radio))
			{
				m_ShelfDisplay = null;
				return;
			}
		}
		m_ShelfDisplay.Shelf(khz);
	}

	void CloseShelf()
	{
		if (m_ShelfDisplay)
			m_ShelfDisplay.Close(Radio);
		m_ShelfDisplay = null;
	}

	override void Release()
	{
		if (m_iUsers == 1)
			CloseShelf();
		super.Release();
	}
}

class GRAY_ShelfPanel : GRAY_FixedPanel
{
	protected ref GRAY_ASIPLCD m_Display;
	protected GRAY_PanelControl m_Selector;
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
	static GRAY_ShelfPanel Installed(IEntity car, bool direct = false)
	{
		GRAY_LeadOutlet port = GRAY_LeadOutlet.Find(car, GRAY_ELead.RACK, null);
		if (!port)
			return null;
		port.Init(car);
		GRAY_MountedSet housing = GRAY_MountedSet.Acquire(car, port, GRAY_ELead.RACK);
		if (!housing)
			return null;
		if (!housing.TwinJack || !housing.Radio || (!direct && housing.Covered()) || GRAY_ASIPHousing.Cast(housing.Radio.FindComponent(GRAY_ASIPHousing)))
		{
			housing.Release();
			return null;
		}
		GRAY_ShelfPanel panel = Create(car, housing.Radio, null, 0, 0, direct);
		panel.m_Set = housing;
		if (direct)
		{
			GRAY_ShelfTarget.Cast(panel.m_Jack).Housing = housing;
			panel.m_fSightRange = 2.65;
			s_Nearby.Insert(panel);
		}
		else if (housing.SpeakerPanel)
			housing.SpeakerPanel.ShareControls(panel.m_aParts);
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
		// The hull context is present on both peers even when the local mesh
		// has not streamed in. The handset and crew endpoints have separate rules.
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(car.FindComponent(ActionsManagerComponent));
		if (!actions)
			return false;
		UserActionContext point = actions.GetContext("ASIPPanel");
		return point && GRAY_ASIPHousing.InRange(actor, point.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_ShelfPanel Create(IEntity car, IEntity model, BaseRadioComponent endpoint = null, int slot = 0, int dial = 0, bool direct = false)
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
		panel.m_Selector = GRAY_ASIPFace.ShelfControls(panel);
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && !endpoint && !direct)
			pc.GRAY_StepShelf(car, GRAY_EASIPKey.FREQ, 0);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanLean(IEntity user)
	{
		if (m_Set)
			return m_Fit && Plate() && !m_Set.Covered() && Reachable(m_Jack.Station, user);
		GRAY_ShelfTarget target = GRAY_ShelfTarget.Cast(m_Jack);
		return Plate() && target.Wearer == user && target.Endpoint && target.Endpoint == SeatRadio(target.Station, user, target.Slot, target.DialIndex);
	}

	//------------------------------------------------------------------------------------------------
	override void RefreshPlate()
	{
		if (!m_Fit && !m_Jack.Endpoint)
			return;
		if (!m_Set && !m_Display)
		{
			m_Display = new GRAY_ASIPLCD();
			if (!m_Display.Open(Plate()))
			{
				m_Display = null;
				return;
			}
		}
		int khz;
		bool on;
		if (m_Set)
		{
			khz = m_Fit.GRAY_ShelfKHz();
			on = m_Fit.GRAY_ShelfOn();
		}
		else if (m_Jack.Endpoint && m_Jack.Endpoint.IsPowered())
		{
			on = true;
			khz = m_Jack.Endpoint.GetTransceiver(GRAY_ShelfTarget.Cast(m_Jack).DialIndex).GetFrequency();
		}
		int position = GRAY_EASIPFunction.OFF;
		if (on)
			position = GRAY_EASIPFunction.SQ_ON;
		m_Selector.SetAngle(GRAY_ASIPFace.DetentAngle(position));
		if (m_Set)
			m_Set.PaintShelf(khz);
		else
			m_Display.Shelf(khz);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool Interact(ActionManager am, float dt)
	{
		if (!m_Canvas && m_Fit && !m_Fit.GRAY_ShelfKHz() && m_Fit.GRAY_ShelfOn())
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
				pc.GRAY_StepShelf(m_Jack.Station, GRAY_EASIPKey.FREQ, 0);
		}
		RefreshPlate();
		m_Selector.Animate(Plate(), dt);
		return super.Interact(am, dt);
	}

	override void Close()
	{
		super.Close();
		if (m_Display)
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
		return Math.Max(0, m_iShelfKHz);
	}

	// A negative value means the physical switch is off. Zero is a dark
	// screen with the switch still on, for example with the LS supply off.
	bool GRAY_ShelfOn()
	{
		return m_iShelfKHz >= 0;
	}

	void GRAY_ShowShelf(int khz, bool on)
	{
		if (!on)
			khz = -1;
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
		// An unassigned truck can be tuned before the first crew member
		// supplies a network or adds a second native dial.
		if (m_LS && m_iShelfStep && m_Tuned.Count() == 1 && (m_Network.IsEmpty() || m_Network == key))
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
		m_LS.GRAY_ShowShelf(khz, m_bKnobOn);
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
		if (khz <= 0 && faction)
			khz = faction.GetFactionRadioFrequency();
		if (khz < low || khz > high)
			khz = initial;
		m_iShelfMin = low;
		m_iShelfMax = high;
		m_iShelfStep = step;
		if (faction)
			m_Network = faction.GetFactionRadioEncryptionKey();
		m_Tuned.Insert(Math.ClampInt(low + Math.Round((khz - low) / (step * 1.0)) * step, low, high));
		ShowShelf();
	}

	//------------------------------------------------------------------------------------------------
	protected void StepAmplifier(int id, int direction, bool speaker)
	{
		if (!m_LS.LS671)
			return;
		if (id == GRAY_EASIPKey.LS_POWER)
		{
			bool on = !m_LS.LSOn();
			if (direction)
				on = direction > 0;
			m_LS.LSSet(GRAY_ELSControl.POWER, on, false);
			Publish();
		}
		else if (!direction)
		{
			m_LS.LSSet(GRAY_ELSControl.PULL, 1 - m_LS.LSPull(), false);
			return;
		}
		else
		{
			// A delayed turn must not change the other shaft after a pull.
			if (speaker != (m_LS.LSPull() != 0) || !GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME)
				|| (speaker && !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS)))
				return;
			int level = Math.ClampInt(m_LS.LSLevel(speaker) + direction, 0, GRAY_CrewBox.MAX_VOLUME);
			m_LS.LSSet(GRAY_ELSControl.VOLUME, level, speaker);
			if (!speaker)
				return;
		}
		// An empty installation retains the settings until a terminal joins.
		foreach (GRAY_VehicleEndpoint terminal : m_Terminals)
		{
			if (terminal && terminal.Controls(this))
			{
				RefreshLS(terminal);
				break;
			}
		}
	}

	void StepShelf(IEntity actor, int id, int direction, bool speaker)
	{
		if (!Replication.IsServer() || !m_LS || ASIPMachine()
			|| m_Station.SupplySwitch() != GRAY_EIntercomPower.NORMAL)
			return;
		if (id == GRAY_EASIPKey.LS_POWER || id == GRAY_EASIPKey.LS_VOLUME)
		{
			StepAmplifier(id, direction, speaker);
			return;
		}
		if (!m_iShelfStep)
			PrimeShelf(m_Station.RackFaction(actor));
		if (!m_iShelfStep || m_Tuned.IsEmpty())
			return;
		if (id == GRAY_EASIPKey.SELECTOR)
		{
			if (!direction)
				m_bKnobOn = !m_bKnobOn;
			else
				m_bKnobOn = direction > 0;
		}
		else if (id == GRAY_EASIPKey.FREQ && direction && Live())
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
	void GRAY_StepShelf(IEntity car, int id, int delta, bool speaker = false)
	{
		RplId wearer = GRAY_SpeakerReceiver.DeviceId(GetControlledEntity());
		RplId vehicle = GRAY_SpeakerReceiver.DeviceId(car);
		int direction = 1;
		if (!delta)
			direction = 0;
		if (delta < 0)
			direction = -1;
		if (Replication.IsServer())
			RpcAsk_GRAYStepShelf(wearer, vehicle, id, direction, speaker);
		else
			Rpc(RpcAsk_GRAYStepShelf, wearer, vehicle, id, direction, speaker);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYStepShelf(RplId wearer, RplId vehicle, int id, int direction, bool speaker)
	{
		IEntity actor = GetControlledEntity();
		if (!Replication.IsServer() || !actor || wearer == RplId.Invalid() || wearer != GRAY_SpeakerReceiver.DeviceId(actor)
			|| direction < -1 || direction > 1 || (id != GRAY_EASIPKey.SELECTOR && id != GRAY_EASIPKey.FREQ
			&& id != GRAY_EASIPKey.LS_POWER && id != GRAY_EASIPKey.LS_VOLUME))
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
			station.Unit().StepShelf(actor, id, direction, speaker);
	}
}

//! An ASIP occupies one physical set and has one carrier. Existing multi-dial
//! sets and intercoms keep their original behavior, network and power policy.
modded class GRAY_RackUnit
{
	protected ref GRAY_ASIPMachine m_ASIP;
	protected bool m_bPortable;
	protected IEntity m_Mount;

	IEntity Housing()
	{
		return m_Mount;
	}

	protected void Place()
	{
		if (m_Mount || !m_Station || (m_iSlot && m_Station.RackRadio == GRAY_VehicleStation.ASIP_ENDPOINT))
			return;
		m_Mount = GRAY_ASIPPosition.Attach(m_Station.GetOwner());
		if (m_Mount)
			Mirror();
	}

	protected void Mirror()
	{
		if (!m_Mount || !m_ASIP)
			return;
		GRAY_ASIPHousing display = GRAY_ASIPHousing.Cast(m_Mount.FindComponent(GRAY_ASIPHousing));
		if (display)
			display.Mirror(this, m_ASIP, m_Station.HasSupply());
	}

	// A change to vehicle supply can originate outside the radio.
	override protected void Publish()
	{
		if (m_ASIP && (m_Speaker || m_ASIP.SpeakerOn()))
			SyncLS();
		super.Publish();
		Mirror();
	}

	void AttachManpack(GRAY_ASIPMachine rt)
	{
		m_bPortable = true;
		m_ASIP = rt;
		// The installed set has a net even before the first driver takes a
		// seat. An authorized exterior operator can monitor it from J5.
		if (rt.Portable() && rt.Portable().Dial())
		{
			m_Network = rt.Portable().Dial().GetRadio().GetEncryptionKey();
			m_Tuned.Clear();
			m_Tuned.Insert(rt.Portable().Dial().GetFrequency());
		}
		rt.Mount(this, false);
		Place();
	}

	bool HasManpack()
	{
		return m_bPortable;
	}

	//------------------------------------------------------------------------------------------------
	//! An unassigned truck may change faction. Its removable radio must never silently
	//! adopt a new network, including after the last user has left the vehicle.
	override bool Available(string key)
	{
		if (m_bPortable)
		{
			if (!m_ASIP || !m_ASIP.Portable() || !m_ASIP.Portable().Dial())
				return false;
			if (m_ASIP.Portable().Dial().GetRadio().GetEncryptionKey() != key)
				return false;
		}
		return super.Available(key);
	}

	void Unplug()
	{
		m_bKnobOn = false;
		Publish();
		foreach (GRAY_VehicleEndpoint terminal : m_Terminals)
		{
			if (terminal && terminal.Crew())
				RackPTT.Disconnect(terminal.Crew());
		}
		m_ASIP = null;
		m_bPortable = false;
		if (m_Mount && !m_Mount.IsDeleted())
			SCR_EntityHelper.DeleteEntityAndChildren(m_Mount);
		m_Mount = null;
	}

	GRAY_ASIPMachine ASIPMachine()
	{
		return m_ASIP;
	}

	// Initialize once per installation. A crew change must not erase a memory.
	override void Initialize(string key, int first, BaseRadioComponent radio)
	{
		super.Initialize(key, first, radio);
		if (!radio || radio.TransceiversCount() != 1)
			return;

		GRAY_ASIPConsole console = GRAY_ASIPConsole.Find(radio.GetOwner());
		if (!console)
			return;
		if (m_ASIP)
		{
			ASIPChanged(m_ASIP);
			return;
		}

		BaseTransceiver dial = radio.GetTransceiver(0);
		int model;
		int fit = console.Terminal().GRAY_RackFit(dial, model);
		m_ASIP = new GRAY_ASIPMachine();
		m_ASIP.Issue(GRAY_ASIPSet.DialStep(Frequency(0)), GRAY_RadioKit.Power(fit, model), m_bKnobOn);
		m_ASIP.Mount(this, console.Amplifier);
		Place();
	}

	void ASIPChanged(GRAY_ASIPMachine source)
	{
		if (!source || m_ASIP != source)
			return;
		int khz = source.Frequency();
		if (khz && m_Tuned.Count())
			m_Tuned[0] = khz;
		m_bKnobOn = source.InService();
		m_iPowerMW = source.Milliwatts();
		if (m_Speaker)
		{
			int code = GRAY_RadioHardware.ASIP;
			if (source.Function() == GRAY_EASIPFunction.SQ_OFF)
				code = GRAY_RadioHardware.ASIP_NO_TONE;
			m_Speaker.Profile = (m_Speaker.Profile & ~GRAY_SpeakerReceiver.ModelBits(15)) | GRAY_SpeakerReceiver.ModelBits(code);
			m_Speaker.Fit = GRAY_RadioKit.Pack(m_iPowerMW, GRAY_RadioKit.Aerial(m_Speaker.Fit, GRAY_RadioHardware.ASIP, true));
		}
		Publish();
	}

	override protected void Apply(GRAY_VehicleEndpoint terminal, bool on)
	{
		super.Apply(terminal, on);
		if (m_ASIP)
		{
			GRAY_ASIPConsole console = GRAY_ASIPConsole.Find(terminal.GetOwner());
			if (console)
				console.Show(m_ASIP, m_Station.HasSupply());
		}
	}

	override void Switched(GRAY_VehicleEndpoint from, bool on)
	{
		if (!m_ASIP)
		{
			super.Switched(from, on);
			return;
		}
		if (m_bSyncing || !from)
			return;
		if (from.Controls(this) && m_ASIP.Feed())
			m_ASIP.Switch(on);
		else
			m_ASIP.AfterNative();
	}

	override void Tuned(GRAY_VehicleEndpoint from, BaseTransceiver dial, int after)
	{
		if (!m_ASIP)
		{
			super.Tuned(from, dial, after);
			return;
		}
		if (m_bSyncing || !from || from.DialIndex(dial) != 0 || Frequency(0) == after)
			return;
		if (from.Controls(this))
			m_ASIP.Tune(after);
		else
			m_ASIP.AfterNative();
	}

	override bool StepPower(GRAY_VehicleEndpoint terminal, BaseTransceiver dial)
	{
		if (!m_ASIP)
			return super.StepPower(terminal, dial);
		return Live() && terminal && terminal.Controls(this) && terminal.DialIndex(dial) == 0 && m_ASIP.Operate(GRAY_EASIPKey.POWER, 1);
	}

	// G already verified the station, powered native dial and current operator.
	int ToggleLS(BaseTransceiver dial)
	{
		if (!m_ASIP || !dial || !dial.GetRadio() || !dial.GetRadio().IsPowered() || !Live()
			|| !m_ASIP.Operate(GRAY_EASIPKey.LS_POWER, 0))
			return -1;
		if (!m_ASIP.SpeakerOn())
			return 0;
		if (m_Speaker)
			return 1;
		// Full public source budget. Do not report or leave a new live output.
		m_ASIP.Operate(GRAY_EASIPKey.LS_POWER, 0);
		return -1;
	}

	void StepLS(int delta)
	{
		m_iSpeakerLevel = Math.ClampInt(m_iSpeakerLevel + delta, 0, GRAY_ListenerSettings.MAX_DIAL_LEVEL);
		if (m_Speaker)
			m_Speaker.SetOutput(m_iSpeakerLevel);
	}

	// Public G-wheel changes arrive through the same source and physical dial.
	override void SetSpeaker(GRAY_RadioSpeaker source)
	{
		super.SetSpeaker(source);
		if (!m_ASIP)
			return;
		foreach (GRAY_VehicleEndpoint terminal : m_Terminals)
		{
			if (!terminal)
				continue;
			GRAY_ASIPConsole c = GRAY_ASIPConsole.Find(terminal.GetOwner());
			if (c)
				c.Show(m_ASIP, m_Station && m_Station.HasSupply());
		}
		Mirror();
	}

	protected void SyncLS()
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (!mode || !Replication.IsServer())
			return;
		bool active = m_ASIP.SpeakerOn() && Live() && GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS);
		if (active == (m_Speaker != null) && (!active || m_Speaker.Key == m_Network))
			return;
		mode.GRAY_Loudspeaker(this, active);
	}

	BaseTransceiver InstalledDial()
	{
		foreach (GRAY_VehicleEndpoint terminal : m_Terminals)
		{
			if (terminal && terminal.Device() && terminal.Device().TransceiversCount())
				return terminal.Device().GetTransceiver(0);
		}
		return null;
	}
}

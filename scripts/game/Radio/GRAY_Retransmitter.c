// Optional marker on a destructible second box. A one-piece field case
// needs only the damage events of its root.
class GRAY_CompanionSetClass : ScriptComponentClass {}

class GRAY_CompanionSet : ScriptComponent
{
	GRAY_Retransmitter Site;

	override void OnDelete(IEntity owner)
	{
		if (Site && GetGame() && GetGame().GetWorld())
			Site.CompanionLost();
		super.OnDelete(owner);
	}
}

// A placed station is opt-in. Stock Conflict towers retain their native
// coverage graph and key policy. A station is never a player or a microphone.
[ComponentEditorProps(category: "Voice Slider", description: "Two linked single-channel FM sets on one network")]
class GRAY_RetransmitterClass : ScriptComponentClass {}

class GRAY_Retransmitter : ScriptComponent
{
	[Attribute("", UIWidgets.Auto, "Set A, first dial")]
	protected ref GRAY_SiteFeed m_A;

	[Attribute("", UIWidgets.Auto, "Set B, second dial")]
	protected ref GRAY_SiteFeed m_B;

	[Attribute("0", UIWidgets.CheckBox, "Use the amplified column of the SINCGARS installation guide for this site")]
	protected bool m_bAmplified;

	[Attribute("1", UIWidgets.CheckBox, "Check single-channel installation spacing. Disable for an engineered installation with independent isolation.")]
	protected bool m_bCheckSpacing;

	[Attribute("1", UIWidgets.CheckBox, "Link both directions. Off makes set A the only input.")]
	protected bool m_bTwoWay;

	[Attribute("0", UIWidgets.CheckBox, "Field installation. Both sets require a physically connected standalone antenna instead of an authored feed.")]
	protected bool m_bFieldCables;

	protected BaseRadioComponent m_Radio;
	protected SCR_DamageManagerComponent m_Cabinet;
	protected GRAY_CompanionSet m_Other;
	protected SCR_DamageManagerComponent m_OtherDamage;
	protected bool m_bMissingSet;
	protected ref GRAY_RetransmissionPort m_First;
	protected ref GRAY_RetransmissionPort m_Second;
	protected ref map<int, ref GRAY_RetransmissionCall> m_Calls;
	protected ref set<SCR_PlayerController> m_Listeners;
	protected ref GRAY_RadioCapture m_Contest;
	protected ref GRAY_FMParts m_Noise;
	protected GRAY_RetransmissionCall m_Current;
	protected float m_fNextAudience;
	protected bool m_bRunning;
	protected bool m_bWired;
	protected float m_fSinad;
	protected static ref map<BaseRadioComponent, GRAY_Retransmitter> s_Sites;

	//------------------------------------------------------------------------------------------------
	static GRAY_Retransmitter ForRadio(BaseRadioComponent radio)
	{
		if (s_Sites && radio)
			return s_Sites.Get(radio);
		return null;
	}

	static bool Destroyed(IEntity entity)
	{
		SCR_DamageManagerComponent health = SCR_DamageManagerComponent.Cast(entity.FindComponent(SCR_DamageManagerComponent));
		if (health && health.GetState() == EDamageState.DESTROYED)
			return true;
		SCR_DestructionMultiPhaseComponent prop = SCR_DestructionMultiPhaseComponent.Cast(entity.FindComponent(SCR_DestructionMultiPhaseComponent));
		return prop && prop.IsDestroyed();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		if (Replication.IsServer() && !SCR_Global.IsEditMode())
			SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		if (!Replication.IsServer())
			return;
		m_Radio = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		m_First = new GRAY_RetransmissionPort();
		m_Second = new GRAY_RetransmissionPort();
		if (!m_Radio || m_Radio.TransceiversCount() != 2
			|| !RadioTransceiver.Cast(m_Radio.GetTransceiver(0)) || !RadioTransceiver.Cast(m_Radio.GetTransceiver(1))
			|| !m_First.Configure(this, m_Radio.GetTransceiver(0), m_A, m_bFieldCables)
			|| !m_Second.Configure(this, m_Radio.GetTransceiver(1), m_B, m_bFieldCables))
		{
			GRAY_VoiceLog.Warn("site.config", "A retransmission site requires two ordinary FM dials and two equipment profiles.");
			return;
		}
		if (!s_Sites)
			s_Sites = new map<BaseRadioComponent, GRAY_Retransmitter>();
		s_Sites.Set(m_Radio, this);
		m_Radio.m_OnPowerChanged.Insert(Power);
		m_Radio.m_OnTansceiverFrequencyChangedInvoker.Insert(Retune);
		m_Radio.m_OnEncryptionKeyChanged.Insert(ChangeNet);
		m_Cabinet = SCR_DamageManagerComponent.Cast(owner.FindComponent(SCR_DamageManagerComponent));
		if (m_Cabinet)
			m_Cabinet.GetOnDamageStateChanged().Insert(CabinetChanged);
		for (IEntity item = owner.GetChildren(); item; item = item.GetSibling())
		{
			m_Other = GRAY_CompanionSet.Cast(item.FindComponent(GRAY_CompanionSet));
			if (!m_Other)
				continue;
			m_Other.Site = this;
			m_OtherDamage = SCR_DamageManagerComponent.Cast(item.FindComponent(SCR_DamageManagerComponent));
			if (m_OtherDamage)
				m_OtherDamage.GetOnDamageStateChanged().Insert(CabinetChanged);
			break;
		}
		m_bWired = true;
		// SetRange requires a fully inserted host. Keep this transport
		// envelope separate from the two physical antenna gains.
		GetGame().GetCallqueue().CallLater(Install, 0, false);
	}

	protected void Install()
	{
		if (!m_Radio || !m_bWired)
			return;
		GRAY_RadioReach.Apply(m_Radio);
		Available();
	}

	//------------------------------------------------------------------------------------------------
	protected void Disconnect()
	{
		if (m_First)
			m_First.Disconnect();
		if (m_Second)
			m_Second.Disconnect();
	}

	// Two independent sockets. The field version has no implicit tower.
	// A cable remains connected across power cycles and bad frequency pairs.
	[RplProp()]
	protected RplId m_PlugA = RplId.Invalid();
	[RplProp()]
	protected RplId m_PlugB = RplId.Invalid();
	// The low bits identify the connected ends. A version changes even
	// when an operator replaces a mast before the next network update.
	[RplProp(onRplName: "CablesChanged")]
	protected int m_iConnected;
	protected ref ScriptInvoker m_OnCables;
	protected bool m_bCablesDirty;

	// Read only. The mast may stream in later than the switchboard. Never
	// infer its position by looking for a nearby or similarly named object.
	IEntity AntennaEntity(int side)
	{
		if (!Connected(side))
			return null;
		if (Replication.IsServer())
		{
			if (!side && m_First && m_First.Mast)
				return m_First.Mast.GetOwner();
			if (side && m_Second && m_Second.Mast)
				return m_Second.Mast.GetOwner();
			return null;
		}
		IEntity entity;
		if (!side)
			entity = GRAY_SpeakerReceiver.Resolve(m_PlugA);
		else
			entity = GRAY_SpeakerReceiver.Resolve(m_PlugB);
		if (GRAY_GroundAntenna.Of(entity))
			return entity;
		return null;
	}

	ScriptInvoker GetOnCablesChanged()
	{
		if (!m_OnCables)
			m_OnCables = new ScriptInvoker();
		return m_OnCables;
	}

	protected void CablesChanged()
	{
		if (m_OnCables)
			m_OnCables.Invoke(this);
	}

	void CableChanged()
	{
		m_bCablesDirty = true;
	}

	protected void PublishCables()
	{
		if (!m_bCablesDirty || !m_bWired)
			return;
		m_bCablesDirty = false;
		int ends;
		RplId a = RplId.Invalid();
		RplId b = RplId.Invalid();
		if (m_First.Mast)
		{
			ends = 1;
			a = GRAY_SpeakerReceiver.DeviceId(m_First.Mast.GetOwner());
		}
		if (m_Second.Mast)
		{
			ends = ends | 2;
			b = GRAY_SpeakerReceiver.DeviceId(m_Second.Mast.GetOwner());
		}
		if ((m_iConnected & 3) == ends && a == m_PlugA && b == m_PlugB)
			return;
		m_PlugA = a;
		m_PlugB = b;
		m_iConnected = ((m_iConnected & ~3) + 4) | ends;
		Replication.BumpMe();
		CablesChanged();
	}

	bool FieldCables() { return m_bFieldCables; }

	bool Accepts(int side, GRAY_GroundAntenna mast)
	{
		if (!mast || !m_bFieldCables || side < 0 || side > 1)
			return false;
		GRAY_SiteFeed feed = m_A;
		if (side == 1)
			feed = m_B;
		BaseRadioComponent radio = BaseRadioComponent.Cast(GetOwner().FindComponent(BaseRadioComponent));
		if (!feed || !feed.Kit || !radio || radio.TransceiversCount() != 2 || mast.Port)
			return false;
		return feed.Accepts(feed.Kit.Resolve(radio.GetTransceiver(side)), mast);
	}

	bool Connected(int side)
	{
		return side >= 0 && side <= 1 && (m_iConnected & (1 << side)) != 0;
	}

	protected GRAY_RetransmissionPort Socket(int side)
	{
		if (!m_bWired || !m_bFieldCables)
			return null;
		if (side == 0)
			return m_First;
		if (side == 1)
			return m_Second;
		return null;
	}

	// Server mission code may install a free mast. An operator may bring
	// the end of a cable they actually hold. No scans or client-supplied gain.
	bool Connect(int side, GRAY_GroundAntenna mast, IEntity user = null)
	{
		if (!Replication.IsServer() || !GetOwner() || !mast || Broken())
			return false;
		GRAY_RetransmissionPort port = Socket(side);
		if (!port || port.Mast || !port.Suitable(GetOwner(), mast))
			return false;
		if (user)
		{
			SCR_VoNComponent carrier = SCR_VoNComponent.Cast(user.FindComponent(SCR_VoNComponent));
			if (!carrier || !GRAY_RetransmitSwitch.AtControls(user, GetOwner()) || !carrier.GRAY_GiveMast(mast))
				return false;
		}
		else if (mast.IsTaken())
			return false;
		port.Mast = mast;
		mast.Cable(this);
		CableChanged();
		Available();
		return true;
	}

	bool Unplug(int side)
	{
		if (!Replication.IsServer())
			return false;
		GRAY_RetransmissionPort port = Socket(side);
		if (!port || !Connected(side))
			return false;
		Stop();
		port.Disconnect();
		Available();
		return true;
	}

	void LostAntenna(GRAY_GroundAntenna mast)
	{
		if (!m_bWired || !Replication.IsServer() || !mast || !GetOwner())
			return;
		GRAY_RetransmissionPort port;
		if (m_First.Mast == mast)
			port = m_First;
		else if (m_Second.Mast == mast)
			port = m_Second;
		if (!port)
			return;
		Stop();
		port.Disconnect();
		PublishCables();
		// A child pending deletion can still be in the hierarchy this frame.
		if (m_Radio && m_Radio.IsPowered())
		{
			m_iFault = GRAY_ESiteFault.ANTENNA;
			Replication.BumpMe();
		}
	}

	void CompanionLost()
	{
		if (m_bWired && Replication.IsServer())
		{
			m_bMissingSet = true;
			CabinetChanged(EDamageState.DESTROYED);
		}
	}

	protected bool Broken()
	{
		return m_bMissingSet || (m_Cabinet && m_Cabinet.GetState() == EDamageState.DESTROYED)
			|| (m_OtherDamage && m_OtherDamage.GetState() == EDamageState.DESTROYED);
	}

	protected void CabinetChanged(EDamageState state)
	{
		if (!m_bWired)
			return;
		if (state == EDamageState.DESTROYED)
		{
			Stop();
			Disconnect();
		}
		Available();
	}

	// Clients can read the last server decision at the controls. No
	// mission-wide transmitter IDs, locations or player names are broadcast.
	[RplProp()]
	protected int m_iFault = GRAY_ESiteFault.CONFIG;
	protected ref ScriptInvoker m_OnCarrier;
	protected int m_iLastCarrier;
	protected int m_iLastOutput;
	[RplProp()]
	protected int m_iDirection;

	// The local panel only needs an idle, A-to-B or B-to-A indication.
	int Direction() { return m_iDirection; }

	int Fault() { return m_iFault; }

	static bool Compatible(BaseRadioComponent station, BaseTransceiver source, int side)
	{
		if (!station || !station.IsPowered() || station.TransceiversCount() != 2 || side < 0 || side > 1
			|| !source || !source.GetRadio() || !source.GetRadio().IsPowered() || source.GetRadio() == station
			|| !UsableNet(station.GetEncryptionKey()) || source.GetRadio().GetEncryptionKey() != station.GetEncryptionKey()
			|| !GRAY_RadioKit.FMChannel(source, source.GetFrequency()))
			return false;
		BaseTransceiver dial = station.GetTransceiver(side);
		return dial && GRAY_FrequencyEntry.OnDial(source.GetFrequency(), dial.GetMinFrequency(), dial.GetMaxFrequency(), dial.GetFrequencyResolution());
	}

	static bool UsableNet(string key)
	{
		return !key.IsEmpty() && key != GRAY_SpectatorVoice.KEY;
	}

	// Optional server integration. Observers get the site and the two
	// frequencies only on acquisition, direction change or loss (0/0).
	ScriptInvoker GetOnCarrierChanged()
	{
		if (!m_OnCarrier)
			m_OnCarrier = new ScriptInvoker();
		return m_OnCarrier;
	}

	protected void Notify(int input, int output)
	{
		if (input == m_iLastCarrier && output == m_iLastOutput)
			return;
		m_iLastCarrier = input;
		m_iLastOutput = output;
		int direction;
		if (input && m_Current)
		{
			direction = 1;
			if (m_Current.Input == m_Second)
				direction = 2;
		}
		if (direction != m_iDirection)
		{
			m_iDirection = direction;
			if (m_bWired)
				Replication.BumpMe();
		}
		if (m_OnCarrier)
			m_OnCarrier.Invoke(this, input, output);
	}

	//------------------------------------------------------------------------------------------------
	protected int CheckSite()
	{
		if (!m_bWired || !m_Radio || !GetOwner() || !m_First.Dial || !m_Second.Dial)
			return GRAY_ESiteFault.CONFIG;
		if (Broken())
			return GRAY_ESiteFault.STOPPED;
		// Physical cables are independent of tuning and power. Resolve both
		// ends even when the first mast is missing or has been destroyed.
		bool installedA = m_First.Locate(GetOwner());
		bool installedB = m_Second.Locate(GetOwner());
		if (!m_Radio.IsPowered())
			return GRAY_ESiteFault.OFF;
		if (m_First.Dial.IsMuted() || m_Second.Dial.IsMuted())
			return GRAY_ESiteFault.STOPPED;
		if (!GRAY_Features.Enabled(GRAY_Features.CUSTOM_VOICE_PROCESSING))
			return GRAY_ESiteFault.UNSUITABLE;
		if (!UsableNet(m_Radio.GetEncryptionKey()))
			return GRAY_ESiteFault.NO_NET;
		int a = m_First.Dial.GetFrequency();
		int b = m_Second.Dial.GetFrequency();
		if (a == b || a <= 0 || b <= 0 || GRAY_VehicleEndpoint.IsChannel(a) || GRAY_VehicleEndpoint.IsChannel(b))
			return GRAY_ESiteFault.CHANNEL;
		if (!installedA || !installedB)
			return GRAY_ESiteFault.ANTENNA;
		if (!m_First.InBand() || !m_Second.InBand())
			return GRAY_ESiteFault.BAND;
		if (!m_bCheckSpacing)
			return GRAY_ESiteFault.READY;
		float distance = vector.Distance(m_First.ReferencePoint(), m_Second.ReferencePoint());
		return GRAY_RetransmissionSpacing.Check(a, b, m_First.Model, m_Second.Model, distance, m_bAmplified, m_bTwoWay);
	}

	bool Available()
	{
		if (Replication.IsServer())
		{
			int reason = CheckSite();
			if (m_iFault != reason)
			{
				m_iFault = reason;
				Replication.BumpMe();
			}
			if (m_bCablesDirty)
				PublishCables();
		}
		return m_iFault == GRAY_ESiteFault.READY;
	}

	protected void Power(bool powered)
	{
		Stop();
		Available();
	}

	protected void Retune(BaseTransceiver dial, int previous, int current)
	{
		if (previous == current)
			return;
		Stop();
		Available();
	}

	protected void ChangeNet(string key)
	{
		Stop();
		Available();
	}

	//------------------------------------------------------------------------------------------------
	// A native delivery of a validated operator report is the only start.
	// A site probe or a retransmitted sound never enters here.
	void Receive(GRAY_RelayMessage message, BaseTransceiver dial, int frequency)
	{
		if (!Replication.IsServer() || !message || !dial || !m_bWired || !m_Radio || dial.GetRadio() != m_Radio
			|| dial.GetFrequency() != frequency || !GRAY_Features.Enabled(GRAY_Features.CUSTOM_VOICE_PROCESSING))
			return;
		BaseTransceiver source;
		IEntity body;
		GRAY_HardwareMessage hardware = GRAY_HardwareMessage.Cast(message);
		bool permission = hardware != null;
		if (hardware)
		{
			source = hardware.Source;
			body = hardware.Body;
		}
		else
		{
			// Foreign same-channel energy may spoil a call. Neither its
			// packets nor its identity are ever forwarded to listeners.
			GRAY_RivalMessage rival = GRAY_RivalMessage.Cast(message);
			if (!GRAY_RivalMessage.Enabled || !rival || !rival.Report || rival.Report.KHz != frequency
				|| rival.TargetKey != m_Radio.GetEncryptionKey())
				return;
			source = rival.Report.Source;
			body = rival.Report.Body;
		}
		if (!source || !body || !source.GetRadio() || source.GetRadio() == m_Radio || source.GetFrequency() != frequency)
			return;
		GRAY_RetransmissionPort input = m_First;
		if (dial != m_First.Dial)
		{
			if (!m_bTwoWay || dial != m_Second.Dial)
				return;
			input = m_Second;
		}
		float now = GetGame().GetWorld().GetWorldTime();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(message.Sender));
		if (!pc || !pc.GRAY_StillKeyed(source, body, frequency, now)
			|| permission != (m_Radio.GetEncryptionKey() == source.GetRadio().GetEncryptionKey()))
			return;
		if (!m_bRunning)
		{
			if (!Available())
				return;
			if (!m_Calls)
			{
				m_Calls = new map<int, ref GRAY_RetransmissionCall>();
				m_Listeners = new set<SCR_PlayerController>();
				m_Contest = new GRAY_RadioCapture();
				m_Noise = new GRAY_FMParts();
			}
			m_bRunning = true;
			GetGame().GetCallqueue().CallLater(Step, GRAY_FieldLink.REFRESH_MS, true);
		}
		GRAY_RetransmissionCall call = m_Calls.Get(message.Sender);
		if (call && call.Source == source && call.Body == body && call.Input == input && call.SameNet == permission)
			return;
		call = new GRAY_RetransmissionCall();
		call.Owner = pc;
		call.SameNet = permission;
		call.Source = source;
		call.Body = body;
		call.Input = input;
		call.Link.Sender = message.Sender;
		call.Link.KHz = frequency;
		call.Link.Dial = dial;
		m_Calls.Set(message.Sender, call);
		pc.GRAY_JoinedSite(this);
		// Finish the current native delivery before publishing a second leg.
		// Simultaneous key downs share one contest, independent of callback order.
		Queue();
	}

	protected bool m_bQueued;
	protected void Queue()
	{
		if (m_bQueued || !m_bRunning)
			return;
		m_bQueued = true;
		GetGame().GetCallqueue().CallLater(StartCall, 0, false);
	}

	protected void StartCall()
	{
		m_bQueued = false;
		Step();
	}

	void Released(SCR_PlayerController pc)
	{
		if (!m_bRunning)
			return;
		GRAY_RetransmissionCall call = m_Calls.Get(pc.GetPlayerId());
		if (!call || call.Owner != pc)
			return;
		if (call == m_Current)
			CloseOutput();
		m_Calls.Remove(pc.GetPlayerId());
		if (m_Calls.IsEmpty())
			Stop();
		else
			Queue();
	}

	//------------------------------------------------------------------------------------------------
	// First usable direction holds the cable. Within that direction FM
	// capture is based on received power, including antenna and terrain.
	protected GRAY_RetransmissionCall Choose()
	{
		GRAY_RetransmissionCall a;
		GRAY_RetransmissionCall b;
		foreach (int sender, GRAY_RetransmissionCall call : m_Calls)
		{
			if (!call.Decodable || !call.Open)
				continue;
			if (call.Input == m_First)
			{
				if (Stronger(call, a))
					a = call;
			}
			else if (Stronger(call, b))
				b = call;
		}
		// A strong but buried signal is not a usable direction. If it
		// fails recovery, try the other receiver before declaring silence.
		bool preferB = b && Stronger(b, a);
		if (a && b && m_Current && m_Current.Open && m_Current.Decodable)
			preferB = m_Current.Input == m_Second;
		if (preferB)
		{
			if (Recover(b))
				return b;
			if (a && Recover(a))
				return a;
		}
		else if (a)
		{
			if (Recover(a))
				return a;
			if (b && Recover(b))
				return b;
		}
		else
		{
			m_Contest.Reset();
			m_fSinad = 0;
			m_Noise.Clear();
		}
		return null;
	}

	protected bool Stronger(GRAY_RetransmissionCall candidate, GRAY_RetransmissionCall leader)
	{
		if (!leader || candidate.Signal > leader.Signal)
			return true;
		if (candidate.Signal != leader.Signal || leader == m_Current)
			return false;
		return candidate == m_Current || candidate.Link.Sender < leader.Link.Sender;
	}

	protected bool Recover(GRAY_RetransmissionCall best)
	{
		m_Contest.Reset();
		if (GRAY_RivalMessage.Enabled)
		{
			foreach (int sender, GRAY_RetransmissionCall other : m_Calls)
			{
				if (other != best && other.Input == best.Input && other.Link.Ready)
					m_Contest.Add(other.Signal, sender);
			}
			m_Contest.Resolve(best.Signal);
		}
		GRAY_FieldLink link = best.Link;
		m_Noise.Clear();
		m_fSinad = GRAY_RadioHardware.Voice(link.ReceivedDbm + link.Real.Total - link.Base, link.TxModel, link.RxModel, m_Contest.Ratio, m_Noise);
		return m_fSinad >= GRAY_RadioHardware.BURIED;
	}

	protected void Step()
	{
		if (!m_bRunning)
			return;
		if (!Available())
		{
			Stop();
			return;
		}
		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		int started;
		if (window)
			started = System.GetTickCount();
		float now = GetGame().GetWorld().GetWorldTime();
		int needed;
		for (int i = m_Calls.Count() - 1; i >= 0; i--)
		{
			GRAY_RetransmissionCall call = m_Calls.GetElement(i);
			if (!call.Valid(now))
			{
				if (call == m_Current)
					CloseOutput();
				if (call.Owner)
					call.Owner.GRAY_LeftSite(this);
				m_Calls.Remove(m_Calls.GetKey(i));
				continue;
			}
			call.Decodable = call.SameNet && GRAY_RadioKit.FMChannel(call.Source, call.Link.KHz);
			if (call.Decodable)
			{
				if (call.Input == m_First)
					needed = needed | 1;
				else
					needed = needed | 2;
			}
		}
		// No terrain work for a foreign carrier on a quiet receiver. Keep
		// its lease so a later wanted signal sees that interference immediately.
		bool skyReady;
		foreach (int player, GRAY_RetransmissionCall candidate : m_Calls)
		{
			if (now < candidate.Next || (!candidate.Decodable && (!GRAY_RivalMessage.Enabled || !needed)))
				continue;
			if ((candidate.Input == m_First && !(needed & 1)) || (candidate.Input == m_Second && !(needed & 2)))
				continue;
			if (!skyReady && GRAY_RadioRealism.Any())
			{
				GRAY_RadioSky.Update(GetOwner().GetWorld(), candidate.Input.Origin);
				skyReady = true;
			}
			candidate.Measure(now);
			if (window)
				window.SiteLinks++;
		}
		if (m_Calls.IsEmpty())
			Stop();
		else
			Publish(Choose(), now);
		if (window)
		{
			window.SiteSteps++;
			int elapsed = window.Measure(started);
			window.SiteMs += elapsed;
			window.DispatchMs += elapsed;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Recheck the current destination on every active pass. Only a new
	// carrier or a periodic refresh needs a native listener discovery.
	protected void Publish(GRAY_RetransmissionCall best, float now)
	{
		if (best != m_Current)
		{
			CloseOutput(!best);
			m_Current = best;
		}
		if (!best)
			return;
		for (int i = m_Listeners.Count() - 1; i >= 0; i--)
		{
			SCR_PlayerController pc = m_Listeners[i];
			if (!pc || !pc.GRAY_UpdateReturn(this, now))
				m_Listeners.Remove(i);
		}
		if (now < m_fNextAudience)
			return;
		m_fNextAudience = now + GRAY_HardwareHint.HORIZON;
		GRAY_RetransmissionPort output = Output();
		GRAY_SiteProbe probe = new GRAY_SiteProbe();
		probe.Station = this;
		probe.Sender = best.Link.Sender;
		probe.SetEncryptionKey(m_Radio.GetEncryptionKey());
		output.Dial.BeginTransmission(probe);
		if (GRAY_RadioWindow.Active)
			GRAY_RadioWindow.Active.SiteProbes++;
		Notify(best.Link.KHz, output.Dial.GetFrequency());
	}

	bool Offer(SCR_PlayerController pc, RplId device, int index, int freq)
	{
		if (!m_Current || pc == m_Current.Owner || m_Listeners.Contains(pc))
			return true;
		if (!pc.GRAY_StartReturn(this, device, index, freq))
			return false;
		m_Listeners.Insert(pc);
		if (GRAY_RadioWindow.Active)
			GRAY_RadioWindow.Active.SiteReturns++;
		return true;
	}

	GRAY_RetransmissionPort Output()
	{
		if (!m_Current)
			return null;
		if (m_Current.Input == m_First)
			return m_Second;
		return m_First;
	}

	GRAY_RetransmissionCall Current() { return m_Current; }
	float Sinad() { return m_fSinad; }
	float Lead() { return m_Contest.Lead; }
	GRAY_FMParts Noise() { return m_Noise; }

	//------------------------------------------------------------------------------------------------
	protected void CloseOutput(bool idle = true)
	{
		m_Current = null;
		m_fNextAudience = 0;
		if (!m_Listeners)
			return;
		foreach (SCR_PlayerController pc : m_Listeners)
		{
			if (pc)
				pc.GRAY_EndReturn(this);
		}
		m_Listeners.Clear();
		if (idle)
			Notify(0, 0);
	}

	protected void Stop()
	{
		if (!m_bRunning)
			return;
		m_bRunning = false;
		m_bQueued = false;
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(Step);
			GetGame().GetCallqueue().Remove(StartCall);
		}
		CloseOutput();
		foreach (int sender, GRAY_RetransmissionCall call : m_Calls)
		{
			if (call.Owner)
				call.Owner.GRAY_LeftSite(this);
		}
		m_Calls.Clear();
	}

	override void OnDelete(IEntity owner)
	{
		if (m_bWired)
		{
			if (GetGame() && GetGame().GetCallqueue())
				GetGame().GetCallqueue().Remove(Install);
			m_bWired = false;
			if (m_Cabinet)
				m_Cabinet.GetOnDamageStateChanged().Remove(CabinetChanged);
			if (m_Other)
				m_Other.Site = null;
			if (m_OtherDamage)
				m_OtherDamage.GetOnDamageStateChanged().Remove(CabinetChanged);
			if (s_Sites)
			{
				s_Sites.Remove(m_Radio);
				if (s_Sites.IsEmpty())
					s_Sites = null;
			}
			if (m_Radio)
			{
				m_Radio.m_OnPowerChanged.Remove(Power);
				m_Radio.m_OnTansceiverFrequencyChangedInvoker.Remove(Retune);
				m_Radio.m_OnEncryptionKeyChanged.Remove(ChangeNet);
			}
			Stop();
			Disconnect();
		}
		super.OnDelete(owner);
	}
}

// Has no hardware report or audio payload and cannot key another station.
class GRAY_SiteProbe : GRAY_RelayMessage
{
	GRAY_Retransmitter Station;

	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		// An incompatible dial, an intercom proxy or a private speaker
		// must not consume the only offer for a second eligible radio.
		if (Station && !Station.Offer(pc, receiverId, index, freq))
			Delivered.RemoveItem(pc.GetPlayerId());
	}
}

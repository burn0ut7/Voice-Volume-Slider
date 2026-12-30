modded class SCR_PlayerController
{
	static const ResourceName GRAY_LISTENER = "{4B78B49D71502071}Prefabs/Radio_VoiceListener.et";

	protected BaseRadioComponent m_GRAYListening;
	protected GRAY_SpeakerReceiver m_GRAYReceiver;
	protected RplId m_GRAYProxyId = RplId.Invalid();
	protected BaseTransceiver m_GRAYProxyDial;
	protected float m_fGRAYNextSpeaker;
	protected ref GRAY_RelayBudget m_GRAYLevelChanges;
	protected float m_fGRAYNextListener;
	GRAY_RadioSpeaker GRAY_SpeakerSource;

	//------------------------------------------------------------------------------------------------
	void GRAY_RequestSpeaker(BaseTransceiver dial, bool adjust = false, int publicStep = 0)
	{
		if (this != GetGame().GetPlayerController() || !dial || !dial.GetRadio() || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return;
		BaseRadioComponent radio = dial.GetRadio();
		RplId id = GRAY_SpeakerReceiver.DeviceId(radio.GetOwner());
		if (id == RplId.Invalid())
			return;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (!slider)
			return;
		// A handheld's personal volume must never seed its public loudspeaker.
		int level = GRAY_TransceiverMix.NORMAL_LEVEL;
		if (!GRAY_HandheldRadioComponent.FromDial(dial))
			level = slider.RadioLevel(dial);
		if (adjust && publicStep)
			level = publicStep;
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			if (radio.GetTransceiver(i) != dial)
				continue;
			if (Replication.IsServer())
				RpcAsk_GRAYSpeaker(id, i, dial.GetFrequency(), level, adjust);
			else
				Rpc(RpcAsk_GRAYSpeaker, id, i, dial.GetFrequency(), level, adjust);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Only the current operator can set a dial step. Position, range,
	// hardware, key and audience remain server decisions.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYSpeaker(RplId id, int index, int frequency, int level, bool adjust)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (!Replication.IsServer() || !mode || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (level < -GRAY_ListenerSettings.MAX_DIAL_LEVEL || level > GRAY_ListenerSettings.MAX_DIAL_LEVEL || (level < 0 && !adjust))
			return;
		if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
		{
			if (adjust)
				return;
			level = 10;
		}
		if (adjust)
		{
			if (!m_GRAYLevelChanges)
				m_GRAYLevelChanges = new GRAY_RelayBudget();
			// Allow a full sweep of the twenty-step control in a second.
			if (!m_GRAYLevelChanges.Admit(now, 1, false, 32, 32))
				return;
		}
		else
		{
			if (now < m_fGRAYNextSpeaker)
				return;
			m_fGRAYNextSpeaker = now + 400;
		}
		IEntity body = GetControlledEntity();
		IEntity item = GRAY_SpeakerReceiver.Resolve(id);
		// Phone output belongs to the exchange. A private receiver can
		// never be converted to a public speaker through the field menu.
		if (!item || item.FindComponent(GRAY_V60Component) || item.FindComponent(GRAY_SpeakerReceiver) || !GRAY_RadioSpeaker.Alive(body))
			return;
		BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
		if (!radio || index < 0 || index >= radio.TransceiversCount() || radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return;
		BaseTransceiver dial = radio.GetTransceiver(index);
		if (!dial || dial.GetFrequency() != frequency || !radio.IsPowered())
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint)
		{
			SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
			if (!mic || mic.GRAY_ResolveVehicleRadio(endpoint.m_bRack, body, endpoint.Slot()) != radio || !endpoint.Allowed(body))
				return;
		}
		else if (!item.FindComponent(SCR_RadioComponent) || !GRAY_StillOwned(dial, body, frequency))
			return;
		bool panel = endpoint && endpoint.m_bRack;
		if (adjust && (panel || !endpoint))
		{
			// Apply a step at the shared control, so two operators never
			// overwrite each other with a stale copy of the public level.
			int before;
			if (panel)
				before = endpoint.SpeakerLevel(dial);
			else
				before = SCR_RadioComponent.GRAY_PublicLevel(dial);
			if (before < 0 || !level)
				return;
			level = Math.ClampInt(before + level, 0, GRAY_ListenerSettings.MAX_DIAL_LEVEL);
		}
		else if (level < 0)
			return;
		int result;
		if (panel && endpoint.RackUnit() && endpoint.RackUnit().HasLS())
		{
			if (index != 0)
				return;
			result = endpoint.RackUnit().AdjustLS(endpoint, adjust, level);
		}
		else if (adjust)
		{
			if (mode.GRAY_SetSpeakerLevel(body, dial, level))
			{
				if (endpoint && !panel)
					return;
				result = 1;
			}
			// The set may have stopped after power loss or a change of owner.
		}
		else
		{
			// Seed a new portable output once. Later public steps never
			// write through to a carrier's personal headset.
			int startLevel = level;
			if (!endpoint && (level == 0 || GRAY_HandheldRadioComponent.FromDial(dial)))
				startLevel = GRAY_TransceiverMix.NORMAL_LEVEL;
			result = mode.GRAY_ToggleSpeaker(body, dial, startLevel);
		}
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYSpeaker(result, id, index, level, adjust);
		else
			Rpc(RpcDo_GRAYSpeaker, result, id, index, level, adjust);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYSpeaker(int result, RplId id, int index, int level, bool adjust)
	{
		if (this != GetGame().GetPlayerController())
			return;
		IEntity item = GRAY_SpeakerReceiver.Resolve(id);
		GRAY_VehicleEndpoint terminal;
		if (item)
		{
			terminal = GRAY_VehicleEndpoint.Cast(item.FindComponent(GRAY_VehicleEndpoint));
			BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
			Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
			if (terminal && !terminal.m_bRack && slider && radio && index >= 0 && index < radio.TransceiversCount() && radio.GetTransceiver(index))
			{
				BaseTransceiver dial = radio.GetTransceiver(index);
				slider.GRAY_SpeakerState(dial, result > 0, level);
			}
			if (!terminal && !adjust && result > 0 && level == 0)
				level = GRAY_TransceiverMix.NORMAL_LEVEL;
		}
		GRAY_VoiceSliderDisplay hud = GRAY_VoiceSliderDisplay.GetInstance();
		if (!hud)
			return;
		if (adjust)
		{
			if (terminal && terminal.m_bRack && result > 0)
				hud.ShowLevel("Rack " + (terminal.Slot() + 1).ToString() + " speaker", level, GRAY_ListenerSettings.MAX_DIAL_LEVEL, (level * 10).ToString() + "%");
			else if (!terminal && result > 0)
				hud.ShowLevel("Speaker", 0, 0, (level * 10).ToString() + "%");
			return;
		}
		string state = "Off";
		if (result > 0)
			state = "On";
		else if (result < 0)
			state = "Unavailable";
		if (terminal && terminal.m_bRack)
			hud.ShowLevel("Rack " + (terminal.Slot() + 1).ToString() + " speaker", 0, 0, state);
		else if (!terminal && result > 0)
			hud.ShowLevel("Speaker On", 0, 0, (level * 10).ToString() + "%");
		else
			hud.ShowLevel("Speaker", 0, 0, state);
	}

	//------------------------------------------------------------------------------------------------
	// Private speaker and crew return share the same ownership contract. They
	// have separate slots and retry budgets so one can never evict the other.
	bool GRAY_CreateListener(IEntity body, out BaseRadioComponent listening, out GRAY_SpeakerReceiver owner, inout float nextStart, GRAY_CrewReturn feed = null, bool monitor = false, BaseInventoryStorageComponent watchSlots = null, ResourceName receiverPrefab = GRAY_LISTENER)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < nextStart)
			return false;
		nextStart = now + 3000;
		RplComponent controller = RplComponent.Cast(FindComponent(RplComponent));
		RplIdentity identity = GetRplIdentity();
		if (monitor)
			receiverPrefab = GRAY_MonitorReceiver.PREFAB;
		Resource resource = Resource.Load(receiverPrefab);
		if (!controller || !controller.GetNode() || !identity.IsValid() || GRAY_SpeakerReceiver.DeviceId(body) == RplId.Invalid() || !resource || !resource.IsValid())
		{
			GRAY_VoiceLog.Warn("speaker.resource", "Listener prefab or player identity unavailable.", GetPlayerId());
			return false;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = body.GetOrigin();
		IEntity device = GetGame().SpawnEntityPrefab(resource, body.GetWorld(), params);
		if (!device)
			return false;
		RplComponent node = RplComponent.Cast(device.FindComponent(RplComponent));
		BaseRadioComponent radio = BaseRadioComponent.Cast(device.FindComponent(BaseRadioComponent));
		GRAY_SpeakerReceiver receiver = GRAY_SpeakerReceiver.Cast(device.FindComponent(GRAY_SpeakerReceiver));
		GameRplSchedulerInsertionCtx context = new GameRplSchedulerInsertionCtx();
		context.OnlyRelevantTo = identity;
		context.CanBeStreamed = true;
		if (!node || node.IsSelfInserted() || !radio || radio.TransceiversCount() != 1 || !receiver
			|| !node.InsertToReplication(context) || node.Id() == RplId.Invalid())
		{
			GRAY_VoiceLog.Warn("speaker.insert", "Could not register the private receiver.", GetPlayerId());
			SCR_EntityHelper.DeleteEntityAndChildren(device);
			return false;
		}
		// A standalone node streamed to other peers in the plain game mode,
		// even with OnlyRelevantTo. Share the controller's private replication
		// hierarchy. Keep the dial off until native inventory ownership resolves.
		node.GetNode().SetParent(controller.GetNode());
		if (node.GetNode().GetParent() != controller.GetNode())
		{
			GRAY_VoiceLog.Warn("speaker.insert", "Could not restrict the receiver to its listener.", GetPlayerId());
			SCR_EntityHelper.DeleteEntityAndChildren(device);
			return false;
		}
		receiver.Listener = this;
		BaseRadioComponent headset;
		if (feed)
		{
			headset = feed.Device;
			receiver.PrepareCrew(feed.Path);
		}
		if (watchSlots)
		{
			GRAY_MonitorReceiver watch = GRAY_MonitorReceiver.Cast(receiver);
			if (watch)
				watch.WatchStorage = watchSlots;
		}
		if (!receiver.Equip(body, node, controller, headset))
		{
			receiver.EndInsert();
			GRAY_VoiceLog.Warn("speaker.slot", "Could not place the receiver in the character's dedicated radio slot.", GetPlayerId());
			SCR_EntityHelper.DeleteEntityAndChildren(device);
			return false;
		}
		listening = radio;
		owner = receiver;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_HasListener()
	{
		return m_GRAYListening != null;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CanStartListener(float now)
	{
		return now >= m_fGRAYNextListener;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_SpeakerReceiver GRAY_ListenTo(GRAY_RadioSpeaker source, IEntity body)
	{
		if (!Replication.IsServer() || !source || !body || GetControlledEntity() != body)
			return null;
		if (!m_GRAYListening && !GRAY_CreateListener(body, m_GRAYListening, m_GRAYReceiver, m_fGRAYNextListener))
			return null;
		BaseTransceiver dial = m_GRAYListening.GetTransceiver(0);
		if (!dial || !m_GRAYReceiver)
			return null;
		bool starting = m_GRAYListenerId == RplId.Invalid();
		if (!m_GRAYReceiver.Seated(body, starting))
		{
			// Allow an asynchronous insert to finish, never a detached
			// powered device. The original spawn cooldown bounds the wait.
			if (!m_GRAYListening.IsPowered() && GetGame().GetWorld().GetWorldTime() < m_fGRAYNextListener)
				return m_GRAYReceiver;
			GRAY_VoiceLog.Warn("speaker.owner", m_GRAYReceiver.OwnerIssue(body), GetPlayerId());
			m_fGRAYNextListener = GetGame().GetWorld().GetWorldTime() + 3000;
			return null;
		}
		if (starting)
		{
			// Publish only the final owner-private ID. The proxy must not
			// manually attach a receiver while inventory is moving it.
			m_GRAYReceiver.EndInsert();
			m_GRAYListenerId = GRAY_SpeakerReceiver.DeviceId(m_GRAYListening.GetOwner());
			if (m_GRAYListenerId == RplId.Invalid())
				return null;
			m_fGRAYNextListener = 0;
			Replication.BumpMe();
		}
		m_GRAYReceiver.Bind(source, body);
		if (!GRAY_TuneListener(dial, source.Key, source.Frequency))
			return null;
		GRAY_SpeakerSource = source;
		return m_GRAYReceiver;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_TuneListener(notnull BaseTransceiver dial, string key, int frequency)
	{
		BaseRadioComponent radio = dial.GetRadio();
		if (radio.GetEncryptionKey() != key)
			radio.SetEncryptionKey(key);
		if (dial.GetFrequency() != frequency)
			dial.SetFrequency(frequency);
		if (dial.GetFrequency() != frequency || radio.GetEncryptionKey() != key)
		{
			radio.SetPower(false);
			return false;
		}
		if (dial.IsMuted())
			dial.SetMuteState(false);
		if (!radio.IsPowered())
			radio.SetPower(true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_StopListening()
	{
		GRAY_SpeakerSource = null;
		if (!Replication.IsServer())
			return;
		if (m_GRAYReturnSite && m_GRAYOutputId == m_GRAYListenerId)
			GRAY_EndReturn(m_GRAYReturnSite);
		if (m_GRAYReceiver)
			m_GRAYReceiver.EndInsert();
		if (m_GRAYListening)
			GRAY_Revoke(m_GRAYListening);
		m_GRAYListening = null;
		m_GRAYReceiver = null;
		if (m_GRAYListenerId != RplId.Invalid())
		{
			m_GRAYListenerId = RplId.Invalid();
			Replication.BumpMe();
		}
	}

	//------------------------------------------------------------------------------------------------
	// Prime the local mix before the first VoN callback. Resolve the
	// controller's owner-only ID once, including on a listen server.
	BaseTransceiver GRAY_SyncListener(IEntity body)
	{
		if (m_GRAYListenerId == RplId.Invalid() || !body || this != GetGame().GetPlayerController())
			return null;
		if (m_GRAYProxyId != m_GRAYListenerId || !m_GRAYProxyDial || !m_GRAYProxyDial.GetRadio())
		{
			IEntity device = GRAY_SpeakerReceiver.Resolve(m_GRAYListenerId);
			if (!device || !device.FindComponent(GRAY_SpeakerReceiver))
				return null;
			BaseRadioComponent radio = BaseRadioComponent.Cast(device.FindComponent(BaseRadioComponent));
			if (!radio || radio.TransceiversCount() != 1)
				return null;
			m_GRAYProxyDial = radio.GetTransceiver(0);
			m_GRAYProxyId = m_GRAYListenerId;
		}
		if (!m_GRAYProxyDial)
			return null;
		IEntity item = m_GRAYProxyDial.GetRadio().GetOwner();
		if (item && item.GetParent() != body && !Replication.IsServer())
		{
			GRAY_SpeakerReceiver receiver = GRAY_SpeakerReceiver.From(m_GRAYProxyDial);
			if (receiver)
				receiver.Attach(body);
		}
		return m_GRAYProxyDial;
	}

	//------------------------------------------------------------------------------------------------
	int GRAY_PathListener(RplId radio)
	{
		if (radio == m_GRAYListenerId && GRAY_SpeakerSource)
			return GRAY_SpeakerSource.PathId;
		return GetPlayerId();
	}

	//------------------------------------------------------------------------------------------------
	override void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		m_GRAYProxyDial = null;
		m_GRAYProxyId = RplId.Invalid();
		m_GRAYMonitorTx = null;
		GRAY_StopListening();
		super.OnControlledEntityChanged(from, to);
	}
}

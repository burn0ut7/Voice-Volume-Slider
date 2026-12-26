modded class SCR_PlayerController
{
	static const ResourceName GRAY_LISTENER = "{4B78B49D71502071}Prefabs/Radio_VoiceListener.et";

	protected BaseRadioComponent m_GRAYListening;
	protected GRAY_SpeakerReceiver m_GRAYReceiver;
	protected float m_fGRAYNextSpeaker;
	protected float m_fGRAYNextListener;
	GRAY_RadioSpeaker GRAY_SpeakerSource;

	//------------------------------------------------------------------------------------------------
	void GRAY_RequestSpeaker(BaseTransceiver dial)
	{
		if (this != GetGame().GetPlayerController() || !dial || !dial.GetRadio() || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return;
		BaseRadioComponent radio = dial.GetRadio();
		RplId id = GRAY_SpeakerReceiver.DeviceId(radio.GetOwner());
		if (id == RplId.Invalid())
			return;
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			if (radio.GetTransceiver(i) != dial)
				continue;
			if (Replication.IsServer())
				RpcAsk_GRAYSpeaker(id, i, dial.GetFrequency());
			else
				Rpc(RpcAsk_GRAYSpeaker, id, i, dial.GetFrequency());
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Only the current operator can put a set on speaker. Never accept a client
	// position, key, gain, audience or an arbitrary vehicle in place of its endpoint.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYSpeaker(RplId id, int index, int frequency)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (!Replication.IsServer() || !mode || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYNextSpeaker)
			return;
		m_fGRAYNextSpeaker = now + 400;
		IEntity body = GetControlledEntity();
		IEntity item = GRAY_SpeakerReceiver.Resolve(id);
		if (!item || !GRAY_RadioSpeaker.Alive(body))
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
			if (!mic || mic.GRAY_ResolveVehicleRadio(endpoint.m_bRack, body) != radio || !endpoint.Allowed(body))
				return;
		}
		else if (!item.FindComponent(SCR_RadioComponent) || !GRAY_StillOwned(dial, body, frequency))
			return;
		int result = mode.GRAY_ToggleSpeaker(body, dial);
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYSpeaker(result);
		else
			Rpc(RpcDo_GRAYSpeaker, result);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYSpeaker(int result)
	{
		if (this != GetGame().GetPlayerController())
			return;
		GRAY_VoiceSliderDisplay hud = GRAY_VoiceSliderDisplay.GetInstance();
		if (!hud)
			return;
		string state = "Off";
		if (result > 0)
			state = "On";
		else if (result < 0)
			state = "Unavailable";
		hud.ShowLevel("Speaker", 0, 0, state);
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_CreateListener(IEntity body)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYNextListener)
			return false;
		m_fGRAYNextListener = now + 3000;
		RplComponent controller = RplComponent.Cast(FindComponent(RplComponent));
		RplIdentity identity = GetRplIdentity();
		Resource resource = Resource.Load(GRAY_LISTENER);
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
		if (!receiver.Equip(body, node, controller))
		{
			receiver.EndInsert();
			GRAY_VoiceLog.Warn("speaker.slot", "Could not place the receiver in the character's dedicated radio slot.", GetPlayerId());
			SCR_EntityHelper.DeleteEntityAndChildren(device);
			return false;
		}
		m_GRAYListening = radio;
		m_GRAYReceiver = receiver;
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
		if (!m_GRAYListening && !GRAY_CreateListener(body))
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
		bool retuned;
		if (m_GRAYListening.GetEncryptionKey() != source.Key)
		{
			m_GRAYListening.SetEncryptionKey(source.Key);
			retuned = true;
		}
		if (dial.GetFrequency() != source.Frequency)
		{
			dial.SetFrequency(source.Frequency);
			retuned = true;
		}
		if (retuned && (dial.GetFrequency() != source.Frequency || m_GRAYListening.GetEncryptionKey() != source.Key))
			return null;
		if (dial.IsMuted())
			dial.SetMuteState(false);
		if (!m_GRAYListening.IsPowered())
			m_GRAYListening.SetPower(true);
		GRAY_SpeakerSource = source;
		return m_GRAYReceiver;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_StopListening()
	{
		GRAY_SpeakerSource = null;
		if (!Replication.IsServer())
			return;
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
	void GRAY_SyncListener(IEntity body)
	{
		if (m_GRAYListenerId == RplId.Invalid() || Replication.IsServer() || this != GetGame().GetPlayerController())
			return;
		IEntity device = GRAY_SpeakerReceiver.Resolve(m_GRAYListenerId);
		if (!device || device.GetParent() == body)
			return;
		GRAY_SpeakerReceiver receiver = GRAY_SpeakerReceiver.Cast(device.FindComponent(GRAY_SpeakerReceiver));
		if (receiver)
			receiver.Attach(body);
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
		m_GRAYMonitorTx = null;
		GRAY_StopListening();
		super.OnControlledEntityChanged(from, to);
	}
}

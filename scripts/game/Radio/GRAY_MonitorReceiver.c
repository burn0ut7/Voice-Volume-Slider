//! A named slot type keeps the index independent of crew and retransmission slots.
class GRAY_MonitorEquipmentSlot : SCR_EquipmentStorageSlot
{
}

//! All listeners at a post share one physical receiver. Only the observation
//! is shared. Membership, return radios and their power stay per operator.
class GRAY_MonitorSample
{
	vector Point;
	float Height;
	int State;
	int Profile;
	int Fit;
	protected ref GRAY_FieldCover m_Cover;
	protected BaseTransceiver m_Dial;
	protected float m_fSampled;
	protected int m_iFrequency;

	//------------------------------------------------------------------------------------------------
	void Measure(BaseTransceiver dial, IEntity anchor, SCR_PlayerController subject, float now)
	{
		int frequency = dial.GetFrequency();
		if (!subject && m_Dial == dial && m_fSampled == now && frequency == m_iFrequency)
			return;
		m_Dial = dial;
		m_fSampled = now;
		m_iFrequency = frequency;
		int model;
		bool rack;
		Fit = GRAY_RadioKit.Read(dial, model, rack);
		Profile = GRAY_SpeakerReceiver.DialBits(model, dial) | (model << 16) | (GRAY_RadioKit.Listen(dial, 0) << 6) | (GRAY_RadioKit.SpeechMode(dial, null) << 13);
		Height = GRAY_FieldLink.Height(anchor);
		Point = anchor.GetOrigin();
		if (rack)
		{
			int cm;
			IEntity mount;
			Point = GRAY_VehicleStation.RackPosition(anchor, cm, mount);
			Height = cm * 0.01;
			State = GRAY_RadioCover.OUTSIDE;
			Profile |= 4;
		}
		else if (subject)
			State = subject.GRAY_WatchedCover(anchor, now, frequency * 0.001);
		else
		{
			if (!m_Cover)
				m_Cover = new GRAY_FieldCover();
			State = m_Cover.Sample(anchor, now, frequency * 0.001);
		}
	}
}

[ComponentEditorProps(category: "Voice Slider", description: "Private, receive-only field radio feed")]
class GRAY_MonitorReceiverClass : GRAY_SpeakerReceiverClass
{
}

//! Delivery stays on a real native receiver with the operator's private parent.
//! The network point and the simulated RF endpoint follow the source equipment.
class GRAY_MonitorReceiver : GRAY_SpeakerReceiver
{
	static const ResourceName PREFAB = "{D785F3BA902E35A1}Prefabs/Radio_MonitorReceiver.et";
	BaseInventoryStorageComponent WatchStorage;
	protected int m_iMonitorSlot = -1;
	protected BaseTransceiver m_Source;
	protected BaseRadioComponent m_SourceRadio;
	protected BaseRadioComponent m_Return;
	protected float m_fStart;
	protected SCR_PlayerController m_Subject;
	protected ref GRAY_MonitorSample m_Sample;

	[RplProp()]
	protected RplId m_Handset = RplId.Invalid();

	[RplProp()]
	vector Point;

	[RplProp()]
	float Height;

	[RplProp()]
	int State;

	[RplProp(onRplName: "RefreshParent")]
	protected int m_iGeneration;

	//------------------------------------------------------------------------------------------------
	static GRAY_MonitorReceiver FromDial(BaseTransceiver dial)
	{
		return GRAY_MonitorReceiver.Cast(GRAY_SpeakerReceiver.From(dial));
	}

	//------------------------------------------------------------------------------------------------
	// Server-only physical endpoint for packet radio path selection.
	BaseTransceiver MeshSource()
	{
		return m_Source;
	}

	//------------------------------------------------------------------------------------------------
	//! Physical set shared by authorized listeners at the same post.
	IEntity SourceItem()
	{
		if (m_SourceRadio)
			return m_SourceRadio.GetOwner();
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static bool FieldDial(BaseTransceiver dial)
	{
		if (!dial || !RadioTransceiver.Cast(dial) || !dial.GetRadio() || dial.GetRadio().IsEditorRadio())
			return false;
		BaseRadioComponent radio = dial.GetRadio();
		IEntity item = radio.GetOwner();
		if (!item || item.IsDeleted() || item.FindComponent(GRAY_SpeakerReceiver) || item.FindComponent(GRAY_V60Component)
			|| item.FindComponent(GRAY_MilkyWayComponent) || item.FindComponent(GRAY_VehicleEndpoint)
			|| GRAY_V60Component.IsPhone(dial) || radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return false;
		int frequency = dial.GetFrequency();
		return frequency > 0 && frequency <= 2479000 && !GRAY_VehicleEndpoint.IsChannel(frequency);
	}

	//------------------------------------------------------------------------------------------------
	override int Slot()
	{
		return m_iMonitorSlot;
	}

	//------------------------------------------------------------------------------------------------
	// The portable speaker layout has only three model bits. A private
	// monitor may be following a multiband set with a higher model ID.
	override int Fit(out int model, out bool rack)
	{
		model = (m_iProfile >> 16) & 15;
		rack = (m_iProfile & 4) != 0;
		return m_iFit;
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver Dial()
	{
		if (m_Return && m_Return.IsPowered())
			return m_Return.GetTransceiver(0);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	RplId NodeId()
	{
		if (m_Node)
			return m_Node.Id();
		return RplId.Invalid();
	}

	//------------------------------------------------------------------------------------------------
	override bool Equip(IEntity body, RplComponent node, RplComponent controller, BaseRadioComponent headset = null)
	{
		if (!Replication.IsServer() || !body || !node || !controller)
			return false;
		m_Return = BaseRadioComponent.Cast(GetOwner().FindComponent(BaseRadioComponent));
		m_fStart = GetGame().GetWorld().GetWorldTime();
		if (!WatchStorage)
		{
			GRAY_SpeakerStorageComponent privateSlots = GRAY_SpeakerStorageComponent.Cast(body.FindComponent(GRAY_SpeakerStorageComponent));
			if (!privateSlots)
				return false;
			for (int i; i < privateSlots.GetSlotsCount(); i++)
			{
				if (GRAY_MonitorEquipmentSlot.Cast(privateSlots.GetSlot(i)))
				{
					m_iMonitorSlot = i;
					break;
				}
			}
			return m_iMonitorSlot >= 0 && super.Equip(body, node, controller);
		}
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		if (!inventory || WatchStorage.GetOwner() != body || !GRAY_SpectatorVoice.Active(body))
			return false;
		m_Node = node;
		m_Controller = controller;
		m_Wearer = DeviceId(body);
		m_Equipment = InventoryItemComponent.Cast(GetOwner().FindComponent(InventoryItemComponent));
		m_Insert = new GRAY_SpeakerInsert();
		m_Insert.Receiver = this;
		return inventory.TryInsertItemInStorage(GetOwner(), WatchStorage, -1, m_Insert);
	}

	//------------------------------------------------------------------------------------------------
	override bool Seated(IEntity body, bool finish = false)
	{
		if (!WatchStorage)
			return super.Seated(body, finish);
		if (!body || !m_Equipment || !m_Equipment.GetParentSlot() || m_Equipment.GetParentSlot().GetStorage() != WatchStorage
			|| WatchStorage.GetOwner() != body || !m_Node || !m_Controller || (m_Insert && m_Insert.Failed))
			return false;
		RplNode device = m_Node.GetNode();
		RplNode controller = m_Controller.GetNode();
		if (!device || !controller)
			return false;
		if (device.GetParent() != controller && finish && m_Insert && !m_Insert.RestoreAttempted
			&& Listener && Listener.GetControlledEntity() == body && BelongsTo(body) && Replication.IsServer())
		{
			m_Insert.RestoreAttempted = true;
			device.SetParent(controller);
		}
		return device.GetParent() == controller;
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshParent()
	{
		if (!Replication.IsServer())
			Attach(SCR_PlayerController.GetLocalControlledEntity());
	}

	//------------------------------------------------------------------------------------------------
	bool ForHandset(IEntity item)
	{
		return m_Handset.IsValid() && DeviceId(item) == m_Handset;
	}

	//------------------------------------------------------------------------------------------------
	bool Watching()
	{
		return !m_Handset.IsValid();
	}

	//------------------------------------------------------------------------------------------------
	override bool Channels(IEntity listener, out float leftGain, out float rightGain)
	{
		leftGain = 0;
		rightGain = 0;
		if (!BelongsTo(listener))
			return false;
		if (Watching())
		{
			if (!GRAY_SpectatorVoice.Active(listener))
				return false;
			leftGain = 1;
			rightGain = 1;
			return true;
		}
		GRAY_V60Component phone = GRAY_V60Component.Conversation();
		if (!phone || !ForHandset(phone.GetOwner()))
			return false;
		phone.ListenChannels(leftGain, rightGain);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Authorized(IEntity body, bool server)
	{
		if (!BelongsTo(body) || Watching() != GRAY_SpectatorVoice.Active(body))
			return false;
		if (!server)
			return true;
		return Listener && Listener.GetControlledEntity() == body && Seated(body) && m_Return && m_Return.IsPowered()
			&& m_SourceRadio && m_SourceRadio.IsPowered() && m_Source && !m_Source.IsMuted()
			&& m_Source.GetFrequency() == m_Return.GetTransceiver(0).GetFrequency()
			&& m_Return.GetEncryptionKey() == m_SourceRadio.GetEncryptionKey();
	}

	//------------------------------------------------------------------------------------------------
	void Silence()
	{
		if (Replication.IsServer() && m_Return && m_Return.IsPowered())
			m_Return.SetPower(false);
	}

	//------------------------------------------------------------------------------------------------
	void Stop()
	{
		if (!Replication.IsServer())
			return;
		Silence();
		Unbind();
		EndInsert();
		if (GetOwner() && !GetOwner().IsDeleted())
			SCR_EntityHelper.DeleteEntityAndChildren(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override void Release()
	{
		Stop();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		Unbind();
		EndInsert();
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void Unbind()
	{
		if (Listener)
			Listener.GRAY_ForgetFeed(this);
		if (m_Subject)
			m_Subject.GRAY_UnwatchSet(this);
		m_Subject = null;
		if (m_SourceRadio)
		{
			m_SourceRadio.m_OnPowerChanged.Remove(SourcePower);
			m_SourceRadio.m_OnEncryptionKeyChanged.Remove(SourceKey);
			m_SourceRadio.m_OnTansceiverFrequencyChangedInvoker.Remove(SourceTuning);
		}
		m_Source = null;
		m_SourceRadio = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void SourcePower(bool power)
	{
		if (!power)
			Silence();
	}

	//------------------------------------------------------------------------------------------------
	protected void SourceKey(string key)
	{
		Silence();
	}

	//------------------------------------------------------------------------------------------------
	protected void SourceTuning(BaseTransceiver dial, int oldFrequency, int newFrequency)
	{
		if (dial == m_Source)
			Silence();
	}

	//------------------------------------------------------------------------------------------------
	void Keyed(BaseRadioComponent radio)
	{
		if (radio == m_SourceRadio && !GRAY_RadioDuplex.FullDuplex())
			Silence();
	}

	//------------------------------------------------------------------------------------------------
	bool UpdatePost(GRAY_V60Component handset, BaseTransceiver source, GRAY_MonitorSample sample)
	{
		if (!handset || !source || !sample || !Listener || !handset.HeldBy(Listener) || WatchStorage)
			return false;
		RplId id = DeviceId(handset.GetOwner());
		if (!id.IsValid() || (m_Handset.IsValid() && m_Handset != id))
			return false;
		m_Handset = id;
		m_Sample = sample;
		GRAY_ServiceWindow window = GRAY_ServiceWindow.Get();
		if (window)
			window.Posts++;
		return Follow(source, source.GetRadio().GetOwner(), true);
	}

	//------------------------------------------------------------------------------------------------
	//! The owning game mode supplies the approved source. No network entry
	//! point accepts a frequency, key, position, player ID or receiver ID.
	bool Follow(BaseTransceiver source, IEntity anchor, bool enabled)
	{
		if (!Replication.IsServer() || !Listener || !m_Return || !anchor || !FieldDial(source))
		{
			Silence();
			return false;
		}
		IEntity body = Listener.GetControlledEntity();
		if (!BelongsTo(body) || Watching() != GRAY_SpectatorVoice.Active(body))
		{
			Silence();
			return false;
		}
		float now = GetGame().GetWorld().GetWorldTime();
		if (!Seated(body, true))
		{
			Silence();
			return m_Insert && !m_Insert.Failed && now - m_fStart < 1000;
		}
		EndInsert();
		if (m_Source != source || !m_SourceRadio)
		{
			Silence();
			Unbind();
			m_Source = source;
			m_SourceRadio = source.GetRadio();
			Listener.GRAY_RetainFeed(this);
			m_SourceRadio.m_OnPowerChanged.Insert(SourcePower);
			m_SourceRadio.m_OnEncryptionKeyChanged.Insert(SourceKey);
			m_SourceRadio.m_OnTansceiverFrequencyChangedInvoker.Insert(SourceTuning);
			if (Watching())
			{
				PlayerManager players = GetGame().GetPlayerManager();
				m_Subject = SCR_PlayerController.Cast(players.GetPlayerController(players.GetPlayerIdFromControlledEntity(anchor)));
				if (m_Subject)
					m_Subject.GRAY_WatchSet(this);
			}
		}
		if (Watching() && (!m_Subject || m_Subject.GetControlledEntity() != anchor))
		{
			Silence();
			return false;
		}
		if (!enabled || !m_SourceRadio.IsPowered() || source.IsMuted() || (m_Subject && m_Subject.GRAY_SetBusy(m_SourceRadio, now)))
		{
			Silence();
			return true;
		}
		int frequency = source.GetFrequency();
		string key = m_SourceRadio.GetEncryptionKey();
		BaseTransceiver copy = m_Return.GetTransceiver(0);
		if (copy.GetFrequency() != frequency || m_Return.GetEncryptionKey() != key)
			Silence();
		UpdatePoint(anchor, now);
		return Listener.GRAY_TuneMonitor(copy, key, frequency);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdatePoint(IEntity anchor, float now)
	{
		if (!m_Sample)
			m_Sample = new GRAY_MonitorSample();
		m_Sample.Measure(m_Source, anchor, m_Subject, now);
		if (vector.DistanceSq(GetOwner().GetOrigin(), m_Sample.Point) > 0.01)
			GetOwner().SetOrigin(m_Sample.Point);
		if (m_iGeneration && m_iProfile == m_Sample.Profile && m_iFit == m_Sample.Fit && State == m_Sample.State
			&& Height == m_Sample.Height && vector.DistanceSq(Point, m_Sample.Point) < 0.01)
			return;
		Point = m_Sample.Point;
		Height = m_Sample.Height;
		State = m_Sample.State;
		m_iProfile = m_Sample.Profile;
		m_iFit = m_Sample.Fit;
		m_iGeneration++;
		GRAY_ServiceWindow window = GRAY_ServiceWindow.Get();
		if (window)
			window.Changes++;
		Replication.BumpMe();
	}
}

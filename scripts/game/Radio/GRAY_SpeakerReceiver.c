// Native VonRadioMessage resolves a normal listener through the receiving
// item's parent slot. Give it a dedicated non-loadout slot on the character.
class GRAY_SpeakerStorageComponentClass : SCR_EquipmentStorageComponentClass
{
}

class GRAY_SpeakerStorageComponent : SCR_EquipmentStorageComponent
{
	override bool OnOverrideCanStoreItem() { return true; }
	override bool OnOverrideCanStoreResource() { return true; }
	override bool OnOverrideCanRemoveItem() { return true; }
	override bool OnOverrideCanReplaceItem() { return true; }

	override bool CanStoreItem(IEntity item, int slotID)
	{
		if (!item)
			return false;
		GRAY_SpeakerReceiver receiver = GRAY_SpeakerReceiver.Cast(item.FindComponent(GRAY_SpeakerReceiver));
		return receiver && receiver.BelongsTo(GetOwner()) && (slotID < 0 || slotID == receiver.Slot());
	}

	override bool CanStoreResource(ResourceName resourceName, int slotID)
	{
		if (resourceName == SCR_PlayerController.GRAY_SITE_LISTENER)
			return slotID < 0 || slotID == GRAY_RepeaterReceiver.STORAGE_SLOT;
		if (resourceName != SCR_PlayerController.GRAY_LISTENER)
			return false;
		return slotID <= 1 || (slotID < GetSlotsCount() && GRAY_RackReturnSlot.Cast(GetSlot(slotID)));
	}

	override bool CanRemoveItem(IEntity item) { return false; }
	override bool CanReplaceItem(IEntity nextItem, int slotID) { return false; }
}

// Inserting an item can replace the replication parent set at spawn.
// Finish on the inventory event, including when the request was queued.
class GRAY_SpeakerInsert : ScriptedInventoryOperationCallback
{
	GRAY_SpeakerReceiver Receiver;
	bool Failed, RestoreAttempted;

	override protected void OnComplete()
	{
		if (Receiver && Receiver.Listener)
			Receiver.Seated(Receiver.Listener.GetControlledEntity(), true);
	}

	override protected void OnFailed()
	{
		Failed = true;
	}
}

// A native dial for one nearby listener. No gadget, menu entry or mic.
// The voice graph still owns the stream. Only its final stereo gains move.
[ComponentEditorProps(category: "Voice Slider", description: "Listen to a nearby radio loudspeaker")]
class GRAY_SpeakerReceiverClass : ScriptComponentClass
{
}

class GRAY_SpeakerReceiver : ScriptComponent
{
	static const int PORTABLE = 0;
	static const int RACK = 1;
	static const int INTERCOM = 2;
	// The dedicated crew return is separate from an intercom played aloud.
	static const int HEADSET = 3;

	// Authority only. A disconnect can destroy the controller before the next pass.
	SCR_PlayerController Listener;
	int LastPass;
	protected InventoryItemComponent m_Equipment;
	protected GRAY_SpeakerStorageComponent m_Storage;
	protected RplComponent m_Node, m_Controller;
	protected ref GRAY_SpeakerInsert m_Insert;

	// Voice callbacks, the mixer and up to four background sounds in a
	// batch can request the same camera-relative gains in one frame.
	protected int m_iMixFrame = -1;
	protected IEntity m_MixListener;
	protected RplId m_MixAnchor, m_MixItem;
	protected int m_iMixProfile;
	protected float m_fMixLeft, m_fMixRight;

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		if (!Replication.IsServer())
			return;
		if (Listener)
			Listener.GRAY_StopListening();
		else
			SCR_PlayerController.GRAY_Revoke(BaseRadioComponent.Cast(GetOwner().FindComponent(BaseRadioComponent)));
	}

	[RplProp()]
	protected RplId m_Anchor = RplId.Invalid();

	[RplProp()]
	protected RplId m_Item = RplId.Invalid();

	[RplProp()]
	protected RplId m_Wearer = RplId.Invalid();

	[RplProp()]
	protected int m_iProfile;

	[RplProp()]
	protected int m_iFit;

	//------------------------------------------------------------------------------------------------
	bool BelongsTo(IEntity body)
	{
		return body && m_Wearer != RplId.Invalid() && DeviceId(body) == m_Wearer;
	}

	//------------------------------------------------------------------------------------------------
	//! Path zero is the wired circuit. Paths 1..4 belong to the two installed
	//! sets. Look up the named slots so other private listeners can coexist.
	void PrepareCrew(int path)
	{
		if (Replication.IsServer())
			m_iProfile = HEADSET | (path << 2);
	}

	//------------------------------------------------------------------------------------------------
	protected bool FindCrewSlot()
	{
		int path = m_iProfile >> 2;
		if (!path)
			return true;
		if (!m_Storage)
			return false;
		for (int i = 0; i < m_Storage.GetSlotsCount(); i++)
		{
			if (!GRAY_RackReturnSlot.Cast(m_Storage.GetSlot(i)))
				continue;
			path--;
			if (path == 0)
			{
				m_iProfile |= i << 8;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Authority only. Let inventory establish the native voice route.
	bool Equip(IEntity body, RplComponent node, RplComponent controller, BaseRadioComponent headset = null)
	{
		if (!Replication.IsServer() || !body || !node || !controller)
			return false;
		IEntity device = GetOwner();
		m_Storage = GRAY_SpeakerStorageComponent.Cast(body.FindComponent(GRAY_SpeakerStorageComponent));
		m_Equipment = InventoryItemComponent.Cast(device.FindComponent(InventoryItemComponent));
		InventoryStorageManagerComponent manager = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		if (headset)
		{
			if (Kind() != HEADSET || !FindCrewSlot())
				return false;
			m_Item = DeviceId(headset.GetOwner());
			if (m_Item == RplId.Invalid())
				return false;
		}
		if (!m_Storage || !m_Equipment || !manager || m_Storage.GetSlotsCount() <= Slot() || !m_Storage.GetSlot(Slot()))
			return false;
		m_Node = node;
		m_Controller = controller;
		m_Wearer = DeviceId(body);
		if (headset)
			Replication.BumpMe();
		m_Insert = new GRAY_SpeakerInsert();
		m_Insert.Receiver = this;
		return manager.TryInsertItemInStorage(device, m_Storage, m_Storage.GetSlot(Slot()).GetID(), m_Insert);
	}

	//------------------------------------------------------------------------------------------------
	int Slot()
	{
		if (Kind() != HEADSET)
			return 0;
		int target = m_iProfile >> 8;
		if (target < 1)
			return 1;
		return target;
	}

	//------------------------------------------------------------------------------------------------
	// Keep the headset's native dial as the source of menu, meter and mixer
	// state. Never attribute a delayed packet to the next seat or wearer.
	BaseTransceiver Headset(IEntity body, int frequency)
	{
		if (Kind() != HEADSET || !BelongsTo(body))
			return null;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (!mic || mic.GRAY_IsSpectator())
			return null;
		int path = (m_iProfile >> 2) & 63;
		int slot, channel;
		if (path)
		{
			slot = (path - 1) / 2;
			channel = (path - 1) % 2;
		}
		else if (!mic.GRAY_OnIntercom())
			return null;
		BaseRadioComponent radio = mic.GRAY_ResolveVehicleRadio(path > 0, body, slot);
		if (!radio || !radio.IsPowered() || DeviceId(radio.GetOwner()) != m_Item)
			return null;
		if (channel >= radio.TransceiversCount())
			return null;
		BaseTransceiver line = radio.GetTransceiver(channel);
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(line);
		if (!line || line.IsMuted() || !terminal || !terminal.Connected(channel) || !terminal.Master(channel)
			|| terminal.ListenLine(line.GetFrequency()) != frequency)
			return null;
		return line;
	}

	//------------------------------------------------------------------------------------------------
	// Restore the controller only during setup. Never move the item out of
	// its slot, and never repair an active device onto a different player.
	bool Seated(IEntity body, bool finish = false)
	{
		if (!body || !m_Equipment || !m_Storage || m_Storage.GetOwner() != body || !m_Node || !m_Controller || (m_Insert && m_Insert.Failed))
			return false;
		InventoryStorageSlot slot = m_Equipment.GetParentSlot();
		if (!slot || slot.GetStorage() != m_Storage || slot != m_Storage.GetSlot(Slot()))
			return false;
		RplNode device = m_Node.GetNode();
		RplNode controller = m_Controller.GetNode();
		if (!device || !controller)
			return false;
		if (device.GetParent() == controller)
			return true;
		if (!finish || !Replication.IsServer() || !m_Insert || m_Insert.Receiver != this || m_Insert.RestoreAttempted
			|| !Listener || Listener.GetControlledEntity() != body || !BelongsTo(body))
			return false;
		m_Insert.RestoreAttempted = true;
		device.SetParent(controller);
		return device.GetParent() == controller;
	}

	//------------------------------------------------------------------------------------------------
	void EndInsert()
	{
		if (m_Insert)
			m_Insert.Receiver = null;
		m_Insert = null;
	}

	//------------------------------------------------------------------------------------------------
	string OwnerIssue(IEntity body)
	{
		if (m_Insert && m_Insert.Failed)
			return "Inventory rejected the queued receiver insertion.";
		if (!m_Equipment || !m_Storage || m_Storage.GetOwner() != body)
			return "Listener or receiver storage changed.";
		InventoryStorageSlot slot = m_Equipment.GetParentSlot();
		if (!slot)
			return "Receiver has no inventory slot.";
		if (slot.GetStorage() != m_Storage || slot != m_Storage.GetSlot(Slot()))
			return "Receiver is in the wrong storage slot.";
		return "Receiver is equipped but its private replication parent is missing.";
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_SpeakerReceiver From(BaseTransceiver dial)
	{
		if (!dial)
			return null;
		BaseRadioComponent radio = dial.GetRadio();
		if (!radio || !radio.GetOwner())
			return null;
		return GRAY_SpeakerReceiver.Cast(radio.GetOwner().FindComponent(GRAY_SpeakerReceiver));
	}

	//------------------------------------------------------------------------------------------------
	static RplId DeviceId(IEntity entity)
	{
		if (entity)
		{
			RplComponent node = RplComponent.Cast(entity.FindComponent(RplComponent));
			if (node)
				return node.Id();
		}
		return RplId.Invalid();
	}

	//------------------------------------------------------------------------------------------------
	static IEntity Resolve(RplId id)
	{
		if (id == RplId.Invalid())
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (node)
			return node.GetEntity();
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Two metres per 10% up to half volume. Above that, each step
	// adds one metre. Use the same public dial on server and listener.
	static float Radius(int kind, int volume = 10)
	{
		if (volume <= 0)
			return 0;
		if (kind == INTERCOM)
			return 6;
		return volume + Math.Min(volume, 5);
	}

	//------------------------------------------------------------------------------------------------
	int Kind()
	{
		return m_iProfile & 3;
	}

	//------------------------------------------------------------------------------------------------
	// Bits 3..5 and 15 are the four-bit radio code. Leave level, output
	// and speech in their original positions.
	static int ModelBits(int code)
	{
		return ((code & 7) << 3) | ((code & 8) << 12);
	}

	static int ModelCode(int profile)
	{
		return ((profile >> 3) & 7) | ((profile >> 12) & 8);
	}

	// Private receiver feeds use bits 16..19 for the base model. The
	// carrier squelch setting travels above it, separate from local gain.
	static int PanelBits(int code, int circuit)
	{
		int bits = ModelBits(code);
		if (code == GRAY_RadioHardware.FALCON_NOISE || code == GRAY_RadioHardware.FALCON_AM)
			bits |= ((circuit >> 16) & 7) << 20;
		return bits;
	}

	//------------------------------------------------------------------------------------------------
	static int DialBits(int model, BaseTransceiver dial)
	{
		int code = GRAY_RadioHardware.Code(model, dial);
		if (code == GRAY_RadioHardware.FALCON_NOISE || code == GRAY_RadioHardware.FALCON_AM)
			return PanelBits(code, GRAY_ASIPConsole.From(dial).Circuit());
		return ModelBits(code);
	}

	//------------------------------------------------------------------------------------------------
	int ReceiverCode()
	{
		return ModelCode(m_iProfile);
	}

	//------------------------------------------------------------------------------------------------
	int NoiseLevel()
	{
		return (m_iProfile >> 20) & 7;
	}

	int Fit(out int model, out bool rack)
	{
		model = GRAY_RadioHardware.Decode(ModelCode(m_iProfile));
		rack = (m_iProfile & 4) != 0;
		return m_iFit;
	}

	//------------------------------------------------------------------------------------------------
	int Output()
	{
		return (m_iProfile >> 6) & 3;
	}

	//------------------------------------------------------------------------------------------------
	// The original seat endpoint can disappear while the panel is on.
	int PanelSpeech()
	{
		return (m_iProfile >> 13) & 3;
	}

	//------------------------------------------------------------------------------------------------
	IEntity Anchor()
	{
		return Resolve(m_Anchor);
	}

	//------------------------------------------------------------------------------------------------
	IEntity RadioItem()
	{
		return Resolve(m_Item);
	}

	//------------------------------------------------------------------------------------------------
	// A dial can still have a live mixer row for a short time after its
	// physical set was dropped. It is no longer a second, private call.
	bool Replaces(BaseTransceiver previous, int frequency)
	{
		if (m_Anchor != m_Item || m_Item == RplId.Invalid() || !previous || previous.GetFrequency() != frequency)
			return false;
		BaseRadioComponent radio = previous.GetRadio();
		return radio && radio.GetOwner() && !radio.GetOwner().GetParent() && DeviceId(radio.GetOwner()) == m_Item;
	}

	// Only crew with this rack's actual audible return can prefer it to a
	// second dial or show its frequency. Nearby listeners remain anonymous.
	bool CabinReceive(IEntity listener, BaseTransceiver receiver)
	{
		if (Kind() != RACK || !listener || !BelongsTo(listener))
			return false;
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(listener);
		if (!vehicle || Anchor() != vehicle)
			return false;
		GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(vehicle.FindComponent(GRAY_VehicleComms));
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(listener.FindComponent(SCR_VoNComponent));
		if (!kit || !kit.SpeakerPTT || !mic)
			return false;
		BaseRadioComponent rack = mic.GRAY_ResolveVehicleRadio(true, listener);
		if (!rack || !rack.IsPowered() || !rack.TransceiversCount() || rack.GetEncryptionKey() != receiver.GetRadio().GetEncryptionKey())
			return false;
		BaseTransceiver dial = rack.GetTransceiver(0);
		float left, right;
		return dial && !dial.IsMuted() && dial.GetFrequency() == receiver.GetFrequency() && Channels(listener, left, right);
	}

	//------------------------------------------------------------------------------------------------
	// The antenna follows the actual set or its operator. A listener does not
	// inherit the operator's seat, channel access, mast or cabin shielding.
	float Antenna(out vector position)
	{
		IEntity body = Anchor();
		if (!body)
			return 0;
		if (m_iProfile & 4)
		{
			int cm;
			position = GRAY_VehicleStation.RackPosition(body, cm);
			return cm * 0.01;
		}
		position = body.GetOrigin();
		return GRAY_FieldLink.Height(body);
	}

	//------------------------------------------------------------------------------------------------
	// Position the sound at the box, never at the antenna or remote talker.
	static bool Locate(IEntity anchor, IEntity item, int kind, out vector position, SCR_RadioComponent radio = null, out GRAY_VehicleComms cabin = null)
	{
		cabin = null;
		if (!anchor)
			return false;
		if (kind != PORTABLE)
		{
			bool cargo;
			GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(anchor);
			if (!station)
				station = GRAY_VehicleStation.Connected(anchor, cargo);
			if (!station || !station.GetOwner())
				return false;
			cabin = station.Cabin;
			vector local = "0 1.1 0";
			if (cabin && kind == RACK)
				local = cabin.SpeakerPosition;
			position = station.GetOwner().CoordToParent(local);
			return true;
		}
		if (anchor == item)
		{
			position = item.GetOrigin();
			return !item.GetParent();
		}
		if (!ChimeraCharacter.Cast(anchor) || GRAY_SpectatorVoice.Active(anchor))
			return false;
		cabin = GRAY_VehicleComms.Enclosure(anchor);
		position = anchor.GetOrigin() + Vector(0, GRAY_FieldLink.Height(anchor) * 0.8, 0);
		if (item)
		{
			if (!radio)
				radio = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
			if (radio && radio.GetMode() == EGadgetMode.IN_HAND && vector.DistanceSq(position, item.GetOrigin()) < 2.25)
			{
				position = item.GetOrigin();
				GRAY_V60Component phone = GRAY_V60Component.Cast(radio);
				if (phone)
					position = phone.ReceiverPosition();
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static vector Ear(IEntity body)
	{
		return body.GetOrigin() + Vector(0, GRAY_FieldLink.Height(body), 0);
	}

	//------------------------------------------------------------------------------------------------
	// Use the quiet voice near distance, with a longer tail for a small box.
	protected static const float REFERENCE_METRES = 1.5;
	protected static const float TAIL_FRACTION = 0.5;
	protected static const float SIDE_PAN = 0.95;
	protected static const float SPEAKER_GAIN = 0.5;
	protected static const float REAR_GAIN = 0.55;

	// Keep the vertical component in the direction so walking over a
	// dropped set moves the image through center instead of flipping ears.
	static void Project(vector offset, vector right, vector forward, float radius, out float leftGain, out float rightGain, int volume = 10)
	{
		leftGain = 0;
		rightGain = 0;
		float distance = offset.Length();
		if (volume <= 0 || distance >= radius || radius <= 0)
			return;
		vector direction = offset * (1.0 / Math.Max(distance, 0.35));
		float pan = Math.Clamp(vector.Dot(direction, right), -1, 1) * SIDE_PAN;
		float rear = Math.Clamp(-vector.Dot(direction, forward), 0, 1);
		float level = SPEAKER_GAIN * (volume * 0.1) * (1 - (1 - REAR_GAIN) * rear);
		// Direct speech returns power. Convert it to amplitude once with the pan.
		float near = Math.Min(REFERENCE_METRES, radius * (1 - TAIL_FRACTION));
		float spread = SCR_VoNComponent.GRAY_DistanceGain(distance, radius, 1, 1, near, 0, TAIL_FRACTION);
		leftGain = level * Math.Sqrt(spread * (1 - pan));
		rightGain = level * Math.Sqrt(spread * (1 + pan));
	}

	//------------------------------------------------------------------------------------------------
	bool Channels(IEntity listener, out float leftGain, out float rightGain)
	{
		leftGain = 0;
		rightGain = 0;
		if (!listener || GetOwner().GetParent() != listener || GRAY_SpectatorVoice.Active(listener))
			return false;
		int frame = listener.GetWorld().GetFrameNumber();
		if (frame == m_iMixFrame && m_MixListener == listener && m_MixAnchor == m_Anchor && m_MixItem == m_Item && m_iMixProfile == m_iProfile)
		{
			leftGain = m_fMixLeft;
			rightGain = m_fMixRight;
			return leftGain + rightGain > 0;
		}
		vector position;
		IEntity anchor = Anchor();
		IEntity item;
		if (Kind() == PORTABLE)
		{
			if (m_Item == m_Anchor)
				item = anchor;
			else
				item = Resolve(m_Item);
		}
		GRAY_VehicleComms cabin;
		if (!Locate(anchor, item, Kind(), position, null, cabin))
			return false;

		// Turning the head changes the balance. A detached camera must not extend earshot.
		vector mat[4];
		CameraBase camera;
		if (GetGame().GetCameraManager())
			camera = GetGame().GetCameraManager().CurrentCamera();
		if (camera)
			camera.GetWorldTransform(mat);
		else
			listener.GetWorldTransform(mat);
		int volume = (m_iProfile >> 8) & 31;
		vector ear = Ear(listener);
		float transmission = GRAY_VehicleComms.AirPath(cabin, position, listener, ear, Kind());
		if (transmission > 0)
		{
			Project(position - ear, mat[0], mat[2], Radius(Kind(), volume) * Math.Sqrt(transmission), leftGain, rightGain, volume);
			leftGain *= transmission;
			rightGain *= transmission;
		}
		m_iMixFrame = frame;
		m_MixListener = listener;
		m_MixAnchor = m_Anchor;
		m_MixItem = m_Item;
		m_iMixProfile = m_iProfile;
		m_fMixLeft = leftGain;
		m_fMixRight = rightGain;
		return leftGain + rightGain > 0;
	}

	//------------------------------------------------------------------------------------------------
	void Bind(GRAY_RadioSpeaker source, IEntity listener)
	{
		if (!Replication.IsServer())
			return;
		RplId wearer = DeviceId(listener);
		// Low byte holds kind, mount, model and output. Only assigned
		// listeners need the operator's dial level in bits 8..12, below speech.
		int profile = source.Profile;
		if (!source.PanelBusy)
			profile |= source.Level << 8;
		if (m_Anchor == source.AnchorId && m_Item == source.ItemId && m_iProfile == profile && m_iFit == source.Fit && m_Wearer == wearer)
			return;
		m_Wearer = wearer;
		m_Anchor = source.AnchorId;
		m_Item = source.ItemId;
		m_iProfile = profile;
		m_iFit = source.Fit;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	// Keep the controller as replication parent. Attach the local entity
	// to the character for native VoN without registering a menu entry.
	void Attach(IEntity listener)
	{
		IEntity device = GetOwner();
		if (Replication.IsServer() || !device || !BelongsTo(listener))
			return;
		InventoryItemComponent equipment = InventoryItemComponent.Cast(device.FindComponent(InventoryItemComponent));
		if (equipment && equipment.GetParentSlot())
			return;
		// The initial stream-in can attach the proxy to the root controller.
		// Reparent only our own device and only after the wearer matches.
		IEntity parent = device.GetParent();
		if (parent && !Replication.IsServer() && parent == GetGame().GetPlayerController())
			parent.RemoveChild(device, true);
		if (device.GetParent())
			return;
		vector mat[4];
		listener.GetWorldTransform(mat);
		device.SetWorldTransform(mat);
		listener.AddChild(device, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
	}
}

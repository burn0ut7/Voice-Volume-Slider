[EntityEditorProps(category: "Voice Slider/Radio", description: "SINCGARS ASIP faceplate and server controls")]
class GRAY_ASIPConsoleClass : ScriptComponentClass
{
}

class GRAY_ASIPConsole : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Receiver in this item, crew endpoint or visible housing.", "", ParamEnumArray.FromEnum(GRAY_EPackType), category: "Manpack")]
	protected GRAY_EPackType m_eReceiver;

	[Attribute("", UIWidgets.EditBox, "Issued frequencies in kHz. 119F MAN, 1–6, CUE. 117F nets 00–99. Zero is empty.", category: "Manpack")]
	protected ref array<int> m_aPresets;

	[Attribute("0", UIWidgets.CheckBox, "Vehicle RF amplifier fitted (AM-7238 or AM-7588A). Leave off for MX-12275 or AM-2060.", category: "Vehicle")]
	bool Amplifier;

	[RplProp(onRplName: "Changed")]
	protected int m_iControl;
	[RplProp(onRplName: "Changed")]
	protected int m_iCircuit;
	[RplProp(condition: RplCondition.Custom, customConditionName: "StreamReadout")]
	protected int m_iPage;
	[RplProp(condition: RplCondition.Custom, customConditionName: "StreamReadout")]
	protected int m_iClockShift;
	[RplProp(condition: RplCondition.Custom, customConditionName: "StreamReadout")]
	protected string m_sDisplay;
	[RplProp(condition: RplCondition.Custom, customConditionName: "StreamReadout")]
	protected int m_iStroke;

	// Only the operating net's alternate PTT target, never its preset bank.
	[RplProp(condition: RplCondition.Custom, customConditionName: "StreamReadout")]
	protected int m_iChangeover;

	int Changeover()
	{
		return m_iChangeover;
	}

	// Crew terminals and portables keep their own device state. The extra
	// mesh on the vehicle delivers the LCD only to nearby observers.
	bool StreamReadout()
	{
		return !GRAY_ASIPHousing.Cast(this);
	}

	protected ref GRAY_ASIPGlass m_WorldGlass;

	void RefreshGlass()
	{
		if (m_WorldGlass)
			m_WorldGlass.Refresh();
	}

	void ReleaseGlass()
	{
		if (m_WorldGlass)
			m_WorldGlass.Detach();
	}

	protected ref GRAY_ASIPMachine m_Set;
	protected GRAY_VehicleEndpoint m_Endpoint;
	protected GRAY_RT1523Component m_Item;
	protected GRAY_RadioSocketComponent m_Stud;
	protected SCR_VONEntryRadio m_Wheel;
	protected BaseRadioComponent m_Device;
	protected bool m_bApplying;
	protected bool m_bShownBent;
	protected ref GRAY_ASIPDock m_Dock;
	protected InventoryItemComponent m_Inventory;
	protected bool m_bRecheckStorage;
	protected int m_iDown = -1;
	protected bool m_bLongPress;

	static GRAY_ASIPConsole Find(IEntity item)
	{
		if (!item)
			return null;
		return GRAY_ASIPConsole.Cast(item.FindComponent(GRAY_ASIPConsole));
	}

	static GRAY_ASIPConsole From(BaseTransceiver dial)
	{
		if (!dial || !dial.GetRadio())
			return null;
		return Find(dial.GetRadio().GetOwner());
	}

	GRAY_EPackType Kind()
	{
		return m_eReceiver;
	}

	int Options()
	{
		return m_iClockShift;
	}

	bool Monitor()
	{
		if (m_eReceiver == GRAY_EPackType.ASIP)
			return Function() == GRAY_EASIPFunction.SQ_OFF;
		return (m_iControl & GRAY_PackReceiver.MONITOR) != 0;
	}

	bool AmplitudeModulated()
	{
		return m_eReceiver == GRAY_EPackType.RT1796 && (m_iControl & GRAY_PackReceiver.AM);
	}

	bool CanTransmit()
	{
		return m_eReceiver == GRAY_EPackType.ASIP || !(m_iControl & GRAY_PackReceiver.INHIBIT);
	}

	bool Empty()
	{
		if (m_eReceiver == GRAY_EPackType.RT1796)
			return (m_iControl & (1 << 14)) != 0;
		return m_eReceiver == GRAY_EPackType.ASIP && (m_iControl & GRAY_ASIPSet.EMPTY);
	}

	bool Legal(int khz)
	{
		if (m_eReceiver == GRAY_EPackType.RT1796)
			return GRAY_FalconNet.Valid(khz);
		if (m_eReceiver == GRAY_EPackType.RT841)
			return khz >= 30000 && khz <= 75950 && khz % 50 == 0;
		return GRAY_ASIPSet.Valid(khz);
	}

	int Step(int khz, int delta)
	{
		int low = 30000;
		int high = GRAY_ASIPSet.MAX_KHZ;
		int spacing = GRAY_ASIPSet.STEP_KHZ;
		if (m_eReceiver == GRAY_EPackType.RT841)
		{
			high = 75950;
			spacing = 50;
		}
		else if (m_eReceiver == GRAY_EPackType.RT1796)
		{
			high = 511999;
			spacing = 1;
		}
		else
			khz = GRAY_ASIPSet.DialStep(khz);
		khz += spacing * delta;
		if (khz > high)
			return low;
		if (khz < low)
			return high;
		return khz;
	}

	int Controls()
	{
		return m_iControl;
	}

	int Circuit()
	{
		return m_iCircuit;
	}

	int Stroke()
	{
		return m_iStroke;
	}

	//------------------------------------------------------------------------------------------------
	int ReadoutPage()
	{
		return m_iPage;
	}

	int Function()
	{
		return m_iControl & 15;
	}

	int Level()
	{
		return (m_iControl >> 7) & 15;
	}

	int Brightness()
	{
		return (m_iControl >> 11) & 7;
	}

	bool Bent()
	{
		return (m_iControl & (1 << 16)) != 0;
	}

	bool Removable()
	{
		return (m_iControl & (1 << 20)) != 0;
	}

	bool Mounted()
	{
		return (m_iControl & (1 << 17)) != 0;
	}

	string Readout()
	{
		if (m_iPage >= GRAY_EASIPPage.DATE && m_iPage <= GRAY_EASIPPage.SECONDS)
			return GRAY_ASIPSet.Time(m_iPage, m_iClockShift);
		return m_sDisplay;
	}

	BaseTransceiver Dial()
	{
		if (m_Device && m_Device.TransceiversCount())
			return m_Device.GetTransceiver(0);
		return null;
	}

	GRAY_VehicleEndpoint Terminal()
	{
		return m_Endpoint;
	}

	GRAY_ASIPMachine Machine()
	{
		if (m_Endpoint && m_Endpoint.RackUnit())
			return m_Endpoint.RackUnit().ASIPMachine();
		return m_Set;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Device = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		m_Item = GRAY_RT1523Component.Cast(owner.FindComponent(GRAY_RT1523Component));
		if (m_Item)
			m_Stud = GRAY_RadioSocketComponent.Cast(owner.FindComponent(GRAY_RadioSocketComponent));
		m_Endpoint = GRAY_VehicleEndpoint.Cast(owner.FindComponent(GRAY_VehicleEndpoint));
		if (!System.IsConsoleApp() && GetGame().InPlayMode() && (m_Item || GRAY_ASIPHousing.Cast(this)))
			m_WorldGlass = new GRAY_ASIPGlass(this, m_Item);
		if (m_Item && Replication.IsServer())
			GetGame().GetCallqueue().Call(Initialize);
	}

	protected void Initialize()
	{
		BaseTransceiver dial = Dial();
		if (!m_Item || !dial || m_Set)
			return;

		int model;
		int fit = m_Item.GRAY_Fit(dial, model);
		int initial = dial.GetFrequency();
		switch (m_eReceiver)
		{
			case GRAY_EPackType.RT1796:
				m_Set = new GRAY_FalconMachine();
				break;
			case GRAY_EPackType.RT841:
				m_Set = new GRAY_RT841Machine();
				break;
			default:
				m_Set = new GRAY_ASIPMachine();
				initial = GRAY_ASIPSet.DialStep(initial);
		}
		m_Set.Issue(initial, GRAY_RadioKit.Power(fit, model), m_Device.IsPowered(), m_aPresets);
		m_Set.Bind(this);
		m_Device.m_OnPowerChanged.Insert(PowerChanged);
		m_Device.m_OnTansceiverFrequencyChangedInvoker.Insert(Tuned);
		m_Set.Commit();
		m_Inventory = InventoryItemComponent.Cast(GetOwner().FindComponent(InventoryItemComponent));
		if (m_Inventory)
		{
			m_Inventory.m_OnParentSlotChangedInvoker.Insert(StorageChanged);
			RecheckStorage();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A move may report removal and insertion before either manager is settled.
	//! Read the native parent on the next frame, never a cached destination.
	protected void StorageChanged(InventoryStorageSlot previous, InventoryStorageSlot next)
	{
		// Removal is only valid at the place where the operator started it.
		// Insertion has already seated the whip and must finish its turn.
		if (m_Stud)
			m_Stud.CancelRemoval();
		QueueStorageCheck();
	}

	//------------------------------------------------------------------------------------------------
	void QueueStorageCheck()
	{
		if (m_bRecheckStorage || !m_Inventory || !Replication.IsServer())
			return;
		m_bRecheckStorage = true;
		GetGame().GetCallqueue().Call(RecheckStorage);
	}

	//------------------------------------------------------------------------------------------------
	protected void RecheckStorage()
	{
		m_bRecheckStorage = false;
		if (!Replication.IsServer() || !m_Set || !m_Inventory || !GetOwner() || GetOwner().IsDeleted())
			return;
		if (m_Dock)
			m_Dock.ObserveStorage();
		if (m_Dock || !m_Inventory.GetParentSlot() || (m_Stud && m_Stud.Busy()))
			return;
		m_Dock = new GRAY_ASIPDock();
		if (!m_Dock.FromCargo(this, m_Inventory))
			m_Dock = null;
	}

	protected void PowerChanged(bool on)
	{
		if (m_bApplying || !m_Set)
			return;
		if (m_Set.Mounted())
			m_Set.AfterNative();
		else
			m_Set.Switch(on);
	}

	protected void Tuned(BaseTransceiver tx, int before, int after)
	{
		if (m_bApplying || !m_Set)
			return;
		if (m_Set.Mounted())
			m_Set.AfterNative();
		else
			m_Set.Tune(after);
	}

	// The local VON row owns its widget. Do not run a wheel refresh loop on
	// every handheld just to detect a memory or mode change made here.
	void Watch(SCR_VONEntryRadio entry)
	{
		m_Wheel = entry;
	}

	string WheelLabel()
	{
		int index = (m_iControl >> 4) & 7;
		string memory = "CH " + GRAY_ASIPSet.ChannelName(index);
		string family = "119F";
		if (m_eReceiver == GRAY_EPackType.RT1796)
		{
			family = "117F";
			memory = "NET " + ((m_iControl >> 21) & 127).ToString(2);
		}
		else if (m_eReceiver == GRAY_EPackType.RT841)
		{
			family = "77";
			memory = "30–52";
			if (m_iControl & GRAY_RT841Machine.HIGH_BAND)
				memory = "53–75";
		}
		if (!m_Endpoint)
			return family + "  " + memory;
		string rack = "Rack " + (m_Endpoint.Slot() + 1).ToString();
		int panel = m_Endpoint.SpeakerLevel(Dial());
		if (panel >= 0)
			return rack + "  SPK " + panel.ToString();
		return rack + "  " + memory;
	}

	protected void Changed()
	{
		if (m_Item && !m_Item.HasHandDisplay())
			GRAY_PackFace.Pose(this, GetOwner());
		if (m_Item && m_bShownBent != Bent())
		{
			m_bShownBent = Bent();
			m_Item.SyncWhip();
		}
		if (m_Wheel && m_Wheel.GetTransceiver() == Dial())
			m_Wheel.Update();
	}

	void Show(GRAY_ASIPMachine machine, bool supplied)
	{
		int control = machine.Controls();
		int circuit = machine.Circuit(supplied);
		if (machine.Mounted() && machine.Portable())
			control |= 1 << 20;
		string readout;
		int page;
		if (supplied || m_eReceiver == GRAY_EPackType.RT841)
		{
			page = machine.Page();
			if (page == GRAY_EASIPPage.BLANK)
				readout = machine.RestingLabel();
			else if (page < GRAY_EASIPPage.DATE || page > GRAY_EASIPPage.SECONDS)
				readout = machine.Display();
		}
		int shift = machine.ClockShift();
		int changeover;
		GRAY_FalconReceiver falcon = GRAY_FalconReceiver.Cast(machine);
		if (falcon && supplied && StreamReadout())
			changeover = falcon.Changeover();
		if (m_iControl == control && m_iCircuit == circuit && m_sDisplay == readout && m_iPage == page && m_iClockShift == shift && m_iStroke == machine.Stroke() && m_iChangeover == changeover)
			return;

		bool moved = m_iControl != control || m_iCircuit != circuit;
		m_iControl = control;
		m_iCircuit = circuit;
		m_sDisplay = readout;
		m_iPage = page;
		m_iClockShift = shift;
		m_iStroke = machine.Stroke();
		m_iChangeover = changeover;
		if (moved)
			Changed();
		PublishReadout();
		Replication.BumpMe();
	}

	protected void PublishReadout()
	{
		RefreshGlass();
	}

	// A stowed manpack and a crew endpoint must never both deliver this signal.
	void Apply(GRAY_ASIPMachine machine)
	{
		if (!m_Item || !Dial() || machine != m_Set || m_bApplying)
			return;

		m_bApplying = true;
		bool on = machine.InService() && !machine.Mounted();
		if (!on && m_Device.IsPowered())
			m_Device.SetPower(false);
		int khz = machine.Frequency();
		if (khz > 0 && Dial().GetFrequency() != khz)
			Dial().SetFrequency(khz);
		int prior = GRAY_RadioHardware.PanelCode(Kind(), m_iControl);
		int circuit = m_iCircuit;
		Show(machine, !machine.Mounted());
		if (prior != GRAY_RadioHardware.PanelCode(Kind(), m_iControl) || circuit != m_iCircuit)
			m_Item.UpdateSpeaker();
		m_Item.RefreshHardware(machine.Milliwatts());
		if (on && !m_Device.IsPowered())
			m_Device.SetPower(true);
		m_bApplying = false;
	}

	// Hand action range in metres. The operator may not reach through a wall,
	// into a container or into another player's pack.
	static const float REACH = 2.15;

	bool WithinReach(SCR_ChimeraCharacter body, bool trace)
	{
		IEntity item = GetOwner();
		if (!body || !m_Item || Mounted() || !item)
			return false;
		InventoryItemComponent part = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (!part)
			return false;

		// Only the exposed receiver pocket is serviceable on the ground.
		// A worn carrier or a carrier stowed in cargo is never a public control.
		IEntity surface = item;
		InventoryStorageSlot slot = part.GetParentSlot();
		if (slot)
		{
			if (!GRAY_ASIPReceiverSlot.Cast(slot) || !slot.GetStorage())
				return false;
			surface = slot.GetStorage().GetOwner();
			if (!surface)
				return false;
			InventoryItemComponent pack = InventoryItemComponent.Cast(surface.FindComponent(InventoryItemComponent));
			if (!pack || pack.GetParentSlot() || (item.GetParent() && item.GetParent() != surface))
				return false;
		}
		if (surface.GetParent())
			return false;
		vector eye = body.EyePosition();
		// The casing origin may sit against the supporting surface.
		vector at = item.CoordToParent("0 0 0.014");
		if (vector.DistanceSq(eye, at) > REACH * REACH)
			return false;
		if (!trace)
			return true;
		TraceParam ray = new TraceParam();
		ray.LayerMask = EPhysicsLayerDefs.Projectile;
		ray.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		ray.Exclude = body;
		ray.Start = eye;
		ray.End = at;
		return body.GetWorld().TraceMove(ray, null) >= 1 || ray.TraceEnt == surface || ray.TraceEnt == item || (ray.TraceEnt && ray.TraceEnt.GetParent() == item);
	}

	bool Authorized(SCR_PlayerController pc)
	{
		if (!Replication.IsServer() || !pc || !Machine())
			return false;
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(pc.GetControlledEntity());
		if (!body || !GRAY_RadioSpeaker.Alive(body) || body.GetCharacterController().IsUnconscious() || GRAY_SpectatorVoice.Active(body))
			return false;

		if (m_Endpoint)
			return m_Endpoint.Crew() == pc && m_Endpoint.Controls(m_Endpoint.RackUnit());
		if (!m_Item || Mounted())
			return false;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		return (inventory && inventory.Contains(GetOwner())) || WithinReach(body, true);
	}

	void Undocked(GRAY_ASIPDock dock)
	{
		if (!dock || dock != m_Dock)
			return;
		if (m_Set && m_Set.Mounted() && GetOwner() && !GetOwner().IsDeleted())
			m_Set.Mount(null, false);
		m_Dock = null;
	}

	protected bool Transfer(SCR_PlayerController pc)
	{
		if (m_Endpoint)
		{
			GRAY_ASIPConsole pack = Machine().Portable();
			return pack && pack.m_Dock && pack.m_Dock.Retrieve(pc);
		}
		if (!m_Item || m_Dock || m_Item.GetMode() == EGadgetMode.IN_HAND)
			return false;

		if (m_Stud && m_Stud.Busy())
			return false;

		bool cargo;
		GRAY_VehicleStation station = GRAY_VehicleStation.Find(pc.GetControlledEntity(), cargo);
		m_Dock = new GRAY_ASIPDock();
		if (m_Dock.Install(this, pc, station))
		{
			pc.GRAY_ReleaseRackKey(m_Device);
			return true;
		}
		m_Dock = null;
		return false;
	}

	IEntity Whip(int slot = 0)
	{
		if (m_Stud)
			return m_Stud.Part(slot);
		return null;
	}

	int Turning(int slot = 0)
	{
		if (m_Stud)
			return m_Stud.Motion(slot);
		return 0;
	}

	bool Accepts(int key)
	{
		if (key < 0 || key == GRAY_EASIPKey.HANDSET_PTT)
			return false;
		if (m_eReceiver == GRAY_EPackType.ASIP)
			return key <= GRAY_EASIPKey.LEVEL;
		if (key == GRAY_EASIPKey.DOCK || key == GRAY_EASIPKey.BEND || key == GRAY_EASIPKey.SOCKET
			|| key == GRAY_EASIPKey.SELECTOR || key == GRAY_EASIPKey.CHANNEL || key == GRAY_EASIPKey.LEVEL
			|| key == GRAY_EASIPKey.BREAKER)
			return true;
		if (m_eReceiver == GRAY_EPackType.RT1796)
			return key <= GRAY_EFalconKey.SOFTER || key == GRAY_EPackKey.HIGH_SOCKET || key == GRAY_EPackKey.PRE_UP || key == GRAY_EPackKey.PRE_DOWN || key == GRAY_EASIPKey.POWER;
		return (key >= GRAY_EPackKey.BAND && key <= GRAY_EPackKey.MATCH) || key == GRAY_EASIPKey.LS_POWER;
	}

	bool Command(SCR_PlayerController pc, int key, int step)
	{
		if (!Authorized(pc) || !Accepts(key))
			return false;
		if (key == GRAY_EASIPKey.DOCK)
			return Transfer(pc);
		if (key == GRAY_EPackKey.HIGH_SOCKET)
		{
			if (!m_Stud || m_Stud.Busy() || Mounted())
				return false;
			if (step < 0)
				return m_Stud.Begin(pc, GRAY_EPanelCommand.DETACH_GPS);
			return m_Stud.Begin(pc, GRAY_EPanelCommand.ATTACH_GPS);
		}
		if (key == GRAY_EASIPKey.SOCKET)
		{
			if (!m_Stud || m_Stud.Busy() || Mounted())
				return false;
			if (step < 0)
				return m_Stud.Begin(pc, GRAY_EPanelCommand.UNSCREW);
			if (step > 0)
				return m_Stud.Begin(pc, GRAY_EPanelCommand.ATTACH);
			return m_Stud.Begin(pc, GRAY_EPanelCommand.ATTACH_SHORT);
		}
		if (key == GRAY_EASIPKey.BEND && (!m_Stud || !m_Stud.Part() || m_Stud.Busy()))
			return false;
		if (m_eReceiver == GRAY_EPackType.ASIP && key >= 0 && key <= GRAY_EASIPKey.BATT && step)
			return Machine().KeepDisplay(pc, key, step < 0);
		return Machine().Operate(key, step, pc);
	}

	//------------------------------------------------------------------------------------------------
	//! One entry on the down edge. Hold and release refresh the same seven-second
	//! window without repeating the digit, action, volume change or store.
	void FaceKey(int key, GRAY_EPanelEvent phase)
	{
		if (phase == GRAY_EPanelEvent.PRESS)
		{
			EndHold();
			m_iDown = key;
			Request(key);
			GetGame().GetCallqueue().CallLater(ContinueHold, 130, false);
		}
		else if (key == m_iDown && (phase == GRAY_EPanelEvent.RELEASE || phase == GRAY_EPanelEvent.CANCEL))
			EndHold();
	}

	//------------------------------------------------------------------------------------------------
	protected void ContinueHold()
	{
		if (m_iDown < 0 || !GetOwner() || GetOwner().IsDeleted())
			return;
		m_bLongPress = true;
		Request(m_iDown, 1);
		GetGame().GetCallqueue().CallLater(ContinueHold, 3500, false);
	}

	//------------------------------------------------------------------------------------------------
	void EndHold()
	{
		if (m_iDown >= 0 && GetGame())
		{
			GetGame().GetCallqueue().Remove(ContinueHold);
			if (m_bLongPress && GetOwner() && !GetOwner().IsDeleted())
				Request(m_iDown, -1);
		}
		m_bLongPress = false;
		m_iDown = -1;
	}

	void Request(int key, int step = 0)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GRAY_ASIPInput(this, key, step);
	}

	override void OnDelete(IEntity owner)
	{
		if (m_WorldGlass)
			m_WorldGlass.Stop();
		m_WorldGlass = null;
		EndHold();
		if (GetGame())
		{
			GetGame().GetCallqueue().Remove(Initialize);
			GetGame().GetCallqueue().Remove(RecheckStorage);
		}
		if (m_Inventory)
			m_Inventory.m_OnParentSlotChangedInvoker.Remove(StorageChanged);
		if (m_Set)
		{
			if (m_Dock)
				m_Dock.Detach();
			m_Set.Stop();
			if (m_Device)
			{
				m_Device.m_OnPowerChanged.Remove(PowerChanged);
				m_Device.m_OnTansceiverFrequencyChangedInvoker.Remove(Tuned);
			}
		}
		super.OnDelete(owner);
	}
}

modded class SCR_PlayerController
{
	protected float m_fASIPBudget;

	void GRAY_ASIPInput(GRAY_ASIPConsole console, int key, int step)
	{
		if (this != GetGame().GetPlayerController() || !console)
			return;
		RplComponent node = RplComponent.Cast(console.GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYASIP(node.Id(), key, step);
		else
			Rpc(RpcAsk_GRAYASIP, node.Id(), key, step);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYASIP(RplId id, int key, int step)
	{
		if (!Replication.IsServer() || key < 0 || key > GRAY_EPackKey.HIGH_SOCKET || step < -1 || step > 1)
			return;
		// Allow a burst of twelve key edges and up to 24 presses per second.
		float now = GRAY_ASIPMachine.Now();
		if (m_fASIPBudget > now + 500)
			return;
		m_fASIPBudget = Math.Max(m_fASIPBudget, now) + 1000.0 / 24;
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (!node)
			return;
		GRAY_ASIPConsole console = GRAY_ASIPConsole.Find(node.GetEntity());
		if (!console || !console.Command(this, key, step))
			return;
		if (console.Kind() != GRAY_EPackType.ASIP)
		{
			if (key == GRAY_EASIPKey.LEVEL || (console.Kind() == GRAY_EPackType.RT1796 && (key == GRAY_EFalconKey.LOUDER || key == GRAY_EFalconKey.SOFTER)))
				ASIPLevel(id, console.Level());
			return;
		}
		if (console.Machine() && console.Machine().Page() == GRAY_EASIPPage.VOL
			&& ((key == GRAY_EASIPKey.LEVEL && step) || (!step && key >= 1 && key <= 9 && console.Level() == key)))
			ASIPLevel(id, console.Level());
	}
}

//! Only the RT gets these extra wheel actions. Existing radio and intercom
//! entries keep their bindings, native step sizes and channel cycle.
[BaseContainerProps()]
class GRAY_ASIPCondition : SCR_VONMenuActiveActionCondition
{
	[Attribute("0", UIWidgets.EditBox, "0 Inspect, 1 install or retrieve, 2 bend")]
	int Mode;

	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		if (!super.IsAvailable(data) || !m_RadialMenu)
			return false;
		SCR_VONEntryRadio row = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		if (!row)
			return false;
		GRAY_ASIPConsole console = GRAY_ASIPConsole.From(row.GetTransceiver());
		if (!console)
			return false;
		if (Mode == 1)
		{
			if (console.Terminal())
				return console.Removable();
			bool cargo;
			IEntity user = SCR_PlayerController.GetLocalControlledEntity();
			GRAY_VehicleStation station = GRAY_VehicleStation.Find(user, cargo);
			if (!station || !station.AcceptsPack(console.Kind()) || !station.SeatRack(user, cargo) || !station.ASIPStorage())
				return false;
			// A portable installed by another operator occupies the matching
			// endpoint even on clients without the server's cargo reference.
			SCR_VoNComponent mic = SCR_VoNComponent.Cast(user.FindComponent(SCR_VoNComponent));
			return mic && !mic.GRAY_ResolveVehicleRadio(true, user, station.ASIPSlot());
		}
		if (Mode == 2)
			return !console.Mounted() && !console.Terminal() && console.Whip() && !console.Turning();
		return true;
	}
}

[BaseContainerProps()]
modded class SCR_VONMenu
{
	protected GRAY_ASIPConsole GRAY_SelectedASIP()
	{
		if (!m_RadialMenu || !m_RadialMenu.IsOpened())
			return null;
		SCR_VONEntryRadio row = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		if (!row)
			return null;
		return GRAY_ASIPConsole.From(row.GetTransceiver());
	}

	override protected void OnOpenMenu(SCR_SelectionMenu menu)
	{
		super.OnOpenMenu(menu);
		InputManager input = GetGame().GetInputManager();
		input.AddActionListener("GRAY_ASIPInspect", EActionTrigger.DOWN, GRAY_OpenASIP);
		input.AddActionListener("GRAY_ASIPTransfer", EActionTrigger.DOWN, GRAY_MoveASIP);
	}

	override protected void OnCloseMenu(SCR_SelectionMenu menu)
	{
		InputManager input = GetGame().GetInputManager();
		input.RemoveActionListener("GRAY_ASIPInspect", EActionTrigger.DOWN, GRAY_OpenASIP);
		input.RemoveActionListener("GRAY_ASIPTransfer", EActionTrigger.DOWN, GRAY_MoveASIP);
		super.OnCloseMenu(menu);
	}

	protected void GRAY_OpenASIP(float value, EActionTrigger reason)
	{
		GRAY_ASIPConsole console = GRAY_SelectedASIP();
		if (!console)
			return;
		m_RadialMenu.Close();
		GetGame().GetCallqueue().Call(GRAY_ASIPView.Inspect, console);
	}

	protected void GRAY_MoveASIP(float value, EActionTrigger reason)
	{
		GRAY_ASIPConsole console = GRAY_SelectedASIP();
		if (!console)
			return;
		m_RadialMenu.Close();
		console.Request(GRAY_EASIPKey.DOCK);
	}
}

//! Only this outward-facing slot permits operation while still in a loose carrier.
class GRAY_ASIPReceiverSlot : SCR_EquipmentStorageSlot
{
}

class GRAY_ASIPInspectAction : ScriptedUserAction
{
	protected GRAY_ASIPConsole m_Set;
	protected SCR_EquipmentStorageComponent m_Pocket;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Set = GRAY_ASIPConsole.Find(pOwnerEntity);
		if (!m_Set)
			m_Pocket = SCR_EquipmentStorageComponent.Cast(pOwnerEntity.FindComponent(SCR_EquipmentStorageComponent));
	}

	protected GRAY_ASIPConsole Exposed()
	{
		if (m_Pocket && m_Pocket.GetSlotsCount())
			return GRAY_ASIPConsole.Find(m_Pocket.Get(0));
		if (m_Set && !m_Set.GetOwner().GetParent())
			return m_Set;
		return null;
	}

	bool Focus(IEntity user)
	{
		if (CanBePerformedScript(user))
			return GRAY_ASIPView.Inspect(Exposed());
		return false;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		GRAY_ASIPConsole receiver = Exposed();
		return receiver && receiver.WithinReach(SCR_ChimeraCharacter.Cast(user), false);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		GRAY_ASIPConsole receiver = Exposed();
		return receiver && receiver.WithinReach(SCR_ChimeraCharacter.Cast(user), true);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (SCR_PlayerController.GetLocalControlledEntity() == pUserEntity)
			Focus(pUserEntity);
	}
}

//! The vanilla vehicle action collector visits the hull and compartments.
//! Resolve the actual fitted panel on demand so an empty bay has no action.
class GRAY_ASIPRackAction : ScriptedUserAction
{
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return !GRAY_ASIPView.Current() && GRAY_ASIPView.Receiver(GetOwner(), SCR_ChimeraCharacter.Cast(user));
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	bool Focus(IEntity user)
	{
		if (SCR_PlayerController.GetLocalControlledEntity() != user)
			return false;
		GRAY_ASIPConsole radio = GRAY_ASIPView.Receiver(GetOwner(), SCR_ChimeraCharacter.Cast(user));
		return radio && GRAY_ASIPView.Inspect(radio);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		Focus(pUserEntity);
	}
}

// The stock collector uses the character's position and can choose a door
// or pickup behind the panel. While leaned in, offer only the real H-250
// action under the sight. Keep native object-action dispatch and server checks.
modded class SCR_InteractionHandlerComponent
{
	protected GRAY_HandsetAction GRAY_PanelHandset(IEntity user, out UserActionContext point)
	{
		point = GRAY_ASIPView.Current().HandsetPoint();
		if (!point)
			return null;
		array<BaseUserAction> actions = {};
		point.GetActionsList(actions);
		foreach (BaseUserAction entry : actions)
		{
			GRAY_HandsetAction grip = GRAY_HandsetAction.Cast(entry);
			if (grip && grip.CanBeShownScript(user))
				return grip;
		}
		return null;
	}

	override protected void AggregateActions(array<BaseUserAction> actionsList, array<bool> canPerformList)
	{
		GRAY_ASIPView view = GRAY_ASIPView.Current();
		PlayerController pc = GetGame().GetPlayerController();
		if (!view || !view.PhysicalRadio() || !pc || pc.FindComponent(SCR_InteractionHandlerComponent) != this)
		{
			super.AggregateActions(actionsList, canPerformList);
			return;
		}
		actionsList.Clear();
		canPerformList.Clear();
		UserActionContext point;
		GRAY_HandsetAction grip = GRAY_PanelHandset(pc.GetControlledEntity(), point);
		if (grip)
		{
			actionsList.Insert(grip);
			canPerformList.Insert(grip.CanBePerformedScript(pc.GetControlledEntity()));
		}
	}

	override void ActionPerform(float value, EActionTrigger reason)
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (reason == EActionTrigger.DOWN && pc && pc.FindComponent(SCR_InteractionHandlerComponent) == this && GRAY_ASIPView.Viewing(pc.GetControlledEntity()))
		{
			super.ActionPerform(0, EActionTrigger.UP);
			ChimeraCharacter user = ChimeraCharacter.Cast(pc.GetControlledEntity());
			UserActionContext point;
			GRAY_HandsetAction grip = GRAY_PanelHandset(user, point);
			if (grip && user && GetCanInteractScript(user) && grip.CanBePerformedScript(user))
			{
				grip.SetActiveContext(point);
				user.DoStartObjectAction(grip);
				user.DoPerformObjectAction(grip);
			}
			else
				GRAY_ASIPView.Current().Back();
			return;
		}
		super.ActionPerform(value, reason);
	}
}

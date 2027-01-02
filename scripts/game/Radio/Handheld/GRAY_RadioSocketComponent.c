[EntityEditorProps(category: "Voice Slider/Radio", description: "Removable radio whip")]
class GRAY_WhipComponentClass : ScriptComponentClass
{
}

class GRAY_WhipComponent : ScriptComponent
{
	[Attribute("33.274", UIWidgets.EditBox, "Whip length in cm, measured from socket seat", "1 1000")]
	float LengthCM;

	[Attribute("0", UIWidgets.CheckBox, "Receive-only positioning antenna for the auxiliary socket")]
	bool Positioning;

	[Attribute("0", UIWidgets.CheckBox, "Use a matched unity gain radiator instead of the VHF whip length estimate")]
	bool UnityGain;

	[Attribute("0", UIWidgets.EditBox, "Rated gain in dBi when specified. Zero retains the ordinary length estimate unless Unity Gain is checked.", "-40 10 0.1")]
	float RatedGainDBI;

	int Profile()
	{
		if (UnityGain)
			return GRAY_Antenna.Custom(GRAY_EAntenna.INSTALLED_DBI, 0);
		if (RatedGainDBI != 0)
			return GRAY_Antenna.Custom(GRAY_EAntenna.INSTALLED_DBI, RatedGainDBI);
		return GRAY_Antenna.Custom(GRAY_EAntenna.WHIP_CM, LengthCM);
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_WhipComponent Find(IEntity item)
	{
		if (!item)
			return null;
		return GRAY_WhipComponent.Cast(item.FindComponent(GRAY_WhipComponent));
	}
}

[EntityEditorProps(category: "Voice Slider/Radio", description: "Threaded RF socket and optional positioning socket")]
class GRAY_RadioSocketComponentClass : ScriptComponentClass
{
}

//! Inventory owns the whip throughout. Never spawn, delete or duplicate one to play a turn.
class GRAY_RadioSocketComponent : ScriptComponent
{
	protected static const float TURN_MS = 1460;
	protected SCR_EquipmentStorageComponent m_Storage;
	protected InventoryStorageSlot m_Seat;
	protected float m_fStarted;
	protected IEntity m_Whip;
	protected SCR_PlayerController m_Operator;

	[RplProp(onRplName: "StartTurn")]
	protected int m_iMotion;

	// The magnitude identifies the moving slot. The sign identifies insertion or removal.
	protected int m_iSlot;

	//------------------------------------------------------------------------------------------------
	bool Busy()
	{
		return m_iMotion != 0;
	}

	//------------------------------------------------------------------------------------------------
	int Motion(int slot = 0)
	{
		if (Math.AbsInt(m_iMotion) != slot + 1)
			return 0;
		if (m_iMotion < 0)
			return -1;
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_HandheldRadioComponent Radio()
	{
		return GRAY_HandheldRadioComponent.Cast(GetOwner().FindComponent(GRAY_HandheldRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected void Changed()
	{
		if (!Replication.IsServer() || !GetOwner() || GetOwner().IsDeleted())
			return;
		GRAY_HandheldRadioComponent radio = Radio();
		if (radio)
			radio.RefreshHardware();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Storage = SCR_EquipmentStorageComponent.Cast(owner.FindComponent(SCR_EquipmentStorageComponent));
		if (!m_Storage || !Replication.IsServer())
			return;
		GetGame().GetCallqueue().Call(BindSeat);
	}

	//------------------------------------------------------------------------------------------------
	protected void BindSeat()
	{
		if (!m_Storage || !m_Storage.GetSlotsCount())
			return;
		m_Seat = m_Storage.GetSlot(0);
		m_Seat.GetAttachedEntityInvoker().Insert(SocketChanged);
		m_Seat.GetDetachedEntityInvoker().Insert(SocketChanged);
		Changed();
	}

	//------------------------------------------------------------------------------------------------
	protected void SocketChanged(IEntity item)
	{
		GetGame().GetCallqueue().Call(Changed);
	}

	//------------------------------------------------------------------------------------------------
	IEntity Part(int slot = 0)
	{
		if (m_Storage && slot >= 0 && slot < m_Storage.GetSlotsCount())
			return m_Storage.Get(slot);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	int Aerial()
	{
		GRAY_WhipComponent whip = GRAY_WhipComponent.Find(Part());
		if (whip && !whip.Positioning)
			return whip.Profile();

		// A disconnected port uses the largest terminal loss supported by Slider.
		return GRAY_Antenna.Custom(GRAY_EAntenna.INSTALLED_DBI, -40);
	}

	//------------------------------------------------------------------------------------------------
	protected bool PositioningPort(int slot)
	{
		return slot == 1;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Carried(InventoryStorageManagerComponent inventory, bool shortest, int slot)
	{
		array<IEntity> items = {};
		inventory.FindItemsWithComponents(items, {GRAY_WhipComponent}, EStoragePurpose.PURPOSE_DEPOSIT);
		IEntity selected;
		float length;
		foreach (IEntity item : items)
		{
			GRAY_WhipComponent whip = GRAY_WhipComponent.Find(item);
			if (!whip || whip.Positioning != PositioningPort(slot) || !inventory.Contains(item) || !inventory.CanMoveItemToStorage(item, m_Storage, slot))
				continue;
			InventoryItemComponent part = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			if (!part || !part.GetParentSlot() || part.GetParentSlot().GetStorage().GetOwner().FindComponent(GRAY_RadioSocketComponent))
				continue;
			if (!selected || (shortest && whip.LengthCM < length) || (!shortest && whip.LengthCM > length))
			{
				selected = item;
				length = whip.LengthCM;
			}
		}
		return selected;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseInventoryStorageComponent Destination(InventoryStorageManagerComponent inventory, IEntity whip)
	{
		BaseInventoryStorageComponent dst = inventory.FindStorageForItem(whip, EStoragePurpose.PURPOSE_DEPOSIT);
		if (!dst || dst == m_Storage || !inventory.CanMoveItemToStorage(whip, dst))
			return null;
		return dst;
	}

	//------------------------------------------------------------------------------------------------
	protected InventoryStorageManagerComponent SocketOperator(GRAY_HandheldRadioComponent radio, SCR_PlayerController pc)
	{
		return radio.HeldBy(pc);
	}

	//------------------------------------------------------------------------------------------------
	bool Begin(SCR_PlayerController pc, int operation)
	{
		GRAY_HandheldRadioComponent radio = Radio();
		if (!Replication.IsServer() || m_iMotion || !radio)
			return false;
		InventoryStorageManagerComponent inventory = SocketOperator(radio, pc);
		if (!inventory)
			return false;

		int slot;
		if (operation == GRAY_EPanelCommand.DETACH_GPS || operation == GRAY_EPanelCommand.ATTACH_GPS)
			slot = 1;
		if (!m_Storage || m_Storage.GetSlotsCount() <= slot)
			return false;

		IEntity part = Part(slot);
		if (operation == GRAY_EPanelCommand.UNSCREW || operation == GRAY_EPanelCommand.DETACH_GPS)
		{
			if (!part || !GRAY_WhipComponent.Find(part) || !Destination(inventory, part))
				return false;
			m_iMotion = -(slot + 1);
		}
		else
		{
			if (part || (operation != GRAY_EPanelCommand.ATTACH && operation != GRAY_EPanelCommand.ATTACH_SHORT && operation != GRAY_EPanelCommand.ATTACH_GPS))
				return false;
			part = Carried(inventory, operation == GRAY_EPanelCommand.ATTACH_SHORT, slot);
			if (!part || !inventory.TryMoveItemToStorage(part, m_Storage, slot))
				return false;
			m_iMotion = slot + 1;
		}

		m_Whip = part;
		m_Operator = pc;
		StartTurn();
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void StartTurn()
	{
		GetGame().GetCallqueue().Remove(Turn);
		ResetSlot();
		if (!m_iMotion)
			return;
		m_iSlot = Math.AbsInt(m_iMotion) - 1;
		m_fStarted = GetGame().GetWorld().GetWorldTime();
		GetGame().GetCallqueue().CallLater(Turn, 16, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void ResetSlot()
	{
		if (!Part(m_iSlot))
			return;
		vector rest[4];
		Math3D.MatrixIdentity4(rest);
		m_Storage.GetSlot(m_iSlot).SetAdditiveTransformLS(rest);
	}

	//------------------------------------------------------------------------------------------------
	protected void TurnPose(float twist, float lift, out vector turn[4])
	{
		Math3D.AnglesToMatrix(Vector(-900 * twist, 0, 0), turn);
		turn[3] = Vector(-0.013 * lift * lift, 0.009 * twist + 0.048 * lift * lift, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Turn()
	{
		float elapsed = (GetGame().GetWorld().GetWorldTime() - m_fStarted) / TURN_MS;
		if (elapsed >= 1)
		{
			GetGame().GetCallqueue().Remove(Turn);
			ResetSlot();
			if (Replication.IsServer())
				Finish();
			return;
		}
		if (!Part(m_iSlot))
			return;
		float t = elapsed;
		if (m_iMotion > 0)
			t = 1 - t;

		float twist = Math.Clamp(t / 0.79, 0, 1);
		float lift = Math.Clamp((t - 0.79) / 0.21, 0, 1);
		twist = twist * twist * (3 - 2 * twist);
		vector turn[4];
		TurnPose(twist, lift, turn);
		m_Storage.GetSlot(m_iSlot).SetAdditiveTransformLS(turn);
	}

	//------------------------------------------------------------------------------------------------
	// A brief stow invalidates the operation even if the same player raises the radio again.
	void CancelRemoval()
	{
		if (!Replication.IsServer() || m_iMotion >= 0)
			return;
		GetGame().GetCallqueue().Remove(Turn);
		ResetSlot();
		m_Whip = null;
		m_Operator = null;
		m_iMotion = 0;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish()
	{
		GRAY_HandheldRadioComponent radio = Radio();
		if (radio && m_iMotion < 0 && m_Whip && Part(m_iSlot) == m_Whip)
		{
			InventoryStorageManagerComponent inventory = SocketOperator(radio, m_Operator);
			if (inventory)
			{
				BaseInventoryStorageComponent dst = Destination(inventory, m_Whip);
				if (!dst || !inventory.TryMoveItemToStorage(m_Whip, dst))
				{
					int operation = GRAY_EPanelCommand.UNSCREW;
					if (m_iSlot == 1)
						operation = GRAY_EPanelCommand.DETACH_GPS;
					m_Operator.GRAY_OperationFailed(radio, operation);
				}
			}
		}
		m_Whip = null;
		m_Operator = null;
		m_iMotion = 0;
		Changed();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(Turn);
		GetGame().GetCallqueue().Remove(BindSeat);
		GetGame().GetCallqueue().Remove(Changed);
		if (m_Seat)
		{
			m_Seat.GetAttachedEntityInvoker().Remove(SocketChanged);
			m_Seat.GetDetachedEntityInvoker().Remove(SocketChanged);
		}
		super.OnDelete(owner);
	}
}

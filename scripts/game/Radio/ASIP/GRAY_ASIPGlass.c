//! One client-side render target per exposed, nearby physical set. Hidden
//! cargo, the dedicated server and distant vehicles own no display widgets.
class GRAY_ASIPGlass
{
	static const float RANGE = 3.0;
	protected GRAY_ASIPConsole m_Console;
	protected GRAY_ASIPHousing m_Rack;
	protected GRAY_RT1523Component m_Handheld;
	protected InventoryItemComponent m_Item;
	protected ref GRAY_PackLCD m_Surface;
	protected float m_fNextRequest;

	void GRAY_ASIPGlass(GRAY_ASIPConsole console, GRAY_RT1523Component item)
	{
		m_Console = console;
		m_Rack = GRAY_ASIPHousing.Cast(console);
		m_Handheld = item;
		if (item)
			m_Item = InventoryItemComponent.Cast(console.GetOwner().FindComponent(InventoryItemComponent));
		GetGame().GetCallqueue().Call(Check);
	}

	static bool Nearby(IEntity viewer, IEntity owner)
	{
		if (!owner || owner.IsDeleted() || !viewer || !GRAY_PanelLink.Nearby(viewer, owner))
			return false;
		if (vector.DistanceSq(viewer.GetOrigin(), owner.GetOrigin()) <= RANGE * RANGE)
			return true;
		// A standing operator's feet can be outside the display radius
		// while the character's eyes are still in reach of the switches.
		GRAY_ASIPHousing rack = GRAY_ASIPHousing.Cast(owner.FindComponent(GRAY_ASIPHousing));
		return rack && rack.WithinReach(SCR_ChimeraCharacter.Cast(viewer), false);
	}

	protected bool Exposed(IEntity owner)
	{
		if (m_Rack)
			return m_Rack.Mounted() && owner.GetParent() != null;
		if (!m_Handheld || !m_Item || m_Console.Mounted() || m_Handheld.HasHandDisplay() || m_Handheld.GetMode() == EGadgetMode.IN_HAND)
			return false;
		InventoryStorageSlot slot = m_Item.GetParentSlot();
		if (!slot)
			return !owner.GetParent();
		if (!GRAY_ASIPReceiverSlot.Cast(slot) || !slot.GetStorage())
			return false;
		IEntity pack = slot.GetStorage().GetOwner();
		if (!pack)
			return false;
		InventoryItemComponent bag = InventoryItemComponent.Cast(pack.FindComponent(InventoryItemComponent));
		return bag && !bag.GetParentSlot() && !pack.GetParent();
	}

	protected void Check()
	{
		if (!m_Console || !m_Console.GetOwner() || m_Console.GetOwner().IsDeleted())
			return;
		Refresh();
		int ms = 500;
		if (m_Surface)
			ms = 90;
		GetGame().GetCallqueue().CallLater(Check, ms, false);
	}

	void Refresh()
	{
		if (!m_Console)
			return;
		IEntity owner = m_Console.GetOwner();
		if (!Nearby(SCR_PlayerController.GetLocalControlledEntity(), owner) || !Exposed(owner))
		{
			Detach();
			return;
		}
		if (!m_Surface)
		{
			// A re-equipped world mesh can be back in its bind pose even
			// though the last movement happened while it was in hand.
			if (m_Handheld)
				GRAY_PackFace.Pose(m_Console, owner);
			m_Surface = GRAY_PackLCD.ForRadio(m_Console);
			if (!m_Surface.Open(owner))
			{
				m_Surface = null;
				return;
			}
		}
		if (m_Rack && !Replication.IsServer() && !m_Rack.HasReadout() && GRAY_ASIPMachine.Now() >= m_fNextRequest)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
				pc.GRAY_ReadRack(GRAY_SpeakerReceiver.DeviceId(owner));
			m_fNextRequest = GRAY_ASIPMachine.Now() + 1000;
		}
		m_Surface.Paint(m_Console);
	}

	void Detach()
	{
		if (m_Surface)
		{
			IEntity owner;
			if (m_Console)
				owner = m_Console.GetOwner();
			m_Surface.Close(owner);
			m_Surface = null;
		}
		// A page can arrive before the mount attachment on a joining client.
		// Discard that early snapshot too, so re-entry requests a fresh one.
		if (m_Rack && m_Rack.HasReadout())
			m_Rack.ForgetReadout();
		m_fNextRequest = 0;
	}

	void Stop()
	{
		if (GetGame())
			GetGame().GetCallqueue().Remove(Check);
		Detach();
		m_Console = null;
	}
}

// A new observer requests one snapshot. Subsequent edits come from the
// server's normal commit path. Range and life state are checked at both ends.
modded class SCR_PlayerController
{
	protected float m_fNextRackRead;

	void GRAY_ReadRack(RplId id)
	{
		if (!Replication.IsServer() && this == GetGame().GetPlayerController() && id != RplId.Invalid())
			Rpc(RpcAsk_GRAYRackPage, id);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYRackPage(RplId id)
	{
		if (!Replication.IsServer())
			return;
		float now = GRAY_ASIPMachine.Now();
		if (now < m_fNextRackRead)
			return;
		m_fNextRackRead = now + 120;
		GRAY_ASIPHousing rack = GRAY_ASIPHousing.Cast(GRAY_ASIPConsole.Find(GRAY_SpeakerReceiver.Resolve(id)));
		if (rack)
			rack.SendPage(this, id);
	}

	void GRAY_RackPage(RplId id, int page, string label, int shift, int stroke)
	{
		if (Replication.IsServer())
			Rpc(RpcDo_GRAYRackPage, id, page, label, shift, stroke);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYRackPage(RplId id, int page, string label, int shift, int stroke)
	{
		if (this != GetGame().GetPlayerController())
			return;
		IEntity owner = GRAY_SpeakerReceiver.Resolve(id);
		if (!GRAY_ASIPGlass.Nearby(GetControlledEntity(), owner))
			return;
		GRAY_ASIPHousing rack = GRAY_ASIPHousing.Cast(GRAY_ASIPConsole.Find(owner));
		if (rack)
			rack.ReceivePage(page, label, shift, stroke);
	}
}

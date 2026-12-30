//! Scenario interaction with the game's existing remote-fuze component.
//! Only the server owns links. Neither a target entity ID nor a position comes from a client.
class GRAY_PhoneLink
{
	GRAY_PhoneLine Line;
	SCR_PlayerController Operator;
	SCR_ExplosiveChargeComponent Charge;
	bool Placed;
	protected RplId m_Id;
	protected float m_fGrace;

	//------------------------------------------------------------------------------------------------
	bool Begin(GRAY_PhoneLine line, SCR_PlayerController pc, SCR_ExplosiveChargeComponent target)
	{
		if (!Replication.IsServer() || !line || !line.Device || !line.Device.HeldBy(pc) || line.Link || line.Call)
			return false;
		if (!target || !target.GetTrigger() || target.GetUsedFuzeType() != SCR_EFuzeType.NONE)
			return false;
		IEntity item = target.GetOwner();
		if (!item || item.GetParent() || item.IsDeleted() || vector.DistanceSq(pc.GetControlledEntity().GetOrigin(), item.GetOrigin()) > 4)
			return false;
		RplComponent node = RplComponent.Cast(item.FindComponent(RplComponent));
		if (!node || node.Role() != RplRole.Authority || !target.GetRplId().IsValid())
			return false;
		m_Id = GRAY_SpeakerReceiver.DeviceId(line.Device.GetOwner());
		if (m_Id == RplId.Invalid())
			return false;
		Line = line;
		Operator = pc;
		Charge = target;
		Charge.GetTrigger().SetUser(ChimeraCharacter.Cast(pc.GetControlledEntity()));
		Charge.ConnectDetonator(SCR_EFuzeType.REMOTE, m_Id);
		if (!Charge.IsDetonatorConnected(m_Id))
			return false;
		line.Link = this;
		m_fGrace = GetGame().GetWorld().GetWorldTime() + 45000;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Retain(bool active)
	{
		if (!Line || !Line.Device || !Line.Device.GetOwner() || Line.Device.GetOwner().IsDeleted())
			return;
		IEntity item = Line.Device.GetOwner();
		SCR_GarbageSystem garbage = SCR_GarbageSystem.GetByEntityWorld(item);
		if (garbage)
			garbage.UpdateBlacklist(item, active || item.GetParent() != null);
	}

	//------------------------------------------------------------------------------------------------
	bool Update(float now)
	{
		if (!Line || !Line.Device || !Line.Powered || !Charge || !Charge.GetOwner() || Charge.GetOwner().IsDeleted())
			return false;
		if (Charge.GetUsedFuzeType() != SCR_EFuzeType.REMOTE || !Charge.IsDetonatorConnected(m_Id) || Charge.GetOwner().GetParent())
			return false;
		IEntity item = Line.Device.GetOwner();
		if (!item || item.IsDeleted())
			return false;
		if (item.GetParent() || Line.Carrier())
		{
			if (Placed || !Operator || Line.Holder() != Operator || now >= m_fGrace)
				return false;
			return vector.DistanceSq(Operator.GetControlledEntity().GetOrigin(), Charge.GetOwner().GetOrigin()) <= 9;
		}
		if (vector.DistanceSq(item.GetOrigin(), Charge.GetOwner().GetOrigin()) > 9)
			return false;
		if (!Placed)
		{
			Placed = true;
			Retain(true);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		if (Charge && Charge.GetOwner() && !Charge.GetOwner().IsDeleted() && Charge.IsDetonatorConnected(m_Id))
			Charge.RemoveDetonatorFromTheList(m_Id);
		if (Placed)
			Retain(false);
		if (Line && Line.Link == this)
			Line.Link = null;
		Charge = null;
	}

	//------------------------------------------------------------------------------------------------
	bool Signal(SCR_PlayerController caller, float now)
	{
		if (!Replication.IsServer() || !caller || !Update(now) || !Placed || !caller.GetControlledEntity())
			return false;
		SCR_ExplosiveTriggerComponent trigger = Charge.GetTrigger();
		if (!trigger)
			return false;
		// Consume the link before the scenario callback, which can delete both items inline.
		Line.Link = null;
		Retain(false);
		trigger.SetUser(ChimeraCharacter.Cast(caller.GetControlledEntity()));
		trigger.UseTrigger();
		return true;
	}
}

//! A crew box belongs to its occupant. A turret action follows the turret
//! pivot, while the station and issued endpoint still belong to the hull.
class GRAY_CrewLeanAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.CheckBox, "Focus the commander's master amplifier")]
	bool Master;

	protected GRAY_FixedPanel Resolve(IEntity user)
	{
		if (!user || user != SCR_PlayerController.GetLocalControlledEntity() || GRAY_ASIPView.Current() || GRAY_FixedPanel.OnCrewDial(GetOwner()))
			return null;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(user.FindComponent(CompartmentAccessComponent));
		if (!access)
			return null;
		BaseCompartmentSlot seat = access.GetCompartment();
		if (!Master)
		{
			GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(GetOwner().FindComponent(GRAY_VehicleComms));
			if (kit && kit.HasPhoneBox() && GetContextIndex("gray_audio_" + kit.HandsetSeat) >= 0 && kit.AimingAtPhone(user))
				return null;
		}
		if (!seat && !Master && GetContextIndex(GRAY_LavPanel.CONTEXT) >= 0)
		{
			GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(GetOwner().FindComponent(GRAY_VehicleComms));
			if (fit && fit.RearPanel() && fit.RearPanel().CanLean(user))
				return fit.RearPanel();
		}
		if (!seat || seat.GetOccupant() != user || (GetOwner() != seat.GetVehicle() && GetOwner() != seat.GetOwner()))
			return null;
		if (!Master && GetContextIndex(GRAY_CrewMount.SeatContext(seat)) < 0 && GetContextIndex("gray_lean_" + seat.GetCompartmentName()) < 0)
			return null;
		return GRAY_FixedPanel.CrewPanel(user, seat.GetVehicle(), Master);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return Resolve(user) != null;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GRAY_ASIPView.Lean(Resolve(pUserEntity));
	}
}

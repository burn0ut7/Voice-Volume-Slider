//! A door is a reach action. Only the installed radio supplies the plug.
//! The action selects a latch. It never supplies a cable contact.
[BaseContainerProps()]
class GRAY_CabinRoute
{
	[Attribute("", UIWidgets.EditBox, "Fixed action context in the open doorway")]
	string Context;

	[Attribute("-1", UIWidgets.EditBox, "Native compartment door index. Use -1 for an open bay")]
	int Door;

	//------------------------------------------------------------------------------------------------
	static GRAY_CabinRoute Find(IEntity mount, string context)
	{
		if (!mount || context.IsEmpty())
			return null;
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (fit && fit.HandsetDoors)
		{
			foreach (GRAY_CabinRoute passage : fit.HandsetDoors)
			{
				if (passage && passage.Context == context)
					return passage;
			}
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	bool Open(IEntity mount)
	{
		if (Door < 0)
			return true;
		BaseCompartmentManagerComponent seats = BaseCompartmentManagerComponent.Cast(mount.FindComponent(BaseCompartmentManagerComponent));
		if (!seats || !seats.GetDoorInfo(Door))
			return false;
		if (!seats.IsDoorFake(Door))
			return seats.IsDoorOpen(Door);
		// A fake door can be a closed panel. Only an open-sided fit
		// permits reaching through one, e.g. the uncovered M998.
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		return fit && fit.OpenHandsetBays;
	}

	//------------------------------------------------------------------------------------------------
	// The latch changes before the animated leaf clears the opening.
	bool Ready(IEntity mount)
	{
		if (!Open(mount))
			return false;
		if (Door < 0)
			return true;
		BaseCompartmentManagerComponent seats = BaseCompartmentManagerComponent.Cast(mount.FindComponent(BaseCompartmentManagerComponent));
		return seats.IsDoorFake(Door) || !seats.GetDoorUser(Door);
	}

	//------------------------------------------------------------------------------------------------
	// The server does not spawn a cosmetic mesh. HandsetTail is the
	// measured i_cable exit in the installed assembly's local frame.
	static float Source(IEntity mount, out vector start)
	{
		start = vector.Zero;
		if (!mount)
			return 0;
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (!fit || fit.HandsetTail == vector.Zero || fit.CableLength <= 0)
			return 0;
		start = mount.CoordToParent(fit.HandsetTail);
		return fit.CableLength;
	}
}

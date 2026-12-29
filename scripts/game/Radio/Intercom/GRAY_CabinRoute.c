//! A door is a reach action. Only the installed radio supplies the plug.
//! Points are in vehicle space and do not follow a moving door leaf.
[BaseContainerProps()]
class GRAY_CabinRoute
{
	[Attribute("", UIWidgets.EditBox, "Fixed action context in the open doorway")]
	string Context;

	[Attribute("-1", UIWidgets.EditBox, "Native compartment door index. Use -1 for an open bay")]
	int Door;

	[Attribute("0 0 0", UIWidgets.Coords, "Optional guide after the strain relief, in vehicle space")]
	vector First;

	[Attribute("0 0 0", UIWidgets.Coords, "Optional guide to clear the seat or console")]
	vector Second;

	[Attribute("0 0 0", UIWidgets.Coords, "Optional guide before the doorway")]
	vector Third;

	//------------------------------------------------------------------------------------------------
	static GRAY_CabinRoute Find(IEntity mount, string context)
	{
		if (!mount || context.IsEmpty())
			return null;
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (fit && fit.HandsetGuides)
		{
			foreach (GRAY_CabinRoute passage : fit.HandsetGuides)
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
		return seats.IsDoorFake(Door) || seats.IsDoorOpen(Door);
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
	// The fixed exit is also the start of the outdoor obstacle solver.
	// Keep the geometry available while the visual is retracting.
	int Guides(IEntity mount, UserActionContext point, out vector path[4])
	{
		int count;
		if (First != vector.Zero)
			path[count++] = First;
		if (Second != vector.Zero)
			path[count++] = Second;
		if (Third != vector.Zero)
			path[count++] = Third;
		path[count++] = mount.CoordToLocal(point.GetOrigin());
		return count;
	}

	//------------------------------------------------------------------------------------------------
	static int Trace(IEntity mount, string context, out vector path[4])
	{
		GRAY_CabinRoute route = Find(mount, context);
		if (!route)
			return 0;
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(mount.FindComponent(ActionsManagerComponent));
		if (!actions)
			return 0;
		UserActionContext point = actions.GetContext(context);
		if (!point)
			return 0;
		return route.Guides(mount, point, path);
	}

	//------------------------------------------------------------------------------------------------
	float Remaining(IEntity mount, UserActionContext point, float outside)
	{
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (!fit || fit.HandsetLength <= 0)
			return 0;
		vector path[4];
		int count = Guides(mount, point, path);
		vector previous = fit.HandsetTail;
		float left = fit.HandsetLength;
		for (int i = 0; i < count; i++)
		{
			left -= vector.Distance(previous, path[i]);
			previous = path[i];
		}
		return Math.Min(outside, left);
	}
}

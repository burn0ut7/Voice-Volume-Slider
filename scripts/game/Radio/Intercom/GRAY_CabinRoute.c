//! The rack owns the interaction. Doorways only constrain reach and cable routing.
[BaseContainerProps()]
class GRAY_CabinRoute
{
	[Attribute("", UIWidgets.EditBox, "Fixed action context in the open doorway")]
	string Context;

	[Attribute("-1", UIWidgets.EditBox, "Native compartment door index. Use -1 for an open bay")]
	int Door;

	[Attribute("0", UIWidgets.EditBox, "Maximum eye distance down through an open roof to the receiver, in metres. Zero uses doorway reach.")]
	float OverheadReach;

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
//! Pick one open passage. A handset already in use stays on its own route.
	static UserActionContext Nearby(IEntity car, SCR_ChimeraCharacter actor, ActionsManagerComponent actions, string tether = "")
	{
		if (!car || !actor || !actions)
			return null;
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
		if (!fit || !fit.HandsetDoors)
			return null;
		UserActionContext best;
		float limit = float.MAX;
		vector eye = actor.EyePosition();
		foreach (GRAY_CabinRoute route : fit.HandsetDoors)
		{
			if (!route || (!tether.IsEmpty() && route.Context != tether))
				continue;
			UserActionContext point = actions.GetContext(route.Context);
			if (!point)
				continue;
			float distance = vector.DistanceSq(eye, point.GetOrigin());
			if (route.OverheadReach > 0)
			{
				// Test the actual receiver from above the cabin. Solid roofs
				// and obstructions must pass the same trace as any doorway.
				if (distance > route.OverheadReach * route.OverheadReach)
					continue;
				vector offset = car.CoordToLocal(eye) - car.CoordToLocal(point.GetOrigin());
				if (offset[1] < 0.9 || Math.AbsFloat(offset[0]) > 0.85 || Math.AbsFloat(offset[2]) > 1.35)
					continue;
			}
			else if (distance >= 1.12 * 1.12)
				continue;
			if (distance >= limit || !route.Ready(car) || !ClearBay(car, actor, point))
				continue;
			best = point;
			limit = distance;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	static bool ClearBay(IEntity car, SCR_ChimeraCharacter actor, UserActionContext point)
	{
		TraceParam ray = new TraceParam();
		ray.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerDefs.Projectile;
		ray.Exclude = actor;
		ray.Start = actor.EyePosition();
		ray.End = point.GetOrigin();
		if (car.GetWorld().TraceMove(ray, null) >= 1)
			return true;
		// A hinged door is a child of the hull. Accept only the last
		// hand-width at the verified open latch.
		return ray.TraceEnt && (ray.TraceEnt == car || ray.TraceEnt.GetRootParent() == car)
			&& vector.DistanceSq(ray.ContactPoint, ray.End) < 0.01;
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
		vector tail = fit.HandsetTail;
		GRAY_AudioStorage ports = GRAY_AudioStorage.Find(mount);
		if (ports && ports.Shared())
		{
			int index = ports.PhonePort();
			if (index < 0)
				return false;
			// RT-1523 i_audio plus the fitted U-229 boot, in shelf coordinates.
			if (index != GRAY_AudioStorage.SPEAKER)
			{
				tail = "0.108391 1.24586 0.208149";
				if (index == GRAY_AudioStorage.UPPER)
					tail[1] = tail[1] + 0.03134;
			}
		}
		start = mount.CoordToParent(tail);
		return fit.CableLength;
	}
}

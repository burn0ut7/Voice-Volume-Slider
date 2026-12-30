//! Geometry shared by direct speech and radio. The two paths classify
//! materials and openings independently.
class GRAY_VehicleHull
{
	protected IEntity m_Vehicle;

	//------------------------------------------------------------------------------------------------
	// Only this vehicle. The people in it and what they carry do not count.
	protected bool Body(notnull IEntity hit, vector start = "0 0 0", vector dir = "0 0 0")
	{
		IEntity part = hit;
		while (part)
		{
			if (part == m_Vehicle)
				return true;
			if (part.IsInherited(ChimeraCharacter))
				return false;
			part = part.GetParent();
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// One bit for each open door or hatch on the hull, and on the turret when the seat is in one.
	protected static int Doors(BaseCompartmentSlot seat, IEntity vehicle)
	{
		BaseCompartmentManagerComponent own = seat.GetManager();
		BaseCompartmentManagerComponent hull = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		int doors = Open(hull);
		if (own != hull)
			doors = doors * 31 + Open(own);
		return doors;
	}

	//------------------------------------------------------------------------------------------------
	protected static int Open(BaseCompartmentManagerComponent manager)
	{
		int doors;
		for (int i = 0; manager && i < 24; i++)
		{
			if (!manager.GetDoorInfo(i))
				break;
			// Fake doors report permanently open, even on sealed armor.
			if (manager.IsDoorOpen(i) && !manager.IsDoorFake(i))
				doors |= 1 << i;
		}
		return doors;
	}
}

//! Only the air path from an installed loudspeaker. Private audio and
//! receiver sensitivity do not depend on the state of a door.
enum GRAY_ECabinShell
{
	OPEN,
	GLAZED,
	ARMORED
}

modded class GRAY_VehicleComms
{
	[Attribute("0", UIWidgets.ComboBox, "How the hull attenuates a loudspeaker heard outside", "", ParamEnumArray.FromEnum(GRAY_ECabinShell))]
	int SpeakerCabin;

	[Attribute("0 1.1 0", UIWidgets.Coords, "Installed radio loudspeaker position in vehicle space")]
	vector SpeakerPosition;

	protected float m_fNextApertures;
	protected bool m_bOpenCab;
	protected ref array<vector> m_Openings;
	protected BaseCompartmentManagerComponent m_CabinDoors;

	//------------------------------------------------------------------------------------------------
	// Read the native doors once per active hull, shared by all nearby ears.
	// Entry points indicate which side is open, never a cable constraint.
	protected void SampleOpenings(IEntity vehicle, float now)
	{
		if (m_Openings && now < m_fNextApertures)
			return;
		if (!m_Openings)
		{
			m_Openings = {};
			m_CabinDoors = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		}
		m_Openings.Clear();
		m_fNextApertures = now + 150;
		bool fitted;
		for (int index = 0; m_CabinDoors && index < 24; index++)
		{
			CompartmentDoorInfo door = m_CabinDoors.GetDoorInfo(index);
			if (!door)
				break;
			if (m_CabinDoors.IsDoorFake(index))
				continue;
			fitted = true;
			if (!m_CabinDoors.IsDoorOpen(index) || !door.GetEntryPointInfo())
				continue;
			m_Openings.Insert(vehicle.CoordToLocal(door.GetEntryPointInfo().GetWorldTransformAxis(3)));
		}
		// The open M998 inherits the armored carrier's radio shelf but has
		// no operable doors. A fake door on a sealed hull is never a gap.
		m_bOpenCab = !fitted && SpeakerCabin == GRAY_ECabinShell.GLAZED;
	}

	//------------------------------------------------------------------------------------------------
	float SpeakerGain(IEntity listener, vector ear, int kind)
	{
		IEntity vehicle = GetOwner();
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(this);
		if (!vehicle || (kind == GRAY_SpeakerReceiver.RACK && fit.LS671 && !fit.LSOn()))
			return 0;
		if (SpeakerCabin == GRAY_ECabinShell.OPEN || CompartmentAccessComponent.GetVehicleIn(listener) == vehicle)
			return 1;
		SampleOpenings(vehicle, vehicle.GetWorld().GetWorldTime());
		if (m_bOpenCab)
			return 1;
		bool armored = SpeakerCabin == GRAY_ECabinShell.ARMORED;
		if (!m_Openings.IsEmpty())
		{
			vector local = vehicle.CoordToLocal(ear);
			foreach (vector opening : m_Openings)
			{
				if (opening[1] > 1.25)
				{
					// A raised roof hatch radiates above the hull. Someone
					// down beside the opposite plate still hears nothing.
					if (local[1] >= opening[1] - 0.2 && vector.DistanceSqXZ(local, opening) < 4)
						return 0.25;
					continue;
				}
				int axis;
				if (Math.AbsFloat(opening[2]) > 1.5 * Math.AbsFloat(opening[0]))
					axis = 2;
				if (local[axis] * opening[axis] <= 0)
					continue;
				if (armored)
					return 0.35;
				return 0.6;
			}
		}
		if (armored)
			return 0;
		return 0.2;
	}
}

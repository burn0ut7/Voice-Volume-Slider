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
	// Only a closed driving or passenger compartment shields the ear.
	// A turned-out operator hears the open air. There are no ray casts here.
	static GRAY_VehicleComms Enclosure(IEntity actor)
	{
		ChimeraCharacter body = ChimeraCharacter.Cast(actor);
		if (!body || !body.IsInVehicle())
			return null;
		CompartmentAccessComponent access = body.GetCompartmentAccessComponent();
		if (!access)
			return null;
		BaseCompartmentSlot seat = access.GetCompartment();
		if (!seat || seat.GetOccupant() != body || seat.IsOccupantTurnedOut())
			return null;
		IEntity vehicle = seat.GetVehicle();
		if (!vehicle)
			return null;
		return GRAY_VehicleComms.Cast(vehicle.FindComponent(GRAY_VehicleComms));
	}

	//------------------------------------------------------------------------------------------------
	// A public voice can cross two hulls. The server's selection and
	// the client's stereo mix must agree on every crossed boundary.
	static float AirPath(GRAY_VehicleComms source, vector speaker, IEntity listener, vector ear, int kind)
	{
		if (source && kind == GRAY_SpeakerReceiver.RACK && source.LS671 && !source.LSOn())
			return 0;
		GRAY_VehicleComms room = Enclosure(listener);
		if (room == source)
			return 1;
		float gain = 1;
		if (source)
			gain = source.AcrossHull(ear);
		if (room && gain > 0)
			gain *= room.AcrossHull(speaker);
		return gain;
	}

	//------------------------------------------------------------------------------------------------
	protected float AcrossHull(vector outside)
	{
		if (SpeakerCabin == GRAY_ECabinShell.OPEN)
			return 1;
		IEntity vehicle = GetOwner();
		if (!vehicle)
			return 0;
		SampleOpenings(vehicle, vehicle.GetWorld().GetWorldTime());
		if (m_bOpenCab)
			return 1;
		bool armored = SpeakerCabin == GRAY_ECabinShell.ARMORED;
		if (!m_Openings.IsEmpty())
		{
			vector local = vehicle.CoordToLocal(outside);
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

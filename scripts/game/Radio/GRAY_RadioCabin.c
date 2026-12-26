// Loss into a vehicle, from its real body. Rays leave the seat in every direction. Metal stops them, while
// glass, canvas and open doors let them out. How much of the view is open, and how large the openings are
// against the wave, gives the loss. Sources and limits are in RADIO-EXPERIMENTS.md#vehicles.
//
// A seat is worked out once, a few rays at a time, and kept. Rack antennas sit outside and never ask.
class GRAY_RadioCabin
{
	// Rays for a full answer, and how many one visit may trace.
	static const int RAYS = 256;
	static const int BATCH = 64;
	// Damage is noticed after this many milliseconds.
	static const int LIFE = 30000;
	static const int SEATS = 128;
	static const float REACH = 15;
	// Step past glass or canvas before looking for the next surface, in metres.
	static const float SKIP = 0.05;
	static const int LAYERS = 8;
	// Head height above the seat in metres.
	static const float HEAD = 0.7;
	static const float DEEPEST = 100;

	protected static ref map<string, ref GRAY_RadioCabin> s_mSeats = new map<string, ref GRAY_RadioCabin>();
	// Counter for the cost check.
	static int Traces;

	protected int m_iMade;
	protected int m_iRays;
	protected int m_iOpen;
	protected int m_iMetal;
	protected float m_fMetal;
	protected IEntity m_Vehicle;

	//------------------------------------------------------------------------------------------------
	static float Loss(BaseCompartmentSlot seat, float mhz)
	{
		IEntity vehicle = seat.GetVehicle();
		IEntity owner = seat.GetOwner();
		if (!vehicle || !owner)
			return 0;
		int now = System.GetTickCount();
		string key = string.Format("%1 %2 %3", vehicle.GetID(), owner.GetID(), seat.GetCompartmentSlotID());
		GRAY_RadioCabin cabin = s_mSeats.Get(key);
		if (!cabin || cabin.m_Vehicle != vehicle || now - cabin.m_iMade > LIFE || now < cabin.m_iMade)
		{
			if (s_mSeats.Count() >= SEATS)
				s_mSeats.Clear();
			cabin = new GRAY_RadioCabin();
			cabin.m_iMade = now;
			cabin.m_Vehicle = vehicle;
			s_mSeats.Set(key, cabin);
		}
		if (cabin.m_iRays < RAYS)
			cabin.Look(vehicle.GetWorld(), seat.GetPosition() + vehicle.GetTransformAxis(1) * HEAD, vehicle);
		return cabin.Answer(mhz);
	}

	//------------------------------------------------------------------------------------------------
	protected float Answer(float mhz)
	{
		// With no gap found, one could still hide between the rays.
		float open = Math.Max(m_iOpen, 0.5) / m_iRays;
		float size = 1;
		if (m_iMetal > 0)
			size = m_fMetal / m_iMetal;
		return Leak(open, size, mhz);
	}

	//------------------------------------------------------------------------------------------------
	// Loss through openings that fill this share of the view from this distance in metres.
	static float Leak(float open, float distance, float mhz)
	{
		if (open >= 0.499)
			return 0;
		// One round hole with the same view. Distance over radius.
		float side = 1 - 2 * open;
		float deep = side / Math.Sqrt(1 - side * side);
		// A hole whose rim is as long as the wave rings and lets it straight in.
		float rim = Math.PI2 * distance / deep * mhz / 299.792458;
		if (rim >= 0.999)
			return 0;
		// Static field behind a hole in a metal sheet. A metal body on the ground gathers three times
		// the field that would be there without it.
		float field = 3 * (Math.Atan2(1, deep) - deep / (1 + deep * deep)) / Math.PI;
		field = field / (1 - rim * rim);
		return Math.Clamp(-20 * Math.Log10(Math.Max(field, 0.000001)), 0, DEEPEST);
	}

	//------------------------------------------------------------------------------------------------
	static void Forget()
	{
		s_mSeats.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void Look(BaseWorld world, vector at, IEntity vehicle)
	{
		TraceParam ray = new TraceParam();
		ray.Flags = TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		for (int i = 0; i < BATCH; i++)
		{
			// Every batch covers the whole sphere, and later ones fill the gaps.
			int step = m_iRays;
			float height = 0;
			float half = 0.5;
			int digits = step;
			while (digits > 0)
			{
				if (digits & 1)
					height += half;
				half *= 0.5;
				digits = digits >> 1;
			}
			float up = height * 2 - 1 + 1.0 / RAYS;
			float flat = Math.Sqrt(Math.Max(0, 1 - up * up));
			vector way = Vector(Math.Cos(step * 2.399963) * flat, up, Math.Sin(step * 2.399963) * flat);
			float gone = 0;
			bool stopped = false;
			for (int layer = 0; layer < LAYERS && gone < REACH; layer++)
			{
				ray.Start = at + way * gone;
				ray.End = at + way * REACH;
				ray.SurfaceProps = null;
				Traces++;
				float hit = world.TraceMove(ray, Body);
				if (hit >= 1)
					break;
				gone += hit * (REACH - gone);
				GameMaterial skin = ray.SurfaceProps;
				if (!skin || Metal(skin.GetName()))
				{
					stopped = true;
					break;
				}
				gone += SKIP;
			}
			m_iRays++;
			if (stopped)
			{
				m_iMetal++;
				m_fMetal += gone;
			}
			else
			{
				m_iOpen++;
			}
		}
	}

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
	// Vehicles are metal unless the game's own surface material says otherwise.
	static bool Metal(string name)
	{
		name.ToLower();
		array<string> clear = {"glass", "fabric", "canvas", "cloth", "leather", "plastic", "rubber", "wood", "foam", "weapon"};
		foreach (string part : clear)
		{
			if (name.Contains(part))
				return false;
		}
		return true;
	}
}

//! One endpoint of a listener's direct speech path. No network or radio state.
//! Sample the local head once per mixer pass, and distant heads only inside voice range.
class GRAY_DirectVoice : GRAY_VehicleHull
{
	protected ChimeraCharacter m_Body;
	protected vector m_vHead;
	protected BaseCompartmentSlot m_Seat;
	protected float m_fMotor = 1;

	// Openings are measured from this seat. The moving line to the other head
	// is checked separately, so stepping in front of the opening matters.
	protected ref TraceParam m_Ray;
	protected vector m_vSeatPoint;
	protected vector m_vOpening;
	protected int m_iDoors;
	protected static const int SURVEY_MS = 900;
	protected static int s_iNextPhase;
	protected int m_iPhase;
	protected float m_fChecked = -1;
	protected float m_fSwingUntil;
	protected float m_fNextSurvey;
	protected int m_iClear;
	protected float m_fLeak;
	protected bool m_bOverhead;

	// Spread routine checks across twelve mixer passes. Seats, doors
	// and head movement still invalidate the geometry immediately.
	void GRAY_DirectVoice()
	{
		m_iPhase = s_iNextPhase;
		s_iNextPhase = (s_iNextPhase + 75) % SURVEY_MS;
	}

	//------------------------------------------------------------------------------------------------
	void Sample(notnull ChimeraCharacter body)
	{
		m_Body = body;
		m_vHead = body.EyePosition();
		BaseCompartmentSlot seat;
		if (body.IsInVehicle())
		{
			CompartmentAccessComponent access = body.GetCompartmentAccessComponent();
			if (access)
				seat = access.GetCompartment();
			if (seat && (seat.GetOccupant() != body || seat.IsOccupantTurnedOut()))
				seat = null;
		}

		IEntity vehicle;
		if (seat)
			vehicle = seat.GetVehicle();
		if (vehicle != m_Vehicle || seat != m_Seat)
		{
			m_Seat = seat;
			m_Vehicle = vehicle;
			m_fChecked = -1;
			m_fNextSurvey = 0;
			m_iDoors = 0;
			m_fSwingUntil = 0;
		}

		m_fMotor = 1;
		if (vehicle)
			m_fMotor = Motor(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! Use the speaker's head, never the listener camera. Leave room for
	//! an over-the-shoulder conversation and soften the effect up close.
	static float Facing(float dot, float metres)
	{
		float rear = Math.Clamp(0.5 - 0.5 * dot, 0, 1);
		return 1 - 0.48 * rear * rear * Math.Clamp((metres - 0.5) / 2.5, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! The native soundscape already supplies engine noise. Only trim voice
	//! for the extra effort of talking over it, once per shared vehicle.
	protected static float Motor(IEntity vehicle)
	{
		VehicleHelicopterSimulation rotor = VehicleHelicopterSimulation.Cast(vehicle.FindComponent(VehicleHelicopterSimulation));
		if (rotor && rotor.RotorCount() > 0)
			return 1 - 0.76 * GRAY_MotorPickup.RotorSpeed(vehicle, rotor);

		BaseVehicleControllerComponent engine = BaseVehicleControllerComponent.Cast(vehicle.FindComponent(BaseVehicleControllerComponent));
		if (!engine || !engine.IsEngineOn())
			return 1;

		Physics physics = vehicle.GetPhysics();
		if (!physics)
			return 0.8;

		return 0.8 - 0.28 * Math.Clamp(physics.GetVelocity().Length() / 20, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! The acoustic model has no bearing on RF shielding. A fabric roof,
	//! ordinary side glass and armored glass need different speech paths.
	protected static float Panel(GameMaterial material)
	{
		if (!material)
			return 0;

		string name = material.GetName();
		name.ToLower();
		if (name.Contains("armor"))
			return 0;

		if (name.Contains("fabric") || name.Contains("canvas") || name.Contains("plastic") || name.Contains("cloth"))
			return 0.125;

		if (name.Contains("glass"))
			return 0.03;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Air(vector start, vector end)
	{
		if (!m_Ray)
		{
			m_Ray = new TraceParam();
			m_Ray.Flags = TraceFlags.ENTS;
			m_Ray.LayerMask = EPhysicsLayerPresets.Projectile;
		}

		m_Ray.Start = start;
		m_Ray.End = end;
		m_Ray.SurfaceProps = null;
		return m_Vehicle.GetWorld().TraceMove(m_Ray, Body) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Check the real opening left by animated doors, missing tops and
	//! hatches. Some closed armored vehicles have always-open fake doors.
	protected void Survey(float now)
	{
		if (m_fChecked == now)
			return;

		m_fChecked = now;
		vector local = m_Vehicle.CoordToLocal(m_vHead);
		int doors = Doors(m_Seat, m_Vehicle);
		if (doors != m_iDoors)
		{
			m_iDoors = doors;
			m_fSwingUntil = now + 1800;
		}
		else if (now < m_fNextSurvey && vector.DistanceSq(local, m_vSeatPoint) < 0.04)
			return;

		m_vSeatPoint = local;
		int tick = now;
		int elapsed = (tick + m_iPhase) % SURVEY_MS;
		m_fNextSurvey = now + SURVEY_MS - elapsed;
		if (now < m_fSwingUntil)
			m_fNextSurvey = now + 100;

		m_iClear = 0;
		m_vOpening = vector.Zero;
		m_fLeak = 0;
		vector right = m_Vehicle.GetTransformAxis(0);
		vector front = m_Vehicle.GetTransformAxis(2);
		int soft, glass;
		m_bOverhead = Air(m_vHead, m_vHead + m_Vehicle.GetTransformAxis(1) * 5);
		if (!m_bOverhead && Panel(m_Ray.SurfaceProps) >= 0.125)
			soft = 2;

		for (int i = 0; i < 8; i++)
		{
			float angle = i * Math.PI * 0.25;
			vector radial = Vector(Math.Cos(angle), 0, Math.Sin(angle));
			vector direction = right * radial[0] + front * radial[2];
			if (Air(m_vHead, m_vHead + direction * 8))
			{
				m_iClear++;
				m_vOpening += radial;
				continue;
			}

			float panel = Panel(m_Ray.SurfaceProps);
			if (panel >= 0.125)
				soft++;
			else if (panel > 0)
				glass++;
		}

		// A seat back in a LAV or the edge of a window in an armored
		// door does not make the whole hull acoustically transparent.
		if (soft >= 2)
			m_fLeak = 0.125;
		else if (glass >= 3)
			m_fLeak = 0.03;

		if (m_vOpening.LengthSq() > 0.01)
			m_vOpening.Normalize();
	}

	//------------------------------------------------------------------------------------------------
	//! A panel or a bend around a corner costs both clarity and reach.
	//! Ease the last quarter so standing on the edge does not chop words.
	protected static float Through(float gain, float metres, float reach)
	{
		if (gain <= 0 || metres >= reach)
			return 0;

		float left = Math.Min(1, 4 * (reach - metres) / reach);
		return gain * left * left * (3 - 2 * left);
	}

	//------------------------------------------------------------------------------------------------
	protected float Across(vector other, float metres, float radius, float now, inout bool muffled)
	{
		Survey(now);
		// Require an exit as well as a clear line. A single long trace
		// can slip between plates or end inside a large vehicle.
		if (m_iClear == 0 && !m_bOverhead)
		{
			muffled = true;
			return Through(m_fLeak, metres, radius * m_fLeak * 1.4);
		}

		vector delta = other - m_vHead;
		float height = vector.Dot(delta, m_Vehicle.GetTransformAxis(1));
		bool toward = m_iClear > 0;
		float bend = 1;
		if (m_iClear > 0 && m_iClear < 4 && m_vOpening.LengthSq() > 0.01 && metres > 0)
		{
			vector local = m_Vehicle.VectorToLocal(delta);
			float side = vector.Dot(m_vOpening, local) / metres;
			bend = Math.Clamp(0.8 + 0.4 * side, 0.4, 1);
			toward = side > 0.25;
		}
		if (m_bOverhead && height > 0.3 * metres)
			toward = true;

		if (toward)
		{
			int paths = ClearPaths(delta, other, metres);
			if (paths >= 2)
			{
				if (m_iClear >= 4 && m_bOverhead)
					return 1;

				return Through(0.6 + 0.1 * paths, metres, 0.75 * radius);
			}
		}

		// A single open door favors its side of the hull. A soft panel
		// on the opposite side must never get quieter as that door opens.
		muffled = true;
		float width = Math.Min(m_iClear, 4) * 0.25;
		float corner = Through((0.14 + 0.31 * width) * bend, metres, radius * (0.18 + 0.32 * width) * bend);
		return Math.Max(corner, Through(m_fLeak, metres, radius * m_fLeak * 1.4));
	}

	//------------------------------------------------------------------------------------------------
	protected int ClearPaths(vector delta, vector other, float metres)
	{
		vector end = other;
		if (metres > 10)
			end = m_vHead + delta * (10 / metres);

		// A head-sized fan avoids hearing a whole sentence through a seam.
		vector offset = Vector(-delta[2], 0, delta[0]);
		if (offset.LengthSq() < 0.0001)
			offset = m_Vehicle.GetTransformAxis(0);
		offset = offset.Normalized() * 0.13;
		offset[1] = 0.06;
		int paths;
		if (Air(m_vHead, end))
			paths++;
		if (Air(m_vHead + offset, end + offset))
			paths++;
		if (Air(m_vHead - offset, end - offset))
			paths++;
		return paths;
	}

	//------------------------------------------------------------------------------------------------
	//! The remote head can be above the hatch before the slot reports
	//! turnout. An open hatch over a seated driver has no side exits.
	protected IEntity Cabin(float now)
	{
		if (!m_Vehicle)
			return null;

		int hatch = m_Seat.GetTurnOutDoorIndex();
		if (hatch >= 0 && m_Seat.GetManager() && m_Seat.GetManager().IsDoorOpen(hatch))
		{
			Survey(now);
			if (m_bOverhead && m_iClear >= 4)
				return null;
		}

		return m_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	float To(notnull GRAY_DirectVoice listener, float radius, float now, out bool muffled)
	{
		muffled = false;
		vector delta = listener.m_vHead - m_vHead;
		float metres = delta.Length();
		float gain = 1;
		AimingComponent head = m_Body.GetHeadAimingComponent();
		if (head && metres > 0.5)
			gain = Facing(vector.Dot(head.GetAimingDirectionWorld(), delta) / metres, metres);

		if (!m_Vehicle && !listener.m_Vehicle)
			return gain;

		IEntity source = Cabin(now);
		IEntity target = listener.Cabin(now);
		if (source && source == target)
		{
			// A partition (e.g. ambulance cab to treatment bay) is crossed
			// only once. Never charge crew for speaking through their roof.
			if (m_Seat.GetCompartmentSection() != listener.m_Seat.GetCompartmentSection() && !Air(m_vHead, listener.m_vHead))
			{
				muffled = true;
				gain *= Through(0.125, metres, radius * 0.18);
			}
			return gain * m_fMotor;
		}

		if (source)
			gain *= m_fMotor * Across(listener.m_vHead, metres, radius, now, muffled);
		if (gain > 0 && target)
			gain *= listener.m_fMotor * listener.Across(m_vHead, metres, radius, now, muffled);

		return gain;
	}
}

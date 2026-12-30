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
	protected static const int GLASS = 1;
	protected static const int SOFT = 2;
	protected static const int ARMOR = 3;
	protected int m_iPanel;
	protected bool m_bOverhead;
	protected bool m_bRoofPort;
	protected bool m_bOpenExit;
	protected ref array<BaseCompartmentSlot> m_aSeats;
	protected ref array<int> m_aDoorIndices;
	protected ref array<vector> m_aLowDoors;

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
	protected static int Panel(GameMaterial material)
	{
		if (!material)
			return 0;

		string name = material.GetName();
		name.ToLower();
		if (name.Contains("armor") || name.Contains("armour"))
			return ARMOR;

		if (name.Contains("fabric") || name.Contains("canvas") || name.Contains("plastic") || name.Contains("cloth"))
			return SOFT;

		if (name.Contains("glass"))
			return GLASS;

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
		if (GRAY_DirectWindow.Active)
			GRAY_DirectWindow.Active.Traces++;
		return m_Vehicle.GetWorld().TraceMove(m_Ray, Body) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! An offset gun ring can be open even when there is metal directly
	//! above the driver. Check both legs through the nearby gunner station.
	//! The slot alone says nothing about the state of its hatch.
	protected bool OpenRoofPort(vector up)
	{
		foreach (BaseCompartmentSlot station : m_aSeats)
		{
			if (!station || station == m_Seat || station.GetType() != ECompartmentType.TURRET
				|| station.GetCompartmentSection() != m_Seat.GetCompartmentSection())
				continue;

			vector point = station.GetPosition() + up * 0.7;
			if (vector.DistanceSq(m_vHead, point) > 6.25)
				continue;
			if (Air(point, point + up * 5) && Air(m_vHead, point))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A low exit can be below every head-height ray. Allow one bend through
	//! the closest passenger seat in this section. Both legs must be clear.
	protected bool ReachesDoor(vector entry, vector up)
	{
		if (Air(m_vHead, entry))
			return true;

		float nearest = 9;
		vector via;
		foreach (BaseCompartmentSlot seat : m_aSeats)
		{
			if (!seat || seat == m_Seat || seat.GetType() != ECompartmentType.CARGO
				|| seat.GetCompartmentSection() != m_Seat.GetCompartmentSection())
				continue;

			vector point = seat.GetPosition() + up * 0.7;
			float distanceSq = vector.DistanceSq(point, entry);
			if (distanceSq < nearest && vector.DistanceSq(m_vHead, point) <= 9)
			{
				nearest = distanceSq;
				via = point;
			}
		}
		return nearest < 9 && Air(m_vHead, via) && Air(via, entry);
	}

	//------------------------------------------------------------------------------------------------
	protected void SurveyPorts()
	{
		m_bRoofPort = false;
		m_bOpenExit = false;
		if (m_aLowDoors)
			m_aLowDoors.Clear();
		bool enclosed = !m_bOverhead && m_iClear < 4;
		if (!enclosed && !m_iDoors)
			return;

		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return;

		vector up = m_Vehicle.GetTransformAxis(1);
		if (enclosed)
		{
			if (!m_aSeats)
				m_aSeats = {};
			m_aSeats.Clear();
			manager.GetCompartments(m_aSeats);
			m_bRoofPort = OpenRoofPort(up);
		}
		if (!m_iDoors || m_Seat.GetManager() != manager)
			return;

		if (!m_aDoorIndices)
			m_aDoorIndices = {};
		m_aDoorIndices.Clear();
		m_Seat.GetAvailableDoorIndices(m_aDoorIndices);
		foreach (int index : m_aDoorIndices)
		{
			if (index < 0 || index >= 24 || !(m_iDoors & (1 << index)))
				continue;

			if (m_iClear > 0 || m_bOverhead)
			{
				m_bOpenExit = true;
				return;
			}

			CompartmentDoorInfo door = manager.GetDoorInfo(index);
			if (!door || !door.GetEntryPointInfo())
				continue;

			vector entry = door.GetEntryPointInfo().GetWorldTransformAxis(3) + up * 0.7;
			if (vector.Dot(m_vHead - entry, up) < 0.25 || !ReachesDoor(entry, up))
				continue;

			if (!m_aLowDoors)
				m_aLowDoors = {};
			m_aLowDoors.Insert(m_Vehicle.CoordToLocal(entry));
		}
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

		if (GRAY_DirectWindow.Active)
			GRAY_DirectWindow.Active.Surveys++;
		m_vSeatPoint = local;
		int tick = now;
		// Keep passengers staggered while the door moves too. Its initial
		// state change and any seat change are always checked immediately.
		int cadence = SURVEY_MS;
		if (now < m_fSwingUntil)
			cadence = 150;
		int elapsed = (tick + m_iPhase) % cadence;
		m_fNextSurvey = now + cadence - elapsed;

		m_iClear = 0;
		m_vOpening = vector.Zero;
		m_iPanel = 0;
		vector right = m_Vehicle.GetTransformAxis(0);
		vector front = m_Vehicle.GetTransformAxis(2);
		int soft, armor;
		m_bOverhead = Air(m_vHead, m_vHead + m_Vehicle.GetTransformAxis(1) * 5);
		if (!m_bOverhead)
		{
			int roof = Panel(m_Ray.SurfaceProps);
			if (roof == SOFT)
				soft = 2;
			else if (roof == ARMOR)
				armor = 2;
		}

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

			int panel = Panel(m_Ray.SurfaceProps);
			if (panel == SOFT)
				soft++;
			else if (panel == GLASS)
				m_iPanel = GLASS;
			else if (panel == ARMOR)
				armor++;
		}

		// One ordinary pane is a path even on an armored truck. Require
		// the roof or two side hits for fabric or a sealed armored shell.
		if (soft >= 2)
			m_iPanel = SOFT;
		else if (!m_iPanel && armor >= 2)
			m_iPanel = ARMOR;

		SurveyPorts();
		if (m_vOpening.LengthSq() > 0.01)
			m_vOpening.Normalize();
	}

	//------------------------------------------------------------------------------------------------
	//! Fade to a murmur past the useful talking distance. Let the voice
	//! profile set the final cutoff instead of adding another hard edge.
	protected static float Through(float gain, float metres, float reach)
	{
		if (metres <= 0.75 * reach)
			return gain;

		float past = 4 * metres / reach - 3;
		float loss = 1 + past * past;
		return gain / (loss * loss);
	}

	//------------------------------------------------------------------------------------------------
	//! Keep conversation usable right beside a window. Leave the close
	//! range to the voice profile, then fade the sound through the glass.
	protected float Indirect(float metres, float radius)
	{
		if (m_bRoofPort || m_iPanel == SOFT)
			return Through(0.30, metres, 5 + radius * 0.22);

		// The profile already attenuates speech. Let the filtered voice
		// carry to about 20 m at Yell, or half that through a closed hull.
		float effort = Math.Clamp((radius - 40) / 60, 0, 1);
		if (m_iPanel == ARMOR)
			return Through(0.012 + 0.018 * effort, metres, 3 + radius * 0.09) / Math.Max(1, metres / 5);

		// An unidentified surface is weak evidence of soundproofing.
		float gain = 0.08;
		if (m_iPanel == GLASS)
			gain = 0.20 + 0.08 * effort;

		return Through(gain, metres, 5 + radius * 0.20) / Math.Max(1, metres / 3.5);
	}

	//------------------------------------------------------------------------------------------------
	protected bool SolidPanel()
	{
		return !m_bRoofPort && m_iPanel != SOFT;
	}

	//------------------------------------------------------------------------------------------------
	protected float Across(vector other, float metres, float radius, float now, inout bool muffled, inout bool throughPanel)
	{
		Survey(now);
		// Require an exit as well as a clear line. A single long trace
		// can slip between plates or end inside a large vehicle.
		if (m_iClear == 0 && !m_bOverhead)
		{
			float gain = Indirect(metres, radius);
			bool viaDoor;
			bool atDoor;
			// A solid panel strips the consonants. A real opening bypasses
			// this layer, but cannot clear a panel crossed at the other end.
			if (m_aLowDoors && !m_aLowDoors.IsEmpty())
			{
				// Use the distance via the opening, so an order at the
				// door carries better than one across the opposite plate.
				vector outside = m_Vehicle.CoordToLocal(other);
				foreach (vector entry : m_aLowDoors)
				{
					float path = vector.Distance(m_vSeatPoint, entry) + vector.Distance(entry, outside);
					float opening = Through(0.18, path, radius * 0.20) / Math.Max(1, path * 0.5);
					if (opening <= gain)
						continue;

					gain = opening;
					viaDoor = true;
					atDoor = vector.DistanceSq(entry, outside) <= 4;
				}
			}
			if (!atDoor)
				muffled = true;
			if (!viaDoor && SolidPanel())
				throughPanel = true;

			return gain;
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

		float width = Math.Min(m_iClear, 4) * 0.25;
		if (toward)
		{
			int paths = ClearPaths(delta, other, metres);
			if (paths >= 2)
			{
				if (m_iClear >= 4 && m_bOverhead)
					return 1;

				// Only an open physical exit and a clear head-to-head path
				// bypass the cabin filter. Never undo the other endpoint.
				if (!m_bOpenExit)
					muffled = true;
				float opening = 0.28 + 0.08 * paths + 0.24 * width;
				return Through(opening, metres, Math.Max(4, 0.75 * radius));
			}
		}

		// Keep the thick sound on the far side while the panel carries
		// more than the gap. Brighten at the jamb before the path clears.
		muffled = true;
		float reach = Math.Max(4, radius * (0.18 + 0.32 * width) * bend);
		float corner = Through((0.14 + 0.31 * Math.Sqrt(width)) * bend, metres, reach);
		float panel = Indirect(metres, radius);
		if (panel >= corner && SolidPanel())
			throughPanel = true;
		return Math.Max(corner, panel);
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
		if (paths > 0 && Air(m_vHead - offset, end - offset))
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
		if (m_Seat.GetType() == ECompartmentType.TURRET || (hatch >= 0 && m_Seat.GetManager() && m_Seat.GetManager().IsDoorOpen(hatch)))
		{
			Survey(now);
			if (m_bOverhead && m_iClear >= 4)
				return null;
		}

		return m_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	float To(notnull GRAY_DirectVoice listener, float radius, float now, out bool muffled, out bool throughPanel = false)
	{
		muffled = false;
		throughPanel = false;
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
				throughPanel = true;
				gain *= Through(0.125, metres, radius * 0.18);
			}
			return gain * m_fMotor;
		}

		// Two nearby cabins can compound into silence. Keep the stronger
		// obstruction in full and halve the other loss in decibels.
		float incoming = 1;
		if (target)
			incoming = listener.m_fMotor * listener.Across(m_vHead, metres, radius, now, muffled, throughPanel);
		if (!source || incoming <= 0)
			return gain * incoming;

		float outgoing = m_fMotor * Across(listener.m_vHead, metres, radius, now, muffled, throughPanel);
		if (!target)
			return gain * outgoing;

		return gain * Math.Min(incoming, outgoing) * Math.Sqrt(Math.Max(incoming, outgoing));
	}
}

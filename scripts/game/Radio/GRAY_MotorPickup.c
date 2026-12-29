// The game has no nearby sound-project registry. Track only locally instantiated
// vehicle audio components. No world queries or dedicated server sampling.
modded class SCR_VehicleSoundComponent
{
	static ref set<SCR_VehicleSoundComponent> GRAY_Sources = new set<SCR_VehicleSoundComponent>();
	protected ref GRAY_MotorSounds m_GRAYMotor;
	protected bool m_GRAYResolved;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!System.IsConsoleApp() && GetGame().InPlayMode())
			GRAY_Sources.Insert(this);
	}

	void ~SCR_VehicleSoundComponent()
	{
		if (GRAY_Sources)
			GRAY_Sources.RemoveItem(this);
	}

	GRAY_MotorSounds GRAY_Profile()
	{
		if (!m_GRAYResolved)
		{
			m_GRAYResolved = true;
			m_GRAYMotor = GRAY_MotorSounds.Resolve(GetComponentSource(GetOwner()));
			if (!m_GRAYMotor)
				m_GRAYMotor = GRAY_MotorSounds.Fallback(GetOwner());
		}
		return m_GRAYMotor;
	}
}

class GRAY_MotorPickup
{
	static const ResourceName GLOBALS = "{A60F08955792B575}Sounds/_SharedData/Variables/GlobalVariables.conf";
	protected float m_NextSample, m_NextBump, m_LastVertical, m_LastCheck;
	protected IEntity m_Chassis;
	protected float m_BumpExposure, m_LastSpeed;
	protected int m_Bump = -1;
	protected int m_Last = -1;

	//------------------------------------------------------------------------------------------------
	static float RotorSpeed(IEntity vehicle, VehicleHelicopterSimulation heli)
	{
		float target = heli.RotorGetRPMTarget(0);
		float rpm = Math.AbsFloat(heli.RotorGetRPM(0));
		// Proxy vehicles can publish the audio RPM before their local
		// physics rotor advances. Read the same signal as the native rotor.
		SignalsManagerComponent signals = SignalsManagerComponent.Cast(vehicle.FindComponent(SignalsManagerComponent));
		float spin;
		if (signals)
		{
			int raw = signals.FindSignal("MainRotorRPM");
			if (raw >= 0)
				rpm = Math.Max(rpm, Math.AbsFloat(signals.GetSignalValue(raw)));
			int scaled = signals.FindSignal("MainRotorRPMScaled");
			if (scaled >= 0)
				spin = signals.GetSignalValue(scaled);
		}
		if (target > 0)
			spin = Math.Max(spin, rpm / target);
		return Math.Clamp(spin, 0, 1);
	}

	// Idle and revving samples are different recordings of the same engine.
	protected int Motor(IEntity vehicle, GRAY_MotorSounds sounds, float exposure, out float strength, out float motion)
	{
		strength = 0;
		motion = 0;
		if (!sounds)
			return -1;
		VehicleHelicopterSimulation heli = VehicleHelicopterSimulation.Cast(vehicle.FindComponent(VehicleHelicopterSimulation));
		if (heli && heli.RotorCount() > 0)
		{
			float spin = RotorSpeed(vehicle, heli);
			if (spin < 0.22)
				return -1;
			float speed = Math.AbsFloat(heli.GetSpeedKmh());
			strength = exposure * spin * (0.92 + Math.Min(speed / 450, 0.24));
			motion = Math.Clamp(speed / 45, 0, 1) * spin;
			if (speed > 20)
				return sounds.High;
			return sounds.Idle;
		}

		VehicleWheeledSimulation car = VehicleWheeledSimulation.Cast(vehicle.FindComponent(VehicleWheeledSimulation));
		if (!car)
		{
			VehicleFixedWingSimulation aircraft = VehicleFixedWingSimulation.Cast(vehicle.FindComponent(VehicleFixedWingSimulation));
			if (aircraft)
			{
				if (!aircraft.EngineIsOn())
					return -1;
				float throttle = Math.Clamp(aircraft.GetThrottle(), 0, 1);
				return Engine(sounds, exposure, throttle, 0, 1, throttle, throttle, 0, strength, motion);
			}
			VehicleTrackedSimulation tracks = VehicleTrackedSimulation.Cast(vehicle.FindComponent(VehicleTrackedSimulation));
			if (!tracks || !tracks.EngineIsOn() || tracks.EngineGetRPM() <= 0)
				return -1;
			return Engine(sounds, exposure, tracks.EngineGetRPM(), tracks.EngineGetRPMIdle(), tracks.EngineGetRPMMax(), tracks.EngineGetLoad(), 0, 0, strength, motion);
		}
		if (!car.EngineIsOn() || car.EngineGetRPM() <= 0)
			return -1;

		return Engine(sounds, exposure, car.EngineGetRPM(), car.EngineGetRPMIdle(), car.EngineGetRPMMax(), car.EngineGetLoad(), car.GetThrottle(), car.GetBrake(), strength, motion);
	}

	protected int Engine(GRAY_MotorSounds sounds, float exposure, float rpm, float idle, float limit, float torque, float throttle, float brake, out float strength, out float motion)
	{
		float rev = Math.Clamp((rpm - idle) / Math.Max(1, limit - idle), 0, 1);
		float load = Math.Clamp(Math.AbsFloat(torque), 0, 1);
		// RPM anchors the blend. Pedal and load move it slightly ahead of
		// the next RPM reading, including lift-off under braking.
		motion = Math.Clamp(rev + 0.09 * throttle + 0.055 * load - 0.13 * brake, 0, 1);
		// The native engine meter is shared, so use it only to trim an
		// independently verified running vehicle, never to select one.
		float heard = Math.Clamp(AudioSystem.GetVariableValue("Vehicles_Engine", GLOBALS) * 6, 0, 1);
		// Low idle fundamentals lose more energy through the radio filter.
		// Compensate before distance and cabin loss so distant motors still fade.
		strength = exposure * (0.73 + rev * 0.27 + load * 0.14) * (0.82 + heard * 0.18);
		if (motion > 0.68)
			return sounds.High;
		if (motion > 0.22)
			return sounds.Cruise;
		return sounds.Idle;
	}

	protected void Bump(float now, array<int> codes)
	{
		if (!m_Chassis || now - m_LastCheck < 75)
			return;
		Physics physics = m_Chassis.GetPhysics();
		if (!physics)
			return;
		vector velocity = physics.GetVelocity();
		float change = Math.AbsFloat(velocity[1] - m_LastVertical);
		float elapsed = now - m_LastCheck;
		m_LastVertical = velocity[1];
		m_LastCheck = now;
		float speed = velocity.Length();
		float loss = m_LastSpeed - speed;
		m_LastSpeed = speed;
		if (elapsed > 160 || m_BumpExposure <= 0)
			return;

		// Ordinary braking and turns should never sound like a collision.
		// Require a rapid loss of speed, including vertical landings.
		if (loss >= 3.2 && loss >= elapsed * 0.032 && GRAY_CombatFallback.Active)
		{
			int hit = 103; // Car body
			if (m_Chassis.FindComponent(VehicleHelicopterSimulation))
				hit = 106;
			else if (m_Bump == 144)
				hit = 99;
			int impact = Math.ClampInt(Math.Round((26 + loss * 3) * m_BumpExposure), 1, 63);
			GRAY_CombatFallback.Active.ChassisImpact(hit, impact, now);
			m_NextBump = now + 340;
			return;
		}
		if (now < m_NextBump || m_Bump < 0 || change < 0.68 || speed < 2.24)
			return;
		// One real chassis jolt, never a periodic rattle.
		int step = Math.ClampInt(Math.Round(Math.Min(change * 14, 36) * m_BumpExposure), 0, 36);
		if (!step)
			return;
		codes.Insert((m_Bump + 1) | (step << 16));
		m_NextBump = now + 340;
	}

	void Stop()
	{
		m_NextSample = 0;
		m_Chassis = null;
		m_Bump = -1;
		m_Last = -1;
	}

	void Poll(IEntity body, float now, array<int> codes)
	{
		if (!body)
			return;
		if (now < m_NextSample)
		{
			if (m_Chassis && now - m_LastCheck >= 75 && vector.DistanceSq(body.GetOrigin(), m_Chassis.GetOrigin()) < 144)
				Bump(now, codes);
			return;
		}
		m_NextSample = now + 400;
		IEntity ride = CompartmentAccessComponent.GetVehicleIn(body);
		IEntity chassis = ride;
		int bump = -1;
		m_BumpExposure = 1;
		float best, motion;
		int chosen = -1;
		if (ride)
		{
			SCR_VehicleSoundComponent audio = SCR_VehicleSoundComponent.Cast(ride.FindComponent(SCR_VehicleSoundComponent));
			GRAY_MotorSounds profile;
			if (audio)
				profile = audio.GRAY_Profile();
			else
				profile = GRAY_MotorSounds.Fallback(ride);
			if (profile)
			{
				bump = profile.Bump;
				float coverage = Math.Clamp(AudioSystem.GetVariableValue("GCurrVehicleCoverage", GLOBALS), 0, 1);
				chosen = Motor(ride, profile, 0.96 - coverage * 0.36, best, motion);
			}
		}
		// A quiet or parked ride must not mask a louder source outside.
		{
			vector pos = body.GetOrigin();
			foreach (SCR_VehicleSoundComponent source : SCR_VehicleSoundComponent.GRAY_Sources)
			{
				if (!source)
					continue;
				IEntity vehicle = source.GetOwner();
				if (!vehicle || vehicle == ride)
					continue;
				float sq = vector.DistanceSq(pos, vehicle.GetOrigin());
				if (sq >= GRAY_RadioExposure.MAX_DISTANCE * GRAY_RadioExposure.MAX_DISTANCE)
					continue;
				float strength, nearbyMotion;
				GRAY_MotorSounds nearby = source.GRAY_Profile();
				int candidate = Motor(vehicle, nearby, 1, strength, nearbyMotion);
				if (candidate < 0)
					continue;
				float distance = Math.Sqrt(sq);
				float exposure = GRAY_RadioExposure.MotorGain(distance, strength);
				if (ride)
					exposure *= 0.55;
				strength *= exposure;
				if (strength > best)
				{
					best = strength;
					motion = nearbyMotion;
					chosen = candidate;
					if (!ride && nearby)
					{
						chassis = vehicle;
						bump = nearby.Bump;
						m_BumpExposure = GRAY_RadioExposure.DistanceGain(distance, 12);
					}
				}
			}
		}
		if (chassis != m_Chassis)
		{
			m_Chassis = chassis;
			m_LastCheck = now - 200;
			m_NextBump = now + 160;
		}
		m_Bump = bump;
		ReportMotor(chosen, best, motion, codes);
	}

	protected void ReportMotor(int chosen, float best, float motion, array<int> codes)
	{
		// Fade the last audible take before native playback drops a step-2 sound.
		if (chosen < 0 || best < 0.05)
		{
			// Step 1 with motion marks a natural shutdown. The server
			// sends step 1 without motion on radio release.
			if (m_Last >= 0)
			{
				codes.Insert((m_Last + 1) | (1 << 16) | (1 << 22));
				m_Last = -1;
			}
			return;
		}
		m_Last = chosen;
		int level = Math.ClampInt(Math.Round(best * 60), 2, 63);
		int blend = 1 + Math.ClampInt(Math.Round(motion * 62), 0, 62);
		codes.Insert((chosen + 1) | (level << 16) | (blend << 22));
	}
}

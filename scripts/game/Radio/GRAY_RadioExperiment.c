// A local RX sample. Each native callback owns only its result so a late
// completion cannot retune a held path or write into a different session.
class GRAY_RadioCover : InteriorRequestCallback
{
	static const int AUTO_RX = 5;
	static const int PENDING = 0;
	static const int OUTSIDE = 1;
	static const int ROOM = 2;
	static const int ROOF = 3;
	static const int EXPOSED = 4;
	static const int UNKNOWN = 5;
	// A room under a heavy ceiling in a big building. Sent in three bits, so 7 is the last free value.
	static const int LARGE = 6;
	// Shorter side of a big building, in metres.
	static const float BIG = 14;
	// Walls needed around a synchronous transmitter probe to count as a room.
	static const int WALLS = 6;
	int State;
	protected int m_iInside = ROOM;

	//------------------------------------------------------------------------------------------------
	void Probe(IEntity body, vector antenna, bool immediate = false)
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(body.GetWorld());
		if (!world)
		{
			State = UNKNOWN;
			return;
		}
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
		if (access)
		{
			BaseCompartmentSlot seat = access.GetCompartment();
			if (seat && seat.GetOccupant() == body && seat.GetVehicle())
			{
				State = EXPOSED;
				if (!seat.IsOccupantTurnedOut() && HasRoof(body, seat))
					State = ROOF;
				return;
			}
		}
		// A server snapshot needs the answer before native forwarding finishes.
		if (immediate || RplSession.Mode() == RplMode.Dedicated)
		{
			State = OUTSIDE;
			if (Walls(world, antenna, body) >= WALLS)
				State = Inside(world, antenna, body);
			return;
		}
		SoundWorld sound = world.GetSoundWorld();
		if (!sound)
		{
			State = UNKNOWN;
			return;
		}
		m_iInside = Inside(world, antenna, body);
		sound.CalculateInterirorAt(antenna, this);
	}

	//------------------------------------------------------------------------------------------------
	// ROOM or LARGE for a point already known to be indoors. Needs no list of buildings, so it works on
	// any map. See RADIO-EXPERIMENTS.md#large-buildings.
	static int Inside(BaseWorld world, vector at, IEntity body = null)
	{
		TraceParam ray = new TraceParam();
		ray.Start = at;
		ray.End = at + "0 20 0";
		ray.Flags = TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		ray.Exclude = body;
		if (world.TraceMove(ray, null) >= 1)
			return ROOM;
		IEntity house = House(ray.TraceEnt);
		GameMaterial ceiling = ray.SurfaceProps;
		if (!house || !ceiling)
			return ROOM;
		vector low, high;
		house.GetBounds(low, high);
		if (Math.Min(high[0] - low[0], high[2] - low[2]) < BIG)
			return ROOM;
		string name = ceiling.GetName();
		name.ToLower();
		array<string> heavy = {"concrete", "brick", "stone", "asphalt", "soil"};
		foreach (string word : heavy)
		{
			if (name.Contains(word))
				return LARGE;
		}
		return ROOM;
	}

	//------------------------------------------------------------------------------------------------
	// Sides of the building overhead that surround this point, 0 to 8. Minus one has no roof.
	static int Walls(BaseWorld world, vector at, IEntity body = null)
	{
		TraceParam ray = new TraceParam();
		ray.Start = at;
		ray.End = at + "0 20 0";
		ray.Flags = TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		ray.Exclude = body;
		if (world.TraceMove(ray, null) >= 1)
			return -1;
		IEntity house = House(ray.TraceEnt);
		if (!house)
			return -1;
		int walls;
		for (int i = 0; i < 8; i++)
		{
			float angle = i * Math.PI2 * 0.125;
			ray.End = at + Vector(Math.Cos(angle) * 15, 0, Math.Sin(angle) * 15);
			ray.TraceEnt = null;
			if (world.TraceMove(ray, null) < 1 && House(ray.TraceEnt) == house)
				walls++;
		}
		return walls;
	}

	//------------------------------------------------------------------------------------------------
	// Doors, windows and roof parts are children of their building.
	protected static IEntity House(IEntity hit)
	{
		IEntity house;
		while (hit)
		{
			if (hit.IsInherited(Building))
				house = hit;
			hit = hit.GetParent();
		}
		return house;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasRoof(IEntity body, BaseCompartmentSlot seat)
	{
		TraceParam ray = new TraceParam();
		ray.Start = seat.GetPosition() + Vector(0, 0.7, 0);
		ray.End = ray.Start + Vector(0, 2, 0);
		ray.Flags = TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		ray.Exclude = body;
		body.GetWorld().TraceMove(ray, null);
		IEntity hit = ray.TraceEnt;
		IEntity vehicle = seat.GetVehicle();
		while (hit)
		{
			if (hit == vehicle)
				return true;
			hit = hit.GetParent();
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void OnCompleted(float interior, float roomSize)
	{
		State = OUTSIDE;
		if (interior >= 0.5)
			State = m_iInside;
	}

	//------------------------------------------------------------------------------------------------
	static string Label(int state)
	{
		string names[7] = {"Pending", "Outdoors", "Room", "Vehicle roof", "Exposed seat", "Unavailable", "Large building"};
		return "Auto RX   /   " + names[state];
	}
}

// All settings below are hypothetical. Nothing here changes native delivery or audio.
class GRAY_RadioExperiment
{
	int Tx;
	int Rx;
	int Antenna;
	int Efficiency;
	int ReceiverFloor;
	float EfficiencyLoss;
	int Tilt;
	int Clutter;
	int AutoCover;
	int Reflection;
	int Rival;
	int Noise;
	int Duplex;
	int Budget;
	// Use the live receiver's distance fit and squelch instead of a lab budget.
	bool Gameplay;
	float ExcessLoss;
	int Model;
	bool Ridges;
	float MHz;
	float PathLoss;
	float Gain;
	float Fade;
	float Margin;
	float Reverse;
	float Received;
	float NoiseFloor;
	float Sensitivity;
	float RivalPower;
	float Capture;
	float Threshold;
	float AntennaLoss;
	float TiltLoss;
	float CoverLoss;
	float Power;
	float Reserve;
	float Quality;
	bool Open;
	string Reason;

	//------------------------------------------------------------------------------------------------
	static string Name(int model, bool ridges = false)
	{
		if (model == 5 && ridges)
			return "Three ridges";
		string names[6] = {"Hybrid", "Single edge", "Free space", "Deygout", "Bullington", "Site"};
		return names[model];
	}

	//------------------------------------------------------------------------------------------------
#ifdef ENABLE_DIAG
	int Configure()
	{
		Efficiency = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_EFFICIENCY);
		ReceiverFloor = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_SENSITIVITY);
		Tx = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_POWER);
		Rx = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RETURN);
		Antenna = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_AERIAL);
		Tilt = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TILT);
		Clutter = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_COVER);
		Reflection = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_BOUNCE);
		Rival = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RIVAL);
		Noise = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_NOISE);
		Duplex = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DUPLEX);
		// Preserve older setup IDs. The fifth noise preset cannot share
		// the duplex bit used by the original four-preset encoding.
		int floorId = 65536 * Noise;
		if (Noise == 4)
			floorId = 8388608;
		return Tx + 4 * Rx + 16 * Antenna + 64 * Tilt + 256 * Clutter + 2048 * Reflection + 8192 * Rival + floorId + 262144 * Duplex + 524288 * Efficiency + 2097152 * ReceiverFloor;
	}

	//------------------------------------------------------------------------------------------------
#endif
	// Reciprocal two-ray experiment over an idealized plane. Use the stable
	// difference of squares to retain path differences on kilometre-long links.
	protected float ReflectionGain(GRAY_RadioPath path)
	{
		if (!Reflection || path.Clearance <= 0)
			return 0;

		float tx = Math.Max(0, path.Source[1] - path.Ground[0]);
		float rx = Math.Max(0, path.Listener[1] - path.Ground[path.Segments]);
		float span = path.Step * path.Segments;
		float direct = Math.Sqrt(span * span + (tx - rx) * (tx - rx));
		float reflected = Math.Sqrt(span * span + (tx + rx) * (tx + rx));
		float excess = 4 * tx * rx / (direct + reflected);
		float amplitude = 0.45;
		if (Reflection == 2)
			amplitude = 0.7;
		amplitude *= direct / reflected * Math.Clamp(path.Clearance / 1.5, 0, 1);
		amplitude /= 1.0 + path.Roughness / 12.0;
		float phase = Math.PI2 * excess / path.Wavelength;
		return 10 * Math.Log10(1 + amplitude * amplitude - 2 * amplitude * Math.Cos(phase));
	}

	//------------------------------------------------------------------------------------------------
	// Path must already be tuned. A 1 W pair on quiet, ideal equipment
	// recovers the original adjustable 82/92/102 dB gameplay budgets.
	void Evaluate(GRAY_RadioPath path, float mhz, int budget, int model, bool survey = false, float receiverNoise = 0)
	{
		MHz = mhz;
		Budget = budget;
		Model = model;
		Ridges = model == 5 && path.Ridges;
		PathLoss = path.Loss(model);
		float powers[4] = {30, 20, 36.99, 43.98};
		Power = powers[Tx];
		float centers[4] = {0, 38, 46, 54};
		float center = centers[Antenna];
		AntennaLoss = 0;
		if (center > 0)
		{
			float offset = (mhz - center) / 12.0;
			AntennaLoss = 10 * Math.Log10(1 + offset * offset);
		}
		float tilt[4] = {0, 3.01, 6.02, 18};
		TiltLoss = tilt[Tilt];
		float losses[5] = {0, 4, 8, 14, 24};
		if (Clutter != GRAY_RadioCover.AUTO_RX)
			CoverLoss = losses[Clutter];
		else
		{
			// A local cabin or room says nothing about virtual grid receivers.
			CoverLoss = 0;
			if (!survey && AutoCover == GRAY_RadioCover.ROOM)
				CoverLoss = losses[3];
			if (!survey && AutoCover == GRAY_RadioCover.LARGE)
				CoverLoss = losses[4];
			if (!survey && AutoCover == GRAY_RadioCover.ROOF)
				CoverLoss = losses[2];
		}
		Fade = ReflectionGain(path);
		// Combined TX and RX antenna efficiency, in addition to detuning.
		float pairLoss[4] = {0, 0.9691, 3.0103, 6.0206};
		EfficiencyLoss = pairLoss[Efficiency];
		Gain = Fade - AntennaLoss - EfficiencyLoss - TiltLoss - CoverLoss;
		ExcessLoss = 0;
		if (Gameplay)
		{
			float txAGL = path.Source[1] - path.Ground[0];
			float rxAGL = path.Listener[1] - path.Ground[path.Segments];
			ExcessLoss = GRAY_RadioHardware.Excess(path.Distance, GRAY_RadioHardware.HeightGain(mhz, txAGL, rxAGL));
		}
		Received = Power + Gain - PathLoss - ExcessLoss;
		NoiseFloor = -110 + 10 * Noise;
		if (Noise == 4)
			NoiseFloor = -122;
		if (receiverNoise < 0)
			NoiseFloor = receiverNoise;
		float floors[4] = {-100, -94, -106, -112};
		Sensitivity = floors[ReceiverFloor];
		Reserve = 130 - budget;
		Threshold = Math.Max(Sensitivity, NoiseFloor + 10) + Reserve;
		if (Gameplay)
		{
			Reserve = 0;
			Sensitivity = GRAY_FieldLink.ReferenceSquelch();
			Threshold = GRAY_FieldLink.ReferenceSquelch();
		}
		float carriers[5] = {-200, -85, -70, -55, -40};
		RivalPower = carriers[Rival];
		Capture = Received - RivalPower;
		Margin = ModelMargin(PathLoss);
		Reverse = powers[Rx] + Gain - PathLoss - ExcessLoss - Threshold;
		Reason = "Link budget";
		if (Gameplay)
			Reason = "FM squelch";
		else if (Sensitivity > NoiseFloor + 10)
			Reason = "RX sensitivity";
		else if (Noise || ReceiverFloor)
			Reason = "Noise floor";
		if (Rival && Capture - 6 < Received - Threshold)
			Reason = "Co-channel";
		if (Duplex)
			Reason = "RX transmitting";
	}

	//------------------------------------------------------------------------------------------------
	float ModelMargin(float loss)
	{
		return BudgetMargin(loss, Budget);
	}

	//------------------------------------------------------------------------------------------------
	// A larger budget relaxes sensitivity but cannot defeat a stronger co-channel signal.
	float BudgetMargin(float loss, int budget)
	{
		float margin = Power + Gain - loss - ExcessLoss - Threshold + (budget - Budget);
		if (Rival)
			margin = Math.Min(margin, Power + Gain - loss - ExcessLoss - RivalPower - 6);
		return margin;
	}

	//------------------------------------------------------------------------------------------------
	// The gameplay gate has no separate opening margin.
	float OpenMargin()
	{
		if (Gameplay)
			return 0;
		return 3;
	}

	//------------------------------------------------------------------------------------------------
	static float Clarity(float margin, bool wasOpen, bool keyed)
	{
		if (keyed || !CanReceive(margin, wasOpen))
			return 0;
		return Math.Clamp(margin / 18, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool CanReceive(float margin, bool wasOpen)
	{
		return margin >= 3 || (wasOpen && margin >= 0);
	}

	//------------------------------------------------------------------------------------------------
	void Squelch(bool reset)
	{
		if (Gameplay)
		{
			Open = !Duplex && Margin >= 0;
			Quality = 0;
			if (Open)
				Quality = GRAY_FieldLink.Analog(Received);
			return;
		}
		bool wasOpen = !reset && Open;
		Open = !Duplex && CanReceive(Margin, wasOpen);
		Quality = Clarity(Margin, wasOpen, Duplex);
	}
}

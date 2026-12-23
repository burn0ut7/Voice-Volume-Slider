// Project paths and banks are paired from the installed vehicle sound resources.
// Preserve event indices when extending this list. Only shared banks reuse an ID.
class GRAY_MotorSounds
{
	static const ResourceName FILE = "{ACFA7B316C18D942}Relay/VehicleMicrophone.acp";
	int Idle, Cruise, High, Bump;
	protected static ref map<string, ref GRAY_MotorSounds> s_Extra;

	static void Bind(string path, int idle, int cruise, int high)
	{
		if (!s_Extra)
			s_Extra = new map<string, ref GRAY_MotorSounds>();
		s_Extra.Set(path, new GRAY_MotorSounds(idle, cruise, high, -1));
	}

	// Unmapped projects still need a real simulation and running engine.
	static GRAY_MotorSounds Fallback(IEntity vehicle)
	{
		if (vehicle.FindComponent(VehicleHelicopterSimulation))
			return new GRAY_MotorSounds(188, 188, 189, -1);
		if (vehicle.FindComponent(VehicleFixedWingSimulation))
			return new GRAY_MotorSounds(159, 160, 161, -1);
		if (vehicle.FindComponent(VehicleTrackedSimulation))
			return new GRAY_MotorSounds(153, 154, 155, 144);
		if (!vehicle.FindComponent(VehicleWheeledSimulation))
			return null;
		Physics physics = vehicle.GetPhysics();
		if (physics && physics.GetMass() > 5000)
			return new GRAY_MotorSounds(159, 160, 161, 144);
		return new GRAY_MotorSounds(162, 163, 164, 145);
	}

	void GRAY_MotorSounds(int idle, int cruise, int high, int bump)
	{
		Idle = idle;
		Cruise = cruise;
		High = high;
		Bump = bump;
	}

	static GRAY_MotorSounds Resolve(BaseContainer source)
	{
		array<ResourceName> files = {};
		if (!source || !source.Get("Filenames", files))
			return null;
		foreach (ResourceName file : files)
		{
			if (s_Extra && file.Length() > 18)
			{
				GRAY_MotorSounds extra = s_Extra.Get(file.Substring(18, file.Length() - 18));
				if (extra)
					return extra;
			}
			if (file.Contains("}Sounds/Vehicles/Wheeled/BRDM2/Vehicles_BRDM2_Engine.acp"))
				return new GRAY_MotorSounds(147, 148, 149, 144);
			if (file.Contains("}Sounds/Vehicles/Wheeled/BTR70/Vehicles_BTR70_Engine.acp"))
				return new GRAY_MotorSounds(150, 151, 152, 144);
			if (file.Contains("}Sounds/Vehicles/Wheeled/LAV25/Vehicles_LAV25_Engine.acp"))
				return new GRAY_MotorSounds(153, 154, 155, 144);
			if (file.Contains("}Sounds/Vehicles/Wheeled/M151A2/Vehicles_M151A2_Engine.acp"))
				return new GRAY_MotorSounds(156, 157, 158, 145);
			if (file.Contains("}Sounds/Vehicles/Wheeled/M923A1/Vehicles_M923A1_Engine.acp"))
				return new GRAY_MotorSounds(159, 160, 161, 144);
			if (file.Contains("}Sounds/Vehicles/Wheeled/M998/Vehicles_M998_Engine.acp"))
				return new GRAY_MotorSounds(162, 163, 164, 145);
			if (file.Contains("}Sounds/Vehicles/Wheeled/S105/Vehicles_S105_Engine.acp"))
				return new GRAY_MotorSounds(165, 166, 167, 146);
			if (file.Contains("}Sounds/Vehicles/Wheeled/S1203/Vehicles_S1203_Engine.acp"))
				return new GRAY_MotorSounds(168, 169, 170, 146);
			if (file.Contains("}Sounds/Vehicles/Wheeled/T601/Vehicles_T601_Engine.acp"))
				return new GRAY_MotorSounds(171, 172, 173, 146);
			if (file.Contains("}Sounds/Vehicles/Wheeled/UAZ452/Vehicles_UAZ452_Engine.acp"))
				return new GRAY_MotorSounds(174, 175, 176, 145);
			if (file.Contains("}Sounds/Vehicles/Wheeled/UAZ469/Vehicles_UAZ469_Engine.acp"))
				return new GRAY_MotorSounds(174, 175, 176, 145);
			if (file.Contains("}Sounds/Vehicles/Wheeled/Ural4320/Vehicles_Ural4320_Engine.acp"))
				return new GRAY_MotorSounds(177, 178, 179, 144);
			if (file.Contains("}Sounds/Vehicles/Wheeled/V2101/Vehicles_V2101_Engine.acp"))
				return new GRAY_MotorSounds(180, 181, 182, 146);
			if (file.Contains("}Sounds/Vehicles/Helicopters/Mi-8MT/Vehicles_Mi-8MT_Rotor_Turbine.acp"))
				return new GRAY_MotorSounds(186, 186, 187, -1);
			if (file.Contains("}Sounds/Vehicles/Helicopters/UH1H/Vehicles_UH1H_Rotor_Turbine.acp"))
				return new GRAY_MotorSounds(188, 188, 189, -1);
		}
		return null;
	}

	static void Load(GRAY_EventCatalog catalog)
	{
		catalog.Motor(144, GRAY_RelayRouting.BUMP, "GRAY_APC_COMPRESS");
		catalog.Motor(145, GRAY_RelayRouting.BUMP, "GRAY_MilitaryCar_COMPRESS");
		catalog.Motor(146, GRAY_RelayRouting.BUMP, "GRAY_CivilianCar_COMPRESS");
		catalog.Motor(147, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_BRDM2_Engine_RPM0");
		catalog.Motor(148, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_BRDM2_Engine_RPM3");
		catalog.Motor(149, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_BRDM2_Engine_RPM5");
		catalog.Motor(150, GRAY_RelayRouting.MOTOR, "GRAY_BTR70_Engine_RPM0");
		catalog.Motor(151, GRAY_RelayRouting.MOTOR, "GRAY_BTR70_Engine_RPM3");
		catalog.Motor(152, GRAY_RelayRouting.MOTOR, "GRAY_BTR70_Engine_RPM5");
		catalog.Motor(153, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_LAV25_Engine_RPM0");
		catalog.Motor(154, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_LAV25_Engine_RPM3");
		catalog.Motor(155, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_LAV25_Engine_RPM5");
		catalog.Motor(156, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_M151A2_Engine_RPM0");
		catalog.Motor(157, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_M151A2_Engine_RPM3");
		catalog.Motor(158, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_M151A2_Engine_RPM6");
		catalog.Motor(159, GRAY_RelayRouting.MOTOR, "GRAY_M939_Engine_RPM0");
		catalog.Motor(160, GRAY_RelayRouting.MOTOR, "GRAY_M939_Engine_RPM3");
		catalog.Motor(161, GRAY_RelayRouting.MOTOR, "GRAY_M939_Engine_RPM5");
		catalog.Motor(162, GRAY_RelayRouting.MOTOR, "GRAY_M998_Engine_RPM0");
		catalog.Motor(163, GRAY_RelayRouting.MOTOR, "GRAY_M998_Engine_RPM3");
		catalog.Motor(164, GRAY_RelayRouting.MOTOR, "GRAY_M998_Engine_RPM6");
		catalog.Motor(165, GRAY_RelayRouting.MOTOR, "GRAY_S105_Engine_RPM0");
		catalog.Motor(166, GRAY_RelayRouting.MOTOR, "GRAY_S105_Engine_RPM3");
		catalog.Motor(167, GRAY_RelayRouting.MOTOR, "GRAY_S105_Engine_RPM6");
		catalog.Motor(168, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_S1203_Engine_RPM0");
		catalog.Motor(169, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_S1203_Engine_RPM3");
		catalog.Motor(170, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_S1203_Engine_RPM6");
		catalog.Motor(171, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_T601_Engine_RPM0");
		catalog.Motor(172, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_T601_Engine_RPM5");
		catalog.Motor(173, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_T601_Engine_RPM9");
		catalog.Motor(174, GRAY_RelayRouting.MOTOR, "GRAY_UAZ469_Engine_RPM0");
		catalog.Motor(175, GRAY_RelayRouting.MOTOR, "GRAY_UAZ469_Engine_RPM3");
		catalog.Motor(176, GRAY_RelayRouting.MOTOR, "GRAY_UAZ469_Engine_RPM6");
		catalog.Motor(177, GRAY_RelayRouting.MOTOR, "GRAY_Ural4320_Engine_RPM_0");
		catalog.Motor(178, GRAY_RelayRouting.MOTOR, "GRAY_Ural4320_Engine_RPM_2");
		catalog.Motor(179, GRAY_RelayRouting.MOTOR, "GRAY_Ural4320_Engine_RPM_4");
		catalog.Motor(180, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_V2101_Engine_RPM0");
		catalog.Motor(181, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_V2101_Engine_RPM3");
		catalog.Motor(182, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_V2101_Engine_RPM6");
		catalog.Motor(186, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_Mi_8MT_MainRotor_OffLoad_LP");
		catalog.Motor(187, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_Mi_8MT_MainRotor_OnLoad_LP");
		catalog.Motor(188, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_UH1H_MainRotor_OffLoad_LP");
		catalog.Motor(189, GRAY_RelayRouting.MOTOR, "GRAY_Vehicles_UH1H_MainRotor_OnLoad_LP");
	}
}

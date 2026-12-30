// Generated from mixer routes. The wire IDs must match across peers.
class GRAY_EventCatalog
{
	// Optional pack projects use their own graph and only the original controls.
	static const int BUILTIN_COUNT = 190;
	static const ResourceName METERS = "{1A7D3B090A77E135}EventMeters.conf";
	ref array<ResourceName> Files = {};
	ref array<string> Events = {};

	ref array<int> Keys = {};
	ref array<int> Kind = {};

	void GRAY_EventCatalog()
	{
		Kind.Resize(BUILTIN_COUNT);
		Files.Resize(BUILTIN_COUNT);
		Events.Resize(BUILTIN_COUNT);

		LoadShots();
		LoadBlasts();
		LoadPasses();
		LoadStrikes();
		LoadCrashes();
		Register(183, GRAY_RelayRouting.SPLASH, "{38872E3143B367EC}Relay/Sounds/Vehicles/_SharedData/WaterInteractions/Vehicles_WaterInteractions.acp", "SOUND_VEHICLE_IMPACT_WATER_BIG");
		Register(184, GRAY_RelayRouting.SPLASH, "{38872E3143B367EC}Relay/Sounds/Vehicles/_SharedData/WaterInteractions/Vehicles_WaterInteractions.acp", "SOUND_VEHICLE_IMPACT_WATER_SMALL");
		Register(185, GRAY_RelayRouting.SPLASH, "{38872E3143B367EC}Relay/Sounds/Vehicles/_SharedData/WaterInteractions/Vehicles_WaterInteractions.acp", "SOUND_VEHICLE_IMPACT_WATER_MEDIUM");
		LoadStructures();
		LoadFlybys();
		GRAY_MotorSounds.Load(this);
		LoadPackAudio();
	}

	// Optional audio companion addons append deterministic IDs on every peer.
	protected void LoadPackAudio()
	{
	}

	protected void Extend(int id, int kind, ResourceName file, string eventName)
	{
		if (id != Events.Count() || id >= 65535)
		{
			GRAY_VoiceLog.Warn("relay.catalog", "Incompatible audio pack. Check dependencies and load order.");
			return;
		}
		Kind.Insert(kind);
		Files.Insert(file);
		Events.Insert(eventName);
		if (kind != GRAY_RelayRouting.MOTOR)
			Keys.Insert(id);
	}

	bool Accepts(int id)
	{
		return id >= 0 && id < Events.Count() && !Events[id].IsEmpty();
	}

	// Continuous vehicle audio comes from simulation state, not attack meters.
	void Motor(int id, int kind, string eventName)
	{
		Kind[id] = kind;
		Files[id] = GRAY_MotorSounds.FILE;
		Events[id] = eventName;
	}

	private void Register(int id, int kind, ResourceName file, string eventName)
	{
		Kind[id] = kind;
		Files[id] = file;
		Events[id] = eventName;
		Keys.Insert(id);

	}
	private void LoadShots()
	{
		Register(0, GRAY_RelayRouting.SHOTS, "{A6A56A568799DDA7}Relay/Sounds/Weapons/Rifles/AK-74/Weapons_Rifles_AK-74_Shot.acp", "SOUND_SHOT");
		Register(1, GRAY_RelayRouting.SHOTS, "{8AB45457CC5DB989}Relay/Sounds/Weapons/AircraftWeapons/RocketPods/Weapons_RocketPods_Generic_Shot.acp", "SOUND_SHOT");
		Register(2, GRAY_RelayRouting.SHOTS, "{D4991761A003909F}Relay/Sounds/Weapons/Attachments/Underbarrel/GP-25/Weapons_Attch_Underbarrel_GP25_Shot.acp", "SOUND_SHOT");
		Register(3, GRAY_RelayRouting.SHOTS, "{34F444FD16F50EC4}Relay/Sounds/Weapons/Attachments/Underbarrel/M203/Weapons_Attch_Underbarrel_M203_Shot.acp", "SOUND_SHOT");
		Register(4, GRAY_RelayRouting.SHOTS, "{C5FE84F67293AF82}Relay/Sounds/Weapons/Handguns/M9/Weapons_Handguns_M9_Shot.acp", "SOUND_SHOT");
		Register(5, GRAY_RelayRouting.SHOTS, "{72FFD30806928F40}Relay/Sounds/Weapons/Handguns/PM/Weapons_Handguns_PM_Shot.acp", "SOUND_SHOT");
		Register(6, GRAY_RelayRouting.SHOTS, "{1F72B62B9BF1BA8B}Relay/Sounds/Weapons/HeavyWeapons/KPVT/Weapons_HeavyWeapons_KPVT_Shot.acp", "SOUND_SHOT");
		Register(7, GRAY_RelayRouting.SHOTS, "{D9BD3546F0343662}Relay/Sounds/Weapons/HeavyWeapons/M2/Weapons_HeavyWeapons_M2_Shot.acp", "SOUND_SHOT");
		Register(8, GRAY_RelayRouting.SHOTS, "{17A347C1E371D95D}Relay/Sounds/Weapons/HeavyWeapons/M242/Weapons_HeavyWeapons_M242_Shot.acp", "SOUND_SHOT");
		Register(9, GRAY_RelayRouting.SHOTS, "{BE51C06145375706}Relay/Sounds/Weapons/HeavyWeapons/NSV/Weapons_HeavyWeapons_NSV_Shot.acp", "SOUND_SHOT");
		Register(10, GRAY_RelayRouting.SHOTS, "{344C834B0B1318EC}Relay/Sounds/Weapons/Launchers/M72A3_LAW/Weapons_Launchers_M72A3_LAW_Shot.acp", "SOUND_SHOT");
		Register(11, GRAY_RelayRouting.SHOTS, "{852D6E35991A2267}Relay/Sounds/Weapons/Launchers/RPG7/Weapons_Launchers_RPG7_Shot.acp", "SOUND_SHOT");
		Register(12, GRAY_RelayRouting.SHOTS, "{65130634A664B7D3}Relay/Sounds/Weapons/Machineguns/M240T/Weapons_Machineguns_M240T_Shot.acp", "SOUND_SHOT");
		Register(13, GRAY_RelayRouting.SHOTS, "{1F3D452F1474377F}Relay/Sounds/Weapons/Machineguns/M249/Weapons_Machineguns_M249_Shot.acp", "SOUND_SHOT");
		Register(14, GRAY_RelayRouting.SHOTS, "{A70CBC48E3290AE3}Relay/Sounds/Weapons/Machineguns/M60/Weapons_Machineguns_M60_Shot.acp", "SOUND_SHOT");
		Register(15, GRAY_RelayRouting.SHOTS, "{C064C1D283CCF7F3}Relay/Sounds/Weapons/Machineguns/M60D/Weapons_Machineguns_M60D_Shot.acp", "SOUND_SHOT");
		Register(16, GRAY_RelayRouting.SHOTS, "{0786AD2A70F8A6A2}Relay/Sounds/Weapons/Machineguns/PKM/Weapons_Machineguns_PKMT_Shot.acp", "SOUND_SHOT");
		Register(17, GRAY_RelayRouting.SHOTS, "{6256A86DEA9845A6}Relay/Sounds/Weapons/Machineguns/PKM/Weapons_Machineguns_PKM_Mi8_Aft_Shot.acp", "SOUND_SHOT");
		Register(18, GRAY_RelayRouting.SHOTS, "{6C0D95163252AAEE}Relay/Sounds/Weapons/Machineguns/PKM/Weapons_Machineguns_PKM_Mi8_Front_Shot.acp", "SOUND_SHOT");
		Register(19, GRAY_RelayRouting.SHOTS, "{9B3BDBB3F2CCD87B}Relay/Sounds/Weapons/Machineguns/PKM/Weapons_Machineguns_PKM_Shot.acp", "SOUND_SHOT");
		Register(20, GRAY_RelayRouting.SHOTS, "{87DD06037FE324C6}Relay/Sounds/Weapons/Machineguns/RPK74/Weapons_Machineguns_RPK74_Shot.acp", "SOUND_SHOT");
		Register(21, GRAY_RelayRouting.SHOTS, "{5C3E43014596E54A}Relay/Sounds/Weapons/Machineguns/UK59/Weapons_Machineguns_UK59_Shot.acp", "SOUND_SHOT");
		Register(22, GRAY_RelayRouting.SHOTS, "{E28AE11FD397CA23}Relay/Sounds/Weapons/Mortars/2B14/Weapons_Mortars_2B14_Shot.acp", "SOUND_SHOT");
		Register(23, GRAY_RelayRouting.SHOTS, "{778341000D6D8307}Relay/Sounds/Weapons/Mortars/M252/Weapons_Mortars_M252_Shot.acp", "SOUND_SHOT");
		Register(24, GRAY_RelayRouting.SHOTS, "{879EFA3A5FD369A6}Relay/Sounds/Weapons/Rifles/AKS-74U/Weapons_Rifles_AKS-74U_Shot.acp", "SOUND_SHOT");
		Register(25, GRAY_RelayRouting.SHOTS, "{EF7DA1C455EB0CFA}Relay/Sounds/Weapons/Rifles/M16A2/Weapons_Rifles_M16A2_Shot.acp", "SOUND_SHOT");
		Register(26, GRAY_RelayRouting.SHOTS, "{3609C61A80476471}Relay/Sounds/Weapons/Rifles/M16A2_Carbine/Weapons_Rifles_M16A2_Carbine_Shot.acp", "SOUND_SHOT");
		Register(27, GRAY_RelayRouting.SHOTS, "{2C39E92CBCE568F9}Relay/Sounds/Weapons/Rifles/M21/Weapons_Rifles_M21_Shot.acp", "SOUND_SHOT");
		Register(28, GRAY_RelayRouting.SHOTS, "{4CD725544F7056E2}Relay/Sounds/Weapons/Rifles/SVD/Weapons_Rifles_SVD_Shot.acp", "SOUND_SHOT");
		Register(29, GRAY_RelayRouting.SHOTS, "{6B81E079A231072A}Relay/Sounds/Weapons/Rifles/VZ-58/Weapons_Rifles_VZ-58_Shot.acp", "SOUND_SHOT");
		Register(30, GRAY_RelayRouting.SHOTS, "{F5BE2F24FF72F870}Relay/Sounds/Weapons/Countermeasures/M257_SmokeLauncher/Weapons_Countermeasures_M257_Shot.acp", "SOUND_SHOT");
		Register(31, GRAY_RelayRouting.SHOTS, "{60AB53C6AA8B572B}Relay/Sounds/Weapons/HeavyWeapons/KPVT/Weapons_HeavyWeapons_KPV_Shot.acp", "SOUND_SHOT");
		Register(32, GRAY_RelayRouting.SHOTS, "{D9DE82C7826E17D5}Relay/Sounds/Weapons/Rifles/AK-74/Weapons_Rifles_AK-74_Shot_Suppressed_SuperSonic.acp", "SOUND_SUPPRESSED_SHOT");
		Register(33, GRAY_RelayRouting.SHOTS, "{DE74B53CBEFD35DB}Relay/Sounds/Weapons/Rifles/AKS-74U/Weapons_Rifles_AKS-74U_Shot_Suppressed_SuperSonic.acp", "SOUND_SUPPRESSED_SHOT");
		Register(34, GRAY_RelayRouting.SHOTS, "{EBC469034041FFFF}Relay/Sounds/Weapons/Rifles/M16A2/Weapons_Rifles_M16A2_Shot_Suppressed_SuperSonic.acp", "SOUND_SUPPRESSED_SHOT");
		Register(35, GRAY_RelayRouting.SHOTS, "{5B50E4249794F7BA}Relay/Sounds/Weapons/Rifles/M16A2_Carbine/Weapons_Rifles_M16A2_Carbine_Shot_Suppressed_SuperSonic.acp", "SOUND_SUPPRESSED_SHOT");
	}
	private void LoadBlasts()
	{
		Register(36, GRAY_RelayRouting.BLASTS, "{38C16F2271CB4584}Relay/Sounds/Weapons/Grenades/Weapons_Grenade_Generic.acp", "SOUND_EXPLOSION");
		Register(37, GRAY_RelayRouting.BLASTS, "{613F5E9DEFCF52F3}Relay/Sounds/Weapons/Grenades/SmokeGrenades/Weapons_SmokeGrenade_SmokeLoop.acp", "SOUND_EXPLOSION_SMOKE");
		Register(38, GRAY_RelayRouting.BLASTS, "{2407F835B78E0609}Relay/Sounds/Weapons/Grenades/Weapons_Grenade_Generic_NoShrapnell.acp", "SOUND_EXPLOSION");
		Register(39, GRAY_RelayRouting.BLASTS, "{8FB79D78B4C4D2F8}Relay/Sounds/Destruction/Multiphase/Destruction_Multiphase.acp", "SOUND_MPD_BREAK_GROUNDRADAR");
		Register(40, GRAY_RelayRouting.BLASTS, "{421CFE9349128219}Relay/Sounds/Particles/Logistics/Explosion/Ammo_Rack/Particles_Explosions_Ammo_Rack_Large.acp", "SOUND_EXPLOSION");
		Register(41, GRAY_RelayRouting.BLASTS, "{AFB340C2F07E53C9}Relay/Sounds/Particles/Logistics/Explosion/Ammo_Rack/Particles_Explosions_Ammo_Rack_Medium.acp", "SOUND_EXPLOSION");
		Register(42, GRAY_RelayRouting.BLASTS, "{0F04DB195E554580}Relay/Sounds/Particles/Logistics/Explosion/Ammo_Rack/Particles_Explosions_Ammo_Rack_Small.acp", "SOUND_EXPLOSION");
		Register(43, GRAY_RelayRouting.BLASTS, "{FC4DC9D3DC31050B}Relay/Sounds/Particles/Logistics/Explosion/Battery/Particles_Explosions_Battery.acp", "SOUND_EXPLOSION");
		Register(44, GRAY_RelayRouting.BLASTS, "{7166EDE53175518F}Relay/Sounds/Particles/Logistics/Explosion/Fuel/Particles_Explosions_Fuel_Large.acp", "SOUND_EXPLOSION");
		Register(45, GRAY_RelayRouting.BLASTS, "{5539C88E38AF8C81}Relay/Sounds/Particles/Logistics/Explosion/Fuel/Particles_Explosions_Fuel_Medium.acp", "SOUND_EXPLOSION");
		Register(46, GRAY_RelayRouting.BLASTS, "{09DD0CF3EDF54D36}Relay/Sounds/Particles/Logistics/Explosion/Fuel/Particles_Explosions_Fuel_Small.acp", "SOUND_EXPLOSION");
		Register(47, GRAY_RelayRouting.BLASTS, "{F2E5F6F464D5922D}Relay/Sounds/Particles/Logistics/Explosion/TNT/Particles_Explosions_TNT_Large.acp", "SOUND_EXPLOSION");
		Register(48, GRAY_RelayRouting.BLASTS, "{AA1E548B405548E6}Relay/Sounds/Particles/Logistics/Explosion/TNT/Particles_Explosions_TNT_Medium.acp", "SOUND_EXPLOSION");
		Register(49, GRAY_RelayRouting.BLASTS, "{67DFF8A866060072}Relay/Sounds/Particles/Logistics/Explosion/TNT/Particles_Explosions_TNT_Small.acp", "SOUND_EXPLOSION");
		Register(50, GRAY_RelayRouting.BLASTS, "{CA90B9679EBFD949}Relay/Sounds/Weapons/Ammo/HeliRockets/Weapons_Ammo_HeliRocket_HE.acp", "SOUND_EXPLOSION");
		Register(51, GRAY_RelayRouting.BLASTS, "{59D408A259AB501F}Relay/Sounds/Weapons/Ammo/M203/Weapons_Ammo_M203_40mm_Smoke.acp", "SOUND_EXPLOSION");
		Register(52, GRAY_RelayRouting.BLASTS, "{186355753D2C9BE5}Relay/Sounds/Weapons/Ammo/MortarShells/Weapons_Ammo_MortarShell_8xmm_HE.acp", "SOUND_EXPLOSION");
		Register(53, GRAY_RelayRouting.BLASTS, "{4F4F6F33FBF270F7}Relay/Sounds/Weapons/Ammo/MortarShells/Weapons_Ammo_MortarShell_8xmm_Practice.acp", "SOUND_EXPLOSION");
		Register(54, GRAY_RelayRouting.BLASTS, "{50A3590501AF82E5}Relay/Sounds/Weapons/Ammo/MortarShells/Weapons_Ammo_MortarShell_8xmm_Smoke.acp", "SOUND_EXPLOSION");
		Register(55, GRAY_RelayRouting.BLASTS, "{49385484972D3914}Relay/Sounds/Weapons/Ammo/RPG7/Explosion/Weapons_Ammo_Rocket_RPG7.acp", "SOUND_EXPLOSION");
		Register(56, GRAY_RelayRouting.BLASTS, "{C828119B75D7A5F3}Relay/Sounds/Weapons/Explosives/DemoBlocks/_SharedData/Weapons_Explosives_DemoBlock_Generic.acp", "SOUND_EXPLOSION");
		Register(57, GRAY_RelayRouting.BLASTS, "{EDCB285DAF564F0B}Relay/Sounds/Weapons/Explosives/Mine_M14/Weapons_Explosives_M14.acp", "SOUND_EXPLOSION");
		Register(58, GRAY_RelayRouting.BLASTS, "{57D3453899E4DABA}Relay/Sounds/Weapons/Explosives/Mine_PMN4/Weapons_Explosives_PMN4.acp", "SOUND_EXPLOSION");
		Register(59, GRAY_RelayRouting.BLASTS, "{F371A186A05E1F1C}Relay/Sounds/Weapons/Explosives/_SharedData/Weapons_Explosives_ATMine_Generic.acp", "SOUND_EXPLOSION");
		Register(60, GRAY_RelayRouting.BLASTS, "{4A89983D115F6711}Relay/Sounds/Weapons/_SharedData/ProjectileExplode/Weapons_ProjectileExplode_25x137_HEIT.acp", "SOUND_EXPLOSION");
		Register(61, GRAY_RelayRouting.BLASTS, "{BD0D5BCAB6010089}Relay/Sounds/Environment/Misc/Explosions/Environment_Grenade_Explosion.acp", "SOUND_EXPLOSION");
		Register(62, GRAY_RelayRouting.BLASTS, "{243C330838A166CB}Relay/Sounds/Vehicles/_SharedData/Destruction/Vehicles_Destruction.acp", "SOUND_VEHICLE_DESTRUCTION");
	}
	private void LoadPasses()
	{
		Register(63, GRAY_RelayRouting.PASSES, "{96F4E8544809EF25}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/25mm/Weapons_BulletSonicCracks_25mm.acp", "SOUND_SONIC_CRACK");
		Register(64, GRAY_RelayRouting.PASSES, "{96F4E8544809EF25}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/25mm/Weapons_BulletSonicCracks_25mm.acp", "SOUND_SONIC_CRACK_SECONDARY");
		Register(65, GRAY_RelayRouting.PASSES, "{96F4E8544809EF25}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/25mm/Weapons_BulletSonicCracks_25mm.acp", "SOUND_SONIC_CRACK_IMPACT");
		Register(66, GRAY_RelayRouting.PASSES, "{B8385B6689860A97}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/762/Weapons_BulletSonicCracks_762.acp", "SOUND_SONIC_CRACK");
		Register(67, GRAY_RelayRouting.PASSES, "{B8385B6689860A97}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/762/Weapons_BulletSonicCracks_762.acp", "SOUND_SONIC_CRACK_SECONDARY");
		Register(68, GRAY_RelayRouting.PASSES, "{B8385B6689860A97}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/762/Weapons_BulletSonicCracks_762.acp", "SOUND_SONIC_CRACK_IMPACT");
		Register(69, GRAY_RelayRouting.PASSES, "{14C4799A56ED5F1F}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/HeliRocket/Weapons_BulletSonicCracks_HeliRocket.acp", "SOUND_SONIC_CRACK");
		Register(70, GRAY_RelayRouting.PASSES, "{14C4799A56ED5F1F}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/HeliRocket/Weapons_BulletSonicCracks_HeliRocket.acp", "SOUND_SONIC_CRACK_SECONDARY");
		Register(71, GRAY_RelayRouting.PASSES, "{14C4799A56ED5F1F}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/HeliRocket/Weapons_BulletSonicCracks_HeliRocket.acp", "SOUND_SONIC_CRACK_IMPACT");
		Register(72, GRAY_RelayRouting.PASSES, "{523D7E4D39F11447}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/HMG/Weapons_BulletSonicCracks_HMG.acp", "SOUND_SONIC_CRACK");
		Register(73, GRAY_RelayRouting.PASSES, "{523D7E4D39F11447}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/HMG/Weapons_BulletSonicCracks_HMG.acp", "SOUND_SONIC_CRACK_SECONDARY");
		Register(74, GRAY_RelayRouting.PASSES, "{523D7E4D39F11447}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/HMG/Weapons_BulletSonicCracks_HMG.acp", "SOUND_SONIC_CRACK_IMPACT");
		Register(75, GRAY_RelayRouting.PASSES, "{7F6B540364C53F62}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/Pistol/Weapons_BulletSonicCracks_Pistol.acp", "SOUND_SONIC_CRACK");
		Register(76, GRAY_RelayRouting.PASSES, "{7F6B540364C53F62}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/Pistol/Weapons_BulletSonicCracks_Pistol.acp", "SOUND_SONIC_CRACK_SECONDARY");
		Register(77, GRAY_RelayRouting.PASSES, "{7F6B540364C53F62}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/Pistol/Weapons_BulletSonicCracks_Pistol.acp", "SOUND_SONIC_CRACK_IMPACT");
		Register(78, GRAY_RelayRouting.PASSES, "{866E610CEA1D9D50}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/Rifle/Weapons_BulletSonicCracks_Rifle.acp", "SOUND_SONIC_CRACK");
		Register(79, GRAY_RelayRouting.PASSES, "{866E610CEA1D9D50}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/Rifle/Weapons_BulletSonicCracks_Rifle.acp", "SOUND_SONIC_CRACK_SECONDARY");
		Register(80, GRAY_RelayRouting.PASSES, "{866E610CEA1D9D50}Relay/Sounds/Weapons/_SharedData/BulletSonicCracks/Rifle/Weapons_BulletSonicCracks_Rifle.acp", "SOUND_SONIC_CRACK_IMPACT");
	}
	private void LoadStrikes()
	{
		Register(81, GRAY_RelayRouting.STRIKES, "{C7434062620EEA69}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits.acp", "SOUND_HIT");
		Register(82, GRAY_RelayRouting.STRIKES, "{C7434062620EEA69}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits.acp", "SOUND_LOCAL_HIT_CHAR");
		Register(83, GRAY_RelayRouting.STRIKES, "{C7434062620EEA69}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits.acp", "SOUND_HIT_VEHICLE");
		Register(84, GRAY_RelayRouting.STRIKES, "{C7434062620EEA69}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits.acp", "SOUND_LOCAL_HIT_VEHICLE");
		Register(85, GRAY_RelayRouting.STRIKES, "{C5A2848DE0C02CD8}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137.acp", "SOUND_HIT");
		Register(86, GRAY_RelayRouting.STRIKES, "{C5A2848DE0C02CD8}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137.acp", "SOUND_LOCAL_HIT_CHAR");
		Register(87, GRAY_RelayRouting.STRIKES, "{C5A2848DE0C02CD8}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137.acp", "SOUND_HIT_VEHICLE");
		Register(88, GRAY_RelayRouting.STRIKES, "{C5A2848DE0C02CD8}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137.acp", "SOUND_LOCAL_HIT_VEHICLE");
		Register(89, GRAY_RelayRouting.STRIKES, "{652591DB2CD5CF24}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137_APDST.acp", "SOUND_HIT");
		Register(90, GRAY_RelayRouting.STRIKES, "{652591DB2CD5CF24}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137_APDST.acp", "SOUND_LOCAL_HIT_CHAR");
		Register(91, GRAY_RelayRouting.STRIKES, "{652591DB2CD5CF24}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137_APDST.acp", "SOUND_HIT_VEHICLE");
		Register(92, GRAY_RelayRouting.STRIKES, "{652591DB2CD5CF24}Relay/Sounds/Weapons/_SharedData/BulletHits/Weapons_BulletHits_25x137_APDST.acp", "SOUND_LOCAL_HIT_VEHICLE");
		Register(93, GRAY_RelayRouting.STRIKES, "{EC227C5B1F3BDCBC}Relay/Sounds/Weapons/_SharedData/RocketHits/Weapons_HeliRocketHits.acp", "SOUND_HIT");
		Register(94, GRAY_RelayRouting.STRIKES, "{740CD7BCF0248050}Relay/Sounds/Weapons/_SharedData/RocketHits/Weapons_RocketHits.acp", "SOUND_HIT");
		Register(95, GRAY_RelayRouting.STRIKES, "{B7BF05D30D91A4ED}Relay/Sounds/Weapons/_SharedData/RocketHits/Weapons_UnderbarrelGrenadeHits.acp", "SOUND_HIT");
	}
	private void LoadCrashes()
	{
		Register(96, GRAY_RelayRouting.CRASHES, "{DD56577B77C72001}Relay/Sounds/Vehicles/_SharedData/Crashes/APC/Vehicles_Crashes_APC.acp", "SOUND_VEHICLE_IMPACT_SIDE");
		Register(97, GRAY_RelayRouting.CRASHES, "{DD56577B77C72001}Relay/Sounds/Vehicles/_SharedData/Crashes/APC/Vehicles_Crashes_APC.acp", "SOUND_VEHICLE_IMPACT_TOP");
		Register(98, GRAY_RelayRouting.CRASHES, "{DD56577B77C72001}Relay/Sounds/Vehicles/_SharedData/Crashes/APC/Vehicles_Crashes_APC.acp", "SOUND_VEHICLE_IMPACT_BOTTOM");
		Register(99, GRAY_RelayRouting.CRASHES, "{DD56577B77C72001}Relay/Sounds/Vehicles/_SharedData/Crashes/APC/Vehicles_Crashes_APC.acp", "SOUND_VEHICLE_IMPACT_FRONT");
		Register(100, GRAY_RelayRouting.CRASHES, "{6ABDD83CCF0662AB}Relay/Sounds/Vehicles/_SharedData/Crashes/Cars/Vehicles_Crashes_Cars.acp", "SOUND_VEHICLE_IMPACT_SIDE");
		Register(101, GRAY_RelayRouting.CRASHES, "{6ABDD83CCF0662AB}Relay/Sounds/Vehicles/_SharedData/Crashes/Cars/Vehicles_Crashes_Cars.acp", "SOUND_VEHICLE_IMPACT_TOP");
		Register(102, GRAY_RelayRouting.CRASHES, "{6ABDD83CCF0662AB}Relay/Sounds/Vehicles/_SharedData/Crashes/Cars/Vehicles_Crashes_Cars.acp", "SOUND_VEHICLE_IMPACT_BOTTOM");
		Register(103, GRAY_RelayRouting.CRASHES, "{6ABDD83CCF0662AB}Relay/Sounds/Vehicles/_SharedData/Crashes/Cars/Vehicles_Crashes_Cars.acp", "SOUND_VEHICLE_IMPACT_FRONT");
		Register(104, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_IMPACT_SIDE");
		Register(105, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_IMPACT_TOP");
		Register(106, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_IMPACT_BOTTOM");
		Register(107, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_IMPACT_FRONT");
		Register(108, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_ROTOR_MAIN_DESTROYED");
		Register(109, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_IMPACT_MAIN_ROTOR");
		Register(110, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_ROTOR_TAIL_DESTROYED");
		Register(111, GRAY_RelayRouting.CRASHES, "{A023323303172FE4}Relay/Sounds/Vehicles/_SharedData/Crashes/Helicopters/Vehicles_Crashes_Helicopters.acp", "SOUND_VEHICLE_IMPACT_TAIL_ROTOR");
		Register(112, GRAY_RelayRouting.CRASHES, "{56293B420A7ED779}Relay/Sounds/Vehicles/_SharedData/Crashes/Truck/Vehicles_Crashes_Truck.acp", "SOUND_VEHICLE_IMPACT_SIDE");
		Register(113, GRAY_RelayRouting.CRASHES, "{56293B420A7ED779}Relay/Sounds/Vehicles/_SharedData/Crashes/Truck/Vehicles_Crashes_Truck.acp", "SOUND_VEHICLE_IMPACT_TOP");
		Register(114, GRAY_RelayRouting.CRASHES, "{56293B420A7ED779}Relay/Sounds/Vehicles/_SharedData/Crashes/Truck/Vehicles_Crashes_Truck.acp", "SOUND_VEHICLE_IMPACT_BOTTOM");
		Register(115, GRAY_RelayRouting.CRASHES, "{56293B420A7ED779}Relay/Sounds/Vehicles/_SharedData/Crashes/Truck/Vehicles_Crashes_Truck.acp", "SOUND_VEHICLE_IMPACT_FRONT");
	}
	private void LoadStructures()
	{
		Register(116, GRAY_RelayRouting.STRUCTURES, "{8665290378691FC3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Generic.acp", "SOUND_BUILDING_DESTRUCTION");
		Register(117, GRAY_RelayRouting.STRUCTURES, "{8665290378691FC3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Generic.acp", "SOUND_BUILDING_DESTRUCTION_END");
		Register(118, GRAY_RelayRouting.STRUCTURES, "{8665290378691FC3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Generic.acp", "SOUND_BUILDING_DESTRUCTION_BOUNCE");
		Register(119, GRAY_RelayRouting.STRUCTURES, "{8665290378691FC3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Generic.acp", "SOUND_BUILDING_DESTRUCTION_PRESTART");
		Register(120, GRAY_RelayRouting.STRUCTURES, "{1E95F6921D5E1A9A}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Small.acp", "SOUND_BUILDING_DESTRUCTION");
		Register(121, GRAY_RelayRouting.STRUCTURES, "{1E95F6921D5E1A9A}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Small.acp", "SOUND_BUILDING_DESTRUCTION_END");
		Register(122, GRAY_RelayRouting.STRUCTURES, "{1E95F6921D5E1A9A}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Small.acp", "SOUND_BUILDING_DESTRUCTION_BOUNCE");
		Register(123, GRAY_RelayRouting.STRUCTURES, "{1E95F6921D5E1A9A}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Brick_Small.acp", "SOUND_BUILDING_DESTRUCTION_PRESTART");
		Register(124, GRAY_RelayRouting.STRUCTURES, "{278E0CBB1E44CFBA}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Generic.acp", "SOUND_BUILDING_DESTRUCTION");
		Register(125, GRAY_RelayRouting.STRUCTURES, "{278E0CBB1E44CFBA}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Generic.acp", "SOUND_BUILDING_DESTRUCTION_END");
		Register(126, GRAY_RelayRouting.STRUCTURES, "{278E0CBB1E44CFBA}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Generic.acp", "SOUND_BUILDING_DESTRUCTION_BOUNCE");
		Register(127, GRAY_RelayRouting.STRUCTURES, "{278E0CBB1E44CFBA}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Generic.acp", "SOUND_BUILDING_DESTRUCTION_PRESTART");
		Register(128, GRAY_RelayRouting.STRUCTURES, "{3BD203E8D0D06A07}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Small.acp", "SOUND_BUILDING_DESTRUCTION");
		Register(129, GRAY_RelayRouting.STRUCTURES, "{3BD203E8D0D06A07}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Small.acp", "SOUND_BUILDING_DESTRUCTION_END");
		Register(130, GRAY_RelayRouting.STRUCTURES, "{3BD203E8D0D06A07}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Small.acp", "SOUND_BUILDING_DESTRUCTION_BOUNCE");
		Register(131, GRAY_RelayRouting.STRUCTURES, "{3BD203E8D0D06A07}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Metal_Small.acp", "SOUND_BUILDING_DESTRUCTION_PRESTART");
		Register(132, GRAY_RelayRouting.STRUCTURES, "{2421D15467D367E3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Generic.acp", "SOUND_BUILDING_DESTRUCTION");
		Register(133, GRAY_RelayRouting.STRUCTURES, "{2421D15467D367E3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Generic.acp", "SOUND_BUILDING_DESTRUCTION_END");
		Register(134, GRAY_RelayRouting.STRUCTURES, "{2421D15467D367E3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Generic.acp", "SOUND_BUILDING_DESTRUCTION_BOUNCE");
		Register(135, GRAY_RelayRouting.STRUCTURES, "{2421D15467D367E3}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Generic.acp", "SOUND_BUILDING_DESTRUCTION_PRESTART");
		Register(136, GRAY_RelayRouting.STRUCTURES, "{49B819F867C3134F}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Small.acp", "SOUND_BUILDING_DESTRUCTION");
		Register(137, GRAY_RelayRouting.STRUCTURES, "{49B819F867C3134F}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Small.acp", "SOUND_BUILDING_DESTRUCTION_END");
		Register(138, GRAY_RelayRouting.STRUCTURES, "{49B819F867C3134F}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Small.acp", "SOUND_BUILDING_DESTRUCTION_BOUNCE");
		Register(139, GRAY_RelayRouting.STRUCTURES, "{49B819F867C3134F}Relay/Sounds/Destruction/Buildings/Destruction_Buildings_Wood_Small.acp", "SOUND_BUILDING_DESTRUCTION_PRESTART");
	}
	private void LoadFlybys()
	{
		Register(140, GRAY_RelayRouting.FLYBYS, "{C013F47F3534A2BC}Relay/Sounds/Weapons/_SharedData/BulletFlybys/25mm/Weapons_BulletFlybys_25mm.acp", "SOUND_FLYBY");
		Register(141, GRAY_RelayRouting.FLYBYS, "{F23FBB75BF9A21F0}Relay/Sounds/Weapons/_SharedData/BulletFlybys/HMG/Weapons_BulletFlybys_HMG.acp", "SOUND_FLYBY");
		Register(142, GRAY_RelayRouting.FLYBYS, "{3050D0F9AA4D7F35}Relay/Sounds/Weapons/_SharedData/BulletFlybys/Pistol/Weapons_BulletFlybys_Pistol.acp", "SOUND_FLYBY");
		Register(143, GRAY_RelayRouting.FLYBYS, "{88DC301FA490107D}Relay/Sounds/Weapons/_SharedData/BulletFlybys/Rifle/Weapons_BulletFlybys_Rifle.acp", "SOUND_FLYBY");
	}
}

// One mission-wide policy. Clients never load the server's file or send policy RPCs.
class GRAY_Features
{
	static const int RADIO_BACKGROUND_SOUNDS = 1;
	static const int CUSTOM_VOICE_PROCESSING = 2;
	static const int EAR_ROUTING = 4;
	static const int VOLUME_CONTROLS = 8;
	static const int SPEAKING_LEVELS = 16;
	static const int TRANSCEIVER_VOLUME = 32;
	static const int PLAYER_VOLUME = 64;
	static const int DIRECT_MASTER_VOLUME = 128;
	static const int RADIO_MASTER_VOLUME = 256;
	static const int BABEL = 512;
	static const int VEHICLE_INTERCOM = 1024;
	static const int VEHICLE_RACKS = 2048;
	static const int EXTERNAL_INTERCOM = 4096;
	static const int EXTERNAL_RACKS = 8192;
	static const int HUD = 16384;
	static const int EAR_CONFIRMATION = 32768;
	static const int MODDED_VEHICLES = 65536;
	static const int SPECTATOR_MASTER_VOLUME = 131072;
	static const int RADIO_CONFIRMATION_TONES = 262144;
	static const int REALISTIC_VEHICLE_LOSS = 524288;
	static const int RADIO_SPEAKERS = 1048576;
	static const int RADIO_FULL_DUPLEX = 2097152;
	static const int RADIO_INTERFERENCE = 4194304;
	// Append new switches so the existing replicated bit assignments stay stable.
	static const int REALISTIC_RADIO_FADING = 8388608;
	static const int RADIO_SQUELCH_ASSIST = 16777216;
	static const int RADIO_GROUND_REFLECTION = 33554432;
	static const int RADIO_CROWDING = 67108864;
	static const int DIRECT_VOICE_ACOUSTICS = 134217728;
	// Options that are off unless the server turns them on.
	static const int DEFAULT_OFF = BABEL | RADIO_FULL_DUPLEX | RADIO_SQUELCH_ASSIST | MODDED_VEHICLES;
	static const int DEFAULT_PATH_DETAIL = 1;
	static const int DEFAULT_BATCH_LIMIT = 64;
	static const int DEFAULT_BENCHMARK_SECONDS = 10;
	static const string FILE = "$profile:VoiceSliderServer.json";
	static int BenchmarkSeconds;
	// Per listener, enforced by the host only. Does not affect voice or background event budgets.
	static int ServerHardwareLimit = GRAY_HardwareBudget.DEFAULT_LIMIT;
	// Read by the server only. Clients get the replicated copy.
	static float ServerTerrainLoss = 1;
	static int ServerPathDetail = DEFAULT_PATH_DETAIL;

	// Bit order matches the constants above. Only disabled options need replication.
	protected static const ref array<string> NAMES = BuildNames();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<string> BuildNames()
	{
		array<string> values = {
			"RadioBackgroundSounds",
			"CustomVoiceProcessing",
			"EarRouting",
			"VolumeControls",
			"SpeakingLevels",
			"TransceiverVolume",
			"PlayerVolume",
			"DirectMasterVolume",
			"RadioMasterVolume",
			"Babel",
			"VehicleIntercom",
			"VehicleRacks",
			"ExternalIntercom",
			"ExternalRacks",
			"HUD",
			"EarConfirmation",
			"ModdedVehicleProfiles",
			"SpectatorMasterVolume",
			"RadioConfirmationTones",
			"RealisticVehicleLoss",
			"RadioSpeakers",
			"RadioFullDuplex",
			"RadioInterference",
			"RealisticRadioFading",
			"RadioSquelchAssist",
			"RadioGroundReflection",
			"RadioCrowding",
			"DirectVoiceAcoustics"
		};
		return values;
	}

	static bool Enabled(int feature)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (!mode)
			return (DEFAULT_OFF & feature) == 0;
		return (mode.GRAY_DisabledFeatures() & feature) == 0;
	}

	// Share of the calculated hill, woods and town loss that calls keep, from 0 to 1.
	static float TerrainLoss()
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (!mode)
			return 1;
		return mode.GRAY_TerrainLoss();
	}

	//------------------------------------------------------------------------------------------------
	// Sample density and refresh cadence affect squelch. Use one policy for all listeners.
	static int PathDetail()
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (!mode)
			return DEFAULT_PATH_DETAIL;
		return mode.GRAY_PathDetail();
	}

	//------------------------------------------------------------------------------------------------
	static int Load(string path)
	{
		int limit;
		return LoadPolicy(path, limit);
	}

	static int LoadPolicy(string path, out int limit)
	{
		limit = DEFAULT_BATCH_LIMIT;
		GRAY_RadioReach.Cap = 0;
		GRAY_RivalMessage.Enabled = (DEFAULT_OFF & RADIO_INTERFERENCE) == 0;
		GRAY_RivalMessage.Crowding = (DEFAULT_OFF & RADIO_CROWDING) == 0;
		BenchmarkSeconds = DEFAULT_BENCHMARK_SECONDS;
		ServerHardwareLimit = GRAY_HardwareBudget.DEFAULT_LIMIT;
		ServerTerrainLoss = 1;
		ServerPathDetail = DEFAULT_PATH_DETAIL;
		if (!FileIO.FileExists(path))
		{
			JsonSaveContext defaults = new JsonSaveContext();
			foreach (int bit, string name : NAMES)
				defaults.WriteValue(name, ((1 << bit) & DEFAULT_OFF) == 0);
			defaults.WriteValue("RadioBackgroundBatchesPerSecond", limit);
			defaults.WriteValue("RadioDeliveryMetres", 0);
			defaults.WriteValue("RadioTerrainLoss", 1.0);
			defaults.WriteValue("RadioPathDetail", DEFAULT_PATH_DETAIL);
			defaults.WriteValue("RadioBenchmarkSeconds", DEFAULT_BENCHMARK_SECONDS);
			defaults.WriteValue("RadioHardwareReportsPerSecond", GRAY_HardwareBudget.DEFAULT_LIMIT);
			if (!defaults.SaveToFile(path))
				GRAY_VoiceLog.Warn("settings.server-create", "Cannot create VoiceSliderServer.json. Using defaults.");
			return DEFAULT_OFF;
		}

		JsonLoadContext json = new JsonLoadContext(false);
		if (!json.LoadFromFile(path))
		{
			GRAY_VoiceLog.Warn("settings.server-read", "Invalid VoiceSliderServer.json. Using defaults.");
			return DEFAULT_OFF;
		}

		int configured;
		if (json.ReadValue("RadioBackgroundBatchesPerSecond", configured))
			limit = Math.ClampInt(configured, 16, 256);
		// Zero delivers across the map. A smaller cap saves traffic but cuts calls off hard.
		int delivery;
		if (json.ReadValue("RadioDeliveryMetres", delivery))
			GRAY_RadioReach.Cap = Math.Max(0, delivery);
		// Older profiles may omit this key. Preserve an explicit opt-out.
		int seconds;
		if (json.ReadValue("RadioBenchmarkSeconds", seconds))
			BenchmarkSeconds = seconds;
		int hardwareLimit;
		if (json.ReadValue("RadioHardwareReportsPerSecond", hardwareLimit))
			ServerHardwareLimit = Math.ClampInt(hardwareLimit, GRAY_HardwareBudget.MIN_LIMIT, GRAY_HardwareBudget.DEFAULT_LIMIT);
		int detail;
		if (json.ReadValue("RadioPathDetail", detail) && detail >= 0 && detail <= 2)
			ServerPathDetail = detail;
		float terrain;
		if (json.ReadValue("RadioTerrainLoss", terrain))
			ServerTerrainLoss = Math.Clamp(terrain, 0, 1);

		int disabled;
		foreach (int index, string option : NAMES)
		{
			bool enabled;
			if (!json.ReadValue(option, enabled))
				enabled = ((1 << index) & DEFAULT_OFF) == 0;
			if (!enabled)
				disabled |= 1 << index;
		}

		// The same switch controls server reports and collisions between decodable calls.
		if (disabled & RADIO_INTERFERENCE)
			disabled |= RADIO_CROWDING;
		GRAY_RivalMessage.Enabled = (disabled & RADIO_INTERFERENCE) == 0;
		GRAY_RivalMessage.Crowding = (disabled & RADIO_CROWDING) == 0;
		if (disabled & VOLUME_CONTROLS)
			disabled |= SPEAKING_LEVELS | TRANSCEIVER_VOLUME | PLAYER_VOLUME | DIRECT_MASTER_VOLUME | RADIO_MASTER_VOLUME | SPECTATOR_MASTER_VOLUME;
		if (disabled & CUSTOM_VOICE_PROCESSING)
			disabled |= SPEAKING_LEVELS | DIRECT_VOICE_ACOUSTICS;
		if (disabled & EAR_ROUTING)
			disabled |= EAR_CONFIRMATION;
		if (disabled & VEHICLE_INTERCOM)
			disabled |= EXTERNAL_INTERCOM;
		if (disabled & VEHICLE_RACKS)
			disabled |= EXTERNAL_RACKS;
		return disabled;
	}
}

modded class SCR_BaseGameMode
{
	// Weak reference follows game-mode lifetime. Avoid a native lookup per
	// speaker, vehicle or input sample.
	protected static SCR_BaseGameMode s_GRAYFeatureOwner;

	static SCR_BaseGameMode GRAY_FeatureOwner()
	{
		return s_GRAYFeatureOwner;
	}

	[RplProp()]
	protected int m_GRAYDisabledFeatures = GRAY_Features.DEFAULT_OFF;

	[RplProp()]
	protected float m_fGRAYTerrainLoss = 1;

	[RplProp()]
	protected int m_iGRAYPathDetail = GRAY_Features.DEFAULT_PATH_DETAIL;

	// Seconds between performance reports, or 0 while nothing is recorded.
	[RplProp()]
	protected int m_iGRAYRecordSeconds;

	// One authority-only budget for the whole mission, before radio fan-out.
	protected int m_GRAYBatchLimit = GRAY_Features.DEFAULT_BATCH_LIMIT;
	protected ref GRAY_RelayDispatch m_GRAYServerBudget;
	protected ref GRAY_RadioBenchmark m_GRAYRadioBenchmark;

	bool GRAY_AdmitBackgroundBatch(float now, GRAY_RelayBudget sender)
	{
		if (!m_GRAYServerBudget)
			m_GRAYServerBudget = new GRAY_RelayDispatch();
		return m_GRAYServerBudget.AdmitDispatch(now, m_GRAYBatchLimit, sender);
	}

	float GRAY_TerrainLoss()
	{
		return m_fGRAYTerrainLoss;
	}

	//------------------------------------------------------------------------------------------------
	int GRAY_PathDetail()
	{
		return m_iGRAYPathDetail;
	}

	//------------------------------------------------------------------------------------------------
	int GRAY_RecordSeconds()
	{
		return m_iGRAYRecordSeconds;
	}

	// A recorder that cannot write or has ended must also release the
	// listener timers. A stale recorder cannot stop a later recording.
	void GRAY_StopClientWindows(GRAY_RadioBenchmark owner)
	{
		if (!Replication.IsServer() || !owner || owner != m_GRAYRadioBenchmark || m_iGRAYRecordSeconds <= 0)
			return;
		m_iGRAYRecordSeconds = 0;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	// One player's numbers for the server's file.
	void GRAY_ClientReport(int player, array<int> values)
	{
		if (m_iGRAYRecordSeconds > 0 && m_GRAYRadioBenchmark)
			m_GRAYRadioBenchmark.Client(player, values);
	}

	int GRAY_DisabledFeatures()
	{
		return m_GRAYDisabledFeatures;
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (SCR_Global.IsEditMode())
			return;
		s_GRAYFeatureOwner = this;
		if (!Replication.IsServer())
			return;

		m_GRAYDisabledFeatures = GRAY_Features.LoadPolicy(GRAY_Features.FILE, m_GRAYBatchLimit);
		m_fGRAYTerrainLoss = GRAY_Features.ServerTerrainLoss;
		m_iGRAYPathDetail = GRAY_Features.ServerPathDetail;
		if (GRAY_Features.BenchmarkSeconds > 0)
		{
			m_GRAYRadioBenchmark = new GRAY_RadioBenchmark();
			if (m_GRAYRadioBenchmark.Start(this, GRAY_Features.BenchmarkSeconds))
				m_iGRAYRecordSeconds = Math.ClampInt(GRAY_Features.BenchmarkSeconds, 5, 300);
			else
				m_GRAYRadioBenchmark = null;
		}
		GRAY_VoiceLog.ServerSettings(m_iGRAYRecordSeconds);
		if (m_GRAYDisabledFeatures != GRAY_Features.DEFAULT_OFF || m_fGRAYTerrainLoss < 1
			|| m_iGRAYPathDetail != GRAY_Features.DEFAULT_PATH_DETAIL || m_iGRAYRecordSeconds > 0)
			Replication.BumpMe();
	}
}

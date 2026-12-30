// Preferences never leave the listener's local profile.
class GRAY_ListenerSettings
{
	static const int MAX_PERCENT = 200;
	// The spectator chain has a higher reference level than living speech.
	// The displayed 100% uses the former 60% playback level.
	static const float SPECTATOR_REFERENCE = 0.60;
	protected static const int VOLUME_VERSION = 2;
	static const int MAX_DIAL_LEVEL = MAX_PERCENT / 10;

	protected static ref GRAY_ListenerSettings s_Instance;
	protected string m_File;
	protected ref map<string, int> m_Levels = new map<string, int>();
	int Direct = 100;
	int Radio = 100;
	// Zero means this profile has not imported the old VOIP multiplier yet.
	float ExtraGain;
#ifdef ENABLE_DIAG
	// In-memory bench inputs only. A saved player profile cannot choose
	// receiver bypass, decoding, processing or terrain resolution.
	int FieldRadio = 1;
	bool HardwareVoice = true;
#endif
	int Spectator = 100;
	int RadioTones = GRAY_RadioToneMode.SLIDER;

	static GRAY_ListenerSettings Get()
	{
		if (!s_Instance)
			s_Instance = new GRAY_ListenerSettings("$profile:VoiceSlider.json");
		return s_Instance;
	}

	void GRAY_ListenerSettings(string path)
	{
		m_File = path;
		if (!FileIO.FileExists(path))
			return;

		JsonLoadContext json = new JsonLoadContext(false);
		if (!json.LoadFromFile(path))
		{
			GRAY_VoiceLog.Warn("settings.load", "Could not read listener preferences. Using defaults.");
			return;
		}

		int value;
		float gain;
		if (json.ReadValue("extraGain", gain))
			ExtraGain = Math.Clamp(gain, 1, 2);
		if (json.ReadValue("radioTones", value) && value >= GRAY_RadioToneMode.OFF && value <= GRAY_RadioToneMode.SLIDER)
			RadioTones = value;
		if (json.ReadValue("direct", value))
			Direct = Math.ClampInt(value, 0, MAX_PERCENT);
		if (json.ReadValue("radio", value))
			Radio = Math.ClampInt(value, 0, MAX_PERCENT);
		// Version 1 saved 60 even for a listener who never touched this
		// control. Promote that reference once. A new choice of 60 stays 60.
		int version;
		json.ReadValue("volumeVersion", version);
		if (json.ReadValue("spectator", value) && (version >= VOLUME_VERSION || value != 60))
			Spectator = Math.ClampInt(value, 0, MAX_PERCENT);

		array<string> keys = {};
		array<int> levels = {};
		if (!json.ReadValue("players", keys) || !json.ReadValue("levels", levels) || keys.Count() != levels.Count())
		{
			GRAY_VoiceLog.Warn("settings.format", "Invalid player volume list. Ignoring individual gains.");
			return;
		}

		foreach (int index, string key : keys)
		{
			if (!key.IsEmpty())
				m_Levels.Set(key, Math.ClampInt(levels[index], 0, 500));
		}
	}

	int DirectPercent()
	{
		if (!GRAY_Features.Enabled(GRAY_Features.DIRECT_MASTER_VOLUME))
			return 100;
		return Direct;
	}

	int RadioPercent()
	{
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_MASTER_VOLUME))
			return 100;
		return Radio;
	}

	int SpectatorPercent()
	{
		if (!GRAY_Features.Enabled(GRAY_Features.SPECTATOR_MASTER_VOLUME))
			return 100;
		return Spectator;
	}

	int Level(string key)
	{
		int level;
		if (!key.IsEmpty() && m_Levels.Find(key, level))
			return level;
		return 100;
	}

	void SetLevel(string key, int level)
	{
		if (key.IsEmpty())
			return;

		if (level == 100)
			m_Levels.Remove(key);
		else
			m_Levels.Set(key, Math.ClampInt(level, 0, 500));
		QueueSave();
	}

	static void MixChanged()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (slider)
			slider.GRAY_RefreshRoute();
	}

	void QueueSave()
	{
		MixChanged();
		GetGame().GetCallqueue().Remove(Save);
		GetGame().GetCallqueue().CallLater(Save, 250);
	}

	void Save()
	{
		GetGame().GetCallqueue().Remove(Save);
		array<string> keys = {};
		array<int> levels = {};
		foreach (string key, int level : m_Levels)
		{
			keys.Insert(key);
			levels.Insert(level);
		}
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("volumeVersion", VOLUME_VERSION);
		json.WriteValue("direct", Direct);
		json.WriteValue("radio", Radio);
		if (ExtraGain > 0)
			json.WriteValue("extraGain", ExtraGain);
		json.WriteValue("spectator", Spectator);
		json.WriteValue("radioTones", RadioTones);
		json.WriteValue("players", keys);
		json.WriteValue("levels", levels);
		if (!json.SaveToFile(m_File))
			GRAY_VoiceLog.Warn("settings.save", "Could not write listener preferences.");
		else if (this == s_Instance && ExtraGain > 0)
			GRAY_VoiceBoost.ClearLegacy();
	}
}

// Only the server can resolve authenticated identities. Replicate opaque lookup keys
// on the game mode so a listener need not have the speaker's body in range.
modded class SCR_BaseGameMode
{
	[RplProp(onRplName: "GRAY_RebuildKeys")]
	protected ref array<string> m_GRAYRoster = {};
	protected ref map<int, string> m_GRAYKeys = new map<int, string>();
	protected ref map<int, int> m_GRAYSession = new map<int, int>();

	protected void GRAY_RebuildKeys()
	{
		m_GRAYKeys.Clear();
		foreach (string row : m_GRAYRoster)
		{
			int split = row.IndexOf("/");
			if (split > 0)
				m_GRAYKeys.Set(row.Substring(0, split).ToInt(), row.Substring(split + 1, row.Length() - split - 1));
		}
	}

	override void OnPlayerAuditSuccess(int iPlayerID)
	{
		super.OnPlayerAuditSuccess(iPlayerID);
		if (!Replication.IsServer() || !GRAY_Features.Enabled(GRAY_Features.PLAYER_VOLUME))
			return;
		string uid = SCR_PlayerIdentityUtils.GetPlayerIdentityId(iPlayerID);
		GRAY_RegisterIdentity(iPlayerID, uid);
	}

	protected void GRAY_RegisterIdentity(int iPlayerID, string uid)
	{
		if (!Replication.IsServer() || !GRAY_Features.Enabled(GRAY_Features.PLAYER_VOLUME) || uid.Length() != 36 || uid == "00000000-0000-0000-0000-000000000000" || uid.StartsWith("00bbbddd-"))
			return;

		uid.ToLower();
		string key = uid.Substring(0, 18).Hash().ToString() + "_" + uid.Substring(18, 18).Hash().ToString();
		if (m_GRAYKeys.Get(iPlayerID) == key)
			return;
		GRAY_RemoveKey(iPlayerID);
		m_GRAYRoster.Insert(iPlayerID.ToString() + "/" + key);
		m_GRAYKeys.Set(iPlayerID, key);
		Replication.BumpMe();
	}

	protected void GRAY_RemoveKey(int id)
	{
		string prefix = id.ToString() + "/";
		for (int i = m_GRAYRoster.Count() - 1; i >= 0; i--)
		{
			if (m_GRAYRoster[i].StartsWith(prefix))
				m_GRAYRoster.Remove(i);
		}
		m_GRAYKeys.Remove(id);
	}

	override protected void OnPlayerDisconnected(int playerId, KickCauseCode cause, int timeout)
	{
		m_GRAYSession.Remove(playerId);
		if (Replication.IsServer() && m_GRAYKeys.Contains(playerId))
		{
			GRAY_RemoveKey(playerId);
			Replication.BumpMe();
		}
		super.OnPlayerDisconnected(playerId, cause, timeout);
	}

	bool GRAY_CanRemember(int id)
	{
		return m_GRAYKeys.Contains(id);
	}

	int GRAY_PlayerLevel(int id)
	{
		// A mission may still adjust the result for its active speakers.
		// Only skip the base lookup when both sources are empty.
		if (m_GRAYKeys.IsEmpty() && m_GRAYSession.IsEmpty())
			return 100;
		if (!GRAY_Features.Enabled(GRAY_Features.PLAYER_VOLUME))
			return 100;
		int level;
		if (m_GRAYSession.Find(id, level))
			return level;
		return GRAY_ListenerSettings.Get().Level(m_GRAYKeys.Get(id));
	}

	void GRAY_SetPlayerLevel(int id, int level)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.PLAYER_VOLUME) || !GetGame().GetPlayerManager().IsPlayerConnected(id))
			return;
		level = Math.ClampInt(level, 0, 500);
		if (!GRAY_CanRemember(id))
		{
			m_GRAYSession.Set(id, level);
			GRAY_ListenerSettings.MixChanged();
			return;
		}
		m_GRAYSession.Remove(id);
		GRAY_ListenerSettings.Get().SetLevel(m_GRAYKeys.Get(id), level);
	}
}

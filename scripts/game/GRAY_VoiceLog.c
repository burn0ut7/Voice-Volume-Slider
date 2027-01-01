// Use fixed issue names only. Context never becomes a key or creates a per-player timer.
class GRAY_VoiceLog
{
	protected static ref map<string, ref GRAY_VoiceLog> s_Issues = new map<string, ref GRAY_VoiceLog>();
	protected int m_Last;
	protected int m_Skipped;
	protected bool m_Logged;

	// Once at mission start, then once per confirmed output.
	static void ServerSettings(int seconds)
	{
		PrintFormat("[VoiceSlider] server direct_acoustics=%1 benchmark_seconds=%2 vehicle_intercom=%3 vehicle_racks=%4 radio_speakers=%5",
			GRAY_Features.Enabled(GRAY_Features.DIRECT_VOICE_ACOUSTICS), seconds, GRAY_Features.Enabled(GRAY_Features.VEHICLE_INTERCOM),
			GRAY_Features.Enabled(GRAY_Features.VEHICLE_RACKS), GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS));
	}

	//------------------------------------------------------------------------------------------------
	static void ServerRecorded(int session, string file)
	{
		PrintFormat("[VoiceSlider] server wrote %1 session_utc=%2", file, session);
	}

	static void DirectRecorded(int session)
	{
		PrintFormat("[VoiceSlider] server wrote DirectVoiceV1.csv session_utc=%1", session);
	}

	//------------------------------------------------------------------------------------------------
	static void Warn(string issue, string detail, int player = 0)
	{
		GRAY_VoiceLog state = s_Issues.Get(issue);
		if (!state)
		{
			state = new GRAY_VoiceLog();
			s_Issues.Set(issue, state);
		}

		if (state.m_Logged && System.GetTickCount(state.m_Last) < 60000)
		{
			state.m_Skipped++;
			return;
		}

		state.m_Last = System.GetTickCount();
		state.m_Logged = true;
		string side = "client";
		if (Replication.IsServer())
			side = "server";
		string context;
		if (player > 0)
			context = " slot=" + player.ToString();
		if (state.m_Skipped > 0)
			context += " suppressed=" + state.m_Skipped.ToString();
		state.m_Skipped = 0;
		PrintFormat("[VoiceSlider] %1 %2%3 | %4", side, issue, context, detail, level: LogLevel.WARNING);
	}

	protected static float s_WindowEnd;
	protected static int s_Deliveries;

	//------------------------------------------------------------------------------------------------
	// Count once per admitted batch after synchronous radio delivery, never per listener.
	static void RelayTraffic(float now, int recipients)
	{
		if (now >= s_WindowEnd || now < s_WindowEnd - 1000)
		{
			s_WindowEnd = now + 1000;
			s_Deliveries = 0;
		}
		int previous = s_Deliveries;
		s_Deliveries += recipients;
		if (previous < 2048 && s_Deliveries >= 2048)
			Warn("relay.busy", "At least 2048 recipient deliveries in one second. Check shared radio channel load.");
	}
}

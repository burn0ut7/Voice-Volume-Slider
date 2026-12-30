//! Optional aggregate extension of the regular server recorder. No new
//! timer, logs, client RPCs, identifiers, telephone numbers or locations.
class GRAY_ServiceWindow
{
	static const string HEADER = "session_utc,end_utc,elapsed_ms,phone_ticks,peak_call_records,phone_ms,peak_phone_ms,watch_updates,watch_ms,peak_watch_ms,surveys,candidates,terrain_profiles,handovers,outages,post_updates,endpoint_changes";
	int PhoneTicks, Records, PhoneMs, PeakPhone;
	int Watches, WatchMs, PeakWatch;
	int Surveys, Candidates, Profiles, Handovers, Outages;
	int Posts, Changes;

	//------------------------------------------------------------------------------------------------
	static GRAY_ServiceWindow Get()
	{
		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		if (!window)
			return null;
		if (!window.Services)
			window.Services = new GRAY_ServiceWindow();
		return window.Services;
	}

	//------------------------------------------------------------------------------------------------
	void Phone(int started, int count)
	{
		int ms = System.GetTickCount(started);
		PhoneTicks++;
		Records = Math.Max(Records, count);
		PhoneMs += ms;
		PeakPhone = Math.Max(PeakPhone, ms);
	}

	//------------------------------------------------------------------------------------------------
	void Watch(int started)
	{
		int ms = System.GetTickCount(started);
		Watches++;
		WatchMs += ms;
		PeakWatch = Math.Max(PeakWatch, ms);
	}

	//------------------------------------------------------------------------------------------------
	string Row(int session, int elapsed)
	{
		string output = string.Format("%1,%2,%3,%4,%5,%6,%7,", session, System.GetUnixTime(), elapsed, PhoneTicks, Records, PhoneMs, PeakPhone);
		output += string.Format("%1,%2,%3,%4,%5,%6,", Watches, WatchMs, PeakWatch, Surveys, Candidates, Profiles);
		return output + string.Format("%1,%2,%3,%4", Handovers, Outages, Posts, Changes);
	}
}

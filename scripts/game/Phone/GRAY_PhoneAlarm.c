//! A one-shot game clock. Only the authority checks crossings, even when
//! the handset is on the ground and no client is streaming its entity.
class GRAY_PhoneAlarm
{
	GRAY_PhoneLine Line;
	int Minute;
	int Previous;
	int Token;
	float Deadline;
	float NextRing;
	ref set<int> Listeners = new set<int>();

	//------------------------------------------------------------------------------------------------
	void Pulse()
	{
		if (Line && !Line.Call)
			GRAY_PhoneAlerts.Alert(Line, Token, "ALARM", Listeners);
	}

	//------------------------------------------------------------------------------------------------
	void Stop()
	{
		GRAY_PhoneAlerts.StopListeners(Token, Listeners);
	}

	//------------------------------------------------------------------------------------------------
	bool Due(int current)
	{
		if (current < 0 || current == Previous || Deadline > 0)
			return false;
		int span = (current - Previous + 1440) % 1440;
		int offset = (Minute - Previous + 1440) % 1440;
		Previous = current;
		// A manual rewind of the clock should not fire a future alarm.
		return span <= 720 && offset > 0 && offset <= span;
	}
}

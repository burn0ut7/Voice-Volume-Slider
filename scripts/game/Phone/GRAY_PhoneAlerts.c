//! The server delivers sound to listeners independently of item streaming. Never include caller ID.
class GRAY_PhoneAlerts
{
	static const int PERIOD_MS = 4000;

	//------------------------------------------------------------------------------------------------
	static void SpeakerCue(GRAY_PhoneLine line, string eventName)
	{
		vector position = line.Position();
		PlayerManager players = GetGame().GetPlayerManager();
		array<int> ids = {};
		players.GetPlayers(ids);
		foreach (int id : ids)
		{
			SCR_PlayerController listener = SCR_PlayerController.Cast(players.GetPlayerController(id));
			if (listener && listener.GetControlledEntity() && vector.DistanceSq(listener.GetControlledEntity().GetOrigin(), position) <= 64)
				listener.GRAY_PhoneCue(0, eventName, position);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Outer ranges match the device attenuation curves in GRAY_Phone.acp.
	static float Radius(int style)
	{
		switch (style)
		{
			case GRAY_EPhoneStyle.LOUD: return 22;
			case GRAY_EPhoneStyle.SOFT: return 5;
			case GRAY_EPhoneStyle.VIBRATE: return 2;
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool InRange(IEntity body, vector position, float radius)
	{
		return body && radius > 0 && vector.DistanceSq(GRAY_SpeakerReceiver.Ear(body), position) < radius * radius;
	}

	//------------------------------------------------------------------------------------------------
	static void Pulse(GRAY_PhonePlan plan, GRAY_PhoneLine line, GRAY_PhoneCall call = null)
	{
		if (!call)
		{
			Alert(line, 0, "SMS");
			return;
		}

		if (call.CallerPC)
			call.CallerPC.GRAY_PhoneCue(call.Id, "RINGBACK", call.Caller.Position());

		// Ringback and the nearby device have separate handles on the caller's client.
		if (line.Custom && line.Tone == GRAY_PhoneTone.CUSTOM)
		{
			Alert(line, -call.Id, "", call.Listeners, "", call);
			return;
		}

		string project;
		if (line.Tone >= GRAY_PhonePlan.BUILTIN)
			project = plan.ToneFiles[line.Tone - GRAY_PhonePlan.BUILTIN];
		Alert(line, -call.Id, plan.ToneEvents[line.Tone], call.Listeners, project);
	}

	//------------------------------------------------------------------------------------------------
	static void Alert(GRAY_PhoneLine line, int token, string cue, set<int> listeners = null, string project = "", GRAY_PhoneCall customCall = null)
	{
		float radius = Radius(line.Style);
		if (radius <= 0)
			return;

		SCR_PlayerController holder;
		if (line.Style == GRAY_EPhoneStyle.VIBRATE)
		{
			holder = line.Holder();
			cue = "BUZZ_NEAR";
			project = "";
			customCall = null;
		}
		else if (line.Style == GRAY_EPhoneStyle.SOFT && project.IsEmpty() && !customCall)
			cue += "_SOFT";

		vector pos = line.Position();
		PlayerManager players = GetGame().GetPlayerManager();
		array<int> ids = {};
		players.GetPlayers(ids);
		foreach (int id : ids)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
			if (!pc)
				continue;

			// The holder feels the motor even when the handset is packed. Never double it.
			if (pc == holder)
			{
				pc.GRAY_PhoneCue(token, "BUZZ", pos);
				if (line.Device.HeldBy(pc))
					pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.MOTOR, token, 0);
			}
			else if (!InRange(pc.GetControlledEntity(), pos, radius))
				continue;
			else if (customCall)
				pc.GRAY_CustomRing(line, customCall);
			else
				pc.GRAY_PhoneCue(token, cue, pos, project);

			if (listeners)
				listeners.Insert(id);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void StopListeners(int token, notnull set<int> listeners)
	{
		PlayerManager players = GetGame().GetPlayerManager();
		foreach (int id : listeners)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
			if (pc)
				pc.GRAY_PhoneCue(token, "");
		}
		listeners.Clear();
	}

	//------------------------------------------------------------------------------------------------
	static void Stop(GRAY_PhoneCall call)
	{
		if (call.CallerPC)
			call.CallerPC.GRAY_PhoneCue(call.Id, "");
		StopListeners(-call.Id, call.Listeners);
	}
}

//! Local, short non-looping events. New pulses replace their previous handle, including custom clips.
class GRAY_PhoneSound
{
	static const ResourceName PROJECT = "{C0D6F60A12B70100}sounds/VON/Phone/GRAY_Phone.acp";
	protected ref map<int, AudioHandle> m_Handles = new map<int, AudioHandle>();

	//------------------------------------------------------------------------------------------------
	static AudioHandle Cue(string eventName, vector pos = vector.Zero, string project = "")
	{
		if (System.IsConsoleApp() || eventName.IsEmpty())
			return AudioHandle.Invalid;
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = pos;
		if (project.IsEmpty())
		{
			project = PROJECT;
			eventName = "V60_" + eventName;
		}
		if (!AudioSystem.PlayEventInitialize(project))
			return AudioHandle.Invalid;
		return AudioSystem.PlayEvent(project, eventName, transform);
	}

	//------------------------------------------------------------------------------------------------
	void Custom(int token, string data, vector position, bool soft)
	{
		Play(token, "", vector.Zero, "");
		AudioHandle h = GRAY_PhoneTone.Play(data, position, soft);
		if (h == AudioHandle.Invalid)
		{
			if (soft)
				Play(token, "RING_SOFT", position, "");
			else
				Play(token, "RING", position, "");
		}
		else if (token)
			m_Handles.Set(token, h);
	}

	//------------------------------------------------------------------------------------------------
	void Play(int token, string eventName, vector position, string project)
	{
		AudioHandle old;
		if (token && m_Handles.Find(token, old))
		{
			// IsSoundPlayed reports completion. Interrupt an active tail on answer or decline.
			if (!AudioSystem.IsSoundPlayed(old))
				AudioSystem.TerminateSoundFadeOut(old, true, 35);
			m_Handles.Remove(token);
		}
		if (eventName.IsEmpty())
			return;
		AudioHandle handle = Cue(eventName, position, project);
		if (token && handle != AudioHandle.Invalid)
			m_Handles.Set(token, handle);
	}

	//------------------------------------------------------------------------------------------------
	void ~GRAY_PhoneSound()
	{
		foreach (int id, AudioHandle handle : m_Handles)
		{
			if (!AudioSystem.IsSoundPlayed(handle))
				AudioSystem.TerminateSound(handle);
		}
	}
}

//! One exchange per game world. No proxy, UI or owner of a handset is needed for routing.
modded class SCR_BaseGameMode
{
	protected ref GRAY_PhoneExchange m_GRAYPhoneExchange;

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneExchange GRAY_Phones()
	{
		if (!Replication.IsServer())
			return null;
		if (!m_GRAYPhoneExchange)
			m_GRAYPhoneExchange = new GRAY_PhoneExchange();
		return m_GRAYPhoneExchange;
	}
}

class GRAY_PhoneExchange
{
	ref GRAY_PhoneStorage Storage = new GRAY_PhoneStorage();
	protected ref GRAY_PhonePlan m_Plan = new GRAY_PhonePlan();
	protected ref map<string, ref GRAY_PhoneLine> m_Lines = new map<string, ref GRAY_PhoneLine>();
	protected ref array<ref GRAY_PhoneCall> m_Calls = {};
	protected ref array<ref GRAY_PhoneLink> m_Links = {};
	protected ref array<ref GRAY_PhoneAlarm> m_Alarms = {};
	protected ref GRAY_PhoneBook m_Book;
	protected int m_iSequence;
	protected int m_iClipKey;
	protected bool m_bTicking;
	protected static const int FIRST_NUMBER = 1000000;
	protected static const int NUMBER_COUNT = 9000000;
	ref GRAY_CellNetwork Cells = new GRAY_CellNetwork();
	protected ref array<GRAY_PhoneService> m_Services = {};
	protected static const int BEARERS = 1000;
	// Audio drops at loss of coverage. Only the call state is held for a short handover.
	protected static const float RECONNECT_MS = 1800;

	//------------------------------------------------------------------------------------------------
	static GRAY_PhoneExchange Get()
	{
		if (!GetGame() || !Replication.IsServer())
			return null;
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (mode)
			return mode.GRAY_Phones();
		return null;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneExchange()
	{
		m_Book = new GRAY_PhoneBook(m_Plan, m_Lines);
	}

	//------------------------------------------------------------------------------------------------
	protected bool ReservedNumber(string number)
	{
		foreach (GRAY_PhoneRow preset : m_Plan.Presets)
		{
			if (preset.Number == number)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected string FreeNumber()
	{
		// A single multi-million RandomInt range can overflow in the game VM.
		int offset = Math.RandomInt(0, 900) * 10000 + Math.RandomInt(0, 10000);
		int attempts = Math.Min(NUMBER_COUNT, m_Lines.Count() + m_Plan.Presets.Count() + 1);
		for (int i; i < attempts; i++)
		{
			string number = (FIRST_NUMBER + offset).ToString();
			if (!m_Lines.Contains(number) && !ReservedNumber(number))
				return number;

			// Coprime with the pool size, so collisions never repeat a candidate.
			offset = (offset + 104729) % NUMBER_COUNT;
		}
		return "";
	}

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneLine Register(GRAY_V60Component device, string preferred)
	{
		if (!device || !Replication.IsServer())
			return null;
		string number = preferred;
		if (!GRAY_PhoneText.Number(number) || m_Lines.Contains(number) || Addressed(number))
			number = FreeNumber();
		if (number.IsEmpty())
			return null;

		GRAY_PhoneLine line = new GRAY_PhoneLine();
		line.Number = number;
		line.Device = device;
		m_Lines.Set(number, line);
		return line;
	}

	//------------------------------------------------------------------------------------------------
	void Remove(GRAY_PhoneLine line)
	{
		if (!line || m_Lines.Get(line.Number) != line)
			return;
		if (line.Call)
			Finish(line.Call, "CALL ENDED", "CALL ENDED");
		if (line.Link)
			Unlink(line.Link);
		ClearAlarm(line);
		m_Lines.Remove(line.Number);
	}

	//------------------------------------------------------------------------------------------------
	protected void Schedule()
	{
		if (m_bTicking)
			return;
		m_bTicking = true;
		GetGame().GetCallqueue().CallLater(Tick, 150, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Notice(GRAY_PhoneLine line, string text)
	{
		SCR_PlayerController pc = line.Holder(true);
		if (pc)
			pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.NOTICE, 0, 0, text);
	}

	//------------------------------------------------------------------------------------------------
	void SaveTone(GRAY_PhoneLine line, SCR_PlayerController pc, string encoded)
	{
		if (!line || !pc || line.Holder(true) != pc || !line.Powered || line.Call)
			return;
		GRAY_PhoneTone tone = new GRAY_PhoneTone();
		tone.Key = ++m_iClipKey;
		tone.Data = encoded;
		line.Custom = tone;
		line.Tone = GRAY_PhoneTone.CUSTOM;
		Settings(line, pc);
		pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.NOTICE, 0, 0, "RINGTONE SAVED");
	}

	//------------------------------------------------------------------------------------------------
	protected void Settings(GRAY_PhoneLine line, SCR_PlayerController pc)
	{
		int flags = line.Style | (line.Tone << 4);
		if (line.Powered)
			flags |= 256;
		if (line.EasyText)
			flags |= 512;
		if (line.Link)
			flags |= 1024;
		if (m_Plan.AllowLinks)
			flags |= 2048;
		if (line.Muted)
			flags |= 4096;
		if (line.Speaker)
			flags |= 32768;
		if (line.LocalClock)
			flags |= 65536;
		if (line.Custom)
			flags |= 131072;
		string tones;
		foreach (string tone : m_Plan.ToneNames)
			tones += tone + "|";
		int alarm;
		if (line.Alarm)
		{
			alarm = line.Alarm.Minute + 1;
			if (line.Alarm.Deadline > 0)
				flags |= 262144;
		}
		pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.SETTINGS, flags, line.Unread, line.Missed.ToString(), tones, alarm.ToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void Sync(GRAY_PhoneLine line)
	{
		if (!line || !line.Device || !line.Device.GetOwner() || line.Device.GetOwner().IsDeleted())
			return;
		SCR_PlayerController pc = line.Holder(true);
		if (!pc)
			return;
		Settings(line, pc);
		int token;
		int elapsed;
		string number;
		string name;
		if (line.Call)
		{
			token = line.Call.Id;
			if (line.Call.ServiceLeg)
			{
				if (line.Call.Service)
				{
					number = line.Call.Service.Number();
					name = line.Call.Service.Label();
				}
			}
			else
			{
				number = line.Call.Peer(line).Number;
				name = m_Book.Name(line, number);
			}
			if (line.State == GRAY_EPhoneCall.CONNECTED)
				elapsed = (GetGame().GetWorld().GetWorldTime() - line.Call.Answered) * 0.001;
		}
		pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.STATUS, token, line.State, line.Number, number, elapsed.ToString() + "|" + name);
	}

	//------------------------------------------------------------------------------------------------
	protected void Fail(GRAY_PhoneLine line, string reason)
	{
		SCR_PlayerController pc = line.Holder(true);
		if (pc)
		{
			pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.NOTICE, 0, 0, reason);
			if (reason == "BUSY")
				pc.GRAY_PhoneCue(0, "BUSY", line.Position());
			else
				pc.GRAY_PhoneCue(0, "FAIL", line.Position());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Dial(SCR_PlayerController pc, GRAY_PhoneLine line, string number, float now)
	{
		if (line.Call || line.Link || now < line.NextCall)
		{
			Notice(line, "LINE IN USE");
			return;
		}
		line.NextCall = now + 950;
		if (!GRAY_PhoneText.Number(number) || line.Number == number)
		{
			Fail(line, "INVALID NUMBER");
			return;
		}
		line.Remember(number, "DIALED");
		if (!Cells.Available(line, now))
		{
			Fail(line, "NO SERVICE");
			return;
		}
		if (Addressed(number))
		{
			JoinService(pc, line, number, now);
			return;
		}
		GRAY_PhoneLine dest = m_Lines.Get(number);
		if (!dest || !dest.Device || !dest.Powered || !Cells.Available(dest, now))
		{
			Fail(line, "UNAVAILABLE");
			return;
		}
		if (dest.Call || dest.Holder() == pc)
		{
			Fail(line, "BUSY");
			return;
		}
		if (dest.Link)
		{
			if (!dest.Link.Placed)
			{
				Fail(line, "BUSY");
				return;
			}
			GRAY_PhoneLink linked = dest.Link;
			if (m_Plan.AllowLinks && linked.Signal(pc, now))
			{
				m_Links.RemoveItem(linked);
				Notice(line, "CALL ENDED");
				pc.GRAY_PhoneCue(0, "END", line.Position());
				return;
			}
			Unlink(linked);
			Fail(line, "UNAVAILABLE");
			return;
		}

		GRAY_PhoneCall call = new GRAY_PhoneCall();
		call.Id = ++m_iSequence;
		if (!Allocate(call))
		{
			Fail(line, "BUSY");
			return;
		}
		call.Caller = line;
		call.Receiver = dest;
		call.CallerPC = pc;
		call.Deadline = now + 1000 * m_Plan.RingSeconds;
		call.NextRing = now + GRAY_PhoneAlerts.PERIOD_MS;
		line.State = GRAY_EPhoneCall.DIALING;
		dest.State = GRAY_EPhoneCall.RINGING;
		m_Calls.Insert(call);
		line.Call = call;
		dest.Call = call;
		Sync(line);
		Sync(dest);
		GRAY_PhoneAlerts.Pulse(m_Plan, dest, call);
		Schedule();
	}

	//------------------------------------------------------------------------------------------------
	void RegisterService(GRAY_PhoneService service)
	{
		if (!Replication.IsServer() || !service || m_Services.Contains(service))
			return;
		if (Addressed(service.Number()) || m_Lines.Contains(service.Number()))
		{
			GRAY_VoiceLog.Warn("services.conflict", "Duplicate phone service address. Refusing ambiguous routing.");
			foreach (GRAY_PhoneService existing : m_Services)
			{
				if (existing && existing.Number() == service.Number())
					CloseService(existing);
			}
		}
		m_Services.Insert(service);
	}

	//------------------------------------------------------------------------------------------------
	void CloseService(GRAY_PhoneService service, SCR_PlayerController member = null)
	{
		if (!Replication.IsServer() || !service)
			return;
		for (int i = m_Calls.Count() - 1; i >= 0; i--)
		{
			GRAY_PhoneCall call = m_Calls[i];
			if (call.Service == service && (!member || member == call.CallerPC))
				Finish(call, "DISCONNECTED", "");
		}
	}

	//------------------------------------------------------------------------------------------------
	void RemoveService(GRAY_PhoneService service)
	{
		CloseService(service);
		m_Services.RemoveItem(service);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Addressed(string number)
	{
		if (number.Length() > 6)
			return false;
		foreach (GRAY_PhoneService service : m_Services)
		{
			if (service && service.Number() == number)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! One native channel per active room or ringing/connected pair. Reuse
	//! the room bearer without also reusing a member's call-control token.
	protected bool Allocate(GRAY_PhoneCall call)
	{
		int members;
		set<int> busy = new set<int>();
		foreach (GRAY_PhoneCall other : m_Calls)
		{
			if (other.Channel > 0)
				busy.Insert(other.Channel);
			if (!call.Service || other.Service != call.Service)
				continue;
			if (other.CallerPC == call.CallerPC)
				return false;
			members++;
			call.Bearer = other.Bearer;
			call.Channel = other.Channel;
		}
		if (call.Service && members >= call.Service.Capacity())
			return false;
		if (call.Channel || (call.Service && call.Service.Monitor()))
			return true;
		if (busy.Count() >= BEARERS)
			return false;
		call.Bearer = call.Id;
		int channel = (call.Id % BEARERS) + 1;
		while (busy.Contains(channel))
			channel = (channel % BEARERS) + 1;
		call.Channel = channel;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void JoinService(SCR_PlayerController pc, GRAY_PhoneLine line, string number, float now)
	{
		GRAY_PhoneService service;
		foreach (GRAY_PhoneService candidate : m_Services)
		{
			if (!candidate || candidate.Number() != number)
				continue;
			if (service)
			{
				Fail(line, "UNAVAILABLE");
				return;
			}
			service = candidate;
		}
		if (!service || m_Lines.Contains(number) || !service.Permits(pc, line))
		{
			Fail(line, "UNAVAILABLE");
			return;
		}
		GRAY_PhoneCall call = new GRAY_PhoneCall();
		call.Id = ++m_iSequence;
		call.ServiceLeg = true;
		call.Service = service;
		call.Caller = line;
		call.CallerPC = pc;
		if (!Allocate(call))
		{
			Fail(line, "BUSY");
			return;
		}
		if (service.Monitor())
		{
			BaseTransceiver source = service.Receiver();
			if (source)
				call.Post = pc.GRAY_OpenPost(line.Device, source, service.Sample());
			if (!call.Post)
			{
				Fail(line, "UNAVAILABLE");
				return;
			}
			line.Muted = true;
			line.Device.Route(0);
		}
		else
			line.Device.Route(call.Channel, call.Bearer);

		m_Calls.Insert(call);
		line.Call = call;
		line.State = GRAY_EPhoneCall.CONNECTED;
		call.Answered = now;
		Sync(line);
		pc.GRAY_PhoneCue(0, "CONNECT", line.Position());
		if (call.Post)
			Notice(line, "LISTEN ONLY");
		Schedule();
	}

	//------------------------------------------------------------------------------------------------
	//! A dead radio is never kept powered during grace. A handover between
	//! usable cells does not re-key the endpoints or change the channel.
	protected bool Coverage(GRAY_PhoneCall call, float now)
	{
		GRAY_PhoneLine a = call.Caller;
		GRAY_PhoneLine b = call.Receiver;
		if (!Cells.Available(a, now) || (b && !Cells.Available(b, now)))
		{
			if (a.State != GRAY_EPhoneCall.CONNECTED || (call.ReconnectBy > 0 && now >= call.ReconnectBy))
			{
				Finish(call, "NO SERVICE", "NO SERVICE");
				return false;
			}
			if (!call.ReconnectBy)
			{
				call.ReconnectBy = now + RECONNECT_MS;
				if (call.Post)
					call.Post.Silence();
				Suspend(a);
				if (b)
					Suspend(b);
			}
			return false;
		}
		if (call.ReconnectBy)
		{
			call.ReconnectBy = 0;
			if (!call.Post)
				a.Device.Route(call.Channel, call.Bearer);
			Notice(a, "RECONNECTED");
			if (b)
			{
				b.Device.Route(call.Channel, call.Bearer);
				Notice(b, "RECONNECTED");
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Suspend(GRAY_PhoneLine line)
	{
		line.Device.Route(0);
		line.Speaker = false;
		Sync(line);
		Notice(line, "SIGNAL LOST");
	}

	//------------------------------------------------------------------------------------------------
	protected void ServiceTick(GRAY_PhoneCall call, float now)
	{
		GRAY_PhoneLine line = call.Caller;
		GRAY_PhoneService service = call.Service;
		if (!service || !line || !line.Device || !line.Powered || !call.CallerPC
			|| line.Holder(true) != call.CallerPC || !service.Permits(call.CallerPC, line))
		{
			Finish(call, "DISCONNECTED", "");
			return;
		}
		if (!Coverage(call, now))
			return;
		if (service.Monitor())
		{
			BaseTransceiver source = service.Receiver();
			if (!call.Post || !source || !call.Post.UpdatePost(line.Device, source, service.Sample()))
				Finish(call, "POST OFFLINE", "");
			return;
		}
		CheckOutput(line);
	}

	//------------------------------------------------------------------------------------------------
	protected void Answer(SCR_PlayerController pc, GRAY_PhoneLine line, int token, float now)
	{
		GRAY_PhoneCall call = line.Call;
		if (!call || call.Id != token || call.Receiver != line || line.State != GRAY_EPhoneCall.RINGING)
			return;
		if (now >= call.Deadline || !call.CallerPC || call.Caller.Holder(true) != call.CallerPC || pc == call.CallerPC)
		{
			Finish(call, "NO ANSWER", "MISSED CALL");
			return;
		}
		if (!Cells.Available(line, now, true) || !Cells.Available(call.Caller, now, true))
		{
			Finish(call, "NO SERVICE", "NO SERVICE");
			return;
		}
		GRAY_PhoneAlerts.Stop(call);
		call.ReceiverPC = pc;
		call.Answered = now;
		call.Caller.State = GRAY_EPhoneCall.CONNECTED;
		line.State = GRAY_EPhoneCall.CONNECTED;
		line.Remember(call.Caller.Number, "RECEIVED");
		call.Caller.Device.Route(call.Channel, call.Bearer);
		line.Device.Route(call.Channel, call.Bearer);
		Sync(call.Caller);
		Sync(line);
		call.CallerPC.GRAY_PhoneCue(0, "CONNECT", call.Caller.Position());
		pc.GRAY_PhoneCue(0, "CONNECT", line.Position());
	}

	//------------------------------------------------------------------------------------------------
	protected void Finish(GRAY_PhoneCall call, string callerText, string receiverText)
	{
		if (!call || !m_Calls.Contains(call))
			return;
		GRAY_PhoneLine a = call.Caller;
		GRAY_PhoneLine b = call.Receiver;
		if (call.Post)
		{
			call.Post.Stop();
			call.Post = null;
		}
		if (b && b.State == GRAY_EPhoneCall.RINGING)
		{
			GRAY_PhoneAlerts.Stop(call);
			if (receiverText == "MISSED CALL")
			{
				b.Missed = Math.Min(99, b.Missed + 1);
				b.Remember(a.Number, "MISSED");
			}
		}
		Reset(a, callerText);
		Reset(b, receiverText);
		m_Calls.RemoveItem(call);
	}

	//------------------------------------------------------------------------------------------------
	protected void Reset(GRAY_PhoneLine line, string reason)
	{
		if (!line)
			return;
		bool speaker = line.Speaker;
		line.Call = null;
		line.State = GRAY_EPhoneCall.IDLE;
		line.Muted = false;
		line.Speaker = false;
		if (!line.Device || !line.Device.GetOwner() || line.Device.GetOwner().IsDeleted())
			return;
		line.Device.Route(0);
		Sync(line);
		SCR_PlayerController pc = line.Holder(true);
		if (!pc)
			return;
		if (reason != "MISSED CALL" && reason != "IGNORED")
		{
			if (speaker)
				GRAY_PhoneAlerts.SpeakerCue(line, "END_SPK");
			else
				pc.GRAY_PhoneCue(0, "END", line.Position());
		}
		Notice(line, reason);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Deliver(GRAY_PhoneLine line, GRAY_PhoneLine dest, string text, string photo, GRAY_PhoneGroup conversation, GRAY_PhoneAttachment detail)
	{
		if (!dest || dest == line || !dest.Device || !dest.Powered || dest.Link)
			return false;
		dest.Deliver(line.Number, text, photo, conversation, detail);
		Sync(dest);
		if (!dest.Call)
		{
			GRAY_PhoneAlerts.Pulse(m_Plan, dest);
			Notice(dest, "NEW MESSAGE");
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PhoneGroup Audience(GRAY_PhoneLine line, int action, int id)
	{
		if (action == GRAY_EPhoneRequest.SEND_GROUP)
			return line.Groups.Find(id);
		foreach (GRAY_PhoneMessage received : line.Inbox)
		{
			if (received.Id == id)
				return received.Conversation;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void SendText(SCR_PlayerController pc, GRAY_PhoneLine line, string number, string text, float now, int picture, int action)
	{
		if (now < line.NextText)
		{
			Notice(line, "WAIT A MOMENT");
			return;
		}
		line.NextText = now + 850;
		if (!Cells.Available(line, now))
		{
			Fail(line, "NO SERVICE");
			return;
		}
		string photo;
		GRAY_PhoneAttachment detail;
		if (picture > 0)
		{
			photo = line.Film.Get(line, picture);
			if (photo.IsEmpty())
			{
				Fail(line, "PHOTO EXPIRED");
				return;
			}
			detail = line.Film.Attachment(line, picture);
			text = "PICTURE";
		}
		text = GRAY_PhoneText.Message(text);
		text.TrimInPlace();
		if (text.IsEmpty() || !GRAY_PhoneText.Number(number))
		{
			Fail(line, "CHECK MESSAGE");
			return;
		}
		if (action == GRAY_EPhoneRequest.SEND_SMS)
		{
			GRAY_PhoneLine target = m_Lines.Get(number);
			if (target && Cells.Available(target, now) && Deliver(line, target, text, photo, null, detail))
				Notice(line, "MESSAGE SENT");
			else
				Fail(line, "NOT DELIVERED");
			return;
		}

		// Only a list stored on this handset or the audience of an actual
		// received message can initiate a group send. Never trust a client roster.
		GRAY_PhoneGroup group = Audience(line, action, number.ToInt());
		if (!group)
		{
			Notice(line, "GROUP NOT FOUND");
			return;
		}
		GRAY_PhoneGroup sent = new GRAY_PhoneGroup();
		sent.Name = group.Name;
		sent.Members.Insert(line.Number);
		array<GRAY_PhoneLine> recipients = {};
		int expected;
		foreach (string member : group.Members)
		{
			if (member == line.Number)
				continue;
			expected++;
			GRAY_PhoneLine other = m_Lines.Get(member);
			if (!other || !other.Device || !other.Powered || other.Link || !Cells.Available(other, now))
				continue;
			sent.Members.Insert(member);
			recipients.Insert(other);
		}
		if (recipients.IsEmpty())
		{
			Fail(line, "NOT DELIVERED");
			return;
		}
		line.NextText = now + 1600;
		foreach (GRAY_PhoneLine recipient : recipients)
			Deliver(line, recipient, text, photo, sent, detail);
		pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.GROUP_SENT, recipients.Count(), expected);
	}

	//------------------------------------------------------------------------------------------------
	// Only the completed world action has a charge. The phone command channel has no link opcode.
	void Attach(SCR_PlayerController pc, GRAY_PhoneLine line, SCR_ExplosiveChargeComponent charge)
	{
		if (!Replication.IsServer() || !m_Plan.AllowLinks || !line || m_Lines.Get(line.Number) != line || !line.Powered || line.Link || line.Call)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < line.NextLink || !line.Device || !line.Device.HeldBy(pc))
			return;
		line.NextLink = now + 750;
		GRAY_PhoneLink link = new GRAY_PhoneLink();
		if (!link.Begin(line, pc, charge))
		{
			Notice(line, "NOT CONNECTED");
			return;
		}
		m_Links.Insert(link);
		Schedule();
		Sync(line);
		Notice(line, "LINKED");
	}

	//------------------------------------------------------------------------------------------------
	protected void Unlink(GRAY_PhoneLink link)
	{
		if (!link)
			return;
		GRAY_PhoneLine line = link.Line;
		link.Clear();
		m_Links.RemoveItem(link);
		Sync(line);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckOutput(GRAY_PhoneLine line)
	{
		if (line.Speaker && !line.Device.OnSpeaker())
		{
			line.Speaker = false;
			Sync(line);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearAlarm(GRAY_PhoneLine line)
	{
		if (!line || !line.Alarm)
			return;
		line.Alarm.Stop();
		m_Alarms.RemoveItem(line.Alarm);
		line.Alarm = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetAlarm(GRAY_PhoneLine line, int minute)
	{
		int current = GRAY_PhoneText.MissionMinute();
		if (minute == -2 && line.Alarm && line.Alarm.Deadline > 0 && current >= 0)
			minute = (current + 5) % 1440;
		if (minute == -1)
		{
			ClearAlarm(line);
			Sync(line);
			Notice(line, "ALARM OFF");
			return;
		}
		if (minute < 0 || minute >= 1440 || current < 0)
		{
			Notice(line, "CHECK TIME");
			return;
		}
		ClearAlarm(line);
		GRAY_PhoneAlarm alarm = new GRAY_PhoneAlarm();
		alarm.Line = line;
		alarm.Token = -(++m_iSequence);
		alarm.Minute = minute;
		alarm.Previous = current;
		m_Alarms.Insert(alarm);
		line.Alarm = alarm;
		Schedule();
		Sync(line);
		Notice(line, "ALARM " + GRAY_PhoneText.Hour(minute));
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateAlarms(float now)
	{
		if (m_Alarms.IsEmpty())
			return;
		int current = GRAY_PhoneText.MissionMinute();
		for (int i = m_Alarms.Count() - 1; i >= 0; i--)
		{
			if (!m_Alarms.IsIndexValid(i))
				continue;
			GRAY_PhoneAlarm alarm = m_Alarms[i];
			GRAY_PhoneLine line = alarm.Line;
			if (!line || !line.Device || !line.Powered || line.Alarm != alarm)
			{
				alarm.Stop();
				m_Alarms.Remove(i);
				continue;
			}
			if (alarm.Due(current))
			{
				// Only a previously completed, still-valid world interaction
				// can route a game alarm to a scenario entity.
				GRAY_PhoneLink link = line.Link;
				if (m_Plan.AllowLinks && link && link.Update(now) && link.Placed)
				{
					ClearAlarm(line);
					m_Links.RemoveItem(link);
					if (!link.Signal(link.Operator, now))
						link.Clear();
					continue;
				}
				alarm.Deadline = now + 30000;
				Sync(line);
			}
			if (alarm.Deadline <= 0)
				continue;
			if (now >= alarm.Deadline)
			{
				ClearAlarm(line);
				Sync(line);
			}
			else if (now >= alarm.NextRing)
			{
				alarm.NextRing = now + GRAY_PhoneAlerts.PERIOD_MS;
				alarm.Pulse();
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		float now = GetGame().GetWorld().GetWorldTime();
		int count = m_Calls.Count();
		GRAY_ServiceWindow window;
		int started;
		if (count)
		{
			window = GRAY_ServiceWindow.Get();
			if (window)
				started = System.GetTickCount();
		}
		for (int i = m_Calls.Count() - 1; i >= 0; i--)
		{
			GRAY_PhoneCall call = m_Calls[i];
			if (call.ServiceLeg)
			{
				ServiceTick(call, now);
				continue;
			}
			GRAY_PhoneLine a = call.Caller;
			GRAY_PhoneLine b = call.Receiver;
			if (!a || !b || !a.Device || !b.Device || !a.Powered || !b.Powered)
			{
				Finish(call, "CALL ENDED", "CALL ENDED");
				continue;
			}
			bool answered = b.State == GRAY_EPhoneCall.CONNECTED;
			if (!call.CallerPC || a.Holder(true) != call.CallerPC || (answered && (!call.ReceiverPC || b.Holder(true) != call.ReceiverPC)))
			{
				if (answered)
					Finish(call, "CALL ENDED", "CALL ENDED");
				else
					Finish(call, "CALL ENDED", "MISSED CALL");
				continue;
			}
			if (!Coverage(call, now))
				continue;
			if (answered)
			{
				CheckOutput(a);
				CheckOutput(b);
				continue;
			}
			if (now >= call.Deadline)
				Finish(call, "NO ANSWER", "MISSED CALL");
			else if (now >= call.NextRing)
			{
				call.NextRing = now + GRAY_PhoneAlerts.PERIOD_MS;
				GRAY_PhoneAlerts.Pulse(m_Plan, b, call);
			}
		}
		if (window)
			window.Phone(started, count);
		for (int i = m_Links.Count() - 1; i >= 0; i--)
		{
			if (!m_Links[i].Update(now))
				Unlink(m_Links[i]);
		}
		UpdateAlarms(now);
		if (m_Calls.IsEmpty() && m_Links.IsEmpty() && m_Alarms.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Tick);
			m_bTicking = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Request(SCR_PlayerController pc, GRAY_PhoneLine line, int action, int value, string number, string text)
	{
		if (!Replication.IsServer() || !line || !line.Device || !line.Device.HeldBy(pc) || m_Lines.Get(line.Number) != line)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (action == GRAY_EPhoneRequest.SYNC)
		{
			Sync(line);
			return;
		}
		if (action == GRAY_EPhoneRequest.POWER)
		{
			if (value != 0 && value != 1)
				return;
			if (!value && line.Call)
				Finish(line.Call, "CALL ENDED", "CALL ENDED");
			if (!value && line.Link)
				Unlink(line.Link);
			line.Powered = value == 1;
			if (!line.Powered)
				ClearAlarm(line);
			Sync(line);
			return;
		}
		if (!line.Powered)
			return;
		if (action == GRAY_EPhoneRequest.SPEAKER && line.Call && line.Call.ServiceLeg)
		{
			Notice(line, "PRIVATE LINE");
			return;
		}
		if (line.Call && (action == GRAY_EPhoneRequest.MUTE || action == GRAY_EPhoneRequest.SPEAKER)
			&& (line.Call.Post || line.Call.ReconnectBy > 0))
		{
			if (line.Call.Post)
				Notice(line, "LISTEN ONLY");
			else
				Notice(line, "NO SERVICE");
			return;
		}
		switch (action)
		{
			case GRAY_EPhoneRequest.CALL:
				Dial(pc, line, number, now);
				return;
			case GRAY_EPhoneRequest.ANSWER:
				Answer(pc, line, value, now);
				return;
			case GRAY_EPhoneRequest.END_CALL:
				if (!line.Call || line.Call.Id != value)
					return;
				if (line.State == GRAY_EPhoneCall.RINGING)
					Finish(line.Call, "DECLINED", "IGNORED");
				else if (line.State == GRAY_EPhoneCall.DIALING)
					Finish(line.Call, "CALL ENDED", "MISSED CALL");
				else
					Finish(line.Call, "CALL ENDED", "CALL ENDED");
				return;
			case GRAY_EPhoneRequest.MUTE:
				if (line.State == GRAY_EPhoneCall.CONNECTED && line.Call && line.Call.Id == value)
					line.Muted = !line.Muted;
				break;
			case GRAY_EPhoneRequest.SPEAKER:
				// Each end chooses its own output. The exchange alone opens a public receiver.
				if (line.State != GRAY_EPhoneCall.CONNECTED || !line.Call || line.Call.Id != value || now < line.NextSpeaker)
					return;
				line.NextSpeaker = now + 350;
				if (!line.Device.ToggleOutput(pc.GetControlledEntity()))
				{
					Notice(line, "SPEAKER UNAVAILABLE");
					return;
				}
				line.Speaker = line.Device.OnSpeaker();
				if (line.Speaker)
					GRAY_PhoneAlerts.SpeakerCue(line, "CONNECT_SPK");
				else
					pc.GRAY_PhoneCue(0, "CONNECT", line.Position());
				break;
			case GRAY_EPhoneRequest.ALARM:
				SetAlarm(line, value);
				return;
			case GRAY_EPhoneRequest.CLOCK:
				line.LocalClock = value == 1;
				break;
			case GRAY_EPhoneRequest.UPLOAD:
				line.Film.Upload(pc, line, value, text, now);
				return;
			case GRAY_EPhoneRequest.ALBUM:
				pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.ALBUM, 0, 0, line.Film.List());
				return;
			case GRAY_EPhoneRequest.GROUPS:
				pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.GROUPS, 0, 0, line.Groups.Names());
				return;
			case GRAY_EPhoneRequest.GROUP:
				GRAY_PhoneGroup list = line.Groups.Find(value);
				if (!list)
					Notice(line, "GROUP NOT FOUND");
				else
					pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.GROUP, value, 0, list.Pack());
				return;
			case GRAY_EPhoneRequest.SAVE_GROUP:
				Notice(line, line.Groups.Save(line.Number, value, text));
				return;
			case GRAY_EPhoneRequest.REMOVE_GROUP:
				Notice(line, line.Groups.Remove(value));
				return;
			case GRAY_EPhoneRequest.SEND_GROUP:
			case GRAY_EPhoneRequest.REPLY_GROUP:
			case GRAY_EPhoneRequest.SEND_SMS:
				SendText(pc, line, number, text, now, value, action);
				return;
			case GRAY_EPhoneRequest.BOOK:
			case GRAY_EPhoneRequest.HISTORY:
			case GRAY_EPhoneRequest.INBOX:
				m_Book.Page(pc, line, action, value);
				if (action == GRAY_EPhoneRequest.HISTORY)
					Settings(line, pc);
				return;
			case GRAY_EPhoneRequest.ADD_CONTACT:
			case GRAY_EPhoneRequest.REMOVE_CONTACT:
				Notice(line, m_Book.Edit(line, action, number, text));
				return;
			case GRAY_EPhoneRequest.READ_SMS:
			case GRAY_EPhoneRequest.DELETE_SMS:
				if (!m_Book.Message(pc, line, value, action == GRAY_EPhoneRequest.DELETE_SMS))
					Notice(line, "MESSAGE EXPIRED");
				else if (action == GRAY_EPhoneRequest.DELETE_SMS)
					Notice(line, "MESSAGE DELETED");
				break;
			case GRAY_EPhoneRequest.STYLE:
				line.Style = Math.ClampInt(value, 0, 3);
				break;
			case GRAY_EPhoneRequest.TONE:
				if (value == GRAY_PhoneTone.CUSTOM && line.Custom)
					line.Tone = value;
				else if (m_Plan.ToneNames.IsIndexValid(value))
				{
					line.Tone = value;
					if (value < GRAY_PhonePlan.BUILTIN)
						pc.GRAY_PhoneCue(0, m_Plan.ToneEvents[value] + "_PREVIEW", line.Position());
					else
						pc.GRAY_PhoneCue(0, m_Plan.ToneEvents[value], line.Position(), m_Plan.ToneFiles[value - GRAY_PhonePlan.BUILTIN]);
				}
				break;
			case GRAY_EPhoneRequest.EASY_TEXT:
				line.EasyText = value == 1;
				break;
			default:
				return;
		}
		Settings(line, pc);
	}
}

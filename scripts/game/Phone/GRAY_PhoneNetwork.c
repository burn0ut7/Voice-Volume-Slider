//! A player owns the RPC channel. An item or its remote counterpart can be outside streaming range.
modded class SCR_PlayerController
{
	protected float m_fGRAYPhoneWindow;
	protected int m_iGRAYPhoneCommands;
	protected ref GRAY_PhoneSound m_GRAYPhoneSound;
	protected float m_fGRAYPhotoRead;

	//------------------------------------------------------------------------------------------------
	void GRAY_UsePhone(GRAY_V60Component phone, int command, int value = 0, string number = "", string text = "")
	{
		if (!phone || this != GetGame().GetPlayerController())
			return;

		RplId id = GRAY_SpeakerReceiver.DeviceId(phone.GetOwner());
		if (id == RplId.Invalid())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYPhone(id, command, value, number, text);
		else
			Rpc(RpcAsk_GRAYPhone, id, command, value, number, text);
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_V60Component GRAY_ResolvePhone(RplId id)
	{
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		if (!node || !node.GetEntity())
			return null;
		return GRAY_V60Component.Cast(node.GetEntity().FindComponent(GRAY_V60Component));
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYPhone(RplId id, int command, int value, string number, string text)
	{
		int limit = GRAY_PhoneText.MAX_SMS;
		if (command == GRAY_EPhoneRequest.UPLOAD)
			limit = GRAY_PhonePicture.FRAGMENT;
		if (!Replication.IsServer() || number.Length() > GRAY_PhoneText.MAX_NUMBER || text.Length() > limit)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now >= m_fGRAYPhoneWindow)
		{
			m_fGRAYPhoneWindow = now + 1000;
			m_iGRAYPhoneCommands = 0;
		}
		if (command == GRAY_EPhoneRequest.UPLOAD && !GRAY_HasCredit())
			return;
		if (command != GRAY_EPhoneRequest.UPLOAD && ++m_iGRAYPhoneCommands > 20)
			return;
		GRAY_V60Component phone = GRAY_ResolvePhone(id);
		if (!phone || !phone.Line())
			return;
		if (command == GRAY_EPhoneRequest.PICTURE)
		{
			GRAY_PhoneLine line = phone.Line();
			if (value == 0)
			{
				GRAY_GetDetail(line, 0, null);
				return;
			}
			if (now < m_fGRAYPhotoRead || !GRAY_CanRead(line, value))
				return;
			m_fGRAYPhotoRead = now + 300;
			line.Film.Download(this, line, value);
			return;
		}
		if (!phone.HeldBy(this))
			return;
		GRAY_PhoneExchange exchange = GRAY_PhoneExchange.Get();
		if (exchange)
			exchange.Request(this, phone.Line(), command, value, number, text);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneReply(GRAY_PhoneLine line, int kind, int arg, int count, string a = "", string b = "", string c = "")
	{
		if (!Replication.IsServer() || !line || !line.Device)
			return;
		RplId id = GRAY_SpeakerReceiver.DeviceId(line.Device.GetOwner());
		if (id == RplId.Invalid())
			return;
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYPhone(id, kind, arg, count, a, b, c);
		else
			Rpc(RpcDo_GRAYPhone, id, kind, arg, count, a, b, c);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYPhone(RplId id, int kind, int arg, int count, string a, string b, string c)
	{
		GRAY_V60Component phone = GRAY_ResolvePhone(id);
		if (phone && this == GetGame().GetPlayerController())
			phone.Receive(kind, arg, count, a, b, c);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneCue(int token, string cue, vector pos = vector.Zero, string project = "")
	{
		if (!Replication.IsServer())
			return;
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYPhoneCue(token, cue, pos, project);
		else
			Rpc(RpcDo_GRAYPhoneCue, token, cue, pos, project);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYPhoneCue(int token, string cue, vector pos, string project)
	{
		if (this != GetGame().GetPlayerController() || System.IsConsoleApp())
			return;
		if (!m_GRAYPhoneSound)
			m_GRAYPhoneSound = new GRAY_PhoneSound();
		if (cue == "CUSTOM" || cue == "CUSTOM_SOFT")
		{
			string data = m_GRAYRings.Get(project.ToInt());
			m_GRAYPhoneSound.Custom(token, data, pos, cue == "CUSTOM_SOFT");
			return;
		}
		m_GRAYPhoneSound.Play(token, cue, pos, project);
	}

	protected ref array<ref GRAY_PhoneTransfer> m_GRAYUploads = {};
	protected ref array<ref GRAY_PhoneTransfer> m_GRAYDownloads = {};
	protected float m_fGRAYCreditStamp;
	protected float m_fGRAYCredits = 128;

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_HasCredit()
	{
		float now = GetGame().GetWorld().GetWorldTime();
		m_fGRAYCredits = Math.Clamp(m_fGRAYCredits + (now - m_fGRAYCreditStamp) * 0.07, 0, 128);
		m_fGRAYCreditStamp = now;
		if (m_fGRAYCredits < 1)
			return false;
		m_fGRAYCredits--;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_PostPhoto(GRAY_V60Component device, int photo, GRAY_PhoneFrame frame)
	{
		if (!device || !frame || photo <= 0 || this != GetGame().GetPlayerController() || m_GRAYUploads.Count() >= 3)
			return false;
		GRAY_PhoneTransfer job = new GRAY_PhoneTransfer(device, photo);
		job.Frame = frame;
		job.Encoder = new GRAY_PhoneCodec(frame);
		m_GRAYUploads.Insert(job);
		if (m_GRAYUploads.Count() == 1)
			GetGame().GetCallqueue().CallLater(GRAY_TransferUp, 36, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_TransferUp()
	{
		if (!m_GRAYUploads.IsEmpty())
		{
			GRAY_PhoneTransfer job = m_GRAYUploads[0];
			GRAY_PhoneFrame frame = job.Frame;
			if (job.Phone && GetGame().GetWorld().GetWorldTime() <= job.EndTime && !frame.Failed)
			{
				if (frame.Parts.Count() < job.Next + 4)
					job.Encoder.Run(true, 2);
				for (int i; i < 2 && job.Next < frame.Parts.Count(); i++)
				{
					int n = job.Next++;
					if (Replication.IsServer())
						RpcAsk_GRAYDetail(job.Device, job.Photo, frame.Level, n, frame.Parts[n]);
					else
						Rpc(RpcAsk_GRAYDetail, job.Device, job.Photo, frame.Level, n, frame.Parts[n]);
				}
				if (!frame.Failed && job.Next < frame.Count)
					return;
			}
			m_GRAYUploads.RemoveOrdered(0);
		}
		if (m_GRAYUploads.IsEmpty())
			GetGame().GetCallqueue().Remove(GRAY_TransferUp);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYDetail(RplId device, int photo, int level, int part, string block)
	{
		if (!Replication.IsServer() || block.Length() > GRAY_PhoneFrame.PART_LIMIT || photo <= 0 || !GRAY_HasCredit())
			return;
		GRAY_V60Component phone = GRAY_ResolvePhone(device);
		if (!phone || !phone.Line())
			return;
		GRAY_PhoneLine line = phone.Line();
		GRAY_PhoneAttachment item = line.Film.Original(photo);
		if (!item || item.Author != this || GetGame().GetWorld().GetWorldTime() > item.Deadline)
			return;
		if (part == 0 && !item.Frame)
		{
			if (line.Holder() != this || !line.Powered)
				return;
			item.Frame = GRAY_PhoneExchange.Get().Storage.Reserve(level);
		}
		if (!item.Frame || item.Frame.Level != level || !item.Frame.Add(part, block))
			return;
		if (item.Frame.Ready())
			item.Author = null;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CanRead(GRAY_PhoneLine line, int photo)
	{
		if (!line || !line.Powered || !line.Device || photo < 1)
			return false;
		SCR_PlayerController owner = line.Holder(true);
		if (!owner)
			return false;
		if (this == owner)
			return true;
		GRAY_PanelLink link = line.Device.PanelLink();
		return link && link.ShowingPhoto(photo) && GRAY_PanelLink.Nearby(GetControlledEntity(), owner.GetControlledEntity());
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_GetDetail(GRAY_PhoneLine line, int photo, GRAY_PhoneAttachment item)
	{
		if (!Replication.IsServer() || !line || !line.Device)
			return;
		for (int i = m_GRAYDownloads.Count() - 1; i >= 0; i--)
		{
			if (m_GRAYDownloads[i].Phone == line.Device)
			{
				if (m_GRAYDownloads[i].Photo == photo && item)
					return;
				m_GRAYDownloads.RemoveOrdered(i);
			}
		}
		if (!item || m_GRAYDownloads.Count() >= 3)
			return;
		GRAY_PhoneTransfer job = new GRAY_PhoneTransfer(line.Device, photo);
		job.Asset = item;
		m_GRAYDownloads.Insert(job);
		if (m_GRAYDownloads.Count() == 1)
		{
			GetGame().GetCallqueue().Remove(GRAY_TransferDown);
			GetGame().GetCallqueue().CallLater(GRAY_TransferDown, 36, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_SendBlocks(GRAY_PhoneTransfer job)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (!job.Phone || !job.Asset || now > job.EndTime)
			return true;
		if (!GRAY_CanRead(job.Phone.Line(), job.Photo))
			return true;
		GRAY_PhoneFrame frame = job.Asset.Frame;
		if (!frame)
			return !job.Asset.Author || now >= job.Asset.Deadline;
		if (!frame.Ready() && now >= job.Asset.Deadline)
			return true;
		for (int i; i < 2 && job.Next < frame.Parts.Count(); i++)
		{
			int n = job.Next++;
			if (this == GetGame().GetPlayerController())
				RpcDo_GRAYDetail(job.Device, job.Photo, frame.Level, n, frame.Parts[n]);
			else
				Rpc(RpcDo_GRAYDetail, job.Device, job.Photo, frame.Level, n, frame.Parts[n]);
		}
		return job.Next >= frame.Count;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_TransferDown()
	{
		if (!m_GRAYDownloads.IsEmpty())
		{
			GRAY_PhoneTransfer job = m_GRAYDownloads[0];
			m_GRAYDownloads.RemoveOrdered(0);
			if (!GRAY_SendBlocks(job))
				m_GRAYDownloads.Insert(job);
		}
		if (m_GRAYDownloads.IsEmpty())
			GetGame().GetCallqueue().Remove(GRAY_TransferDown);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYDetail(RplId device, int photo, int level, int n, string block)
	{
		if (this != GetGame().GetPlayerController())
			return;
		GRAY_V60Component phone = GRAY_ResolvePhone(device);
		if (phone)
			phone.ReceiveDetail(photo, level, n, block);
	}

	protected string m_sGRAYTone;
	protected int m_iGRAYTonePosition;
	protected GRAY_V60Component m_GRAYTonePhone;
	protected string m_sGRAYSavingTone;
	protected RplId m_GRAYToneTarget;
	protected float m_fGRAYNextTone;
	protected ref array<ref GRAY_PhoneRingJob> m_GRAYRingJobs = {};
	protected ref array<int> m_GRAYSentSounds = {};
	protected ref map<int, string> m_GRAYRings = new map<int, string>();
	protected string m_sGRAYRingData;

	//------------------------------------------------------------------------------------------------
	bool GRAY_PostTone(GRAY_V60Component phone, string data)
	{
		if (!phone || !m_sGRAYTone.IsEmpty() || this != GetGame().GetPlayerController() || !GRAY_PhoneTone.Valid(data))
			return false;
		m_GRAYTonePhone = phone;
		m_sGRAYTone = data;
		m_iGRAYTonePosition = 0;
		GetGame().GetCallqueue().CallLater(GRAY_PumpTone, 40, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_PumpTone()
	{
		if (m_GRAYTonePhone && m_GRAYTonePhone.GetOwner())
		{
			RplId target = GRAY_SpeakerReceiver.DeviceId(m_GRAYTonePhone.GetOwner());
			int length = m_sGRAYTone.Length();
			for (int i; i < 2 && m_iGRAYTonePosition < length; i++)
			{
				int start = m_iGRAYTonePosition;
				string packet = m_sGRAYTone.Substring(start, GRAY_PhoneTone.CHUNK);
				m_iGRAYTonePosition += GRAY_PhoneTone.CHUNK;
				if (Replication.IsServer())
					RpcAsk_GRAYTone(target, start, length, packet);
				else
					Rpc(RpcAsk_GRAYTone, target, start, length, packet);
			}
			if (m_iGRAYTonePosition < length)
				return;
		}
		m_GRAYTonePhone = null;
		m_sGRAYTone = "";
		GetGame().GetCallqueue().Remove(GRAY_PumpTone);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYTone(RplId id, int offset, int length, string packet)
	{
		if (!Replication.IsServer() || length < GRAY_PhoneTone.CHUNK || length > GRAY_PhoneTone.MAX_BYTES || length % GRAY_PhoneTone.CHUNK || !GRAY_HasCredit() || !GRAY_PhonePicture.Legal(packet))
			return;
		GRAY_V60Component device = GRAY_ResolvePhone(id);
		if (!device || !device.HeldBy(this) || !device.Line() || !device.Line().Powered)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (!offset)
		{
			if (now < m_fGRAYNextTone)
			{
				GRAY_PhoneReply(device.Line(), GRAY_EPhoneReply.NOTICE, 0, 0, "WAIT A MOMENT");
				return;
			}
			m_fGRAYNextTone = now + 2500;
			m_sGRAYSavingTone = "";
			m_GRAYToneTarget = id;
		}
		if (id != m_GRAYToneTarget || offset != m_sGRAYSavingTone.Length() || offset + packet.Length() > length)
			return;
		m_sGRAYSavingTone += packet;
		if (m_sGRAYSavingTone.Length() != length)
			return;
		GRAY_PhoneExchange.Get().SaveTone(device.Line(), this, m_sGRAYSavingTone);
		m_sGRAYSavingTone = "";
		m_GRAYToneTarget = RplId.Invalid();
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_CustomRing(GRAY_PhoneLine line, GRAY_PhoneCall call)
	{
		if (!Replication.IsServer() || !line || !line.Custom || !call)
			return;
		GRAY_PhoneRingJob job = new GRAY_PhoneRingJob();
		job.Line = line;
		job.Call = call;
		job.Token = -call.Id;
		job.Tone = line.Custom;
		if (m_GRAYSentSounds.Contains(line.Custom.Key))
		{
			GRAY_PlayCustom(job);
			return;
		}
		if (m_GRAYRingJobs.Count() >= 4)
			return;
		m_GRAYRingJobs.Insert(job);
		if (m_GRAYRingJobs.Count() == 1)
			GetGame().GetCallqueue().CallLater(GRAY_SendRing, 35, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_PlayCustom(GRAY_PhoneRingJob job)
	{
		string cue = "CUSTOM";
		if (job.Line.Style == GRAY_EPhoneStyle.SOFT)
			cue = "CUSTOM_SOFT";
		GRAY_PhoneCue(job.Token, cue, job.Line.Position(), job.Tone.Key.ToString());
	}

	//------------------------------------------------------------------------------------------------
	protected bool GRAY_RingBlocks(GRAY_PhoneRingJob job)
	{
		if (!job.Line || !job.Call || job.Line.Call != job.Call || job.Line.State != GRAY_EPhoneCall.RINGING || !job.Tone || job.Tone != job.Line.Custom)
			return true;
		// A listener can walk out of range while a custom clip is still arriving.
		if (job.Line.Style >= GRAY_EPhoneStyle.VIBRATE || job.Line.Tone != GRAY_PhoneTone.CUSTOM)
			return true;
		if (!GRAY_PhoneAlerts.InRange(GetControlledEntity(), job.Line.Position(), GRAY_PhoneAlerts.Radius(job.Line.Style)))
			return true;
		int key = job.Tone.Key;
		int count = job.Tone.Data.Length();
		for (int i; i < 3 && job.Offset < count; i++)
		{
			string packet = job.Tone.Data.Substring(job.Offset, GRAY_PhoneTone.CHUNK);
			if (this == GetGame().GetPlayerController())
				RpcDo_GRAYRing(key, job.Offset, count, packet);
			else
				Rpc(RpcDo_GRAYRing, key, job.Offset, count, packet);
			job.Offset += GRAY_PhoneTone.CHUNK;
		}
		if (job.Offset < count)
			return false;
		if (m_GRAYSentSounds.Count() >= 8)
			m_GRAYSentSounds.RemoveOrdered(0);
		m_GRAYSentSounds.Insert(key);
		GRAY_PlayCustom(job);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_SendRing()
	{
		if (!m_GRAYRingJobs.IsEmpty() && GRAY_RingBlocks(m_GRAYRingJobs[0]))
			m_GRAYRingJobs.RemoveOrdered(0);
		if (m_GRAYRingJobs.IsEmpty())
			GetGame().GetCallqueue().Remove(GRAY_SendRing);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYRing(int key, int offset, int length, string data)
	{
		if (this != GetGame().GetPlayerController() || length > GRAY_PhoneTone.MAX_BYTES || !GRAY_PhonePicture.Legal(data))
			return;
		if (!offset)
			m_sGRAYRingData = "";
		if (m_sGRAYRingData.Length() != offset)
			return;
		m_sGRAYRingData += data;
		if (m_sGRAYRingData.Length() == length)
		{
			if (m_GRAYRings.Count() >= 8)
				m_GRAYRings.Remove(m_GRAYRings.GetKey(0));
			m_GRAYRings.Set(key, m_sGRAYRingData);
			m_sGRAYRingData = "";
		}
	}
}

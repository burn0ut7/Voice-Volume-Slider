// The remote character's GetTransmitRadio() is empty on the receiving host.
// Reuse native delivery for a small equipment hint. It cannot start playback.
class GRAY_HardwareMessage : GRAY_RelayMessage
{
	int Model;
	bool Rack;
	BaseTransceiver Source;

	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		pc.GRAY_ForwardHardware(Sender, receiverId, index, freq, Model, Rack, Source);
	}
}

class GRAY_HardwareHint
{
	int Sender;
	BaseTransceiver Dial;
	int KHz;
	int Model;
	bool Rack;
	float Expires;
	int Ticket;
	bool HasPower;
	float PowerExpires;
	float Dbm;
	int TxCover;
}

modded class SCR_VoNComponent
{
	protected BaseTransceiver m_GRAYPublished;
	protected float m_GRAYNextReport;
	protected int m_GRAYReportedKHz;

	override protected event void OnCapture(BaseTransceiver transmitter)
	{
		super.OnCapture(transmitter);
		if (!transmitter || !transmitter.GetRadio() || GRAY_IsSpectator())
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		int freq = transmitter.GetFrequency();
		if (now < m_GRAYNextReport && transmitter == m_GRAYPublished && freq == m_GRAYReportedKHz)
			return;
		m_GRAYNextReport = now + 2000;
		m_GRAYPublished = transmitter;
		m_GRAYReportedKHz = freq;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !pc.GetControlledEntity() || pc.GetControlledEntity().FindComponent(SCR_VoNComponent) != this)
			return;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(transmitter);
		if (endpoint && !endpoint.m_bRack)
			return;
		pc.GRAY_ReportHardware(transmitter);
	}
}

// One short-lived request per actual native delivery. The first answer uses it
// up, then the server repeats the answer only while an endpoint moves fast. Retain
// server-side references so a retune, transfer or respawn invalidates it.
class GRAY_PowerRequest
{
	int Ticket;
	float Expires;
	IEntity SourceBody;
	IEntity Listener;
	SCR_PlayerController Recipient;
	BaseTransceiver Source;
	BaseTransceiver Receiver;
	int Sender;
	int KHz;
	int Model;
	bool Rack;
	// Follow-up state, see GRAY_FollowPower.
	float Until;
	bool Queued;
	vector SourceAt;
	vector ListenerAt;

	// Metres both ends have moved since the last answer.
	float Moved()
	{
		if (!SourceBody || !Listener)
			return 0;
		return vector.Distance(SourceBody.GetOrigin(), SourceAt) + vector.Distance(Listener.GetOrigin(), ListenerAt);
	}
}

modded class SCR_PlayerController
{
	protected int m_GRAYSerial;
	protected ref array<ref GRAY_PowerRequest> m_GRAYPending;
	protected ref GRAY_FieldLink m_GRAYRemoteLink;
	protected ref GRAY_RelayBudget m_GRAYRemoteRate;
	protected float m_GRAYNextHardware;
	protected ref GRAY_RelayBudget m_GRAYHardwareReturns;

	void GRAY_ReportHardware(BaseTransceiver dial)
	{
		BaseRadioComponent radio = dial.GetRadio();
		RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return;
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			if (dial != radio.GetTransceiver(i))
				continue;
			if (Replication.IsServer())
				RpcAsk_GRAYHardware(node.Id(), i, dial.GetFrequency());
			else
				Rpc(RpcAsk_GRAYHardware, node.Id(), i, dial.GetFrequency());
			return;
		}
	}

	protected BaseTransceiver GRAY_OwnedDial(RplId radioId, int index, int freq)
	{
		IEntity body = GetControlledEntity();
		if (!body)
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(radioId));
		if (!node || !node.GetEntity())
			return null;
		BaseRadioComponent radio = BaseRadioComponent.Cast(node.GetEntity().FindComponent(BaseRadioComponent));
		if (!radio || index < 0 || index >= radio.TransceiversCount() || radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return null;
		BaseTransceiver dial = radio.GetTransceiver(index);
		if (!GRAY_StillOwned(dial, body, freq))
			return null;
		return dial;
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void RpcAsk_GRAYHardware(RplId radioId, int index, int freq)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (!Replication.IsServer() || now < m_GRAYNextHardware)
			return;
		m_GRAYNextHardware = now + 250;
		BaseTransceiver dial = GRAY_OwnedDial(radioId, index, freq);
		if (!dial)
			return;
		GRAY_HardwareMessage message = new GRAY_HardwareMessage();
		message.Source = dial;
		message.Model = GRAY_RadioHardware.Resolve(dial);
		message.Rack = GRAY_VehicleEndpoint.From(dial) != null;
		message.Sender = GetPlayerId();
		message.SetEncryptionKey(dial.GetRadio().GetEncryptionKey());
		dial.BeginTransmission(message);
	}

	void GRAY_ForwardHardware(int sender, RplId receiverId, int index, int freq, int model, bool rack, BaseTransceiver source)
	{
		if (!Replication.IsServer())
			return;
		if (!m_GRAYHardwareReturns)
			m_GRAYHardwareReturns = new GRAY_RelayBudget();
		if (!m_GRAYHardwareReturns.Admit(GetGame().GetWorld().GetWorldTime(), 1))
			return;
		if (this == GetGame().GetPlayerController())
		{
			RpcDo_GRAYHardware(sender, receiverId, index, freq, model, rack, 0);
			return;
		}
		BaseTransceiver rx = GRAY_OwnedDial(receiverId, index, freq);
		if (!rx || rx.IsMuted() || !source)
			return;
		if (!m_GRAYPending)
			m_GRAYPending = {};
		if (m_GRAYPending.Count() >= 8)
			m_GRAYPending.RemoveOrdered(0);
		GRAY_PowerRequest req = new GRAY_PowerRequest();
		m_GRAYSerial++;
		req.Ticket = m_GRAYSerial;
		req.Expires = GetGame().GetWorld().GetWorldTime() + 900;
		req.SourceBody = GetGame().GetPlayerManager().GetPlayerControlledEntity(sender);
		req.Listener = GetControlledEntity();
		req.Recipient = SCR_PlayerController.Cast(this);
		req.Source = source;
		req.Receiver = rx;
		req.Sender = sender;
		req.KHz = freq;
		req.Model = model;
		req.Rack = rack;
		m_GRAYPending.Insert(req);
		Rpc(RpcDo_GRAYHardware, sender, receiverId, index, freq, model, rack, req.Ticket);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYHardware(int sender, RplId receiverId, int index, int freq, int model, bool rack, int ticket)
	{
		SCR_PlayerController listener = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!listener || this != listener || listener.GRAY_IsVoiceBlocked(sender))
			return;
		BaseTransceiver dial = GRAY_OwnedDial(receiverId, index, freq);
		if (!dial || dial.IsMuted())
			return;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (!slider || !slider.GRAY_Hardware(sender, dial, freq, model, rack, ticket))
			return;
		if (ticket && !GetGame().GetPlayerManager().GetPlayerControlledEntity(sender))
			Rpc(RpcAsk_GRAYPower, ticket);
	}

	protected bool GRAY_StillOwned(BaseTransceiver dial, IEntity body, int freq)
	{
		if (!body || !dial || !dial.GetRadio() || !dial.GetRadio().IsPowered() || dial.GetFrequency() != freq || GRAY_SpectatorVoice.Active(body))
			return false;
		IEntity owner = dial.GetRadio().GetOwner();
		while (owner && owner != body)
			owner = owner.GetParent();
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		return owner && (!endpoint || (endpoint.m_bRack && endpoint.Allowed(body)));
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void RpcAsk_GRAYPower(int ticket)
	{
		if (!Replication.IsServer() || !m_GRAYPending)
			return;
		for (int i = m_GRAYPending.Count() - 1; i >= 0; i--)
		{
			GRAY_PowerRequest req = m_GRAYPending[i];
			if (req.Ticket != ticket)
				continue;
			m_GRAYPending.RemoveOrdered(i);
			float now = GetGame().GetWorld().GetWorldTime();
			if (!m_GRAYRemoteRate)
				m_GRAYRemoteRate = new GRAY_RelayBudget();
			if (!m_GRAYRemoteRate.Admit(now, 1, false, 4, 4))
				return;
			SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
			if (mode)
				mode.GRAY_QueuePower(req);
			return;
		}
	}

	void GRAY_ResolvePower(GRAY_PowerRequest req)
	{
		if (!Replication.IsServer() || !req || req.Recipient != this)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now >= req.Expires || req.Listener != GetControlledEntity() || req.SourceBody != GetGame().GetPlayerManager().GetPlayerControlledEntity(req.Sender))
			return;
		if (!GRAY_StillOwned(req.Receiver, req.Listener, req.KHz) || !GRAY_StillOwned(req.Source, req.SourceBody, req.KHz) || req.Receiver.IsMuted())
			return;
		string key = req.Receiver.GetRadio().GetEncryptionKey();
		if (key == GRAY_SpectatorVoice.KEY || key != req.Source.GetRadio().GetEncryptionKey())
			return;
		if (!m_GRAYRemoteLink)
			m_GRAYRemoteLink = new GRAY_FieldLink();
		GRAY_FieldLink link = m_GRAYRemoteLink;
		link.TxModel = req.Model;
		link.TxRack = req.Rack;
		link.Dial = req.Receiver;
		link.RxRack = GRAY_VehicleEndpoint.From(req.Receiver) != null;
		link.KHz = req.KHz;
		// Establish the same refraction as a locally measured call.
		GRAY_RadioSky.Update(req.Listener.GetWorld(), req.Listener.GetOrigin());
		link.Measure(req.SourceBody, req.Listener, 0, now);
		if (!link.Ready)
			return;
		Rpc(RpcDo_GRAYPower, req.Ticket, link.RemotePowerDbm(), link.Transmitter.State);
		req.SourceAt = req.SourceBody.GetOrigin();
		req.ListenerAt = req.Listener.GetOrigin();
		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (mode)
			mode.GRAY_FollowPower(req, now);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYPower(int ticket, float dbm, int txCover)
	{
		if (this != GetGame().GetPlayerController() || !GetControlledEntity())
			return;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (slider)
			slider.GRAY_RemotePower(ticket, dbm, txCover);
	}
}

// Limit synchronous terrain work across ALL recipients of a transmission.
// No recurring timer when idle. Drop stale work rather than retaining it.
modded class SCR_BaseGameMode
{
	protected ref array<ref GRAY_PowerRequest> m_GRAYPowerQueue;
	// A sender reports every 2 s while talking. A helicopter covers 140 m in that
	// time, so repeat the estimate between reports once the ends move this far.
	static const float GRAY_FOLLOW_STEP = 10;
	static const int GRAY_FOLLOW_MS = 250;
	static const int GRAY_FOLLOW_LIFE = 2200;
	protected ref array<ref GRAY_PowerRequest> m_aGRAYFollow = {};
	int m_iGRAYFollowed;

	//------------------------------------------------------------------------------------------------
	void GRAY_FollowPower(notnull GRAY_PowerRequest req, float now)
	{
		if (req.Until > 0)
			return;
		req.Until = now + GRAY_FOLLOW_LIFE;
		// A newer report from the same sender replaces the old one.
		for (int i = m_aGRAYFollow.Count() - 1; i >= 0; i--)
		{
			GRAY_PowerRequest old = m_aGRAYFollow[i];
			if (old.Recipient == req.Recipient && old.Sender == req.Sender && old.Receiver == req.Receiver)
				m_aGRAYFollow.Remove(i);
		}
		m_aGRAYFollow.Insert(req);
		if (m_aGRAYFollow.Count() == 1)
			GetGame().GetCallqueue().CallLater(GRAY_CheckFollow, GRAY_FOLLOW_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckFollow()
	{
		if (SCR_BaseGameMode.GRAY_FeatureOwner() != this || !Replication.IsServer())
		{
			m_aGRAYFollow.Clear();
			return;
		}
		float now = GetWorld().GetWorldTime();
		for (int i = m_aGRAYFollow.Count() - 1; i >= 0; i--)
		{
			GRAY_PowerRequest req = m_aGRAYFollow[i];
			if (now >= req.Until || !req.Recipient || !req.SourceBody || !req.Listener)
			{
				m_aGRAYFollow.Remove(i);
				continue;
			}
			// Leave half the queue for first answers. A skipped one is retried.
			if (req.Queued || req.Moved() < GRAY_FOLLOW_STEP || (m_GRAYPowerQueue && m_GRAYPowerQueue.Count() >= 64))
				continue;
			req.Expires = Math.Min(now + 900, req.Until);
			req.Queued = true;
			m_iGRAYFollowed++;
			GRAY_QueuePower(req);
		}
		if (!m_aGRAYFollow.IsEmpty())
			GetGame().GetCallqueue().CallLater(GRAY_CheckFollow, GRAY_FOLLOW_MS, false);
	}


	void GRAY_QueuePower(GRAY_PowerRequest req)
	{
		if (!Replication.IsServer())
			return;
		if (!m_GRAYPowerQueue)
			m_GRAYPowerQueue = {};
		if (m_GRAYPowerQueue.Count() >= 128)
			return;
		m_GRAYPowerQueue.Insert(req);
		if (m_GRAYPowerQueue.Count() == 1)
			GetGame().GetCallqueue().CallLater(GRAY_DrainPower, 0, false);
	}

	protected void GRAY_DrainPower()
	{
		if (SCR_BaseGameMode.GRAY_FeatureOwner() != this || !Replication.IsServer())
		{
			m_GRAYPowerQueue.Clear();
			return;
		}
		for (int i = 0; i < 6 && !m_GRAYPowerQueue.IsEmpty(); i++)
		{
			GRAY_PowerRequest req = m_GRAYPowerQueue[0];
			m_GRAYPowerQueue.RemoveOrdered(0);
			req.Queued = false;
			if (req.Recipient)
				req.Recipient.GRAY_ResolvePower(req);
		}
		if (!m_GRAYPowerQueue.IsEmpty())
			GetGame().GetCallqueue().CallLater(GRAY_DrainPower, 1, false);
	}
}

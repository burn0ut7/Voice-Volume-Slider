// The remote character's GetTransmitRadio() is empty on the receiving host.
// Reuse native delivery for a small equipment hint. It cannot start playback.
class GRAY_HardwareMessage : GRAY_RelayMessage
{
	int Model;
	bool Rack;

	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		pc.GRAY_ForwardHardware(Sender, receiverId, index, freq, Model, Rack);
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

modded class SCR_PlayerController
{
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
		if (!body || GRAY_SpectatorVoice.Active(body))
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(radioId));
		if (!node || !node.GetEntity())
			return null;
		BaseRadioComponent radio = BaseRadioComponent.Cast(node.GetEntity().FindComponent(BaseRadioComponent));
		if (!radio || !radio.IsPowered() || index < 0 || index >= radio.TransceiversCount() || radio.GetEncryptionKey() == GRAY_SpectatorVoice.KEY)
			return null;
		IEntity parent = radio.GetOwner();
		while (parent && parent != body)
			parent = parent.GetParent();
		if (!parent)
			return null;
		BaseTransceiver dial = radio.GetTransceiver(index);
		if (!dial || dial.GetFrequency() != freq)
			return null;
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(dial);
		if (endpoint && (!endpoint.m_bRack || !endpoint.Allowed(body)))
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
		message.Model = GRAY_RadioHardware.Resolve(dial);
		message.Rack = GRAY_VehicleEndpoint.From(dial) != null;
		message.Sender = GetPlayerId();
		message.SetEncryptionKey(dial.GetRadio().GetEncryptionKey());
		dial.BeginTransmission(message);
	}

	void GRAY_ForwardHardware(int sender, RplId receiverId, int index, int freq, int model, bool rack)
	{
		if (!Replication.IsServer())
			return;
		if (!m_GRAYHardwareReturns)
			m_GRAYHardwareReturns = new GRAY_RelayBudget();
		if (!m_GRAYHardwareReturns.Admit(GetGame().GetWorld().GetWorldTime(), 1))
			return;
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYHardware(sender, receiverId, index, freq, model, rack);
		else
			Rpc(RpcDo_GRAYHardware, sender, receiverId, index, freq, model, rack);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYHardware(int sender, RplId receiverId, int index, int freq, int model, bool rack)
	{
		SCR_PlayerController listener = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!listener || this != listener || listener.GRAY_IsVoiceBlocked(sender))
			return;
		BaseTransceiver dial = GRAY_OwnedDial(receiverId, index, freq);
		if (!dial || dial.IsMuted())
			return;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (slider)
			slider.GRAY_Hardware(sender, dial, freq, model, rack);
	}
}

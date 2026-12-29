// This owner-only native receiver is the audio transport. It never appears
// in the radio menu and cannot be used as the operator's transmitter.
// Only the real output dial is visible to the player's HUD, gain and PTT.
[ComponentEditorProps(category: "Voice Slider", description: "Private return for a linked radio site")]
class GRAY_RepeaterReceiverClass : GRAY_SpeakerReceiverClass {}

class GRAY_RepeaterReceiver : GRAY_SpeakerReceiver
{
	static const int STORAGE_SLOT = 2;
	static int Instances;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		Instances++;
	}

	[RplProp(onRplName: "Changed")]
	protected int m_iVersion;
	[RplProp()]
	protected int m_iSender;
	[RplProp()]
	protected int m_iInput;
	[RplProp()]
	protected int m_iOutput;
	[RplProp()]
	protected int m_iIndex;
	[RplProp()]
	protected RplId m_Box = RplId.Invalid();
	[RplProp()]
	protected int m_iModel;
	[RplProp()]
	protected vector m_vOrigin;
	[RplProp()]
	protected float m_fHeight;
	// dBm, dB above cold squelch, dB over the strongest other carrier.
	[RplProp()]
	protected vector m_vReception;
	// Recovered SINAD, impulse fraction, co-channel fraction.
	[RplProp()]
	protected vector m_vAudio;
	protected ref GRAY_RepeatedSignal m_Signal;

	override int Slot() { return STORAGE_SLOT; }

	//------------------------------------------------------------------------------------------------
	override void Release()
	{
		if (!Replication.IsServer())
			return;
		if (Listener)
			Listener.GRAY_RemoveReturn();
		else
			SCR_PlayerController.GRAY_Revoke(BaseRadioComponent.Cast(GetOwner().FindComponent(BaseRadioComponent)));
	}

	//------------------------------------------------------------------------------------------------
	void BindSite(GRAY_Retransmitter site, RplId device, int index, RplId box)
	{
		GRAY_RetransmissionCall call = site.Current();
		GRAY_RetransmissionPort output = site.Output();
		GRAY_FMParts parts = site.Noise();
		vector reception = Vector(call.Signal, call.Margin, site.Lead());
		vector audio = Vector(site.Sinad(), parts.Clicks, parts.Rival);
		int frequency = output.Dial.GetFrequency();
		if (m_iSender == call.Link.Sender && m_iInput == call.Link.KHz && m_iOutput == frequency
			&& m_Item == device && m_Box == box && m_iIndex == index && m_iModel == output.Model && m_iFit == output.Fit
			&& m_vOrigin == output.Origin && m_fHeight == output.Height && m_vReception == reception && m_vAudio == audio)
			return;
		m_iSender = call.Link.Sender;
		m_iInput = call.Link.KHz;
		m_iOutput = frequency;
		m_Item = device;
		m_Box = box;
		m_iIndex = index;
		m_iModel = output.Model;
		m_iFit = output.Fit;
		m_vOrigin = output.Origin;
		m_fHeight = output.Height;
		m_vReception = reception;
		m_vAudio = audio;
		m_iVersion++;
		Changed();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	void Quiet()
	{
		if (!m_iSender)
			return;
		m_iSender = 0;
		m_iVersion++;
		Changed();
		Replication.BumpMe();
	}

	protected void Changed()
	{
		if (m_Signal)
		{
			if (!m_iSender || m_iSender != m_Signal.Sender || m_iInput != m_Signal.InputKHz || m_iOutput != m_Signal.KHz
				|| m_Signal.Fit != m_iFit || m_Signal.Model != m_iModel || m_Signal.Height != m_fHeight
				|| m_Signal.Dial != OutputDial() || m_Signal.Predict(m_Signal.Sampled) != m_vOrigin)
			{
				m_Signal.Close();
				m_Signal = null;
			}
			else
				UpdateSignal();
		}
		if (!Replication.IsServer() && m_iSender && GetGame().GetPlayerController())
			Attach(GetGame().GetPlayerController().GetControlledEntity());
	}

	protected BaseTransceiver OutputDial()
	{
		IEntity item = Resolve(m_Item);
		if (!item)
			return null;
		BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
		if (!radio || !radio.IsPowered() || m_iIndex < 0 || m_iIndex >= radio.TransceiversCount())
			return null;
		return radio.GetTransceiver(m_iIndex);
	}

	protected void UpdateSignal()
	{
		m_Signal.InputDbm = m_vReception[0];
		m_Signal.InputMargin = m_vReception[1];
		m_Signal.InputLead = m_vReception[2];
		m_Signal.Noise = GRAY_RepeatedSignal.Ratio(m_vAudio[0]);
		m_Signal.Clicks = m_vAudio[1];
		m_Signal.Rival = m_vAudio[2];
	}

	//------------------------------------------------------------------------------------------------
	// Revalidate after replication. Never attribute late media to a different
	// occupant, set, key, channel or a speaker that lost the input contest.
	GRAY_RepeatedSignal ResolveCall(SCR_PlayerController pc, int sender, BaseTransceiver transport, int frequency)
	{
		if (sender <= 0 || sender != m_iSender || !pc || pc.GetPlayerId() == sender || !BelongsTo(pc.GetControlledEntity())
			|| !transport || transport.IsMuted() || !transport.GetRadio() || transport.GetRadio().GetOwner() != GetOwner()
			|| !transport.GetRadio().IsPowered() || frequency != m_iInput || transport.GetFrequency() != frequency
			|| m_vAudio[0] < GRAY_RadioHardware.BURIED)
			return null;

		BaseTransceiver target = OutputDial();
		if (!target || target.IsMuted() || !pc.GRAY_HeardOn(target, m_iOutput, m_Box)
			|| target.GetRadio().GetEncryptionKey() != transport.GetRadio().GetEncryptionKey())
			return null;
		float now = GetGame().GetWorld().GetWorldTime();
		if (!m_Signal || m_Signal.Dial != target)
		{
			if (m_Signal)
				m_Signal.Close();
			m_Signal = new GRAY_RepeatedSignal();
			m_Signal.Dial = target;
			m_Signal.Sender = sender;
			m_Signal.InputKHz = m_iInput;
			m_Signal.KHz = m_iOutput;
			m_Signal.Model = m_iModel;
			m_Signal.Fit = m_iFit;
			m_Signal.Rack = true;
			m_Signal.Height = m_fHeight;
			m_Signal.TxCover = GRAY_RadioCover.OUTSIDE;
			m_Signal.Live = true;
			m_Signal.Update(m_vOrigin, vector.Zero, now, 0, false);
			UpdateSignal();
		}
		m_Signal.Expires = now + GRAY_HardwareHint.LIFE;
		return m_Signal;
	}

	override void OnDelete(IEntity owner)
	{
		Instances--;
		if (m_Signal)
			m_Signal.Close();
		super.OnDelete(owner);
	}
}

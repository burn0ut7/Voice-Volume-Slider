modded class SCR_PlayerController
{
	static const ResourceName GRAY_SITE_LISTENER = "{3F33BC0100000011}Prefabs/Radio_RepeaterListener.et";
	// Only while actually transmitting into one or more placed stations.
	protected ref set<GRAY_Retransmitter> m_GRAYUplinks;
	// One private return per player. Do not steal an active return for a
	// second site or replace an existing public loudspeaker or intercom.
	protected GRAY_Retransmitter m_GRAYReturnSite;
	protected BaseRadioComponent m_GRAYTransport;
	protected GRAY_RepeaterReceiver m_GRAYReturn;
	protected RplId m_GRAYOutputId = RplId.Invalid();
	protected RplId m_GRAYOutputBox = RplId.Invalid();
	protected int m_GRAYOutputIndex;
	protected int m_GRAYOutputKHz;
	protected float m_fGRAYNextReturn;
	protected bool m_bGRAYReturnCold;

	// Only an on-site operator copying an actual dial they own can retune a set.
	// Compare the displayed frequency too, so a stale action cannot overwrite
	// another operator's newer tuning.
	void GRAY_CopyRelayChannel(IEntity owner, BaseTransceiver source, int side)
	{
		if (!owner || !source || !source.GetRadio() || !owner.FindComponent(GRAY_Retransmitter))
			return;
		BaseRadioComponent station = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		if (!GRAY_Retransmitter.Compatible(station, source, side))
			return;
		RplId id = GRAY_SpeakerReceiver.DeviceId(owner);
		RplId item = GRAY_SpeakerReceiver.DeviceId(source.GetRadio().GetOwner());
		if (id == RplId.Invalid() || item == RplId.Invalid())
			return;
		for (int i = 0; i < source.GetRadio().TransceiversCount(); i++)
		{
			if (source.GetRadio().GetTransceiver(i) != source)
				continue;
			int before = station.GetTransceiver(side).GetFrequency();
			if (Replication.IsServer())
				RpcAsk_GRAYRelayTune(id, side, before, item, i, source.GetFrequency());
			else
				Rpc(RpcAsk_GRAYRelayTune, id, side, before, item, i, source.GetFrequency());
			return;
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYRelayTune(RplId id, int side, int before, RplId item, int index, int khz)
	{
		if (!Replication.IsServer() || side < 0 || side > 1 || before == khz)
			return;
		IEntity station = GRAY_SpeakerReceiver.Resolve(id);
		if (!station || !station.FindComponent(GRAY_Retransmitter) || !GRAY_RetransmitSwitch.AtControls(GetControlledEntity(), station))
			return;
		BaseRadioComponent radio = BaseRadioComponent.Cast(station.FindComponent(BaseRadioComponent));
		BaseTransceiver source = GRAY_OwnedDial(item, index, khz);
		if (!GRAY_Retransmitter.Compatible(radio, source, side))
			return;
		BaseTransceiver dial = radio.GetTransceiver(side);
		if (dial.GetFrequency() == before)
			dial.SetFrequency(khz);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_StillKeyed(BaseTransceiver dial, IEntity body, int freq, float now)
	{
		return Replication.IsServer() && dial && dial == m_GRAYMonitorTx && freq == m_iGRAYMonitorKHz
			&& now < m_fGRAYMonitorUntil && body == GetControlledEntity() && GRAY_CanTune(dial) && dial.GetFrequency() == freq;
	}

	void GRAY_JoinedSite(GRAY_Retransmitter site)
	{
		if (!m_GRAYUplinks)
			m_GRAYUplinks = new set<GRAY_Retransmitter>();
		m_GRAYUplinks.Insert(site);
	}

	void GRAY_LeftSite(GRAY_Retransmitter site)
	{
		if (m_GRAYUplinks)
			m_GRAYUplinks.RemoveItem(site);
	}

	void GRAY_ReleaseSites()
	{
		if (!m_GRAYUplinks)
			return;
		foreach (GRAY_Retransmitter site : m_GRAYUplinks)
		{
			if (site)
				site.Released(this);
		}
		m_GRAYUplinks.Clear();
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_StartReturn(GRAY_Retransmitter site, RplId device, int index, int freq)
	{
		if (!Replication.IsServer() || !site || !site.Current() || m_GRAYReturnSite || !GetControlledEntity())
			return false;
		m_GRAYReturnSite = site;
		m_GRAYOutputId = device;
		m_GRAYOutputBox = RplId.Invalid();
		SCR_PlayerController controller = this;
		if (device == m_GRAYListenerId && controller.GRAY_SpeakerSource)
			m_GRAYOutputBox = controller.GRAY_SpeakerSource.ItemId;
		m_GRAYOutputIndex = index;
		m_GRAYOutputKHz = freq;
		return GRAY_UpdateReturn(site, GetGame().GetWorld().GetWorldTime());
	}

	protected bool GRAY_OutputValid(GRAY_Retransmitter site)
	{
		GRAY_RetransmissionPort output = site.Output();
		if (!output || !output.Dial || !output.Dial.GetRadio() || output.Dial.GetFrequency() != m_GRAYOutputKHz)
			return false;
		BaseTransceiver rx = GRAY_OwnedDial(m_GRAYOutputId, m_GRAYOutputIndex, m_GRAYOutputKHz, true);
		if (!rx || rx.IsMuted() || rx.GetRadio().GetEncryptionKey() != output.Dial.GetRadio().GetEncryptionKey())
			return false;
		// Only the existing public speaker assignment may admit a bystander.
		// Keep the box identity across proxy reuse, movement and retuning.
		if (m_GRAYOutputId == m_GRAYListenerId)
		{
			SCR_PlayerController controller = this;
			GRAY_RadioSpeaker box = controller.GRAY_SpeakerSource;
			if (!box || box.Kind != GRAY_SpeakerReceiver.PORTABLE || !box.Dial || box.Level <= 0 || box.PanelBusy
				|| box.ItemId != m_GRAYOutputBox || !box.Dial.GetRadio() || !box.Dial.GetRadio().IsPowered()
				|| box.Dial.IsMuted() || box.Dial.GetRadio().GetEncryptionKey() != rx.GetRadio().GetEncryptionKey()
				|| vector.DistanceSq(GRAY_SpeakerReceiver.Ear(GetControlledEntity()), box.Position) >= box.RadiusSq)
				return false;
			rx = box.Dial;
		}
		else if (m_GRAYOutputBox != RplId.Invalid())
			return false;
		if (!GRAY_RadioKit.FMChannel(rx, m_GRAYOutputKHz))
			return false;
		GRAY_HandheldRadioComponent panel = GRAY_HandheldRadioComponent.FromDial(rx);
		return !panel || !panel.ReceptionBlocked();
	}

	// Client media follows the actual F2 receiver. A vanished or reassigned
	// speaker cannot fall back to a personal, centred radio return.
	bool GRAY_HeardOn(BaseTransceiver dial, int khz, RplId box)
	{
		if (box == RplId.Invalid())
			return GRAY_RadioKit.FMChannel(dial, khz) && GRAY_CanTune(dial);
		IEntity body = GetControlledEntity();
		GRAY_SpeakerReceiver proxy = GRAY_SpeakerReceiver.From(dial);
		if (!proxy || proxy.Kind() != GRAY_SpeakerReceiver.PORTABLE || !proxy.BelongsTo(body)
			|| !GRAY_StillOwned(dial, body, khz, true) || GRAY_SpeakerReceiver.DeviceId(proxy.RadioItem()) != box)
			return false;
		float left, right;
		return proxy.Channels(body, left, right) && (left > 0 || right > 0);
	}

	bool GRAY_UpdateReturn(GRAY_Retransmitter site, float now)
	{
		if (!Replication.IsServer() || !site || site != m_GRAYReturnSite)
			return false;
		GRAY_RetransmissionCall call = site.Current();
		if (!call || call.Owner == this || !GRAY_OutputValid(site))
		{
			GRAY_EndReturn(site);
			return false;
		}
		IEntity body = GetControlledEntity();
		SCR_PlayerController controller = this;
		if (!m_GRAYTransport)
		{
			GRAY_SpeakerReceiver receiver;
			if (!controller.GRAY_CreateListener(body, m_GRAYTransport, receiver, m_fGRAYNextReturn, null, false, null, GRAY_SITE_LISTENER))
			{
				GRAY_EndReturn(site);
				return false;
			}
			m_GRAYReturn = GRAY_RepeaterReceiver.Cast(receiver);
		}
		if (!m_GRAYReturn || !m_GRAYReturn.BelongsTo(body) || !m_GRAYReturn.Seated(body, true))
		{
			if (m_GRAYReturn && !m_GRAYTransport.IsPowered() && now < m_fGRAYNextReturn)
				return true;
			GRAY_RemoveReturn();
			return false;
		}
		if (m_bGRAYReturnCold)
		{
			GetGame().GetCallqueue().Remove(GRAY_RemoveReturn);
			m_bGRAYReturnCold = false;
		}
		if (m_fGRAYNextReturn > 0)
		{
			m_fGRAYNextReturn = 0;
			m_GRAYReturn.EndInsert();
		}
		m_GRAYReturn.BindSite(site, m_GRAYOutputId, m_GRAYOutputIndex, m_GRAYOutputBox);
		BaseTransceiver channel = m_GRAYTransport.GetTransceiver(0);
		if (!channel || !controller.GRAY_TuneListener(channel, call.Source.GetRadio().GetEncryptionKey(), call.Link.KHz))
		{
			GRAY_RemoveReturn();
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_EndReturn(GRAY_Retransmitter site)
	{
		if (!Replication.IsServer() || site != m_GRAYReturnSite)
			return;
		m_GRAYReturnSite = null;
		m_GRAYOutputId = RplId.Invalid();
		if (m_GRAYReturn)
			m_GRAYReturn.Quiet();
		if (!m_GRAYTransport)
			return;
		m_GRAYTransport.SetPower(false);
		// A reply or quick re-key can reuse the cold slot. The native radio
		// has no power during this time. No periodic task survives release.
		if (!m_bGRAYReturnCold)
		{
			m_bGRAYReturnCold = true;
			GetGame().GetCallqueue().CallLater(GRAY_RemoveReturn, GRAY_HardwareHint.LIFE, false);
		}
	}

	void GRAY_RemoveReturn()
	{
		if (!Replication.IsServer())
			return;
		m_GRAYReturnSite = null;
		m_GRAYOutputId = RplId.Invalid();
		if (m_bGRAYReturnCold && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(GRAY_RemoveReturn);
		m_bGRAYReturnCold = false;
		if (m_GRAYReturn)
		{
			m_GRAYReturn.Quiet();
			m_GRAYReturn.EndInsert();
		}
		if (m_GRAYTransport)
			GRAY_Revoke(m_GRAYTransport);
		m_GRAYReturn = null;
		m_GRAYTransport = null;
	}

	//------------------------------------------------------------------------------------------------
	// Only an existing server-approved route may carry this sender's
	// bounded effects. Never manufacture a second effect or a hardware RPC.
	bool GRAY_PrivateReturn(BaseRadioComponent radio)
	{
		return m_GRAYTransport && m_GRAYTransport == radio;
	}

	bool GRAY_ReturnsSender(int sender, BaseTransceiver dial, int freq)
	{
		if (!m_GRAYReturnSite || !m_GRAYReturn || !m_GRAYTransport || !m_GRAYTransport.IsPowered()
			|| m_GRAYTransport.GetTransceiver(0) != dial)
			return false;
		GRAY_RetransmissionCall call = m_GRAYReturnSite.Current();
		return call && call.Link.Sender == sender && call.Link.KHz == freq
			&& call.Valid(GetGame().GetWorld().GetWorldTime()) && GRAY_OutputValid(m_GRAYReturnSite);
	}

	void GRAY_ResetRetransmission()
	{
		if (m_GRAYUplinks)
			GRAY_ReleaseSites();
		if (m_GRAYReturnSite || m_GRAYTransport)
			GRAY_RemoveReturn();
	}
}

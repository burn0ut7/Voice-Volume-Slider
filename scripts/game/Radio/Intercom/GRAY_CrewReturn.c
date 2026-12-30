//! Native voice delivery needs an inventory slot to identify its listener.
//! The panels themselves stay outside inventory. Share the existing private
//! speaker insertion and controller-only replication path for the wired line
//! and each monitored rack dial. No duplicate radio gets a transmit entry.
class GRAY_RackReturnSlot : SCR_EquipmentStorageSlot
{
}

class GRAY_CrewReturn
{
	BaseRadioComponent Device;
	int Path;
	BaseRadioComponent Receiver;
	GRAY_SpeakerReceiver Bridge;
	float Retry;
}

modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	protected void GRAY_UpdateReturns(IEntity body)
	{
		GRAY_ReturnDial(body, 0, m_GRAYHeadset, 0);
		GRAY_ReturnDial(body, 1, m_GRAYRack, 0);
		GRAY_ReturnDial(body, 2, m_GRAYRack, 1);
		GRAY_ReturnDial(body, 3, m_GRAYAuxRack, 0);
		GRAY_ReturnDial(body, 4, m_GRAYAuxRack, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_ReturnDial(IEntity body, int path, BaseRadioComponent device, int index)
	{
		GRAY_CrewReturn feed = m_aGRAYReturns[path];
		BaseTransceiver dial;
		if (device && index < device.TransceiversCount())
			dial = device.GetTransceiver(index);
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(dial);
		if (!terminal || !terminal.Connected(index))
		{
			if (feed)
				GRAY_EndReturn(path);
			return;
		}

		if (feed && feed.Device != device)
		{
			GRAY_EndReturn(path);
			feed = null;
		}
		if (!device.IsPowered() || !terminal.Master(index) || dial.IsMuted())
		{
			if (feed && feed.Receiver && feed.Receiver.IsPowered())
				feed.Receiver.SetPower(false);
			return;
		}

		if (!feed)
		{
			feed = new GRAY_CrewReturn();
			feed.Device = device;
			feed.Path = path;
			m_aGRAYReturns[path] = feed;
		}
		if (!feed.Receiver && path < m_aGRAYReturnIds.Count() && m_aGRAYReturnIds[path].IsValid())
		{
			m_aGRAYReturnIds[path] = RplId.Invalid();
			Replication.BumpMe();
		}
		if (!feed.Receiver && !GRAY_CreateListener(body, feed.Receiver, feed.Bridge, feed.Retry, feed))
			return;
		if (m_aGRAYReturnIds.IsEmpty())
		{
			for (int i = 0; i < 5; i++)
				m_aGRAYReturnIds.Insert(RplId.Invalid());
		}
		bool starting = !m_aGRAYReturnIds[path].IsValid();
		if (!feed.Bridge || !feed.Bridge.Seated(body, starting) || feed.Bridge.RadioItem() != device.GetOwner())
		{
			float now = body.GetWorld().GetWorldTime();
			if (starting && !feed.Receiver.IsPowered() && now < feed.Retry)
				return;
			GRAY_VoiceLog.Warn("intercom.owner", "Private receiver lost its equipment slot or station.", GetPlayerId());
			GRAY_EndReturn(path);
			feed.Retry = now + 3000;
			m_aGRAYReturns[path] = feed;
			return;
		}
		if (starting)
		{
			feed.Bridge.EndInsert();
			RplId id = GRAY_SpeakerReceiver.DeviceId(feed.Receiver.GetOwner());
			if (!id.IsValid())
			{
				GRAY_EndReturn(path);
				return;
			}
			m_aGRAYReturnIds[path] = id;
			feed.Retry = 0;
			Replication.BumpMe();
		}
		GRAY_TuneListener(feed.Receiver.GetTransceiver(0), device.GetEncryptionKey(), terminal.ListenLine(dial.GetFrequency()));
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_EndReturn(int path)
	{
		GRAY_CrewReturn feed = m_aGRAYReturns[path];
		if (feed)
		{
			if (feed.Bridge)
				feed.Bridge.EndInsert();
			GRAY_Revoke(feed.Receiver);
			m_aGRAYReturns[path] = null;
		}
		if (path < m_aGRAYReturnIds.Count() && m_aGRAYReturnIds[path].IsValid())
		{
			m_aGRAYReturnIds[path] = RplId.Invalid();
			Replication.BumpMe();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StopReturns()
	{
		for (int i = 0; i < 5; i++)
			GRAY_EndReturn(i);
		if (!m_aGRAYReturnIds.IsEmpty())
		{
			m_aGRAYReturnIds.Clear();
			Replication.BumpMe();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Personal mute is local. Mirror it before the native receive callback,
	//! which can run after audio starts. Recheck the real terminal on delivery.
	void GRAY_SyncWire(IEntity body)
	{
		if (Replication.IsServer() || m_aGRAYReturnIds.IsEmpty() || this != GetGame().GetPlayerController() || body != GetControlledEntity())
			return;
		foreach (RplId id : m_aGRAYReturnIds)
		{
			if (!id.IsValid())
				continue;
			IEntity item = GRAY_SpeakerReceiver.Resolve(id);
			if (!item)
				continue;
			GRAY_SpeakerReceiver bridge = GRAY_SpeakerReceiver.Cast(item.FindComponent(GRAY_SpeakerReceiver));
			if (!bridge || bridge.Kind() != GRAY_SpeakerReceiver.HEADSET || !bridge.BelongsTo(body))
				continue;
			if (item.GetParent() != body)
				bridge.Attach(body);
			BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
			if (!radio || !radio.IsPowered())
				continue;
			BaseTransceiver dial = radio.GetTransceiver(0);
			bool muted = !bridge.Headset(body, dial.GetFrequency());
			if (dial.IsMuted() != muted)
				dial.SetMuteState(muted);
		}
	}
}

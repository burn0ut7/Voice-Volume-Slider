//! Local, short-lived authorization for the exact receiver and talk group.
//! No route can create speech. Native VoN must deliver a packet as well.
class GRAY_MeshGrant
{
	int Sender, Frequency, Hops;
	RplId Device;
	int Index;
	float Margin, Expires, Quality;
	BaseTransceiver Dial;
	IEntity Body;
	string Key;

	//------------------------------------------------------------------------------------------------
	bool Matches(int id, BaseTransceiver dial, int freq, float now)
	{
		return id == Sender && dial && Dial == dial && freq == Frequency && now < Expires && Hops > 0
			&& dial.GetFrequency() == freq && !dial.IsMuted() && dial.GetRadio() && dial.GetRadio().IsPowered()
			&& dial.GetRadio().GetEncryptionKey() == Key && Body && Body == SCR_PlayerController.GetLocalControlledEntity();
	}
}

class GRAY_MeshReceiver
{
	//------------------------------------------------------------------------------------------------
	static GRAY_MPU5Component Device(BaseTransceiver dial)
	{
		return GRAY_MPU5Component.Cast(GRAY_HandheldRadioComponent.FromDial(dial));
	}

	//------------------------------------------------------------------------------------------------
	// Return proxies are not extra relays. A watch uses the watched set
	// and a public speaker uses the actual item, never the bystander's body.
	static GRAY_MPU5Component Physical(BaseTransceiver dial)
	{
		GRAY_SpeakerReceiver speaker = GRAY_SpeakerReceiver.From(dial);
		if (!speaker)
			return Device(dial);
		GRAY_MonitorReceiver monitor = GRAY_MonitorReceiver.Cast(speaker);
		if (monitor)
			return Device(monitor.MeshSource());
		IEntity item = speaker.RadioItem();
		if (!item)
			return null;
		return GRAY_MPU5Component.Cast(item.FindComponent(GRAY_MPU5Component));
	}

	//------------------------------------------------------------------------------------------------
	static bool Routed(BaseTransceiver dial, int freq)
	{
		if (freq < GRAY_MPU5Plan.MIN_KHZ)
			return false;
		// An MPU5 on an unused step between groups must stay silent.
		// Other devices in the same band keep their own receiver model.
		return Device(dial) || (GRAY_MPU5Plan.Address(freq) && GRAY_SpeakerReceiver.From(dial));
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_MeshGrant Find(int id, BaseTransceiver dial, int freq, float now, out bool monitor = false)
	{
		monitor = false;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			return pc.GRAY_MeshFor(id, dial, freq, now, monitor);
		return null;
	}
}

modded class SCR_PlayerController
{
	protected ref array<ref GRAY_MeshGrant> m_GRAYRoutes;

	//------------------------------------------------------------------------------------------------
	GRAY_MeshGrant GRAY_MeshFor(int id, BaseTransceiver dial, int freq, float now, out bool monitor = false)
	{
		monitor = false;
		if (m_GRAYRoutes)
		{
			foreach (GRAY_MeshGrant grant : m_GRAYRoutes)
			{
				if (!grant.Matches(id, dial, freq, now))
					continue;
				if (m_GRAYRoutes.Count() > 1 && GRAY_MonitoredMesh(grant, now))
				{
					monitor = true;
					return null;
				}
				return grant;
			}
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// The selected group interrupts the second group on that particular
	// MPU5. Two separate radios stay independent. Prefer the first PTT
	// when the player has selected some other set in the stock menu.
	protected bool GRAY_MonitoredMesh(GRAY_MeshGrant current, float now)
	{
		foreach (GRAY_MeshGrant other : m_GRAYRoutes)
		{
			if (other.Device != current.Device || other.Index == current.Index
				|| !other.Matches(other.Sender, other.Dial, other.Frequency, now))
				continue;
			if (!GRAY_MeshReceiver.Device(current.Dial))
				return false;
			SCR_VONController controller = SCR_VONController.Cast(FindComponent(SCR_VONController));
			if (controller)
			{
				SCR_VONEntryRadio active = SCR_VONEntryRadio.Cast(controller.GetActiveEntry());
				if (active && active.GetTransceiver() == other.Dial)
					return true;
				if (active && active.GetTransceiver() == current.Dial)
					return false;
			}
			return current.Index != 0;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_SendRoute(int id, int freq, GRAY_MeshLeg leg, bool open)
	{
		int hops;
		if (open)
			hops = leg.Hops;
		if (GRAY_RadioWindow.Active && GRAY_RadioWindow.Active.Mesh)
		{
			if (open)
				GRAY_RadioWindow.Active.Mesh.Grants++;
			else
				GRAY_RadioWindow.Active.Mesh.Revokes++;
		}
		ChimeraWorld world = GetGame().GetWorld();
		WorldTimestamp stamp = world.GetServerTimestamp();
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYRoute(id, leg.Device, leg.Index, freq, hops, leg.QuarterDb, stamp);
		else
			Rpc(RpcDo_GRAYRoute, id, leg.Device, leg.Index, freq, hops, leg.QuarterDb, stamp);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYRoute(int id, RplId device, int index, int freq, int hops, int quarterDb, WorldTimestamp stamp)
	{
		if (this != GetGame().GetPlayerController())
			return;
		ChimeraWorld world = GetGame().GetWorld();
		float now = world.GetWorldTime();
		SCR_PlayerController listener = this;
		BaseTransceiver dial = listener.GRAY_MeshDial(device, index, freq);
		if (!m_GRAYRoutes)
			m_GRAYRoutes = {};
		GRAY_MeshGrant grant;
		for (int i = m_GRAYRoutes.Count() - 1; i >= 0; i--)
		{
			GRAY_MeshGrant old = m_GRAYRoutes[i];
			if (!old.Dial || old.Expires <= now || old.Body != GetControlledEntity() || old.Dial.GetFrequency() != old.Frequency)
			{
				old.Expires = 0;
				m_GRAYRoutes.Remove(i);
			}
			else if (old.Sender == id && old.Device == device && old.Index == index && old.Frequency == freq)
				grant = old;
		}
		float lifetime = GRAY_HardwareHint.LIFE - Math.Max(0, world.GetServerTimestamp().DiffMilliseconds(stamp));
		if (!hops || lifetime <= 0 || !dial || dial.IsMuted() || listener.GRAY_IsVoiceBlocked(id) || !GRAY_MeshReceiver.Routed(dial, freq))
		{
			if (grant)
			{
				grant.Expires = 0;
				m_GRAYRoutes.RemoveItem(grant);
			}
			return;
		}
		if (!grant)
		{
			grant = new GRAY_MeshGrant();
			m_GRAYRoutes.Insert(grant);
		}
		grant.Body = GetControlledEntity();
		grant.Device = device;
		grant.Index = index;
		grant.Sender = id;
		grant.Dial = dial;
		grant.Frequency = freq;
		grant.Key = dial.GetRadio().GetEncryptionKey();
		grant.Expires = now + lifetime;
		grant.Hops = hops;
		grant.Margin = quarterDb * 0.25;
		grant.Quality = GRAY_MeshPath.Clarity(grant.Margin);
	}
}

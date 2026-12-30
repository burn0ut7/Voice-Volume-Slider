// One physical transmitter per rack. Only its authorized endpoints join the
// station list. Reuse the validated hardware report, release and station
// check. Extra handsets require an explicit opt-out from exclusive use.
class GRAY_RackPTT
{
	protected ref array<SCR_PlayerController> m_Users = {};
	protected float m_NextExpiry;
	protected int m_iSlot;

	void GRAY_RackPTT(int slot = 0)
	{
		m_iSlot = slot;
	}

	//------------------------------------------------------------------------------------------------
	void Connect(SCR_PlayerController owner)
	{
		if (!m_Users.Contains(owner))
			m_Users.Insert(owner);
		Refresh(GetGame().GetWorld().GetWorldTime());
	}

	//------------------------------------------------------------------------------------------------
	void Disconnect(SCR_PlayerController owner)
	{
		m_Users.RemoveItem(owner);
		owner.GRAY_RackBusy(false, m_iSlot);
		Refresh(GetGame().GetWorld().GetWorldTime());
	}

	//------------------------------------------------------------------------------------------------
	void Expire(float now)
	{
		if (m_NextExpiry > 0 && now >= m_NextExpiry)
			Refresh(now);
	}

	//------------------------------------------------------------------------------------------------
	bool Keyed(float now)
	{
		Expire(now);
		return now < m_NextExpiry;
	}

	//------------------------------------------------------------------------------------------------
	//! The listed crew already own their terminals. A plug changes the physical
	//! jack, so another operator's plug or lifted receiver takes precedence.
	protected bool Headset(SCR_PlayerController crew)
	{
		SCR_VoNComponent voice = GRAY_AudioLead.Wearer(crew.GetControlledEntity());
		return voice && voice.GRAY_PluggedInto(crew.GRAY_RackAt(m_iSlot));
	}

	//------------------------------------------------------------------------------------------------
	bool OtherHeadset(SCR_PlayerController user)
	{
		foreach (SCR_PlayerController crew : m_Users)
		{
			if (crew && crew != user && crew.GRAY_SeatedAtRack() && Headset(crew))
				return true;
		}
		return false;
	}

	bool CanPlug(SCR_PlayerController user, bool handset = false)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		foreach (SCR_PlayerController crew : m_Users)
		{
			if (!crew || crew == user)
				continue;
			// A seat has its own drop. Only the field desk and exterior
			// sockets compete for the same physical connection.
			if (crew.GRAY_SeatedAtRack())
				continue;
			if (Headset(crew))
				return false;
			if (!handset && (crew.GRAY_RackUntil(this, m_iSlot) > now || crew.GRAY_OnRackCable(crew.GetControlledEntity())))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The optional multi-operator mode applies only to handset users
	// on the primary set. Headsets and other sets retain arbitration.
	protected bool SharedPhone(SCR_PlayerController pc)
	{
		return !m_iSlot && pc && pc.GRAY_SharedRackPhone();
	}

	bool AllowsKey(SCR_PlayerController pc, float now)
	{
		if (!Keyed(now) || pc.GRAY_RackUntil(this, m_iSlot) > now)
			return true;
		if (!SharedPhone(pc))
			return false;
		foreach (SCR_PlayerController other : m_Users)
		{
			if (other && other.GRAY_RackUntil(this, m_iSlot) > now && !SharedPhone(other))
				return false;
		}
		return true;
	}

	void Refresh(float now)
	{
		m_NextExpiry = 0;
		SCR_PlayerController first;
		bool multiple;
		bool shared = true;
		for (int i = m_Users.Count() - 1; i >= 0; i--)
		{
			SCR_PlayerController crew = m_Users[i];
			if (!crew)
			{
				m_Users.Remove(i);
				continue;
			}
			float until = crew.GRAY_RackUntil(this, m_iSlot);
			if (until <= now)
				continue;
			if (!SharedPhone(crew))
				shared = false;
			if (first)
				multiple = true;
			first = crew;
			if (!m_NextExpiry || until < m_NextExpiry)
				m_NextExpiry = until;
		}
		// Follow the existing transmitter claim. At rest one terminal displays the
		// cradle, with an exterior operator taking the phone off its hook.
		SCR_PlayerController patched;
		foreach (SCR_PlayerController listener : m_Users)
		{
			if (Headset(listener))
			{
				patched = listener;
				break;
			}
		}
		SCR_PlayerController phone;
		foreach (SCR_PlayerController operatorPC : m_Users)
		{
			if (operatorPC && operatorPC.GRAY_HasRackHandset())
			{
				phone = operatorPC;
				break;
			}
		}
		SCR_PlayerController presenter = phone;
		if (!presenter)
			presenter = patched;
		if (!presenter)
			presenter = first;
		if (!presenter && !m_Users.IsEmpty())
		{
			presenter = m_Users[0];
			for (int j = m_Users.Count() - 1; j >= 0; j--)
			{
				SCR_PlayerController candidate = m_Users[j];
				if (candidate.GetControlledEntity() && candidate.GRAY_OnRackCable(candidate.GetControlledEntity()))
				{
					presenter = candidate;
					break;
				}
			}
		}

		// Local key-up is immediate. Do not reflect our own delayed key back.
		foreach (SCR_PlayerController other : m_Users)
		{
			other.GRAY_RackBusy((multiple || (first && other != first)) && !(shared && SharedPhone(other)), m_iSlot);
			BaseRadioComponent device = other.GRAY_RackAt(m_iSlot);
			if (!device)
				continue;
			GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(device.GetTransceiver(0));
			if (!endpoint)
				continue;
			int pose = GRAY_EHandsetPose.HIDDEN;
			if (other.GRAY_HasRackHandset() && !m_iSlot)
			{
				pose = GRAY_EHandsetPose.HELD;
				if (other.GRAY_PhoneAtStation())
					pose = GRAY_EHandsetPose.STATION;
			}
			else if (other == patched && other == presenter)
				pose = GRAY_EHandsetPose.HEADSET;
			else if (other == presenter)
			{
				pose = GRAY_EHandsetPose.HOOK;
				if (!other.GRAY_SeatedAtRack() && !m_iSlot && !endpoint.Outlet().IsEmpty())
					pose = GRAY_EHandsetPose.HELD;
			}
			if (pose == GRAY_EHandsetPose.HOOK && endpoint.RackUnit() && !GRAY_HullPhone.RackFitted(endpoint.RackUnit().VehicleOwner()))
				pose = GRAY_EHandsetPose.HIDDEN;
			endpoint.PresentHandset(pose);
		}
	}

	// All crew terminals on one physical set share its transmitter, even
	// in full duplex. The server serializes the first validated key reports.
	// Existing ownership and expiry are enough. No second lease or timer.
	static bool CanKey(SCR_PlayerController pc, BaseTransceiver dial, float now)
	{
		SCR_VoNComponent voice = GRAY_AudioLead.Wearer(pc.GetControlledEntity());
		if (voice && voice.GRAY_ButtonMissing(dial))
			return false;
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(dial);
		if (!terminal)
			return true;
		GRAY_RackUnit unit = terminal.RackUnit();
		if (!terminal.m_bRack || terminal.Crew() != pc || !unit || !unit.RackPTT || !terminal.Routes(dial, true) || !terminal.Controls(unit))
			return false;
		return unit.RackPTT.AllowsKey(pc, now);
	}

	// The report and release hooks precede the vehicle controller extension.
	// Resolve the final controller type here for both callbacks.
	static void Changed(SCR_PlayerController pc, BaseTransceiver tx)
	{
		if (pc && tx)
			pc.GRAY_RackSignal(tx);
	}
}

// One physical transmitter per rack. Only its authorized endpoints join the
// station list. Reuse the validated hardware report, release and station
// check. No player search, new client request, timer or voice payload.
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
	void Refresh(float now)
	{
		m_NextExpiry = 0;
		SCR_PlayerController first;
		bool multiple;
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
			if (first)
				multiple = true;
			first = crew;
			if (!m_NextExpiry || until < m_NextExpiry)
				m_NextExpiry = until;
		}
		// Local key-up is immediate. Do not reflect our own delayed key back.
		foreach (SCR_PlayerController other : m_Users)
			other.GRAY_RackBusy(multiple || (first && other != first), m_iSlot);
	}

	// The report and release hooks precede the vehicle controller extension.
	// Resolve the final controller type here for both callbacks.
	static void Changed(SCR_PlayerController pc, BaseTransceiver tx)
	{
		if (pc && tx)
			pc.GRAY_RackSignal(tx);
	}
}

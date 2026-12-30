modded class SCR_VONEntryRadio
{
	bool GRAY_IsHighlighted()
	{
		return m_bIsSelected;
	}
}

modded class SCR_VONController
{
	BaseTransceiver GRAY_TargetTransceiver(out bool highlighted = false)
	{
		highlighted = false;
		foreach (SCR_VONEntry item : m_aEntries)
		{
			SCR_VONEntryRadio entry = SCR_VONEntryRadio.Cast(item);
			if (entry && entry.GRAY_IsHighlighted() && entry.GetTransceiver())
			{
				highlighted = true;
				return entry.GetTransceiver();
			}
		}

		SCR_VONEntryRadio active = SCR_VONEntryRadio.Cast(GetActiveEntry());
		if (active && active.GetTransceiver())
			return active.GetTransceiver();

		return null;
	}
}

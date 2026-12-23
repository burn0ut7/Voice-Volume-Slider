modded class SCR_VONEntryRadio
{
	bool GRAY_IsHighlighted()
	{
		return m_bIsSelected;
	}
}

modded class SCR_VONController
{
	int GRAY_TargetFrequency()
	{
		foreach (SCR_VONEntry item : m_aEntries)
		{
			SCR_VONEntryRadio entry = SCR_VONEntryRadio.Cast(item);
			if (entry && entry.GRAY_IsHighlighted() && entry.GetTransceiver())
				return entry.GetTransceiver().GetFrequency();
		}

		SCR_VONEntryRadio active = SCR_VONEntryRadio.Cast(GetActiveEntry());
		if (active && active.GetTransceiver())
			return active.GetTransceiver().GetFrequency();

		return 0;
	}
}

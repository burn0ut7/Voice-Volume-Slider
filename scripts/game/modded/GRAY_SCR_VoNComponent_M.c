// The character prefab owns its available voice profiles. Only the index travels.
modded class SCR_VoNComponent
{
	[Attribute(defvalue: "", uiwidget: UIWidgets.Object)]
	protected ref array<ref GRAY_Voice> m_aVoices;

	[RplProp()]
	protected int m_iVoiceIndex = 2; // 40 m in Character_Base

	int GetVoiceIndexBounds()
	{
		if (!m_aVoices)
			return -1;

		return m_aVoices.Count() - 1;
	}

	int GetVoiceIndex()
	{
		return Math.Min(m_iVoiceIndex, GetVoiceIndexBounds());
	}

	GRAY_Voice GetVoice()
	{
		int index = GetVoiceIndex();
		if (index < 0)
			return null;

		return m_aVoices[index];
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RPC_SetVoiceIndex(int index)
	{
		if (index < 0 || index > GetVoiceIndexBounds() || !m_aVoices[index])
			return;

		m_iVoiceIndex = index;
		Replication.BumpMe();
	}

	void ChangeVoiceIndex(int change)
	{
		if (!GetVoice())
			return;

		int index = Math.Clamp(GetVoiceIndex() + change, 0, GetVoiceIndexBounds());
		if (index == GetVoiceIndex() || !m_aVoices[index])
			return;

		m_iVoiceIndex = index;
		Rpc(RPC_SetVoiceIndex, index);
		ShowDirectLevel();
	}

	void ShowDirectLevel()
	{
		int index = GetVoiceIndex();
		if (!GetVoice())
			return;
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if (!display)
			return;

		string spoken;
		PlayerController pc = GetGame().GetPlayerController();
		if (pc && pc.GetControlledEntity())
		{
			GRAY_BabelComponent babel = GRAY_BabelComponent.Cast(pc.GetControlledEntity().FindComponent(GRAY_BabelComponent));
			if (babel)
				spoken = babel.GRAY_Spoken();
		}
		string label = m_aVoices[index].GetDistance().ToString() + " m";
		display.ShowLevel(m_aVoices[index].GetMode(), index + 1, m_aVoices.Count(), label, GRAY_EarRouting.CENTER, false, spoken);
	}

	float GRAY_Gain(vector listener, vector source)
	{
		if (GRAY_IsSpectator() || GRAY_OnIntercom())
			return 0;

		GRAY_Voice profile = GetVoice();
		if (!profile || profile.GetDistance() <= 0)
			return 0;

		return GRAY_DistanceGain(vector.Distance(listener, source), profile.GetDistance(), profile.GetSoundFalloffPower(), profile.GetVolumeMultiplier());
	}

	static float GRAY_DistanceGain(float distance, float radius, float exponent, float volume)
	{
		if (radius <= 0 || distance >= radius || volume <= 0)
			return 0;

		// Keep speech clear close to the source, then fade to hard silence.
		float near = Math.Min(3.0, radius * 0.60);
		float t = Math.Clamp((distance - near) / (radius - near), 0, 1);
		return Math.Clamp(Math.Pow(1 - t, Math.Max(exponent, 0.01)) * volume, 0, 1.25);
	}
}

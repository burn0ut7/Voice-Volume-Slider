// The character prefab owns its available voice profiles. Only the index travels.
modded class SCR_VoNComponent
{
	[Attribute(defvalue: "", uiwidget: UIWidgets.Object)]
	protected ref array<ref GRAY_Voice> m_aVoices;

	[RplProp()]
	protected int m_iVoiceIndex = 2; // 50 m in Character_Base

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
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if (!display)
			return;

		string label = m_aVoices[index].GetDistance().ToString() + " m";
		if (m_aVoices[index].GetDistance() <= 0)
			label = "Direct off";

		display.ShowLevel(label, index, GetVoiceIndexBounds());
	}

	float GRAY_Gain(vector listener, vector source)
	{
		GRAY_Voice profile = GetVoice();
		if (!profile || profile.GetDistance() <= 0)
			return 0;

		float t = vector.Distance(listener, source) / profile.GetDistance();
		if (t >= 1)
			return 0;

		return Math.Clamp(Math.Pow(1 - t, profile.GetSoundFalloffPower()) * profile.GetVolumeMultiplier(), 0, 1);
	}
}

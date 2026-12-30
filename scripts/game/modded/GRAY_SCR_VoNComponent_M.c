// The character prefab owns its available voice profiles. Only the index travels.
modded class SCR_VoNComponent
{
	[Attribute(defvalue: "", uiwidget: UIWidgets.Object)]
	protected ref array<ref GRAY_Voice> m_aVoices;

	[RplProp()]
	protected int m_iVoiceIndex = 3; // 40 m in Character_Base

	int GetVoiceIndexBounds()
	{
		if (!m_aVoices)
			return -1;

		return m_aVoices.Count() - 1;
	}

	int GetVoiceIndex()
	{
		if (!GRAY_Features.Enabled(GRAY_Features.SPEAKING_LEVELS))
			return Math.Min(3, GetVoiceIndexBounds());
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
		if (!GRAY_Features.Enabled(GRAY_Features.SPEAKING_LEVELS))
			return;
		if (index < 0 || index > GetVoiceIndexBounds() || !m_aVoices[index])
			return;

		m_iVoiceIndex = index;
		Replication.BumpMe();
	}

	void ChangeVoiceIndex(int change)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.SPEAKING_LEVELS))
			return;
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
		if (!GRAY_Features.Enabled(GRAY_Features.SPEAKING_LEVELS))
		{
			if (!spoken.IsEmpty())
				display.ShowLevel("LANGUAGE", 0, 0, "", GRAY_EarRouting.CENTER, false, spoken);
			return;
		}
		display.ShowLevel(m_aVoices[index].GetMode(), index, GetVoiceIndexBounds(), label, GRAY_EarRouting.CENTER, false, spoken);
	}

	float GRAY_Gain(vector listener, vector source)
	{
		// VoN carries nearby speech alongside radio, including a crew headset.
		// Only spectator bodies are forbidden from using the direct path.
		if (GRAY_IsSpectator())
			return 0;

		GRAY_Voice profile = GetVoice();
		if (m_bASIPWhisper && profile && m_aVoices && m_aVoices.Count() && m_aVoices[0]
			&& profile.GetDistance() > m_aVoices[0].GetDistance() && profile.GetVolumeMultiplier() > 0
			&& GRAY_Features.Enabled(GRAY_Features.SPEAKING_LEVELS))
			profile = m_aVoices[0];
		if (!profile || profile.GetDistance() <= 0)
			return 0;

		// The prefab's native shader stays flat. Never release the gain marker
		// for ordinary off-mode speech, or it would be silent at every range.
		if (profile.GetVolumeMultiplier() <= 0)
			return 0;
		if (!GRAY_Features.Enabled(GRAY_Features.CUSTOM_VOICE_PROCESSING))
		{
			// Fixed approximation of the stock 1/r voice preset (1 to 68 m).
			float distance = vector.Distance(listener, source);
			if (distance >= 68)
				return 0;
			float fixedGain = Math.Min(1.0, 5.0 / Math.Max(1.0, distance));
			return fixedGain * fixedGain;
		}
		return GRAY_DistanceGain(vector.Distance(listener, source), profile.GetDistance(), profile.GetSoundFalloffPower(), profile.GetVolumeMultiplier(), profile.GetNearDistance(), profile.GetBodyAllowance());
	}

	static float GRAY_DistanceGain(float distance, float radius, float exponent, float volume, float near = 0, float bodyAllowance = 0, float tailFraction = 0.1)
	{
		// Character origins sit inside the bodies. Whisper measures the gap between them.
		distance -= bodyAllowance;
		if (radius <= 0 || distance >= radius || volume <= 0)
			return 0;

		// The mixer takes power, so square the final amplitude below.
		if (near <= 0)
			near = radius / 7.0;
		near = Math.Min(near, radius * 0.9);
		if (distance <= near)
			return Math.Min(volume, 1.25);

		// At arm's length an inverse-distance drop followed by a second fade
		// makes small movements too loud or too quiet. Use a single smooth fade.
		if (bodyAllowance > 0)
		{
			float remaining = (radius - distance) / (radius - near);
			float fade = remaining * remaining * (3 - 2 * remaining);
			return Math.Min(volume * fade * fade, 1.25);
		}

		float ratio = near / distance;
		float amplitude = ratio;
		if (exponent == 2)
			amplitude *= ratio;
		else if (exponent != 1)
			amplitude = Math.Pow(ratio, Math.Max(exponent, 0.01));

		// Ease the remaining tail to zero at the HUD distance.
		if (distance > radius * (1 - tailFraction))
		{
			float t = (radius - distance) / (radius * tailFraction);
			amplitude *= t * t * (3 - 2 * t);
		}
		return Math.Min(volume * amplitude * amplitude, 1.25);
	}
}

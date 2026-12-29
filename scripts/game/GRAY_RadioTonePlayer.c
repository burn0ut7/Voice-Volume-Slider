enum GRAY_RadioToneMode
{
	OFF,
	REFORGER,
	SLIDER
}

class GRAY_RadioTonePlayer
{
	// Only invoked at capture transitions, never by selection or mixer changes.
	static bool Play(SCR_PlayerController pc, BaseTransceiver dial, bool begin)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_CONFIRMATION_TONES) || !dial || !pc || pc != GetGame().GetPlayerController())
			return false;
		IEntity body = pc.GetControlledEntity();
		if (!body || GRAY_SpectatorVoice.Active(body))
			return false;
		GRAY_ListenerSettings settings = GRAY_ListenerSettings.Get();
		if (settings.RadioTones != GRAY_RadioToneMode.SLIDER || settings.RadioPercent() == 0)
			return false;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (!slider || slider.GRAY_ListeningLevel(dial) == 0)
			return false;
		return slider.GRAY_PlayTransmissionTone(dial, begin) != AudioHandle.Invalid;
	}
}

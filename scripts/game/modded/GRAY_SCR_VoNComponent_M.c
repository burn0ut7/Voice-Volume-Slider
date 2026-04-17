
modded class SCR_VoNComponent : VoNComponent
{
	protected static const string CONFIG = "{23599C437CC8463D}sounds/VON/GRAY_VON.conf";
    protected static bool s_bInitialized = false;
    protected static bool s_bVariableValid = false;
	protected static bool s_bEarRoutingValid = false;
	protected static bool s_bChannelVolumeValid = false;

    override protected event void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
    {
        if (!s_bInitialized)
        {
            s_bInitialized = true;
			s_bEarRoutingValid = (AudioSystem.GetVariableIDByName("EarRouting", CONFIG) != -1);
			s_bChannelVolumeValid = (AudioSystem.GetVariableIDByName("ChannelVolume", CONFIG) != -1);
        }
        
		if (s_bEarRoutingValid)
        {
            float earRouting = GetEarRoutingForTransceiver(receiver);
            AudioSystem.SetVariableByName("EarRouting", earRouting, CONFIG);
        }
		
		if (s_bChannelVolumeValid)
        {
            float channelVolume = GetChannelVolumeForTransceiver(receiver);
            AudioSystem.SetVariableByName("ChannelVolume", channelVolume, CONFIG);
        }
		
		SCR_VONController controller = SCR_VONController.Cast(GetGame().GetPlayerController().FindComponent(SCR_VONController));

        super.OnReceive(playerId, isSenderEditor, receiver, frequency, quality);
    }

    protected float GetEarRoutingForTransceiver(BaseTransceiver transceiver)
    {
        Gray_VoiceSlider settings = Gray_VoiceSlider.GetInstance();
        GRAY_EarRouting routing = settings.GetRouting(transceiver);
        return routing;
    }
	
	protected float GetChannelVolumeForTransceiver(BaseTransceiver transceiver)
    {
        Gray_VoiceSlider settings = Gray_VoiceSlider.GetInstance();
        float volume = settings.GetVolume(transceiver);

        return volume;
    }
}

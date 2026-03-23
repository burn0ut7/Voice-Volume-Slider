modded class SCR_VoNComponent : VoNComponent
{
	protected static const string CONFIG = "{23599C437CC8463D}sounds/VON/GRAY_VON.conf";
    protected static bool s_bInitialized = false;
    protected static bool s_bVariableValid = false;

    override protected event void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
    {
        if (!s_bInitialized)
        {
            s_bInitialized = true;
            int varId = AudioSystem.GetVariableIDByName("EarRouting", CONFIG);
            s_bVariableValid = (varId != -1);
        }
        
        if (s_bVariableValid)
        {
            float earRouting = GetEarRoutingForTransceiver(receiver);
            AudioSystem.SetVariableByName("EarRouting", earRouting, CONFIG);
			
			float current = AudioSystem.GetVariableValue("EarRouting", CONFIG);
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
}
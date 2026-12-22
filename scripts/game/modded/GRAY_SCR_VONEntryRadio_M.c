modded class SCR_VONEntryRadio
{
    override void Update()
    {
        super.Update();
        /*
        SCR_VONEntryComponent entryComp = SCR_VONEntryComponent.Cast(m_EntryComponent);
        if (!entryComp)
            return;
        
        if (!m_RadioTransceiver)
            return;
        
        Gray_VoiceSlider settings = Gray_VoiceSlider.GetInstance();
        GRAY_EarRouting routing = settings.GetRouting(m_RadioTransceiver);
		
        string routingText;
        switch (routing)
        {
            case GRAY_EarRouting.LEFT:
                routingText = "LEFT";
                break;
            case GRAY_EarRouting.RIGHT:
                routingText = "RIGHT";
                break;
            default:
                routingText = "BOTH";
                break;
        }
        
		int volume = settings.GetVolumePercent(m_RadioTransceiver);
		
		string displayText = m_sText + " " + routingText + " | " + volume.ToString();
		
        entryComp.SetFrequencyText(displayText);
		*/
    }
}
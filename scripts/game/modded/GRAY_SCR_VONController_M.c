modded class SCR_VONController
{
	protected string ACTION_SOUND = "{3BFF5131379FA04A}Sounds/UI/Samples/Gadgets/UI_Radio_Turn_Off.wav";
	
	override void DeactivateVON(EVONTransmitType transmitType = EVONTransmitType.NONE)
	{
		super.DeactivateVON(transmitType);
	}
	
	override protected void ResetVON()
	{
		super.ResetVON();

		Gray_VoiceSlider.Sync();
	}
	
	override void Update(float timeSlice)
    {
        super.Update(timeSlice);
        
        if (m_VONMenu && m_VONMenu.GetRadialMenu() && m_VONMenu.GetRadialMenu().IsOpened())
        {
            InputManager inputMgr = GetGame().GetInputManager();
			if(!inputMgr)
				return;
			
            if (inputMgr.GetActionTriggered("GRAY_RadioRoutingAction"))
				OnEarRoutingToggle();
			
			float volumeValue = inputMgr.GetActionValue("GRAY_RadioVolumeAction");
            if (volumeValue != 0)
                OnVolumeAdjust(volumeValue);

            if (inputMgr.GetActionTriggered("GRAY_RadioVolumeUp"))
                OnVolumeAdjust(1);

            if (inputMgr.GetActionTriggered("GRAY_RadioVolumeDown"))
                OnVolumeAdjust(-1);
        }
    }

    protected void OnEarRoutingToggle()
    {
		Print("GRAY | OnEarRoutingToggle");
		
        SCR_RadialMenu radialMenu = m_VONMenu.GetRadialMenu();
        if (!radialMenu)
            return;
        
        SCR_VONEntryRadio radioEntry = SCR_VONEntryRadio.Cast(radialMenu.GetSelectionEntry());
        if (!radioEntry)
            return;
        
        BaseTransceiver transceiver = radioEntry.GetTransceiver();
        if (!transceiver)
            return;
        
        Gray_VoiceSlider settings = Gray_VoiceSlider.GetInstance();
        settings.CycleRouting(transceiver);
		
        AudioSystem.PlaySound(ACTION_SOUND);
		
        radialMenu.UpdateEntries();
    }
	
	protected void OnVolumeAdjust(float value)
    {
		Print("GRAY | OnVolumeAdjust");
		
        SCR_RadialMenu radialMenu = m_VONMenu.GetRadialMenu();
        if (!radialMenu)
            return;

        SCR_VONEntryRadio radioEntry = SCR_VONEntryRadio.Cast(radialMenu.GetSelectionEntry());
        if (!radioEntry)
            return;

        BaseTransceiver transceiver = radioEntry.GetTransceiver();
        if (!transceiver)
            return;

        Gray_VoiceSlider settings = Gray_VoiceSlider.GetInstance();

        float delta;
        if (value > 0)
			delta = 0.1;
        else
			delta = -0.1;

        settings.AdjustVolume(transceiver, delta);
		
		AudioSystem.PlaySound(ACTION_SOUND);
		
        radialMenu.UpdateEntries();
    }
}
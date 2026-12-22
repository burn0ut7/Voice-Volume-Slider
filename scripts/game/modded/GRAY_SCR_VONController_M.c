
modded class SCR_VONController
{
	protected string ACTION_SOUND = "{3BFF5131379FA04A}Sounds/UI/Samples/Gadgets/UI_Radio_Turn_Off.wav";
	
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		
		GetGame().GetInputManager().AddActionListener("GRAY_VoiceVolumeUp", EActionTrigger.DOWN, VoiceVolumeUp);
		GetGame().GetInputManager().AddActionListener("GRAY_VoiceVolumeDown", EActionTrigger.DOWN, VoiceVolumeDown);
		GetGame().GetInputManager().AddActionListener("GRAY_RadioRoutingAction", EActionTrigger.DOWN, RadioRoutingAction);
		GetGame().GetInputManager().AddActionListener("GRAY_RadioVolumeUp", EActionTrigger.DOWN, RadioVolumeUp);
		GetGame().GetInputManager().AddActionListener("GRAY_RadioVolumeDown", EActionTrigger.DOWN, RadioVolumeDown);
	}
	
	override void OnDelete(IEntity owner)
	{
		super.OnDelete(owner);
		
		GetGame().GetInputManager().RemoveActionListener("GRAY_VoiceVolumeUp", EActionTrigger.DOWN, VoiceVolumeUp);
		GetGame().GetInputManager().RemoveActionListener("GRAY_VoiceVolumeDown", EActionTrigger.DOWN, VoiceVolumeDown);
		GetGame().GetInputManager().RemoveActionListener("GRAY_RadioRoutingAction", EActionTrigger.DOWN, RadioRoutingAction);
		GetGame().GetInputManager().RemoveActionListener("GRAY_RadioVolumeUp", EActionTrigger.DOWN, RadioVolumeUp);
		GetGame().GetInputManager().RemoveActionListener("GRAY_RadioVolumeDown", EActionTrigger.DOWN, RadioVolumeDown);
	}
	
	protected void VoiceVolumeUp()
	{
		SCR_VoNComponent.GetInstance().ChangeVoiceIndex(1);
		array <ref SCR_VONEntry> entries = {};
		int count = GetVONEntries(entries);
		
		ResetVON();
		
		PrintFormat("GC | entries:%1", entries);
	}
	
	protected void VoiceVolumeDown()
	{
		SCR_VoNComponent.GetInstance().ChangeVoiceIndex(-1);
	}
	
	protected void RadioRoutingAction()
	{
	
	}
	
	protected void RadioVolumeUp()
	{
	
	}
	
	protected void RadioVolumeDown()
	{
	
	}
	
	SCR_VoNComponent GetVonComp()
	{
		return SCR_VoNComponent.Cast(GetOwner().FindComponent(SCR_VoNComponent));
	}
	
	/*
	protected void OnEarRoutingToggle()
    {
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
	*/
}

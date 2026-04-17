[ComponentEditorProps(category: "GameScripted/", description: "Voice Volume Slider")]
class Gray_VoiceSliderClass : ScriptComponentClass
{
}

enum GRAY_EarRouting
{
    CENTER = 0,
    RIGHT = 1,
    LEFT = 2
}

class Gray_VoiceSlider : ScriptComponent
{
	protected static const string CONFIG = "{23599C437CC8463D}sounds/VON/GRAY_VON.conf";
	
	protected static Gray_VoiceSlider m_instance;
	
	protected ref map<BaseTransceiver, GRAY_EarRouting> m_mRoutingCache = new map<BaseTransceiver, GRAY_EarRouting>();
	protected ref map<BaseTransceiver, float> m_mVolumeByTransceiver = new map<BaseTransceiver, float>();
	
	// Starting Von Comp
	protected int m_voiceIndex = 3;
	
	protected ref array<typename> m_vonComps = {
		GRAY_VoN6,
		GRAY_VoN5,
		GRAY_VoN4,
		GRAY_VoN3,
		GRAY_VoN2,
		GRAY_VoN1,
		GRAY_VoN0
	};

	void Gray_VoiceSlider(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		SetEventMask(ent, EntityEvent.INIT);
	}
	
	protected override void EOnInit(IEntity owner)
	{
		GetGame().GetInputManager().AddActionListener("GRAY_VoiceVolumeUp", EActionTrigger.DOWN, VolumeUp);
		GetGame().GetInputManager().AddActionListener("GRAY_VoiceVolumeDown", EActionTrigger.DOWN, VolumeDown);
	}
	
	void VolumeUp()
	{
		VolumeChange(1);
	}
	
	void VolumeDown()
	{
		VolumeChange(-1);
	}
	
	int GetRange()
	{
		IEntity player = GetGame().GetPlayerController().GetControlledEntity();
		if(!player)
			return 0;
		
		GRAY_VoN vonComp = GRAY_VoN.Cast(player.FindComponent(m_vonComps[m_voiceIndex]));
		if(!vonComp)
			return 0;
		
		return vonComp.GetRange();	
	}
	
	int GetIndex()
	{
		return m_voiceIndex;
	}
	
	int GetBounds()
	{
		return m_vonComps.Count() - 1;
	}
	
	protected void VolumeChange(int value)
	{
		PrintFormat("GRAY | VolumeChange: %1", value);
		
		int desireState = Math.ClampInt((m_voiceIndex + value), 0, m_vonComps.Count() - 1);
		
		if(m_voiceIndex == desireState)
			return;
		
		SetVon(desireState);
	}
	
	void SetVon(int value, bool updateHud = true)
	{
		IEntity player = GetGame().GetPlayerController().GetControlledEntity();
		if(!player)
			return;
		
		SCR_VONController vonContr = SCR_VONController.Cast(GetOwner().FindComponent(SCR_VONController));
		if (!vonContr)
			return;
		
		vonContr.DeactivateVON();
		
		SCR_VoNComponent vonComp = SCR_VoNComponent.Cast(player.FindComponent(m_vonComps[value]));
		if(!vonComp)
			return;
		
		vonContr.SetVONComponent(vonComp);
		m_voiceIndex = value;
		
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if(updateHud)
			display.Update();
	}
	
	static void Sync(){
		Gray_VoiceSlider slider = Gray_VoiceSlider.GetInstance();
		if(!slider)
			return;

		slider.SetVon(slider.GetIndex(), false);
	}
	
	static Gray_VoiceSlider GetInstance()
	{
		if(m_instance)
			return m_instance;
		
		PlayerController pc = GetGame().GetPlayerController();
		if(!pc)
			return null;
		
		Managed comp = pc.FindComponent(Gray_VoiceSlider);
		if(!comp)
			return null;
		
		return Gray_VoiceSlider.Cast(comp);
	}
    
    GRAY_EarRouting GetRouting(BaseTransceiver transceiver)
    {
        if (!transceiver)
            return GRAY_EarRouting.CENTER;
        
        if (!m_mRoutingCache.Contains(transceiver))
            return GRAY_EarRouting.CENTER;
        
        return m_mRoutingCache.Get(transceiver);
    }
    
    void SetRouting(BaseTransceiver transceiver, GRAY_EarRouting routing)
    {
        if (!transceiver)
            return;
        PrintFormat("GRAY | SetRouting: %1 - % 2", routing, transceiver);
        m_mRoutingCache.Set(transceiver, routing);
    }

    GRAY_EarRouting CycleRouting(BaseTransceiver transceiver)
    {
        if (!transceiver)
            return GRAY_EarRouting.CENTER;
        
        GRAY_EarRouting current = GetRouting(transceiver);
        GRAY_EarRouting next;
        
        switch (current)
        {
            case GRAY_EarRouting.CENTER:
                next = GRAY_EarRouting.LEFT;
                break;
            case GRAY_EarRouting.LEFT:
                next = GRAY_EarRouting.RIGHT;
                break;
            case GRAY_EarRouting.RIGHT:
                next = GRAY_EarRouting.CENTER;
                break;
            default:
                next = GRAY_EarRouting.CENTER;
        }
        
        SetRouting(transceiver, next);
        return next;
    }

    string GetRoutingDisplayText(GRAY_EarRouting routing)
    {
        switch (routing)
        {
            case GRAY_EarRouting.LEFT:
                return "L";
            case GRAY_EarRouting.RIGHT:
                return "R";
            default:
                return "C";
        }
        
        return "C";
    }
	
	// Radio Volume
	float GetVolume(BaseTransceiver transceiver)
    {
        if (!transceiver)
            return 1.0;

        if (!m_mVolumeByTransceiver.Contains(transceiver))
            return 1.0;

        return m_mVolumeByTransceiver.Get(transceiver);
    }

    void SetVolume(BaseTransceiver transceiver, float volume)
    {
        if (!transceiver)
            return;

        m_mVolumeByTransceiver.Set(transceiver, Math.Clamp(volume, 0.1, 1.0));
    }

    float AdjustVolume(BaseTransceiver transceiver, float delta)
    {
        float current = GetVolume(transceiver);
        float newVolume = Math.Clamp(current + delta, 0.1, 1.0);
        SetVolume(transceiver, newVolume);
        return newVolume;
    }

    int GetVolumePercent(BaseTransceiver transceiver)
    {
        return Math.Round(GetVolume(transceiver) * 100);
    }

    string GetVolumeDisplayText(BaseTransceiver transceiver)
    {
        int percent = GetVolumePercent(transceiver);
        return percent.ToString() + "%";
    }
}

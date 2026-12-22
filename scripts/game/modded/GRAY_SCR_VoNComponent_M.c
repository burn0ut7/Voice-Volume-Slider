
modded class SCR_VoNComponent : VoNComponent
{
	protected static const string CONFIG = "{23599C437CC8463D}sounds/VON/GRAY_VON.conf";

	[Attribute(defvalue: "", UIWidgets.Object)]
	protected ref array<ref GRAY_Voice> m_aVoices;
	
	[RplProp()]
	protected int m_iVoiceIndex = 1;
	
	void ChangeVoiceIndex(int change)
	{
		PrintFormat("GC | change1:%1", change);
		
		
		change = Math.Clamp(m_iVoiceIndex + change, 0, m_aVoices.Count() - 1);
		
		if(m_iVoiceIndex == change)
			return;
		
		m_iVoiceIndex = change;
		
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if(display)
			display.Update();
		
		PrintFormat("GC | m_iVoiceIndex:%1", m_iVoiceIndex);
		
		
		
		Rpc(RPC_SetVoiceIndex, m_iVoiceIndex);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RPC_SetVoiceIndex(int index)
	{
		m_iVoiceIndex = index;
		Replication.BumpMe();
	}
	
	GRAY_Voice GetVoice()
	{
		return m_aVoices[m_iVoiceIndex];
	}
	
	int GetVoiceIndex()
	{
		return m_iVoiceIndex;
	}
	
	int GetVoiceIndexBounds()
	{
		return m_aVoices.Count() - 1;
	}
	
	float GetVoiceVolume(IEntity source)
	{
		if (!source)
			return 0;
	
		PlayerController playerController = GetGame().GetPlayerController();
		if (!playerController)
			return 0;
	
		IEntity player = playerController.GetControlledEntity();
		if (!player)
			return 0;
	
		SCR_VoNComponent sourceVon = SCR_VoNComponent.Cast(source.FindComponent(SCR_VoNComponent));
		if (!sourceVon)
			return 0;
	
		GRAY_Voice voice = sourceVon.GetVoice();
		if (!voice)
			return 0;
	
		float maxDistance = voice.GetDistance();
		if (maxDistance <= 0)
			return 0;
	
		float distance = vector.Distance(player.GetOrigin(), source.GetOrigin());
	
		if (distance >= maxDistance)
			return 0;
	
		float t = distance / maxDistance;
		t = Math.Clamp(t, 0, 1);
	
		float volume = 1 - t;
		volume = Math.Pow(volume, voice.GetSoundFalloffPower());
		volume *= voice.GetVolumeMultiplier();
	
		return Math.Clamp(volume, 0.05, 1);
	}
	
	static const string WCS_VAR_NAME   = "WCS_VonRange";
	static const string WCS_VAR_CONFIG = "{7DF903C43659F103}sounds/VON/GRAY_LocalVariables_VON.conf";

	protected static bool s_bWCSVarValid;
	protected static bool s_bWCSVarChecked;
	protected static ref map<int, SCR_VoNComponent> s_mWCSPlayerVon = new map<int, SCR_VoNComponent>();
	
	
	void UpdateVolumeSource(IEntity source, int playerId)
	{
		
		if(AudioSystem.GetVariableIDByName(WCS_VAR_NAME, WCS_VAR_CONFIG) == -1)
			return;
		
		float volume = GetVoiceVolume(source);
		//if(volume == 0)
		//	return;
		
		AudioSystem.SetVariableByName(WCS_VAR_NAME, volume, WCS_VAR_CONFIG);

		float current = AudioSystem.GetVariableValue(WCS_VAR_NAME, WCS_VAR_CONFIG);
		PrintFormat("GC | Current:%1 - Volume:%2 - ID:%3", current, volume, AudioSystem.GetVariableIDByName(WCS_VAR_NAME, WCS_VAR_CONFIG));
	}
	
	override protected event void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
    {
		IEntity source = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
		if(!source)
			return;

		UpdateVolumeSource(source, playerId);
		
		super.OnReceive(playerId, isSenderEditor, receiver, frequency, quality);
	}
	
	void MutePlayer(int playerId, bool state)
	{
		SocialComponent social = SocialComponent.Cast(GetGame().GetPlayerController().FindComponent(SocialComponent));
		if(!social)
			return;
		
		social.SetMuted(playerId, state);
	}

	/*
    override protected event void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
    {
        if (!s_bInitialized)
        {
            s_bInitialized = true;
			s_bEarRoutingValid = (AudioSystem.GetVariableIDByName("EarRouting", CONFIG) != -1);
			s_bChannelVolumeValid = (AudioSystem.GetVariableIDByName("ChannelVolume", CONFIG) != -1);
			s_bVoiceSliderVaild = (AudioSystem.GetVariableIDByName("VolumeSlider", CONFIG) != -1);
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
			
		if (s_bChannelVolumeValid)
        {
			IEntity player = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
			SCR_VoNComponent von = SCR_VoNComponent.Cast(player.FindComponent(SCR_VoNComponent));
			
            AudioSystem.SetVariableByName("VolumeSlider", 1, CONFIG);
            float current = AudioSystem.GetVariableValue("VolumeSlider", CONFIG);
			PrintFormat("GC | current:%1 - Valid:%2 - volumelevel:%3", current, s_bVoiceSliderVaild, von.GetVoiceIndex());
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
	*/
	
	static SCR_VoNComponent GetInstance()
	{
		IEntity player = GetGame().GetPlayerController().GetControlledEntity();
		return SCR_VoNComponent.Cast(player.FindComponent(SCR_VoNComponent));
	}
	
	static SCR_VoNComponent GetInstance(int playerId)
	{
		IEntity player = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
		return SCR_VoNComponent.Cast(player.FindComponent(SCR_VoNComponent));
	}
}

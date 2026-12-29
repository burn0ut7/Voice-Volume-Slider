//! Commands go through the player's controller. A changed highlight never redirects a pending gesture.
modded class SCR_PlayerController
{
	protected float m_fGRAYNextPlug;

	//------------------------------------------------------------------------------------------------
	void GRAY_RequestPlug(BaseTransceiver dial, int action)
	{
		if (this != GetGame().GetPlayerController() || !dial)
			return;
		IEntity body = GetControlledEntity();
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic || !GRAY_AudioLead.Eligible(body, dial.GetRadio()))
			return;
		RplId id = GRAY_SpeakerReceiver.DeviceId(dial.GetRadio().GetOwner());
		RplId user = GRAY_SpeakerReceiver.DeviceId(body);
		if (id == RplId.Invalid() || user == RplId.Invalid())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYPlug(user, id, action, mic.GRAY_AudioPort(), mic.GRAY_Headgear());
		else
			Rpc(RpcAsk_GRAYPlug, user, id, action, mic.GRAY_AudioPort(), mic.GRAY_Headgear());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYPlug(RplId wearer, RplId id, int action, RplId previous, int expected)
	{
		if (!Replication.IsServer())
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYNextPlug)
			return;
		m_fGRAYNextPlug = now + 120;
		IEntity body = GetControlledEntity();
		if (!body || wearer == RplId.Invalid() || GRAY_SpeakerReceiver.DeviceId(body) != wearer)
			return;

		int result = GRAY_ChangePlug(body, id, action, previous, expected);
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYPlug(wearer, result);
		else
			Rpc(RpcDo_GRAYPlug, wearer, result);
	}

	//------------------------------------------------------------------------------------------------
	//! Recheck the real inventory, assigned terminal and cable range at use time.
	//! Plugging a physical socket must also work with its power switch off.
	protected int GRAY_ChangePlug(IEntity body, RplId id, int action, RplId previous, int expected)
	{
		if (!Replication.IsServer() || action < GRAY_EPlugAction.LEAD || action > GRAY_EPlugAction.HEADSET)
			return -1;
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!mic || !GRAY_RadioSpeaker.Alive(body) || body != GetControlledEntity())
			return -1;
		ChimeraCharacter user = ChimeraCharacter.Cast(body);
		if (user.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return -1;
		if (m_GRAYStation)
			GRAY_CheckStation();
		if (previous != mic.GRAY_AudioPort() || expected != mic.GRAY_Headgear())
			return -1;

		IEntity device = GRAY_SpeakerReceiver.Resolve(id);
		if (!device)
			return -1;
		BaseRadioComponent radio = BaseRadioComponent.Cast(device.FindComponent(BaseRadioComponent));
		if (!GRAY_AudioLead.Eligible(body, radio))
			return -1;
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.Cast(device.FindComponent(GRAY_VehicleEndpoint));
		if (terminal)
		{
			if (!m_GRAYStation || m_GRAYStation.Wrecked())
				return -1;
			if (terminal.m_bRack)
			{
				GRAY_RackUnit unit = terminal.RackUnit();
				if (!terminal.Controls(unit) || !unit.RackPTT)
					return -1;
				if (id != previous && !unit.RackPTT.CanPlug(this))
					return -2;
			}
			else if (radio != m_GRAYHeadset)
				return -1;
		}

		int fit = expected;
		if (action == GRAY_EPlugAction.LEAD)
		{
			if (id == previous)
			{
				radio = null;
				fit = 0;
			}
			else if (!fit)
			{
				fit = GRAY_EHeadset.FIELD;
				if (terminal && !terminal.m_bRack)
					fit = GRAY_EHeadset.CREW;
			}
		}
		else if (id != previous)
			return -1;
		else if (action == GRAY_EPlugAction.SWITCH)
			fit = fit ^ GRAY_AudioLead.LISTEN_ONLY;
		else
			fit = fit ^ (GRAY_EHeadset.FIELD | GRAY_EHeadset.CREW);

		GRAY_MovePlug(mic, radio, fit);
		return mic.GRAY_Headgear();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYPlug(RplId wearer, int result)
	{
		if (this != GetGame().GetPlayerController() || wearer != GRAY_SpeakerReceiver.DeviceId(GetControlledEntity()))
			return;
		GRAY_VoiceSliderDisplay hud = GRAY_VoiceSliderDisplay.GetInstance();
		if (!hud)
			return;
		string title = "#VVS-AudioJack";
		string value = "#VVS-Disconnected";
		if (result > 0)
		{
			title = GRAY_AudioLead.Label(result);
			value = "#VVS-PTTConnected";
			if (result & GRAY_AudioLead.LISTEN_ONLY)
				value = "#VVS-ListenOnly";
		}
		else if (result == -2)
			value = "#VVS-JackBusy";
		else if (result < 0)
			value = "#VVS-Unavailable";
		hud.ShowLevel(WidgetManager.Translate(title), 0, 0, WidgetManager.Translate(value));
	}
}

[ComponentEditorProps(category: "GameScripted/", description: "Local voice and radio mix")]
class Gray_VoiceSliderClass : ScriptComponentClass
{
}

class Gray_VoiceSlider : ScriptComponent
{
	protected static const ResourceName VARIABLES = "{7DF903C43659F103}sounds/VON/GRAY_LocalVariables_VON.conf";
	protected ref map<int, ref GRAY_SpeakerGain> m_Speakers = new map<int, ref GRAY_SpeakerGain>();
	protected ref array<int> m_Players = {};
	protected float m_NextMix;
	protected int m_RadioLevel = 10;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!System.IsConsoleApp())
			GetGame().GetCallqueue().CallLater(UpdateSlider, 0, true);
	}

	protected void UpdateSlider()
	{
		PlayerController controller = GetGame().GetPlayerController();
		if (!controller || controller != GetOwner() || !controller.GetControlledEntity())
		{
			if (!m_Speakers.IsEmpty() || m_RadioLevel != 10)
				ReleaseMix();
			return;
		}

		IEntity body = controller.GetControlledEntity();
		InputManager input = GetGame().GetInputManager();
		if (input)
			ReadInput(input, body);

		float now = GetGame().GetWorld().GetWorldTime();
		if (now >= m_NextMix)
		{
			m_NextMix = now + 100;
			RefreshMix(body);
		}

		// The game refreshes vehicle state between distance samples.
		// Reassert only audible markers each frame, including before first speech.
		foreach (int id, GRAY_SpeakerGain remote : m_Speakers)
		{
			if (remote.Gain > 0 && remote.Body && remote.Body != body)
				remote.Apply();
		}
	}

	protected void ReadInput(InputManager input, IEntity body)
	{
		float wheel = input.GetActionValue("GRAY_RadioVolumeAction");
		if (wheel > 0 || input.GetActionTriggered("GRAY_RadioVolumeUp"))
			AdjustRadio(1);
		else if (wheel < 0 || input.GetActionTriggered("GRAY_RadioVolumeDown"))
			AdjustRadio(-1);
		else
		{
			bool up = input.GetActionValue("GRAY_VoiceVolumeUp") != 0;
			if (!up && input.GetActionValue("GRAY_VoiceVolumeDown") == 0)
				return;

			SCR_VoNComponent voice = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
			if (voice)
			{
				if (up)
					voice.ChangeVoiceIndex(1);
				else
					voice.ChangeVoiceIndex(-1);
			}
		}
	}

	void AdjustRadio(int delta)
	{
		if (GetOwner() != GetGame().GetPlayerController())
			return;

		int level = Math.Clamp(m_RadioLevel + delta, 0, 10);
		// Load the radio variable even when adjusting before the first packet.
		if (!AudioSystem.SetVariableByName("GRAY_RadioGain", level * 0.1, VARIABLES))
		{
			if (!AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp"))
				return;
			if (!AudioSystem.SetVariableByName("GRAY_RadioGain", level * 0.1, VARIABLES))
				return;
		}

		m_RadioLevel = level;
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if (display)
			display.ShowLevel("Radio " + (m_RadioLevel * 10).ToString() + "%", m_RadioLevel, 10);
	}

	// Poll even while inaudible. A silent stream may never reach OnReceive.
	protected void RefreshMix(IEntity listener)
	{
		PlayerManager players = GetGame().GetPlayerManager();
		m_Players.Clear();
		players.GetPlayers(m_Players);
		for (int i = m_Speakers.Count() - 1; i >= 0; i--)
		{
			int id = m_Speakers.GetKey(i);
			GRAY_SpeakerGain old = m_Speakers.Get(id);
			if (old.Speaker && old.Body != listener && players.GetPlayerControlledEntity(id) == old.Body)
				continue;

			old.Release();
			m_Speakers.Remove(id);
		}

		foreach (int playerId : m_Players)
		{
			IEntity body = players.GetPlayerControlledEntity(playerId);
			if (!body || body == listener)
				continue;

			GRAY_SpeakerGain entry = m_Speakers.Get(playerId);
			if (!entry)
			{
				SCR_VoNComponent speaker = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
				if (!speaker || !speaker.GetVoice())
					continue;

				entry = new GRAY_SpeakerGain(body, speaker);
				m_Speakers.Set(playerId, entry);
			}

			entry.Gain = entry.Speaker.GRAY_Gain(listener.GetOrigin(), body.GetOrigin());
			if (entry.Gain <= 0)
				entry.Release();
		}
	}

	protected void ReleaseMix()
	{
		foreach (int id, GRAY_SpeakerGain entry : m_Speakers)
			entry.Release();

		m_Speakers.Clear();
		if (m_RadioLevel != 10)
		{
			m_RadioLevel = 10;
			AudioSystem.SetVariableByName("GRAY_RadioGain", 1, VARIABLES);
		}
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(UpdateSlider);
		ReleaseMix();
		super.OnDelete(owner);
	}
}

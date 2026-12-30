//! Private controls and stowed alerts follow the listener's radio bus and ear assignment.
class GRAY_FR50Audio
{
	static const ResourceName PROJECT = "{ACF50100FDFE0100}sounds/VON/FR50/FR50.acp";

	//------------------------------------------------------------------------------------------------
	static AudioHandle Play(BaseTransceiver dial, string cue, float scale = 1)
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || !dial || !dial.GetRadio() || !dial.GetRadio().IsPowered())
			return AudioHandle.Invalid;
		Gray_VoiceSlider mixer = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (!mixer)
			return AudioHandle.Invalid;
		return mixer.GRAY_EquipmentCue(dial, PROJECT, cue, scale);
	}

	//------------------------------------------------------------------------------------------------
	static AudioHandle Alert(BaseTransceiver dial, float scale = 1)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return AudioHandle.Invalid;
		return pc.GRAY_LocalFR50Call(dial, scale);
	}

	//------------------------------------------------------------------------------------------------
	static void Stop(inout AudioHandle handle)
	{
		if (handle != AudioHandle.Invalid && !AudioSystem.IsSoundPlayed(handle))
			AudioSystem.TerminateSoundFadeOut(handle, true, 25);
		handle = AudioHandle.Invalid;
	}

	//------------------------------------------------------------------------------------------------
	static string HeldAction(bool side)
	{
		InputManager input = GetGame().GetInputManager();
		if (side)
		{
			if (input.GetActionTriggered("MouseLeft"))
				return "MouseLeft";
			return "GRAY_PanelPress";
		}
		if (input.GetActionTriggered("VONChannel"))
			return "VONChannel";
		for (int i = 1; i <= 5; i++)
		{
			string shortcut = "GRAY_RadioPTT" + i.ToString();
			if (input.GetActionTriggered(shortcut))
				return shortcut;
		}
		return string.Empty;
	}
}

//! One active handset per listener. The call uses the portable speaker mix,
//! with its own variables so key clicks and VON cannot pan the alert.
class GRAY_FR50Speaker
{
	static const ResourceName VARIABLES = "{7DF903C43659F103}sounds/VON/GRAY_LocalVariables_VON.conf";
	static const float DURATION_MS = 1450;
	protected AudioHandle m_Sound = AudioHandle.Invalid;
	protected GRAY_FR50Component m_Set;
	protected IEntity m_Body;
	protected IEntity m_Listener;
	protected int m_iLevel;
	protected float m_fGain;
	protected float m_fEnd;

	//------------------------------------------------------------------------------------------------
	static float Radius(int level)
	{
		return Math.Min(15, GRAY_SpeakerReceiver.Radius(GRAY_SpeakerReceiver.PORTABLE, level));
	}

	//------------------------------------------------------------------------------------------------
	protected bool Mix()
	{
		if (!m_Set || !m_Body || !m_Listener || m_Listener != SCR_PlayerController.GetLocalControlledEntity())
			return false;
		if (m_Listener != m_Body && !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return false;
		vector at;
		if (!m_Set.SpeakerPosition(m_Body, at))
			return false;
		vector view[4];
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (camera)
			camera.GetWorldTransform(view);
		else
			m_Listener.GetWorldTransform(view);

		float left, right;
		GRAY_SpeakerReceiver.Project(at - GRAY_SpeakerReceiver.Ear(m_Listener), view[0], view[2], Radius(m_iLevel), left, right, m_iLevel);
		if (left + right <= 0)
			return false;
		return AudioSystem.SetVariableByName("GRAY_FR50Left", left * m_fGain, VARIABLES)
			&& AudioSystem.SetVariableByName("GRAY_FR50Right", right * m_fGain, VARIABLES);
	}

	//------------------------------------------------------------------------------------------------
	AudioHandle Start(GRAY_FR50Component radio, IEntity holder, IEntity listener, int level, float gain)
	{
		Stop();
		m_Set = radio;
		m_Body = holder;
		m_Listener = listener;
		m_iLevel = level;
		m_fGain = gain;
		if (gain <= 0 || !AudioSystem.PlayEventInitialize(GRAY_FR50Audio.PROJECT) || !Mix())
			return AudioHandle.Invalid;
		vector mat[4];
		radio.GetOwner().GetWorldTransform(mat);
		m_Sound = AudioSystem.PlayEvent(GRAY_FR50Audio.PROJECT, "FR50_SPEAKER", mat);
		if (m_Sound != AudioHandle.Invalid)
		{
			m_fEnd = GetGame().GetWorld().GetWorldTime() + DURATION_MS;
			GetGame().GetCallqueue().CallLater(Follow, 40, true);
		}
		return m_Sound;
	}

	//------------------------------------------------------------------------------------------------
	protected void Follow()
	{
		if (GetGame().GetWorld().GetWorldTime() >= m_fEnd || AudioSystem.IsSoundPlayed(m_Sound) || !Mix())
			Stop();
	}

	//------------------------------------------------------------------------------------------------
	void Stop()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Follow);
		GRAY_FR50Audio.Stop(m_Sound);
	}
}

//! A call is a real one-shot radio transmission. Native delivery selects
//! candidate dials and the existing relay deduplicates them per listener.
class GRAY_FR50Call : GRAY_HardwareMessage
{
	//------------------------------------------------------------------------------------------------
	override void OnDelivery(BaseTransceiver receiver, int freq, float quality)
	{
		if (!receiver || GRAY_SpeakerReceiver.From(receiver))
			return;
		super.OnDelivery(receiver, freq, quality);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		if (!Body || !Source || !Source.GetRadio() || !Source.GetRadio().IsPowered() || Source.GetFrequency() != freq)
			return;
		if (!m_bSampled)
			Sample();
		pc.GRAY_ForwardFR50(this, receiverId, index, freq);
	}
}

modded class SCR_PlayerController
{
	protected float m_fGRAYCallReady;
	protected GRAY_FR50Component m_GRAYAllowedSpeaker;
	protected float m_fGRAYCallPermitUntil;
	protected int m_iGRAYCallPermitKHz;
	protected ref GRAY_FR50Speaker m_GRAYBell;
	protected float m_fGRAYBellUntil;

	//------------------------------------------------------------------------------------------------
	// Only an accepted CALL or a native delivery grants one short-lived cue.
	// The receiver still has to open squelch before it requests the sound.
	void GRAY_AllowFR50Speaker(BaseTransceiver dial)
	{
		if (!Replication.IsServer() || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return;
		GRAY_FR50Component radio = GRAY_FR50Component.Cast(GRAY_HandheldRadioComponent.FromDial(dial));
		if (!radio || !radio.HeldBy(this))
			return;
		m_GRAYAllowedSpeaker = radio;
		m_iGRAYCallPermitKHz = dial.GetFrequency();
		m_fGRAYCallPermitUntil = GetGame().GetWorld().GetWorldTime() + 1200;
	}

	//------------------------------------------------------------------------------------------------
	AudioHandle GRAY_LocalFR50Call(BaseTransceiver dial, float scale)
	{
		if (this != GetGame().GetPlayerController() || !dial || !dial.GetRadio() || !dial.GetRadio().IsPowered())
			return AudioHandle.Invalid;
		Gray_VoiceSlider mixer = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (!mixer)
			return AudioHandle.Invalid;

		// A tuned set wins over the same alert heard from the next player.
		if (m_GRAYBell)
			m_GRAYBell.Stop();
		m_fGRAYBellUntil = GetGame().GetWorld().GetWorldTime() + GRAY_FR50Speaker.DURATION_MS;
		GRAY_FR50Component radio = GRAY_FR50Component.Cast(GRAY_HandheldRadioComponent.FromDial(dial));
		if (!radio || !radio.HeldBy(this) || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return GRAY_FR50Audio.Play(dial, "FR50_CALL", scale);

		int level = mixer.RadioLevel(dial);
		if (level <= 0)
			return AudioHandle.Invalid;
		RplId id = GRAY_SpeakerReceiver.DeviceId(radio.GetOwner());
		if (Replication.IsServer())
			RpcAsk_GRAYFR50Speaker(id, level);
		else
			Rpc(RpcAsk_GRAYFR50Speaker, id, level);
		if (!m_GRAYBell)
			m_GRAYBell = new GRAY_FR50Speaker();
		// Match the private alert's near level at the holder's own ear.
		float gain = 2 * GRAY_ListenerSettings.Get().RadioPercent() * 0.01 * scale;
		return m_GRAYBell.Start(radio, GetControlledEntity(), GetControlledEntity(), level, gain);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYFR50Speaker(RplId id, int level)
	{
		GRAY_FR50Component radio = m_GRAYAllowedSpeaker;
		if (!Replication.IsServer() || !radio || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return;
		if (id == RplId.Invalid() || level < 1 || level > GRAY_ListenerSettings.MAX_DIAL_LEVEL)
			return;
		if (GetGame().GetWorld().GetWorldTime() >= m_fGRAYCallPermitUntil || GRAY_SpeakerReceiver.DeviceId(radio.GetOwner()) != id)
			return;
		m_GRAYAllowedSpeaker = null;
		vector at;
		if (!radio.HeldBy(this) || !radio.SpeakerPosition(GetControlledEntity(), at) || radio.Dial().GetFrequency() != m_iGRAYCallPermitKHz)
			return;
		if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
			level = GRAY_TransceiverMix.NORMAL_LEVEL;

		float reach = GRAY_FR50Speaker.Radius(level);
		PlayerManager players = GetGame().GetPlayerManager();
		array<int> ids = {};
		players.GetPlayers(ids);
		foreach (int playerId : ids)
		{
			if (playerId == GetPlayerId())
				continue;
			IEntity body = players.GetPlayerControlledEntity(playerId);
			if (!body || GRAY_SpectatorVoice.Active(body) || vector.DistanceSq(GRAY_SpeakerReceiver.Ear(body), at) >= reach * reach)
				continue;
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(playerId));
			if (pc)
				pc.GRAY_NearFR50(id, GetPlayerId(), level);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_NearFR50(RplId id, int holder, int level)
	{
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYNearFR50(id, holder, level);
		else
			Rpc(RpcDo_GRAYNearFR50, id, holder, level);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYNearFR50(RplId id, int holder, int level)
	{
		if (this != GetGame().GetPlayerController() || !GRAY_Features.Enabled(GRAY_Features.RADIO_SPEAKERS))
			return;
		if (!GetControlledEntity() || GRAY_SpectatorVoice.Active(GetControlledEntity()))
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYBellUntil || holder == GetPlayerId() || GRAY_IsVoiceBlocked(holder))
			return;
		IEntity item = GRAY_SpeakerReceiver.Resolve(id);
		IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(holder);
		if (!item || !body)
			return;
		GRAY_FR50Component radio = GRAY_FR50Component.Cast(item.FindComponent(GRAY_FR50Component));
		Gray_VoiceSlider mixer = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (!radio || !mixer)
			return;
		if (!m_GRAYBell)
			m_GRAYBell = new GRAY_FR50Speaker();
		float gain = GRAY_ListenerSettings.Get().RadioPercent() * 0.01 * mixer.PlayerPercent(holder) * 0.01;
		if (m_GRAYBell.Start(radio, body, GetControlledEntity(), level, gain) != AudioHandle.Invalid)
			m_fGRAYBellUntil = now + GRAY_FR50Speaker.DURATION_MS;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_ForwardFR50(GRAY_FR50Call message, RplId receiverId, int index, int freq)
	{
		if (!Replication.IsServer() || !message || !message.Source || !message.Source.GetRadio() || index < 0 || index > 4095)
			return;
		BaseTransceiver rx = GRAY_OwnedDial(receiverId, index, freq, true);
		if (!rx || rx.IsMuted() || rx.GetRadio().GetEncryptionKey() != message.Source.GetRadio().GetEncryptionKey())
			return;

		// One alert per listener at a time. Do not create overlapping tones or
		// unbounded terrain work when several call keys are held down.
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fGRAYCallReady)
			return;
		m_fGRAYCallReady = now + 1400;
		GRAY_AllowFR50Speaker(rx);
		int pose = message.Equipment | (index << GRAY_HardwareHint.INDEX_SHIFT);
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYFR50(message.Sender, receiverId, message.Fit, freq, pose, message.Position, message.Stamp);
		else
			Rpc(RpcDo_GRAYFR50, message.Sender, receiverId, message.Fit, freq, pose, message.Position, message.Stamp);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYFR50(int sender, RplId receiverId, int fit, int freq, int pose, vector position, WorldTimestamp stamp)
	{
		if (this != GetGame().GetPlayerController() || sender == GetPlayerId() || !GetControlledEntity() || GRAY_IsVoiceBlocked(sender))
			return;
		int index = pose >> GRAY_HardwareHint.INDEX_SHIFT;
		BaseTransceiver dial = GRAY_OwnedDial(receiverId, index, freq, true);
		if (!dial || dial.IsMuted() || !GRAY_FR50Channels.Number(freq))
			return;
		Gray_VoiceSlider mixer = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (!mixer || mixer.GRAY_DialInhibited(dial))
			return;

		ChimeraWorld world = GetGame().GetWorld();
		float delay = world.GetServerTimestamp().DiffMilliseconds(stamp);
		float now = world.GetWorldTime();
		GRAY_HardwareHint tx = new GRAY_HardwareHint();
		if (!tx.Accept(freq, pose & GRAY_HardwareHint.POSE_MASK, position, vector.Zero, stamp, now, delay, fit))
			return;

		GRAY_FieldLink link = new GRAY_FieldLink();
		link.Dial = dial;
		link.PanelReceiver = GRAY_HandheldRadioComponent.FromDial(dial);
		link.KHz = freq;
		link.TxFit = fit;
		link.TxModel = tx.Model;
		link.RxFit = GRAY_RadioKit.Read(dial, link.RxModel, link.RxRack);
		GRAY_FieldCover cover = new GRAY_FieldCover();
		IEntity body = GetControlledEntity();
		int state = cover.Sample(body, now, freq * 0.001, link.RxRack);
		link.Measure(null, body, state, now, tx);
		float gain = link.Quality() * mixer.PlayerPercent(sender) * 0.01;
		if (gain > 0)
			GRAY_FR50Audio.Alert(dial, gain);
	}
}

// Snapshot only the speech part of the receiver. Each native event has
// its own controls. It must never retune live voice or add a second carrier.
class GRAY_RelayReceiver
{
	protected ref GRAY_FieldLink m_Link;
	protected ref GRAY_RadioResponse m_Local;
	protected ref array<float> m_Values;
	protected float m_fGain;
	protected float m_fTick;
	static const ResourceName CONTROLS = "{1DB300FCFDB6D2EA}Relay/Receiver.conf";
	// Subtle B audition target. The return graph supplies the 6 ms spread.
	protected static const float HEADSET_WIDTH = 0.23;
	protected static const string NAMES[18] = {
		"GRAY_ReturnLowCut", "GRAY_ReturnMicHz", "GRAY_ReturnEmphasis", "GRAY_ReturnRiseDb",
		"GRAY_ReturnMic", "GRAY_ReturnLimit", "GRAY_ReturnGrain", "GRAY_ReturnSmear",
		"GRAY_ReturnRoughness", "GRAY_ReturnBeatHz", "GRAY_ReturnPost", "GRAY_ReturnSpeechHz",
		"GRAY_ReturnDeemphasis", "GRAY_ReturnHP", "GRAY_ReturnHPQ", "GRAY_ReturnClip",
		"GRAY_ReturnLP", "GRAY_ReturnLPQ"
	};

	//------------------------------------------------------------------------------------------------
	// A keyed but silent mic has no VoN callback. Keep its geometry separate
	// from active voices. Only actual playback can refresh the HUD. Sampling
	// must never acquire capture or open the shared voice bus.
	bool Tune(GRAY_RadioField field, int sender, BaseTransceiver dial, GRAY_SpeakerReceiver speaker, IEntity body, float now, GRAY_RepeatedSignal repeated = null)
	{
		// Voice restores the stock radio EQ whenever the field is disabled,
		// including a spectator's listen-only dial. Keep this receiver isolated
		// from the clean spectator chat and from the live voice controls.
		if (!field)
		{
			if (repeated)
				return false;
			if (m_Link || !m_Local)
			{
				m_Link = null;
				m_fTick = 0;
				m_Local = new GRAY_RadioResponse();
				m_Local.Start(GRAY_RadioTimbre.STOCK, false);
				m_Local.Voice = 1;
			}
			return Capture(m_Local, 1);
		}

		int frequency = dial.GetFrequency();
		GRAY_FieldLink live = field.Heard();
		if (live && live.Dial == dial && live.KHz == frequency && now - live.Last < GRAY_RadioField.RELEASE_MS)
		{
			if (live.Blocked())
				return false;
			float share;
			field.LostBy(sender, dial, frequency, now, share);
			if (GRAY_RadioCapture.Suppressed(share))
				return false;
			if ((live.Sender == sender && live.Repeated == repeated) || (field.Collision && share < 1))
				return Capture(field.Response, share);
		}

		if (!m_Link || m_Link.Sender != sender || m_Link.Dial != dial || m_Link.Speaker != speaker || m_Link.KHz != frequency || m_Link.Repeated != repeated)
		{
			m_Link = new GRAY_FieldLink();
			m_Link.Sender = sender;
			m_Link.BindReceiver(dial, speaker);
			m_Link.Repeated = repeated;
			m_Link.KHz = frequency;
			m_Local = new GRAY_RadioResponse();
			m_fTick = 0;
		}
		if (m_Link.Blocked())
		{
			m_fTick = 0;
			return false;
		}
		field.SampleReturn(m_Link, body, now);
		if ((m_Link.Mesh || repeated) && !m_Link.Ready)
			return false;

		int chain = field.VoiceChain();
		bool digital = m_Link.DigitalVoice(GRAY_RadioField.GameplayMode() == 2);
		int profile = GRAY_RadioHardware.VoiceFamily(m_Link.RxModel);
		bool start = m_fTick <= 0 || now - m_fTick >= 950 || m_Local.Digital != digital || m_Local.Chain != chain || m_Local.Profile != profile;
		if (start)
		{
			m_Local.Start(profile, digital, 1, true, 0, chain);
			m_Local.PowerFM = !digital;
			m_Local.Circuit.Output = GRAY_RadioKit.Listen(dial, 0);
			int stamp = Math.Round(now);
			m_Local.Circuit.Seed = (stamp + frequency + sender * 313) & 65535;
		}
		m_Local.TxModel = m_Link.TxModel;
		m_Local.RxModel = m_Link.RxModel;
		m_Local.TxProfile = GRAY_RadioHardware.VoiceFamily(m_Link.TxModel);
		float quality = 1;
		if (m_Link.Ready)
			quality = m_Link.Quality(digital, GRAY_LinkReport.ALONE, m_Local.Circuit.Parts, m_Local.Open);
		// Each event is finite. A first event may arrive long after key-down.
		// Prime once so it does not freeze at the first 25 ms of the attack.
		float lead = m_Link.AudibleLead(GRAY_LinkReport.ALONE);
		int elapsed = Math.ClampInt(now - m_fTick, 0, 1000);
		if (start)
		{
			m_Local.Tick(quality, 0, lead);
			elapsed = GRAY_RadioResponse.STEP;
		}
		m_Local.Tick(quality, elapsed, lead);
		m_fTick = now;
		return Capture(m_Local, 1);
	}

	//------------------------------------------------------------------------------------------------
	bool Capture(GRAY_RadioResponse response, float share)
	{
		if (response.Voice <= 0 || share <= 0)
			return false;
		GRAY_RadioCircuit circuit = response.Circuit;
		float lp, hq, lq;
		float hp = GRAY_RadioTimbre.ReceiverEQ(response.Profile, response.Chain, response.Digital, circuit.Output, response.RxModel, -1, lp, hq, lq);
		m_Values = {
			circuit.LowCut, circuit.MicHz, response.Emphasis, circuit.RiseDb,
			response.Dynamics, circuit.Limiter, response.Grain, circuit.Smear,
			circuit.Roughness, circuit.BeatHz, circuit.Post, circuit.SpeechHz,
			circuit.Deemphasis, hp, hq, response.Clip, lp, lq
		};
		m_fGain = response.Voice * GRAY_RadioTimbre.Trim(response.Chain, response.Digital, true) * share;
		if (response.Chain >= GRAY_RadioResponse.LIGHT)
			m_fGain *= GRAY_RadioResponse.AIR_PAD;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// PlayEvent only supplies the initial main level reliably. The native
	// stereo and DSP pins take snapshots of this private resource at start.
	// Keep their update flags clear. Write every pin, even for the same dial,
	// because another sender may have played since our previous sample.
	float Prepare(float left, float right, float overload, bool headset = false)
	{
		if (!m_Values || m_fGain <= 0)
			return 0;
		bool ok = AudioSystem.SetVariableByName("GRAY_ReturnLeft", left, CONTROLS);
		ok = AudioSystem.SetVariableByName("GRAY_ReturnRight", right, CONTROLS) && ok;
		ok = AudioSystem.SetVariableByName("GRAY_ReturnOverload", overload, CONTROLS) && ok;
		// Only widen private Both. Reset the shared pin for every other route.
		float width = 0;
		if (headset && left > 0 && right > 0)
			width = HEADSET_WIDTH;
		ok = AudioSystem.SetVariableByName("GRAY_ReturnWidth", width, CONTROLS) && ok;
		foreach (int i, float value : m_Values)
			ok = AudioSystem.SetVariableByName(NAMES[i], value, CONTROLS) && ok;
		if (!ok)
		{
			GRAY_VoiceLog.Warn("relay.receiver", "Cannot set receiver controls. Skipping the radio event.");
			return 0;
		}
		return m_fGain;
	}
}

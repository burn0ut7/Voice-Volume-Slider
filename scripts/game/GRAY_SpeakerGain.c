// Native VoN samples this existing input from each remote body before OnReceive.
// Preserve its boolean endpoints and leave foreign values (including legacy Babel markers) alone.
class GRAY_SpeakerGain
{
	IEntity Body;
	float Gain;
	int Percent = 100;
	bool Unknown;
	SCR_VoNComponent Speaker;
	protected SignalsManagerComponent m_Signals;
	protected int m_Signal = -1;
	protected float m_Marker = -1;

	void GRAY_SpeakerGain(IEntity body, SCR_VoNComponent speaker)
	{
		Body = body;
		Speaker = speaker;
		m_Signals = SignalsManagerComponent.Cast(body.FindComponent(SignalsManagerComponent));
		if (m_Signals)
			m_Signal = m_Signals.AddOrFindSignal("IsInPlayerVehicle");
		if (m_Signal < 0)
			GRAY_VoiceLog.Warn("voice.signal", "Character missing IsInPlayerVehicle signal. Check character prefab.", GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body));
	}

	static float Encode(float gain, bool unknown, bool vehicle, int percent = 100)
	{
		// Integer slots and a binary scale keep every percentage exact in float32.
		int slot = 16 + Math.Round(Math.Clamp(gain, 0, 1.25) * 20);
		if (unknown)
			slot += 28;
		if (vehicle)
			slot = 8191 - slot;
		return (slot * 1024 + 256 + Math.ClampInt(percent, 0, 500)) / 8388608.0;
	}

	void Apply()
	{
		if (!m_Signals || m_Signal < 0)
			return;

		float value = m_Signals.GetSignalValue(m_Signal);
		if (value != 0 && value != 1 && (m_Marker < 0 || value != m_Marker))
		{
			m_Marker = -1;
			return;
		}

		// GRAY_SpeakerGain.sig decodes 26 steps in either vehicle state.
		m_Marker = Encode(Gain, Unknown, value > 0.5, Percent);

		if (value != m_Marker)
			m_Signals.SetSignalValue(m_Signal, m_Marker);
	}

	void Release()
	{
		if (m_Marker >= 0 && m_Signals && m_Signals.GetSignalValue(m_Signal) == m_Marker)
			m_Signals.SetSignalValue(m_Signal, Math.Round(m_Marker));

		m_Marker = -1;
	}
}

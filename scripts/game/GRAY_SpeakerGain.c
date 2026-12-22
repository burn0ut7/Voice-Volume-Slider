// Native VoN samples this existing input from each remote body before OnReceive.
// Preserve its boolean endpoints and leave foreign values (including Babel) alone.
class GRAY_SpeakerGain
{
	IEntity Body;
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
	}

	void Apply(float gain)
	{
		if (!m_Signals || m_Signal < 0)
			return;

		// Unmarked inputs decode to digital silence, so mute needs no marker.
		if (gain <= 0)
		{
			Release();
			return;
		}

		float value = m_Signals.GetSignalValue(m_Signal);
		if (value != 0 && value != 1 && (m_Marker < 0 || value != m_Marker))
		{
			m_Marker = -1;
			return;
		}

		// GRAY_SpeakerGain.sig decodes 21 steps in either vehicle state.
		float offset = 0.002 + Math.Round(gain * 20) * 0.0001;
		m_Marker = offset;
		if (value > 0.5)
			m_Marker = 1 - offset;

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

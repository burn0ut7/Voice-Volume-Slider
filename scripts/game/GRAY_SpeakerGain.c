// Native VoN samples this existing input from each remote body before OnReceive.
// Preserve its boolean endpoints and leave foreign values (including legacy Babel markers) alone.
class GRAY_SpeakerGain
{
	int Sample;
	IEntity Body;
	float Gain;
	bool Muffled;
	bool ThroughPanel;
	protected ref GRAY_DirectVoice m_Direct;
	int Percent = 100;
	bool Unknown;
	bool Spectator;
	bool SeparateRadio;
	// A second bank preserves direct speech and player levels when RF is suppressed.
	// Normal 16..41 / 44..69, spectator 80, RF closed 96..121 / 124..149.
	static const int RADIO_CLOSED = 80;
	bool RadioBlocked;
	float RadioScale = 1;
	// 0 keeps the ordinary return. A negative code silences only the radio.
	// Positive codes carry the listener's dial and ear before voices are summed.
	int Headset;

	bool NeedsMarker()
	{
		return Headset != 0 || Spectator || RadioBlocked || RadioScale < 1 || SeparateRadio || Gain > 0 || Unknown || Percent != 100;
	}

	bool HasMarker()
	{
		return m_Marker >= 0;
	}
	SCR_VoNComponent Speaker;
	protected SignalsManagerComponent m_Signals;
	protected int m_Signal = -1;
	protected float m_Marker = -1;
	protected float m_LastGain = -1;
	protected int m_GainSlot;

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

	//------------------------------------------------------------------------------------------------
	void SampleDirect(vector origin, GRAY_DirectVoice listener, float now)
	{
		GRAY_DirectWindow stats = GRAY_DirectWindow.Active;
		if (stats)
			stats.Bodies++;
		Gain = Speaker.GRAY_Gain(origin, Body.GetOrigin());
		Muffled = false;
		ThroughPanel = false;
		if (!listener || Gain <= 0 || Percent <= 0)
			return;

		ChimeraCharacter talker = ChimeraCharacter.Cast(Body);
		if (!talker)
			return;

		if (!m_Direct)
			m_Direct = new GRAY_DirectVoice();

		m_Direct.Sample(talker);
		Gain *= m_Direct.To(listener, Speaker.GetVoice().GetDistance(), now, Muffled, ThroughPanel);
		if (stats)
		{
			stats.Evaluated++;
			if (Gain <= 0)
				stats.Blocked++;
			else if (Muffled)
				stats.Muffled++;
		}
	}

	// The 26 existing marker slots are shared with Babel and player volume.
	// The signal sends the square root of each power level to two serial buses.
	protected static const ref array<float> LEVELS = BuildLevels();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<float> BuildLevels()
	{
		array<float> values = {
			0, 0.000016, 0.000030, 0.000056, 0.0001, 0.00018, 0.00032,
			0.00056, 0.001, 0.0018, 0.003, 0.0056, 0.01, 0.018, 0.03,
			0.05, 0.08, 0.125, 0.20, 0.30, 0.45, 0.60, 1, 1.05, 1.15, 1.25
		};
		return values;
	}

	protected static int GainIndex(float gain)
	{
		if (gain <= 0)
			return 0;

		int low = 0;
		int high = LEVELS.Count() - 1;
		while (low < high)
		{
			int mid = (low + high) / 2;
			if (gain * 2 < LEVELS[mid] + LEVELS[mid + 1])
				high = mid;
			else
				low = mid + 1;
		}
		return low;
	}

	// The last part of a soft fade can already map to the graph's silent slot.
	static bool Audible(float gain)
	{
		return GainIndex(gain) > 0;
	}

	static float Encode(float gain, bool unknown, bool vehicle, int percent = 100, bool blocked = false, bool muffled = false, bool throughPanel = false)
	{
		// Integer slots and a binary scale keep every percentage exact in float32.
		return EncodeSlot(GainIndex(gain) + RadioOffset(blocked), unknown, vehicle, percent, 0, muffled, throughPanel);
	}

	// The marker's low bits are shared with direct speech. Keep the
	// listener's stored volume intact when a nearby voice has both routes.
	static int RadioPercent(int percent, float direct, float share)
	{
		if (direct <= 0 && share < 1)
			return Math.Round(percent * share);
		return percent;
	}

	protected static int RadioOffset(bool blocked)
	{
		if (blocked)
			return RADIO_CLOSED;
		return 0;
	}

	static int HeadsetCode(int level, GRAY_EarRouting ear)
	{
		if (level <= 0)
			return -1;
		// GRAY_HeadsetLeft/Right decode 1..20 both, 21..40 right, 41..60 left.
		return 20 * ear + Math.Min(level, 20);
	}

	protected static float EncodeSlot(int index, bool unknown, bool vehicle, int percent, int headset = 0, bool muffled = false, bool throughPanel = false)
	{
		// In half steps, 9..508 carry a closed panel. GRAY_PlayerLevel
		// restores the percentage and drives both direct filters. The
		// radio and headset tables accept the full range in each slot.
		int volume = Math.ClampInt(percent, 0, 500);
		float level = 256 + volume;
		if (throughPanel && volume > 0)
			level = 4 + volume * 0.5;
		else if (muffled && volume > 0)
			level -= 0.5;

		// Mirror the 64-slot bank, keeping the ear code and player level
		// identical in vehicles. Every marker still rounds to its original bit.
		if (headset > 0)
		{
			if (unknown)
				index += 26;
			int bank = 192 + 64 * index;
			if (vehicle)
				bank = 8192 - 64 - bank;
			return ((bank + headset) * 1024 + level) / 8388608.0;
		}
		int slot = 16 + index;
		if (unknown)
			slot += 28;
		if (vehicle)
			slot = 8191 - slot;
		return (slot * 1024 + level) / 8388608.0;
	}

	// The character updates the vehicle bit independently of speech.
	// Between distance samples only restore a marker that the engine reset.
	void Apply(bool refresh = true)
	{
		if (!m_Signals || m_Signal < 0)
			return;

		float value = m_Signals.GetSignalValue(m_Signal);
		if (!refresh && m_Marker >= 0)
		{
			if (value == m_Marker)
				return;
			if ((value == 0 || value == 1) && (value > 0.5) == (m_Marker > 0.5))
			{
				m_Signals.SetSignalValue(m_Signal, m_Marker);
				return;
			}
		}
		if (value != 0 && value != 1 && (m_Marker < 0 || value != m_Marker))
		{
			m_Marker = -1;
			return;
		}

		// GRAY_SpeakerGain.sig decodes 26 steps in either vehicle state.
		if (m_LastGain != Gain)
		{
			m_LastGain = Gain;
			m_GainSlot = GainIndex(Gain);
		}
		// Slot 80 is outside both the direct and Babel ranges. Preserve the
		// low bits for individual volume, including priority and exact mute.
		if (Spectator)
			m_Marker = EncodeSlot(64, false, value > 0.5, Percent);
		else
		{
			int level = RadioPercent(Percent, Gain, RadioScale);
			if (RadioBlocked || Headset < 0)
				m_Marker = EncodeSlot(m_GainSlot + RADIO_CLOSED, Unknown, value > 0.5, level, 0, Muffled, ThroughPanel);
			else
				m_Marker = EncodeSlot(m_GainSlot, Unknown, value > 0.5, level, Headset, Muffled, ThroughPanel);
		}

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

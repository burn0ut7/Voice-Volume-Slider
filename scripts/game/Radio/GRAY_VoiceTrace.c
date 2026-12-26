#ifdef ENABLE_DIAG
// One receiver control interval, with no identity, audio, frequency or position.
class GRAY_VoiceTick
{
	float At;
	int State;
	int Active;
	int Handoffs;
	bool Held;
	int Chain;
	bool Digital;
	int Tx;
	int Rx;
	int Output;
	float Lead;
	float Quality;
	float Voice;
	float Noise;
	float Burst;
	bool Valid;
	float Hiss;
	float Clicks;
	float Rival;
	float Motion;
	float Tilt;
	bool Dip;
	bool Gap;
	int Run;
	int Writes;
	float PacketAge;
	float OwnerAge;
	float ChallengeMs;
	bool Intercom;
	bool Foreign;
	float SentVoice;
	float SentNoise;

	//------------------------------------------------------------------------------------------------
	string Row(float snapshot)
	{
		string line = string.Format("%1,%2,%3,%4,%5,%6", snapshot, At, State, Active, Handoffs, Held);
		line += string.Format(",%1,%2,%3,%4,%5,%6", Chain, Digital, Tx, Rx, Output, Lead);
		line += string.Format(",%1,%2,%3,%4", Quality, Voice, Noise, Burst);
		line += string.Format(",%1,%2,%3,%4", Valid, Hiss, Clicks, Rival);
		line += string.Format(",%1,%2,%3,%4,%5,%6", Motion, Tilt, Dip, Gap, Run, Writes);
		line += string.Format(",%1,%2,%3,%4,%5", PacketAge, OwnerAge, ChallengeMs, Intercom, Foreign);
		return line + string.Format(",%1,%2", SentVoice, SentNoise);
	}
}

// Bounded history for the Live hardware panel. No strings in the control loop.
class GRAY_VoiceTrace
{
	static const int CAPACITY = 128;
	protected ref array<ref GRAY_VoiceTick> m_aTicks = {};
	protected int m_iNext;
	int Count;

	//------------------------------------------------------------------------------------------------
	void GRAY_VoiceTrace()
	{
		for (int i = 0; i < CAPACITY; i++)
			m_aTicks.Insert(new GRAY_VoiceTick());
	}

	//------------------------------------------------------------------------------------------------
	GRAY_VoiceTick Record(float now, GRAY_RadioField field, int state, int changes)
	{
		GRAY_VoiceTick tick = m_aTicks[m_iNext];
		GRAY_RadioResponse voice = field.Response;
		GRAY_RadioCircuit circuit = voice.Circuit;
		GRAY_FieldLink owner = field.Heard();
		tick.At = now;
		tick.State = state;
		tick.Active = field.Meter.Active;
		tick.Handoffs = changes;
		tick.Held = field.Held;
		tick.Chain = voice.Chain;
		tick.Digital = voice.Digital;
		tick.Tx = GRAY_RadioHardware.UNKNOWN;
		tick.Rx = GRAY_RadioHardware.UNKNOWN;
		tick.Output = circuit.Output;
		tick.Lead = GRAY_LinkReport.ALONE;
		tick.OwnerAge = -1;
		tick.Foreign = false;
		if (owner)
		{
			tick.Lead = owner.Reception.Lead;
			tick.OwnerAge = now - owner.Last;
			tick.Foreign = owner.Reception.Foreign;
			tick.Tx = owner.TxModel;
			tick.Rx = owner.RxModel;
		}
		tick.Quality = voice.Input;
		tick.Voice = voice.Voice;
		tick.Noise = voice.Noise;
		tick.Burst = voice.Burst;
		tick.Valid = circuit.Parts.Valid;
		tick.Hiss = circuit.Parts.Hiss;
		tick.Clicks = circuit.Parts.Clicks;
		tick.Rival = circuit.Parts.Rival;
		tick.Motion = circuit.Motion;
		tick.Tilt = voice.StaticMix;
		tick.Dip = voice.Dip;
		tick.Gap = voice.Gap;
		tick.Run = circuit.Run;
		tick.Writes = field.Meter.Writes;
		m_iNext = (m_iNext + 1) % CAPACITY;
		Count = Math.Min(Count + 1, CAPACITY);
		return tick;
	}

	//------------------------------------------------------------------------------------------------
	bool Save(float now)
	{
		if (!Count)
			return true;
		string path = "$profile:RadioVoiceTraceV2.csv";
		bool header = !FileIO.FileExists(path);
		FileHandle file = FileIO.OpenFile(path, FileMode.APPEND);
		if (!file)
			return false;
		if (header)
			file.WriteLine("snapshot_ms,world_ms,state,active,handoffs,held,chain,digital,tx_model,rx_model,output,lead_db,q,voice,noise,burst_gain,parts_valid,hiss_share,click_share,rival_share,motion,noise_tilt,dip,gap,loss_run,writes,packet_age_ms,owner_age_ms,challenge_ms,intercom,foreign_rival,sent_voice,sent_noise");
		for (int i = 0; i < Count; i++)
		{
			int index = (m_iNext + CAPACITY - Count + i) % CAPACITY;
			file.WriteLine(m_aTicks[index].Row(now));
		}
		file.Close();
		return true;
	}
}
#endif

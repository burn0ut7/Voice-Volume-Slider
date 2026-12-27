#ifdef ENABLE_DIAG
// Workbench only. A matching caller number can be shown on the local panel.
// No identities, tuning, locations or audio go to the file.
class GRAY_DuplexTick
{
	float At;
	bool Full;
	bool Interference;
	bool Keyed;
	bool Rack;
	bool Shared;
	int Stops;
	int Concurrent;
	int Active;
	int Others;
	int Anonymous;
	int Selected;
	int Rival;
	bool Heard;
	bool Held;
	bool Open;
	bool Latched;
	float Signal;
	float Floor;
	float Lead;
	float Ratio;
	float Quality;
	// Requested speech amplitudes before user volume and the native
	// per-body marker. Never infer a voice for an anonymous carrier.
	float SelectedGain;
	float RivalGain;

	//------------------------------------------------------------------------------------------------
	void Sample(float now, GRAY_RadioField field, GRAY_RadioDuplex policy)
	{
		At = now;
		Full = GRAY_RadioDuplex.FullDuplex();
		Interference = GRAY_Features.Enabled(GRAY_Features.RADIO_INTERFERENCE);
		Keyed = policy.Transmitting;
		Rack = policy.CrewKeyed;
		Shared = policy.Unresolved;
		Stops = policy.Blocks;
		Concurrent = policy.Concurrent;
		Active = 0;
		Others = 0;
		Anonymous = 0;
		Selected = 0;
		Rival = 0;
		Heard = false;
		Held = false;
		Open = false;
		Latched = false;
		Signal = 0;
		Floor = 0;
		Lead = GRAY_LinkReport.ALONE;
		Ratio = GRAY_LinkReport.ALONE;
		Quality = 0;
		SelectedGain = 0;
		RivalGain = 0;
		if (!field)
			return;
		Active = field.Meter.Active;
		GRAY_FieldLink link = field.Heard();
		if (!link || !link.Reception.Ready)
			return;
		Heard = true;
		Selected = link.Sender;
		Signal = link.Reception.Signal;
		Floor = link.Reception.Floor;
		Quality = field.Response.Input;
		Open = field.Response.Open;
		Held = field.Held;
		Others = field.Rivals.Count;
		Anonymous = field.Rivals.Hidden;
		Rival = field.Rivals.Other;
		Lead = link.Reception.Lead;
		Ratio = link.Reception.CarrierInterference;
		SelectedGain = link.Share;
		if (field.Collision && Rival)
		{
			field.LostBy(Rival, link.Dial, link.KHz, now, RivalGain);
			Latched = GRAY_RadioCapture.Suppressed(RivalGain);
		}
	}

	//------------------------------------------------------------------------------------------------
	string Row(float now)
	{
		string text = string.Format("%1,%2,%3,%4,%5,%6", now, At, Full, Interference, Keyed, Shared);
		text += string.Format(",%1,%2,%3,%4,%5,%6", Rack, Stops, Concurrent, Active, Others, Anonymous);
		text += string.Format(",%1,%2,%3,%4,%5", Heard, Held, Open, Latched, Others > 0 && !Rival);
		return text + string.Format(",%1,%2,%3,%4,%5,%6,%7", Signal, Floor, Lead, Ratio, Quality, SelectedGain, RivalGain);
	}

	//------------------------------------------------------------------------------------------------
	string State()
	{
		if (!Heard)
		{
			if (Active)
				return "Shared or awaiting path";
			if ((Keyed || Rack) && !Full)
				return "Transmitting   /   set closed";
			return "Listening";
		}
		if (!Open)
			return "Gate closed";
		if (!Others)
			return "No modeled rival";
		if (Lead < 0)
			return "Rival stronger";
		if (Latched)
			return "Captured   /   rival muted";
		if (Held)
			return "Contested   /   EQ held";
		if (Ratio < GRAY_RadioCapture.WINDOW_DB)
			return "Contested";
		return "Capture";
	}
}

// The debug panel owns the recorder. Never allocate this during ordinary play.
class GRAY_DuplexTrace
{
	static const int CAPACITY = 128;
	protected ref array<ref GRAY_DuplexTick> m_Samples = {};
	protected int m_Index;
	protected float m_Next;
	int Count;
	GRAY_DuplexTick Latest;
	GRAY_DuplexTick LastClash;

	//------------------------------------------------------------------------------------------------
	void GRAY_DuplexTrace()
	{
		for (int i = 0; i < CAPACITY; i++)
			m_Samples.Insert(new GRAY_DuplexTick());
	}

	//------------------------------------------------------------------------------------------------
	void Read(float now, GRAY_RadioField field, GRAY_RadioDuplex policy)
	{
		if (Latest && now < m_Next && now >= Latest.At && policy.Transmitting == Latest.Keyed && policy.CrewKeyed == Latest.Rack)
			return;
		m_Next = now + GRAY_RadioResponse.STEP;
		Latest = m_Samples[m_Index];
		if (Latest == LastClash)
			LastClash = null;
		Latest.Sample(now, field, policy);
		if (Latest.Others)
			LastClash = Latest;
		m_Index = (m_Index + 1) % CAPACITY;
		Count = Math.Min(CAPACITY, Count + 1);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_DuplexTick At(int index)
	{
		return m_Samples[(m_Index + CAPACITY - Count + index) % CAPACITY];
	}

	//------------------------------------------------------------------------------------------------
	void Save(float now)
	{
		string file = "$profile:RadioDuplexV2.csv";
		bool header = !FileIO.FileExists(file);
		FileHandle output = FileIO.OpenFile(file, FileMode.APPEND);
		if (!output)
		{
			GRAY_VoiceLog.Warn("duplex.export", "Cannot open RadioDuplexV2.csv");
			return;
		}
		if (header)
			output.WriteLine("snapshot_ms,world_ms,full_duplex,interference,ptt,shared_unmarked,crew_rack,blocked_callbacks,concurrent_callbacks,active,interferers,anonymous,measured,held,open,reject_weaker,strongest_anonymous,wanted_dbm,floor_dbm,lead_db,c_to_i_db,quality,selected_gain,rival_gain");
		for (int i = 0; i < Count; i++)
			output.WriteLine(At(i).Row(now));
		output.Close();
	}
}
#endif

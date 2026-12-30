#ifdef ENABLE_DIAG
// One sender and channel in a nonempty measurement interval. Only the
// most recent link gets a path calculation. Never infer missing packets.
class GRAY_RadioReception
{
	int Sender;
	int KHz;
	int Window;
	int Links;
	int Count;
	float First;
	float Last;
	float Measured;
	float Low;
	float High;
	float Sum;
	string Status;
	string Model;
	float Predicted;
	float Margin;
	bool Open;

	//------------------------------------------------------------------------------------------------
	void Start(int sender, int khz, float now)
	{
		Sender = sender;
		KHz = khz;
		First = now;
		Count = 0;
		Low = 1;
		High = 0;
		Sum = 0;
		Model = "";
		Predicted = -1;
	}

	//------------------------------------------------------------------------------------------------
	void Add(float quality, float now)
	{
		Last = now;
		Low = Math.Min(Low, quality);
		High = Math.Max(High, quality);
		Sum += quality;
		Count++;
	}

	//------------------------------------------------------------------------------------------------
	void Compare(GRAY_RadioExperiment link)
	{
		Status = "Paired";
		Model = GRAY_RadioExperiment.Name(link.Model, link.Ridges);
		Predicted = link.Quality;
		Margin = link.Margin;
		Open = link.Open;
	}
}

class GRAY_RadioTraffic
{
	static const int CAPACITY = 120;
	static const int MAX_LINKS = 16;
	protected ref array<ref GRAY_RadioReception> m_Rows = {};
	protected int m_iNext;
	protected int m_iPending;
	protected int m_iWindow;
	int Count;
	int Callbacks;
	int Paired;
	int NoBody;
	int Overflow;

	//------------------------------------------------------------------------------------------------
	protected int Index(int back)
	{
		return (m_iNext + CAPACITY - 1 - back) % CAPACITY;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_RadioReception Recent(int back)
	{
		return m_Rows[Index(back)];
	}

	//------------------------------------------------------------------------------------------------
	void Observe(int sender, int khz, float quality, float now)
	{
		Callbacks++;
		for (int i = 0; i < m_iPending; i++)
		{
			GRAY_RadioReception row = Recent(i);
			if (row.Sender == sender && row.KHz == khz)
			{
				row.Add(quality, now);
				// Keep the last callback first even when senders interleave.
				for (int j = i; j > 0; j--)
					m_Rows.SwapItems(Index(j), Index(j - 1));
				return;
			}
		}

		if (m_iPending == MAX_LINKS)
		{
			Overflow++;
			return;
		}
		if (Count < CAPACITY)
		{
			m_Rows.Insert(new GRAY_RadioReception());
			Count++;
		}
		GRAY_RadioReception next = m_Rows[m_iNext];
		next.Start(sender, khz, now);
		next.Add(quality, now);
		m_iNext = (m_iNext + 1) % CAPACITY;
		m_iPending++;
	}

	//------------------------------------------------------------------------------------------------
	// Called at the diagnostic tick, even if Locate could not resolve the sender.
	void Finish(float now, int sender, int khz, string status, GRAY_RadioExperiment link)
	{
		if (!m_iPending)
			return;
		m_iWindow++;
		for (int i = 0; i < m_iPending; i++)
		{
			GRAY_RadioReception row = Recent(i);
			row.Window = m_iWindow;
			row.Links = m_iPending;
			row.Measured = now;
			if (row.Sender != sender || row.KHz != khz)
				row.Status = "Other link";
			else if (status != "")
			{
				row.Status = status;
				if (status == "No body")
					NoBody += row.Count;
			}
			else
			{
				row.Compare(link);
				Paired += row.Count;
			}
		}
		m_iPending = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Window number joins concurrent links without exporting player identifiers.
	string Export(float now)
	{
		if (!Count)
			return "No traffic";
		string filename = "$profile:RadioReception.csv";
		bool header = !FileIO.FileExists(filename);
		FileHandle file = FileIO.OpenFile(filename, FileMode.APPEND);
		if (!file)
			return "Write failed";

		if (header)
			file.WriteLine("export_s,window,links,age_ms,first_to_tick_ms,last_to_tick_ms,khz,callbacks,native_min,native_mean,native_max,status,model,margin_db,open,predicted_q,overflow_total");
		for (int i = Count - 1; i >= 0; i--)
		{
			GRAY_RadioReception row = Recent(i);
			string line = string.Format("%1,%2,%3,%4,%5,%6,", now * 0.001, row.Window, row.Links, now - row.Measured, row.Measured - row.First, row.Measured - row.Last);
			line += string.Format("%1,%2,%3,%4,%5,%6,%7,", row.KHz, row.Count, row.Low, row.Sum / row.Count, row.High, row.Status, row.Model);
			if (row.Predicted >= 0)
				line += string.Format("%1,%2,%3", row.Margin, row.Open, row.Predicted);
			else
				line += ",,";
			file.WriteLine(line + "," + Overflow.ToString());
		}
		file.Close();
		return "Saved   " + Count.ToString();
	}
}
#endif

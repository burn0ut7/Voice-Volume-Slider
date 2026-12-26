// Listener-side parameters for the Hardware trial. One instance per receiver.
// Keep model inputs separate from the audition settings below. No PCM access.
class GRAY_RadioCircuit
{
	static const int DIGITAL_PROBE = 5;
	static const int MAX_RUN = 3;

	ref GRAY_FMParts Parts = new GRAY_FMParts();
	int Output;
	int Source;
	float LowCut;
	float Limiter;
	float Post;
	float Deemphasis;
	float Mismatch;
	float Motion;
	float Impulse;
	float Collision;
	float DipGain = 1;
	int Damaged;
	int Run;
	protected int m_iTx = -1;
	protected int m_iRx = -1;
	protected int m_iFrame = -1;
	protected float m_fBaseGrain;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		Parts.Clear();
		Output = 0;
		Source = 0;
		LowCut = 0;
		Limiter = 0;
		Post = 0;
		Deemphasis = 0;
		Mismatch = 0;
		Motion = 0;
		Impulse = 0;
		Collision = 0;
		DipGain = 1;
		Damaged = 0;
		Run = 0;
		m_iTx = -1;
		m_iRx = -1;
		m_iFrame = -1;
		m_fBaseGrain = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Shared with Balanced so transmitter and receiver profiles cannot drift.
	static float Shelf(int family)
	{
		if (family == GRAY_RadioResponse.CLASSIC)
			return 0.70;
		if (family == GRAY_RadioResponse.MODERN)
			return 0.28;
		return 0.45;
	}

	//------------------------------------------------------------------------------------------------
	static float ClipMix(int family)
	{
		if (family == GRAY_RadioResponse.CLASSIC)
			return 0.96;
		if (family == GRAY_RadioResponse.MODERN)
			return 0.82;
		return 0.90;
	}

	//------------------------------------------------------------------------------------------------
	// The same three families drive both ends. Deviation and receiver bandwidth
	// determine how much of the nominal FM excursion fits inside the passband.
	void Tune(int tx, int rx, int sender, int listener, bool digital)
	{
		if (tx == m_iTx && rx == m_iRx)
			return;
		m_iTx = tx;
		m_iRx = rx;
		LowCut = 0.74;
		Limiter = ClipMix(sender);
		Deemphasis = Shelf(listener);
		m_fBaseGrain = 0.08;
		if (sender == GRAY_RadioResponse.CLASSIC)
		{
			LowCut = 0.95;
			m_fBaseGrain = 0.12;
		}
		else if (sender == GRAY_RadioResponse.MODERN)
		{
			LowCut = 0.55;
			m_fBaseGrain = 0.05;
		}

		if (digital)
		{
			Deemphasis = 0;
			Limiter = 0;
			return;
		}

		float swing = GRAY_RadioHardware.SWING[tx];
		float room = GRAY_RadioHardware.BAND[rx] * 0.5 - GRAY_RadioHardware.SPEECH;
		Mismatch = Math.Clamp(1 - room / swing, 0, 1);
		// Color only. The RF calculation already includes the lost deviation.
		Post = 0.60 + 0.40 * Mismatch;
	}

	//------------------------------------------------------------------------------------------------
	// Incorporate the measured fade spread and estimated dip rate only once.
	// A stationary path and a moving path with no observed spread stay steady.
	void Movement(float swing, float rate)
	{
		Motion = Math.Clamp(swing / 6, 0, 1) * Math.Clamp(rate / 4, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	// Fixed-Q probes isolate a cause in the lab. Zero means actual field data
	// or the legacy Q fallback for a preview without a hardware solve.
	void Probe(int source)
	{
		Source = source;
		if (!source)
			return;
		Parts.Set(1, 0, 0);
		if (source == 2)
			Parts.Set(0, 1, 0);
		else if (source == 3)
			Parts.Set(0, 0, 1);
		else if (source == 4)
			Movement(6, 4);
	}

	//------------------------------------------------------------------------------------------------
	// Split the noise texture, never the signal budget. The click share controls
	// isolated peaks. Near equal carriers use a rougher, less bright texture.
	void Shape(float weak, float rival)
	{
		float clicks = weak;
		float competing = rival;
		if (Parts.Valid)
		{
			clicks = Parts.Clicks;
			competing = Parts.Rival;
		}
		Collision = competing * Math.Max(weak, rival);
		Impulse = weak * Math.Clamp(clicks + 0.35 * Motion, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	// A soft first loss and progressively less information on adjacent losses.
	// Each slot is classified once even when a control arrives late. No replay.
	bool Frame(int elapsed, float quality, bool below)
	{
		int frame = (elapsed - 120) / GRAY_RadioResponse.LOSS_SLOT;
		if (below || elapsed < 120)
		{
			Run = 0;
			m_iFrame = -1;
		}
		else if (frame != m_iFrame)
		{
			if (frame != m_iFrame + 1)
				Run = 0;
			m_iFrame = frame;
			float knee = GRAY_RadioResponse.DIGITAL_KNEE;
			float risk = Math.Clamp((knee - quality) / (knee - GRAY_RadioResponse.DIGITAL_FLOOR), 0, 1);
			bool damaged = GRAY_RadioResponse.Rank(frame) + 0.5 < 100 * GRAY_RadioResponse.MAX_LOSS_RATE * risk * risk;
#ifdef ENABLE_DIAG
			// Isolate a single, double and triple damaged slot on clear lab speech.
			if (Source == DIGITAL_PROBE)
				damaged = frame == 5 || (frame >= 14 && frame <= 15) || (frame >= 25 && frame <= 27);
#endif
			if (damaged)
			{
				Run = Math.Min(Run + 1, MAX_RUN);
				Damaged++;
			}
			else
				Run = 0;
		}
		DipGain = 1;
		if (Run == 1)
			DipGain = 0.52;
		else if (Run == 2)
			DipGain = 0.26;
		else if (Run >= MAX_RUN)
			DipGain = 0;
		Post = 0.30 + (1 - DipGain) * 0.70;
		return Run > 0;
	}

	//------------------------------------------------------------------------------------------------
	float Grain()
	{
		return m_fBaseGrain + (1 - DipGain) * 0.16;
	}

#ifdef ENABLE_DIAG
	//------------------------------------------------------------------------------------------------
	string OutputName()
	{
		string names[4] = {"Radio", "Handset", "Headset", "Panel"};
		return names[Output];
	}

	//------------------------------------------------------------------------------------------------
	static string Columns()
	{
		return ",output,probe,parts_valid,hiss_share,click_share,rival_share,motion,impulse,collision_mix,low_cut,limiter,post_lp,deemphasis,mismatch,damaged_slots,loss_run,dip_gain";
	}

	//------------------------------------------------------------------------------------------------
	string Values()
	{
		string line = string.Format(",%1,%2,%3,%4,%5,%6", Output, Source, Parts.Valid, Parts.Hiss, Parts.Clicks, Parts.Rival);
		line += string.Format(",%1,%2,%3,%4,%5,%6", Motion, Impulse, Collision, LowCut, Limiter, Post);
		return line + string.Format(",%1,%2,%3,%4,%5", Deemphasis, Mismatch, Damaged, Run, DipGain);
	}
#endif
}

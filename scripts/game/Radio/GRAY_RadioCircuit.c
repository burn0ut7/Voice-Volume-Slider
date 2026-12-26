// One local receiver. The RF solve owns reach. These coefficients shape
// decoded speech and receiver noise only, with no access to PCM or codec bits.
class GRAY_RadioCircuit
{
	static const int DIGITAL_PROBE = 5;
	static const int MAX_RUN = 3;
	static const int BLOCK_MS = 60;
	static const int ACQUIRE_MS = 120;
	static const int SYNC_MS = 6 * BLOCK_MS;

	ref GRAY_FMParts Parts = new GRAY_FMParts();
	int Output;
	int Source;
	int Seed;
	float LowCut;
	float MicHz;
	float Preemphasis;
	float RiseDb;
	float Limiter;
	float Post;
	float SpeechHz;
	float Deemphasis;
	float Roughness;
	float BeatHz;
	float Spikes;
	float Smear;
	float Mismatch;
	float Motion;
	float BelowGate;
	float Impulse;
	float Collision;
	float DipGain = 1;
	int Damaged;
	int Run;
	protected int m_iTx = -1;
	protected int m_iRx = -1;
	protected int m_iFrame = -1;
	protected int m_iSyncSlot;
	protected int m_iErased = -1;
	protected float m_fBaseGrain;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		Parts.Clear();
		Output = 0;
		Source = 0;
		Seed = 0;
		LowCut = 0;
		MicHz = 230;
		Preemphasis = 0;
		RiseDb = 5;
		Limiter = 0;
		Post = 0;
		SpeechHz = 3200;
		Deemphasis = 0;
		Roughness = 0;
		BeatHz = 75;
		Spikes = 0;
		Smear = 0;
		Mismatch = 0;
		Motion = 0;
		BelowGate = 0;
		Impulse = 0;
		Collision = 0;
		DipGain = 1;
		Damaged = 0;
		Run = 0;
		m_iTx = -1;
		m_iRx = -1;
		m_iFrame = -1;
		m_iSyncSlot = 0;
		m_iErased = -1;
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
	// Repeatable per receiver, different on re-key. The lab leaves Seed at
	// zero to line up takes. Keep products inside signed 32-bit arithmetic.
	protected float Draw(int slot, int salt)
	{
		int n = ((slot & 65535) + Seed + salt) & 65535;
		n = ((n ^ (n >> 7)) * 1973) & 65535;
		n = ((n ^ (n >> 9)) * 13849) & 65535;
		int value = (n ^ (n >> 8)) & 1023;
		return value / 1024.0;
	}

	//------------------------------------------------------------------------------------------------
	// Audio bandwidth is distinct from RF channel spacing. These are listening
	// presets around the speech band, not measured transfer functions.
	protected float SpeechBand(int model)
	{
		switch (model)
		{
			case GRAY_RadioHardware.PRC77:
				return 3150;
			case GRAY_RadioHardware.R148:
				return 3000;
			case GRAY_RadioHardware.R107M:
				return 3850;
			case GRAY_RadioHardware.RF10:
				return 4050;
			case GRAY_RadioHardware.FM25:
				return 3200;
			case GRAY_RadioHardware.FM12:
				return 2650;
		}
		return 3050;
	}

	//------------------------------------------------------------------------------------------------
	void Tune(int tx, int rx, int sender, int listener, bool digital)
	{
		if (tx == m_iTx && rx == m_iRx)
			return;
		m_iTx = tx;
		m_iRx = rx;
		MicHz = 230;
		LowCut = 0.74;
		Limiter = ClipMix(sender);
		Preemphasis = Shelf(sender);
		RiseDb = 5;
		Deemphasis = 0.25;
		m_fBaseGrain = 0.16;
		if (sender == GRAY_RadioResponse.CLASSIC)
		{
			LowCut = 0.95;
			m_fBaseGrain = 0.19;
		}
		else if (sender == GRAY_RadioResponse.MODERN)
		{
			LowCut = 0.55;
			m_fBaseGrain = 0.11;
		}
		if (digital)
		{
			// Keep some lower vowel energy before the receiver earpiece.
			MicHz = 175;
			Preemphasis = 0;
			Deemphasis = 0;
			Limiter = 0;
			return;
		}

		// Different modulation responses even within a family. The R-107M
		// is approximately flat. RF-10 falls off at the low end. The R-148
		// and generic land mobile sets use paired shelves around the limiter.
		if (tx == GRAY_RadioHardware.PRC77)
		{
			LowCut = 0.95;
			MicHz = 295;
		}
		else if (tx == GRAY_RadioHardware.R107M || tx == GRAY_RadioHardware.RF10)
		{
			Preemphasis = 0;
			MicHz = 245;
			LowCut = 1;
			if (tx == GRAY_RadioHardware.RF10)
				MicHz = 395;
		}
		else if (tx == GRAY_RadioHardware.R148 || sender == GRAY_RadioResponse.MODERN)
		{
			LowCut = 1;
			MicHz = 275;
			RiseDb = 13;
			Preemphasis = 1;
		}
		if (rx == GRAY_RadioHardware.R107M || rx == GRAY_RadioHardware.RF10)
			Deemphasis = 0;
		else if (rx == GRAY_RadioHardware.R148 || listener == GRAY_RadioResponse.MODERN)
			Deemphasis = 1;

		float swing = GRAY_RadioHardware.SWING[tx];
		float room = GRAY_RadioHardware.BAND[rx] * 0.5 - GRAY_RadioHardware.SPEECH;
		Mismatch = Math.Clamp(1 - room / swing, 0, 1);
		// Keep speech level steady. The RF calculation already accounts for
		// lost deviation when a wide transmitter meets a narrow receiver.
		SpeechHz = SpeechBand(tx) * (1 - 0.22 * Mismatch);
		Post = 0.90 + 0.10 * Mismatch;
	}

	//------------------------------------------------------------------------------------------------
	// Incorporate the measured fade spread and estimated dip rate only once.
	// A stationary path and a moving path with no observed spread stay steady.
	void Movement(float swing, float rate)
	{
		Motion = Math.Clamp(swing / 1.5, 0, 1) * Math.Clamp(rate / 4, 0, 1);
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
	void Shape(float weak, float rival, int slot)
	{
		float clicks = weak;
		float competing = rival;
		if (Parts.Valid)
		{
			clicks = Parts.Clicks;
			competing = Parts.Rival;
		}
		Collision = competing * Math.Max(weak, rival);
		Impulse = weak * Math.Clamp(clicks + 0.50 * Motion, 0, 1);
		// Co-channel capture sounds rough even when both carriers are strong.
		// Modulate only available speech. No tone, extra caller or second fade.
		if (Collision > 0.03)
		{
			// The control port saturates at about 100 Hz in Workbench.
			// This is audible flutter, not the RF carrier separation.
			Roughness = Collision * (0.43 + 0.47 * Draw(slot / 2, 3241));
			BeatHz = 28 + 65 * Draw(slot / 3, 9097);
		}
	}

	//------------------------------------------------------------------------------------------------
	// One control interval at most, with at least one quiet interval between
	// impulses. Threshold clicks are separate from continuous co-channel noise.
	float Peak(int slot)
	{
		if (Impulse <= 0 || Draw(slot, 173) >= 0.28 * Impulse || Draw(slot - 1, 173) < 0.28)
			return 0;
		return Impulse * (0.8 + 1.4 * Draw(slot, 7621));
	}

	//------------------------------------------------------------------------------------------------
	// A cold start can miss the first sync burst. After full loss of lock,
	// rejoin on the next opportunity in this call, without buffering speech.
	// Six 60 ms bursts follow the DMR voice cadence. The miss curve is a
	// listening model, independent of the RF solver and the engine codec.
	void Unlock(int elapsed)
	{
		m_iSyncSlot = elapsed / SYNC_MS + 1;
		m_iFrame = -1;
		Run = 0;
		DipGain = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Waiting()
	{
		return m_iSyncSlot > 0;
	}

	//------------------------------------------------------------------------------------------------
	// The propagation layer supplies a separate impulse level. Give it
	// receiver-local variation without advancing the simulation's RNG.
	float Pulse(int elapsed, float size)
	{
		return size * (0.35 + 0.65 * Draw(elapsed / GRAY_RadioResponse.STEP, 4987));
	}

	//------------------------------------------------------------------------------------------------
	void Erase(int elapsed)
	{
		m_iErased = elapsed / BLOCK_MS;
		DipGain = 0;
		Smear = 0;
		Roughness = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Erased(int elapsed)
	{
		return m_iErased == elapsed / BLOCK_MS;
	}

	//------------------------------------------------------------------------------------------------
	bool MissedSync(int elapsed, float quality, bool below)
	{
		if (m_iSyncSlot < 0)
			return false;
		int slot = elapsed / SYNC_MS;
		if (slot < m_iSyncSlot)
			return true;

		float risk = Math.Clamp((0.42 - quality) / 0.16, 0, 1);
		if (below || Draw(slot, 22531) < 0.48 * risk * risk)
		{
			m_iSyncSlot = slot + 1;
			return true;
		}
		m_iSyncSlot = -1;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A soft first loss and progressively less information on adjacent losses.
	// Each slot is classified once even when a control arrives late. No replay.
	bool Frame(int elapsed, float quality, bool below)
	{
		int frame = (elapsed - ACQUIRE_MS) / BLOCK_MS;
		if (below || elapsed < ACQUIRE_MS)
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
			// A two-state erasure model. At fixed Q, persistence groups the
			// losses without raising the long-run target fraction. A good
			// link immediately escapes the bad state at a block boundary.
			float persistence = 0.50 * risk;
			float chance = GRAY_RadioResponse.MAX_LOSS_RATE * risk * risk * (1 - persistence);
			if (Run)
				chance += persistence;
			bool damaged = Draw(frame, 4343) < chance;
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
			DipGain = 0.42;
		else if (Run == 2)
			DipGain = 0.15;
		else if (Run >= MAX_RUN)
			DipGain = 0;
		// Damage affects the surviving speech, never the silent gap.
		Post = 1;
		SpeechHz = 3050;
		if (Run && DipGain > 0)
		{
			SpeechHz = 2800 - 650 * Run;
			Smear = 0.58 + 0.16 * Run;
			BeatHz = 49 + 48 * Draw(frame, 1901);
			Roughness = 0.36 + 0.25 * Run;
		}
		return Run > 0;
	}

	//------------------------------------------------------------------------------------------------
	float Grain()
	{
		return m_fBaseGrain + (1 - DipGain) * 0.44;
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
		return ",output,probe,parts_valid,hiss_share,click_share,rival_share,motion,impulse,collision_mix,low_cut,limiter,post_lp,deemphasis,mismatch,damaged_slots,loss_run,dip_gain,speech_hz,beat_hz,roughness,below_gate,voice_seed,mic_hz,rise_db,spikes,smear";
	}

	//------------------------------------------------------------------------------------------------
	string Values()
	{
		string line = string.Format(",%1,%2,%3,%4,%5,%6", Output, Source, Parts.Valid, Parts.Hiss, Parts.Clicks, Parts.Rival);
		line += string.Format(",%1,%2,%3,%4,%5,%6", Motion, Impulse, Collision, LowCut, Limiter, Post);
		line += string.Format(",%1,%2,%3,%4,%5", Deemphasis, Mismatch, Damaged, Run, DipGain);
		line += string.Format(",%1,%2,%3,%4,%5", SpeechHz, BeatHz, Roughness, BelowGate, Seed);
		return line + string.Format(",%1,%2,%3,%4", MicHz, RiseDb, Spikes, Smear);
	}
#endif
}

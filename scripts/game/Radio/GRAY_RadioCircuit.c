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
	protected int m_iChange;
	protected float m_fDensity;
	protected int m_iClick = -1;
	protected int m_iWidth;
	protected float m_fStrength;
	protected float m_fColour;
	protected int m_iNextBeat;
	protected float m_fBeat;
	protected float m_fDepth;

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
		m_iChange = 0;
		m_fDensity = 0;
		m_iClick = -1;
		m_iWidth = 0;
		m_fStrength = 0;
		m_fColour = 0;
		m_iNextBeat = 0;
		m_fBeat = 0;
		m_fDepth = 0;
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
	// Repeatable per receiver, different on re-key. A lab comparison
	// shares one seed. Keep products inside signed 32-bit arithmetic.
	protected float Draw(int slot, int salt)
	{
		int value = GRAY_RadioSeed.Mix((slot & 65535) + Seed + salt) & 1023;
		return value / 1024.0;
	}

	//------------------------------------------------------------------------------------------------
	// Mix the interval with the call before drawing. Adjacent call seeds
	// must not just slide the same pattern forward by one control tick.
	protected float NoiseDraw(int slot, int salt)
	{
		int key = ((slot & 65535) * 4051) ^ ((Seed & 65535) * 353) ^ (slot >> 11);
		key = key ^ (key >> 10);
		return Draw(key & 65535, salt);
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
			case GRAY_RadioHardware.ASIP:
				return 3000;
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
		// Modulate existing audio. No tone, extra caller or second fade.
		if (Collision > 0.03 && rival > 0)
		{
			// The offset between two real oscillators is unknown. Let a
			// local flutter wander within the measured 100 Hz control range.
			if (slot >= m_iNextBeat)
			{
				m_fDepth = 0.35 + 0.64 * NoiseDraw(slot, 3241);
				m_fBeat = 30 + 66 * NoiseDraw(slot, 9097);
				m_iNextBeat = slot + 1 + Math.Floor(NoiseDraw(slot, 5633) * 7);
			}
			Roughness = Collision * m_fDepth * rival;
			BeatHz = m_fBeat;
		}
	}

	//------------------------------------------------------------------------------------------------
	// A near tie can tear through the pauses too. Use only the strongest
	// power difference for the crossover, and the interference fraction
	// for its depth. Neither opens the gate or admits a second voice.
	float DoubleKey(float lead)
	{
		if (Collision <= 0.03 || Math.AbsFloat(lead) >= 1.8)
			return 1;
		float near = 1 - Math.AbsFloat(lead) / 1.8;
		float mix = Collision * near * near * (3 - 2 * near);
		Roughness += (1 - Roughness) * 0.71 * mix;
		BeatHz += (66 - 0.67 * BeatHz) * mix;
		Spikes = 0.45 * mix;
		// Compensate the modulated noise path. Small variations follow
		// the same hold as the flutter, instead of adding a second clock.
		return 1 + mix * (1.75 + 0.52 * m_fDepth);
	}

	//------------------------------------------------------------------------------------------------
	// A steady, marginal FM signal can be quiet for a while, then break up
	// in clusters. A peak lasts one to three intervals and decays in place.
	// Evaluate only the present slot. Never repay missed ticks with clicks.
	float Peak(int slot)
	{
		if (Impulse <= 0)
		{
			m_iWidth = 0;
			return 0;
		}
		if (slot >= m_iChange)
		{
			float band = NoiseDraw(slot, 4403);
			m_fDensity = 0.038 + 0.45 * band * band;
			m_iChange = slot + 5 + Math.Floor(NoiseDraw(slot, 15149) * 29);
		}
		int age = slot - m_iClick;
		if (!m_iWidth || age > m_iWidth)
		{
			if (NoiseDraw(slot, 173) >= m_fDensity * Impulse)
				return 0;
			m_iClick = slot;
			age = 0;
			float width = NoiseDraw(slot, 11743);
			m_iWidth = 1;
			if (width > 0.64)
				m_iWidth = 2;
			if (width > 0.90)
				m_iWidth = 3;
			float drive = NoiseDraw(slot, 7621);
			// Round off the loudest attacks without making every peak
			// the same size. Keep room for the background between them.
			m_fStrength = 0.46 + drive * (1.83 - 0.29 * drive) * Math.Sqrt(drive);
			m_fColour = NoiseDraw(slot, 2777);
		}
		if (age >= m_iWidth)
			return 0;
		float decay = 1;
		if (age == 1)
			decay = 0.52;
		else if (age == 2)
			decay = 0.22;
		Spikes = Math.Max(Spikes, (0.62 + 0.37 * m_fColour) * decay);
		return Impulse * m_fStrength * decay;
	}

	//------------------------------------------------------------------------------------------------
	int ClickSlot()
	{
		return m_iClick;
	}

	//------------------------------------------------------------------------------------------------
	float ClickTilt()
	{
		return 0.43 + 0.17 * m_fColour;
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
		return size * (0.35 + 0.65 * NoiseDraw(elapsed / GRAY_RadioResponse.STEP, 4987));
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
			bool damaged = NoiseDraw(frame, 4343) < chance;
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
		if (Run >= MAX_RUN)
			DipGain = 0;
		// Damage affects the surviving speech, never the silent gap.
		Post = 1;
		SpeechHz = 3050;
		if (Run && DipGain > 0)
		{
			// The remaining fragment may be quite clear or almost gone.
			// Hold its detail for the block, even with several updates.
			float detail = NoiseDraw(frame, 10691);
			DipGain = 0.29 + 0.25 * detail;
			if (Run == 2)
				DipGain = 0.08 + 0.14 * detail;
			SpeechHz = 2800 - 650 * Run;
			Smear = 0.75 + 0.12 * Run - 0.23 * detail;
			BeatHz = 49 + 48 * NoiseDraw(frame, 1901);
			Roughness = 0.48 + 0.22 * Run - 0.18 * detail;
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

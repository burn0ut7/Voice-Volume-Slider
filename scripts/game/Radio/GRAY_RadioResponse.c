// One listener's envelope. The inputs are quality fractions, not measured BER.
// Advance in milliseconds on a bounded control clock, never per audio sample.
class GRAY_RadioResponse
{
	static const int PATROL = 2;
	static const int CLASSIC = 4;
	static const int MODERN = 5;
	static const int STEP = 25;
	// Keep the diagnostic indices stable for matched listening trials.
	static const int SPEAKER = 1;
	static const int LIGHT = 2;
	static const int DYNAMIC = 3;
	static const int BALANCED = 4;
	static const int HARDWARE = 5;
	ref GRAY_RadioCircuit Circuit = new GRAY_RadioCircuit();
	int TxModel;
	int RxModel;
	// Audition settings. Slot lengths follow the existing control clock.
	static const int LOSS_SLOT = 2 * STEP;
	static const float DIGITAL_KNEE = 0.50;
	static const float DIGITAL_OPEN = 0.26;
	static const float DIGITAL_FLOOR = 0.14;
	static const float MAX_LOSS_RATE = 0.45;
	static const float SOFT_GAIN = 0.32;
	static const float GRAIN_MIX = 0.12;
	static const float STATIC_MIX = 0.48;
	static const float STATIC_TRIM = 0.42;
	static const float AIR_PAD = 0.354813; // -9 dB ahead of the live 20 dB clipper
	static const float QUIET = 0.501187; // -6 dB of residual hiss on clear links
	static const float CLICK_LIMIT = 16; // audition ceiling in recovered SINAD, dB
	static const float CAPTURE_WINDOW = 6; // strongest rival within this many dB
	float Emphasis;
	float Grain;
	float StaticMix;
	bool Dip;
	int SoftMs;
	protected int m_iDigitalStep;
	protected bool m_bPreviousGap;
	protected int m_iTunedTx;
	protected float m_fMicOverride;
	int Chain;
	int Bursts;
	float Burst;
	protected int m_iBurstSlot;
	int Profile;
	int TxProfile;
	int Treatment;
	bool SquelchFX;
	float Dynamics;
	bool Digital;
	bool PowerFM;
	bool Open;
	bool Gap;
	float Input;
	float Voice;
	float Noise;
	float Clip = 1;
	int Opens;
	int Closes;
	int Gaps;
	int LostMs;
	int Elapsed;
	protected int m_iBelow;
	protected int m_iSince;
	protected float m_fLevel;
	protected int m_iTexture;
	protected float m_fTexture;

	//------------------------------------------------------------------------------------------------
	static int PreferredChain()
	{
#ifdef ENABLE_DIAG
		if (!GRAY_ListenerSettings.Get().HardwareVoice)
			return 0;
#endif
		return HARDWARE;
	}

	//------------------------------------------------------------------------------------------------
	static int Family(int index)
	{
		if (index == 1)
			return CLASSIC;
		if (index == 2)
			return MODERN;
		return PATROL;
	}

	// The signal lab has a dial but no field link. Use the same carried or rack
	// configuration as gameplay, including an explicit model on a child prefab.
	static int Device(BaseTransceiver dial)
	{
		int model;
		bool rack;
		GRAY_RadioKit.Read(dial, model, rack);
		return GRAY_RadioHardware.VoiceFamily(model);
	}

	//------------------------------------------------------------------------------------------------
	void Start(int profile, bool digital, int treatment = 0, bool edges = false, float dynamics = 0, int chain = 0)
	{
		Chain = chain;
		Circuit.Reset();
		TxModel = GRAY_RadioHardware.UNKNOWN;
		RxModel = GRAY_RadioHardware.UNKNOWN;
		m_iTunedTx = -1;
		m_fMicOverride = dynamics;
		Emphasis = 0;
		Grain = 0;
		StaticMix = 0;
		Dip = false;
		SoftMs = 0;
		m_iDigitalStep = 0;
		m_bPreviousGap = false;
		Bursts = 0;
		Burst = 0;
		m_iBurstSlot = -1;
		Profile = profile;
		// A single-family lab comparison represents a matched pair.
		TxProfile = profile;
		Treatment = treatment;
		SquelchFX = edges;
		Dynamics = Math.Max(0, dynamics);
		Digital = digital;
		PowerFM = false;
		Open = false;
		Gap = false;
		Input = 0;
		Voice = 0;
		Noise = 0;
		Clip = 1;
		Opens = 0;
		Closes = 0;
		Gaps = 0;
		LostMs = 0;
		Elapsed = 0;
		m_iBelow = 0;
		m_iSince = 0;
		m_fLevel = 0;
		m_iTexture = 0;
		m_fTexture = 0;
	}

	// Same fade twice per phrase. The deeper dip exercises close and reopen.
	static float Sweep(int age)
	{
		int t = age % 2000;
		if (t < 920)
			return 0.985 - 0.91 * Math.Clamp(1 - Math.AbsFloat(t - 480) / 410, 0, 1);
		return 0.985 - 0.98 * Math.Clamp((425 - Math.AbsFloat(t - 1410)) / 230, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	float OpenAt()
	{
		if (Digital)
			return DIGITAL_OPEN;
		if (Treatment)
			return 0.045;
		return 0.11;
	}

	//------------------------------------------------------------------------------------------------
	float CloseAt()
	{
		if (Digital)
			return DIGITAL_FLOOR;
		if (Treatment)
			return 0.018;
		return 0.055;
	}

	//------------------------------------------------------------------------------------------------
	string State()
	{
		if (!Open)
			return "Closed";
		if (Digital && Chain == HARDWARE && Circuit.Waiting())
			return "Acquiring";
		if (Gap)
			return "Dropout";
		if (Dip)
			return "Dip";
		if (m_iBelow)
			return "Hang";
		if (m_iSince < 40)
			return "Opening";
		return "Open";
	}

	// Radio microphone response before the receiver mixes in carrier noise.
	// The receiving client models the sender. No second network audio path.
	protected void Transmitter()
	{
		m_iTunedTx = TxProfile;
		Emphasis = GRAY_RadioCircuit.Shelf(TxProfile);
		Dynamics = 0.25;
		if (TxProfile == CLASSIC)
			Dynamics = 0.16;
		else if (TxProfile == MODERN)
			Dynamics = 0.40;
		// Auto uses the hardware above. The lab reserves -1 for explicit Off.
		if (m_fMicOverride != 0)
			Dynamics = Math.Max(0, m_fMicOverride);
		if (Digital)
		{
			Emphasis = 0;
			Grain = GRAIN_MIX;
		}
	}

	// Repeatable, contiguous losses. Increasing Q can only remove lost blocks.
	protected bool Lost(float q)
	{
		// A receiver must first acquire the call. Avoid starting a silent event.
		if (Elapsed < 120)
			return false;
		// Fixed interleaving permits matched A/B listening tests at every Q.
		if (Chain == BALANCED)
		{
			// A short reduction in level stands in for a damaged block. Never
			// extend the call, copy old audio or soften an actual gate closure.
			float depth = Math.Clamp((DIGITAL_KNEE - q) / (DIGITAL_KNEE - DIGITAL_FLOOR), 0, 1);
			return Rank((Elapsed - 120) / LOSS_SLOT) + 0.5 < 100 * MAX_LOSS_RATE * depth * depth;
		}
		if (Chain == DYNAMIC)
		{
			// Hold an erasure for three control ticks. No access to decoded frames.
			int group = (Elapsed - 120) / (3 * STEP);
			int draw = Rank(group);
			float risk = Math.Clamp((0.56 - q) / 0.42, 0, 1);
			return draw + 0.5 < 62 * risk * risk;
		}
		if (Treatment)
		{
			int block = (Elapsed - 120) / 50;
			int order = (block * 41 + 19) % 101;
			float weakness = Math.Clamp((0.56 - q) / 0.42, 0, 1);
			return order < 100 * weakness * weakness * 0.62;
		}
		int slot = (Elapsed - 120) / 80;
		int rank = (slot * 37 + 23) % 101;
		return rank < 100 * Math.Clamp((0.55 - q) * 1.6, 0, 0.92);
	}

	//------------------------------------------------------------------------------------------------
	// A repeatable order for comparisons. No shared RNG or audio-rate work.
	static int Rank(int slot)
	{
		int n = (slot % 8191) * 197 + 101;
		return ((n ^ (n >> 7)) * 47 % 8191) % 100;
	}

	// The hardware solver returns (signal + noise + distortion) / (noise +
	// distortion) in dB. Recover an amplitude ratio, with a floor to bound
	// the output of unsquelched sets. The reference is fixed nominal speech,
	// never the talker's instantaneous level or the native delivery radius.
	protected void Detector(float hiss, float lead)
	{
		float sinad = m_fLevel * GRAY_RadioHardware.CLEAN;
		float weakness = Math.Clamp((CLICK_LIMIT - sinad) / 10, 0, 1);
		float rival = Math.Clamp(1 - Math.AbsFloat(lead) / CAPTURE_WINDOW, 0, 1);
		int slot = Elapsed / STEP;
		Circuit.Shape(weakness, rival, slot);
		float ratio = Math.Pow(10, 0.1 * Math.Max(2, sinad));
		float bed = hiss / Math.Sqrt(ratio - 1);
		// The quieter discriminator hiss is bright. At threshold, more
		// low-mid energy survives the receiver's de-emphasis. Spread that
		// change across the bed so isolated pops do not sound like knocks.
		float tilt = 0.69 + 0.15 * weakness - 0.29 * Circuit.Collision;
		Noise = bed * (1 + 1.28 * tilt) * (1 - 0.23 * Circuit.Impulse);
		StaticMix = Math.Max(0.36, tilt - 0.59 * Circuit.Impulse);
		if (m_iBelow)
		{
			// Loss of carrier during a live call. A deep shadow removes
			// speech straight away, leaving a short, decaying squelch tail.
			float tail = Math.Max(0, 1 - m_iBelow / 100.0);
			Voice *= Math.Max(0, 1 - m_iBelow / 65.0) * (1 - Circuit.BelowGate);
			Noise = Math.Min(1.85, Math.Max(hiss, Noise)) * tail;
			StaticMix = 0.94;
			Circuit.Roughness = 0;
			return;
		}

		Noise = Math.Min(4.8, Math.Min(2.3, Noise) * Circuit.DoubleKey(lead));
		float peak;
		if (m_iSince >= 2 * STEP)
			peak = Circuit.Peak(slot);
		if (peak <= 0)
			return;
		StaticMix = Circuit.ClickTilt();
		Burst = Math.Min(4.8 - Noise, bed * peak * 3.8);
		Noise += Burst;
		int first = Circuit.ClickSlot();
		if (m_iBurstSlot != first)
		{
			m_iBurstSlot = first;
			Bursts++;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Earlier comparison chains retain the same drives and fixed sequence.
	protected void Texture(float hiss, float lead)
	{
		float sinad = m_fLevel * GRAY_RadioHardware.CLEAN;
		float weak = Math.Clamp((CLICK_LIMIT - sinad) / 10, 0, 1);
		Noise *= QUIET + (1 - QUIET) * weak;
		if (Chain < DYNAMIC)
			return;
		float rival = Math.Max(0, 1 - Math.AbsFloat(lead) / CAPTURE_WINDOW);
		float depth = Math.Max(weak, rival);
		int slot = Elapsed / STEP;
		if (Chain == BALANCED)
		{
			// Tilt only the generator. Keep speech and the RF estimate stable.
			StaticMix = STATIC_MIX * depth;
			Noise *= 1 + STATIC_TRIM * depth;
		}
		if (m_iBelow || m_iSince < 2 * STEP)
			return;
		if (depth <= 0)
			return;
		int draw = Rank(slot);
		if (draw + 0.5 >= depth * 24)
			return;
		// Cap events at one tick and leave a gap, even during a tie.
		if (Rank(slot - 1) < 24)
			return;
		if (Chain >= BALANCED)
		{
			// Put more energy into short peaks. Only rival power enters here.
			Burst = hiss * depth * (0.90 + 0.04 * draw + 0.35 * rival);
		}
		else
			Burst = hiss * depth * (0.45 + 0.05 * draw);
		Noise += Burst;
		if (m_iBurstSlot != slot)
		{
			m_iBurstSlot = slot;
			Bursts++;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Tick(float quality, int ms, float lead = 200)
	{
		Burst = 0;
		StaticMix = 0;
		Dip = false;
		if (Chain >= BALANCED && TxProfile != m_iTunedTx)
			Transmitter();
		if (Chain == HARDWARE)
		{
			Circuit.Tune(TxModel, RxModel, TxProfile, Profile, Digital);
			Emphasis = Circuit.Preemphasis;
			Circuit.Impulse = 0;
			Circuit.Collision = 0;
			Circuit.Roughness = 0;
			Circuit.Spikes = 0;
			Circuit.Smear = 0;
			Clip = 0;
		}
		Input = Math.Clamp(quality, 0, 1);
		Elapsed += ms;
		m_iSince += ms;
		if (!Open && Input >= OpenAt())
		{
			Open = true;
			Opens++;
			m_iSince = 0;
			m_fLevel = Input;
		}
		if (Open && Input < CloseAt())
		{
			m_iBelow += ms;
			if (m_iBelow >= 100)
			{
				Open = false;
				Closes++;
				m_iSince = 0;
				m_iBelow = 0;
			}
		}
		else
			m_iBelow = 0;

		if (!Open)
		{
			if (Digital && Chain == HARDWARE && Opens > 0)
				Circuit.Unlock(Elapsed);
			Voice = 0;
			Noise = 0;
			Gap = false;
			return;
		}
		m_fLevel += (Input - m_fLevel) * Math.Min(1, ms / 65.0);
		float attack = Math.Clamp((m_iSince + STEP) / 40.0, 0, 1);
		if (Digital)
		{
			m_iDigitalStep = ms;
			m_bPreviousGap = Gap;
			bool impaired;
			float dipGain = SOFT_GAIN;
			if (Chain == HARDWARE)
			{
				bool seeking = Circuit.MissedSync(Elapsed, m_fLevel, m_iBelow > 0);
				impaired = Circuit.Frame(Elapsed, m_fLevel, m_iBelow > 0 || seeking);
				if (seeking || Circuit.Erased(Elapsed))
				{
					impaired = true;
					Circuit.DipGain = 0;
					Circuit.Roughness = 0;
					Circuit.Smear = 0;
				}
				if (m_iSince < 2 * STEP || m_bPreviousGap)
					Circuit.Smear = 0;
				dipGain = Circuit.DipGain;
				Grain = Circuit.Grain();
			}
			else
				impaired = Lost(m_fLevel);
			Dip = Chain >= BALANCED && impaired && dipGain > 0 && !m_iBelow;
			bool lost = m_iBelow > 0 || (impaired && !Dip);
			if (lost && !Gap)
				Gaps++;
			Gap = lost;
			Noise = 0;
			if (Chain != HARDWARE)
				Clip = 0.85;
			Voice = attack;
			if (Dip)
			{
				Voice *= dipGain;
				SoftMs += ms;
			}
			else if (Gap)
			{
				Voice = 0;
				// A partly concealed block precedes a hard erasure on some losses.
				if (Chain < DYNAMIC && Treatment && !m_iBelow && (Elapsed / 50) % 3 == 0)
				{
					Voice = 0.08;
					Clip = 1;
				}
				LostMs += ms;
			}
			else if (Chain == HARDWARE && m_bPreviousGap && m_fLevel < DIGITAL_KNEE)
			{
				// A marginal decoder can return partway through a syllable.
				// Ease in the first surviving interval. No stale delayed audio.
				float recovery = (DIGITAL_KNEE - m_fLevel) / (DIGITAL_KNEE - DIGITAL_FLOOR);
				recovery = Math.Clamp(recovery, 0, 1);
				Voice *= 1 - 0.38 * recovery;
				Circuit.SpeechHz -= 800 * recovery;
				Grain += 0.12 * recovery;
			}
			return;
		}

		float dirt = 1 - m_fLevel;
		float hiss = 1;
		if (Profile == CLASSIC)
			hiss = 1.35;
		else if (Profile == MODERN)
			hiss = 0.65;

		if (Chain == HARDWARE)
		{
			Voice = attack;
			// Keep receiver self-noise differences modest. Sensitivity
			// and IF bandwidth already enter the recovered quality.
			Detector(1 + 0.45 * (hiss - 1), lead);
			return;
		}

		// Approximate transmitter saturation with the existing clipper mix.
		// Speaker EQ and hiss belong to the receiving set.
		Clip = GRAY_RadioCircuit.ClipMix(TxProfile);
		if (Chain < BALANCED)
			Clip += (1 - Clip) * dirt;
		Voice = attack * Math.Min(1, m_fLevel / 0.65);
		Noise = hiss * (0.12 + 2.6 * dirt * dirt);
		if (PowerFM)
		{
			Voice = attack;
			Noise = hiss * (1.25 - m_fLevel);
		}
		else if (Treatment)
		{
			// Two inexpensive, repeatable fluctuations. Their depth tends to
			// zero on clean links. The carrier and squelch stay independent.
			float rough = dirt * dirt;
			// Re-evaluate the texture at 10 Hz while retaining 25 ms gate timing.
			int period = Elapsed / 100;
			if (period != m_iTexture)
			{
				m_iTexture = period;
				m_fTexture = Math.Sin(period * 1.17) * Math.Sin(period * 1.97);
			}
			float wave = m_fTexture;
			float flutter = rough * wave;
			Voice = attack * Math.Min(1, Math.Sqrt(m_fLevel / 0.82)) * (1 - 0.28 * Math.AbsFloat(flutter));
			Noise = hiss * (0.10 + rough * (2.20 + wave * 0.70));
			// Soften the last few metres ahead of native delivery cutoff.
			Noise *= Math.Clamp(m_fLevel / 0.12, 0, 1);
			if (Chain < BALANCED)
				Clip = Math.Clamp(Clip + 0.08 * flutter, 0, 1);
		}
		if (Chain >= LIGHT)
			Texture(hiss, lead);
		if (!PowerFM && SquelchFX && m_iSince < 50 && Input > 0.12)
			Noise += hiss * 4.0 * (1 - m_iSince / 50.0);
		if (m_iBelow)
		{
			if (!PowerFM && SquelchFX && m_fLevel > 0.04)
				Noise += hiss * 5.5 * (1 - m_iBelow / 100.0);
			Voice *= 1 - m_iBelow * 0.01;
			if (PowerFM)
				Noise *= 1 - m_iBelow * 0.01;
			else
				Noise *= 1.15;
		}
	}

	//------------------------------------------------------------------------------------------------
	// A pulse of static over the call, after Tick. Its size jumps about, which makes it crackle.
	// Too short to work the squelch.
	void Hit(float amount)
	{
		if (!Open || Gap || amount <= 0)
			return;
		amount = Math.Min(1, amount);
		if (Chain == HARDWARE)
			amount = Circuit.Pulse(Elapsed, amount);
		else
			amount *= Math.RandomFloat(0.35, 1);
		if (Digital)
		{
			if (amount <= 0.6)
				return;
			Voice = 0;
			if (Chain == HARDWARE)
				Circuit.Erase(Elapsed);
			if (Chain >= BALANCED)
			{
				// Hit follows Tick. Count this interval once at its final level.
				if (Dip)
					SoftMs -= m_iDigitalStep;
				Dip = false;
				if (!m_bPreviousGap)
					Gaps++;
				Gap = true;
				LostMs += m_iDigitalStep;
			}
			return;
		}
		Noise += amount * 4;
		if (Chain == HARDWARE)
		{
			// A lightning pulse belongs on the receiver noise branch. Leave
			// its gate and detector-burst count alone, even on a quiet link.
			Circuit.Spikes = Math.Max(Circuit.Spikes, 0.94 * Math.Sqrt(amount));
			Noise = Math.Min(4.8, Noise);
		}
		Voice *= 1 - 0.75 * amount;
	}
}

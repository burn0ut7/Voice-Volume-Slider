// One listener's envelope. The inputs are quality fractions, not measured BER.
// Advance in milliseconds on a bounded control clock, never per audio sample.
class GRAY_RadioResponse
{
	static const int PATROL = 2;
	static const int CLASSIC = 4;
	static const int MODERN = 5;
	static const int STEP = 25;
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
	void Start(int profile, bool digital, int treatment = 0, bool edges = false, float dynamics = 0)
	{
		Profile = profile;
		// A single-family lab comparison represents a matched pair.
		TxProfile = profile;
		Treatment = treatment;
		SquelchFX = edges;
		Dynamics = dynamics;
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
			return 0.26;
		if (Treatment)
			return 0.045;
		return 0.11;
	}

	//------------------------------------------------------------------------------------------------
	float CloseAt()
	{
		if (Digital)
			return 0.14;
		if (Treatment)
			return 0.018;
		return 0.055;
	}

	//------------------------------------------------------------------------------------------------
	string State()
	{
		if (!Open)
			return "Closed";
		if (Gap)
			return "Dropout";
		if (m_iBelow)
			return "Hang";
		if (m_iSince < 40)
			return "Opening";
		return "Open";
	}

	// Repeatable, contiguous losses. Increasing Q can only remove lost blocks.
	protected bool Lost(float q)
	{
		// A receiver must first acquire the call. Avoid starting a silent event.
		if (Elapsed < 120)
			return false;
		// Fixed interleaving permits matched A/B listening tests at every Q.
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
	void Tick(float quality, int ms)
	{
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
			Voice = 0;
			Noise = 0;
			Gap = false;
			return;
		}
		m_fLevel += (Input - m_fLevel) * Math.Min(1, ms / 65.0);
		float attack = Math.Clamp((m_iSince + STEP) / 40.0, 0, 1);
		if (Digital)
		{
			bool lost = Lost(m_fLevel) || m_iBelow > 0;
			if (lost && !Gap)
				Gaps++;
			Gap = lost;
			Noise = 0;
			Clip = 0.85;
			Voice = attack;
			if (Gap)
			{
				Voice = 0;
				// A partly concealed block precedes a hard erasure on some losses.
				if (Treatment && !m_iBelow && (Elapsed / 50) % 3 == 0)
				{
					Voice = 0.08;
					Clip = 1;
				}
				LostMs += ms;
			}
			return;
		}

		float dirt = 1 - m_fLevel;
		float hiss = 1;
		if (Profile == CLASSIC)
			hiss = 1.35;
		else if (Profile == MODERN)
			hiss = 0.65;

		// Approximate transmitter saturation with the existing clipper mix.
		// Speaker EQ and hiss belong to the receiving set.
		float clean = 0.9;
		if (TxProfile == CLASSIC)
			clean = 0.96;
		else if (TxProfile == MODERN)
			clean = 0.82;
		Clip = clean + (1 - clean) * dirt;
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
			Clip = Math.Clamp(Clip + 0.08 * flutter, 0, 1);
		}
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
		amount = Math.Min(1, amount) * Math.RandomFloat(0.35, 1);
		if (Digital)
		{
			if (amount > 0.6)
				Voice = 0;
			return;
		}
		Noise += amount * 4;
		Voice *= 1 - 0.75 * amount;
	}
}

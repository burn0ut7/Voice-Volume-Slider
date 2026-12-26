// All counters cover the current signal panel session. Times below are frame
// intervals observed by the listener script, not the audio thread's CPU time.
class GRAY_RadioSignalMeter
{
	int Frames;
	int Peak;
	int Writes;
	int Failed;
	int Skipped;
	int Controls;
	int Active;
	int MaxActive;
	int Overlaps;
	int Changes;
	int PreviewCount;
	int LostTicks;
	int WorkMs;
	int PeakWork;
	protected int m_iPrevious;
	protected int m_iSum;
	protected int m_aHistogram[101];

	//------------------------------------------------------------------------------------------------
	void Frame()
	{
		int tick = System.GetTickCount();
		if (m_iPrevious)
		{
			int delta = Math.Max(0, System.GetTickCount(m_iPrevious));
			Frames++;
			m_iSum += delta;
			Peak = Math.Max(Peak, delta);
			int bin = Math.Min(delta, 100);
			m_aHistogram[bin] = m_aHistogram[bin] + 1;
		}
		m_iPrevious = tick;
	}

	//------------------------------------------------------------------------------------------------
	float Mean()
	{
		return m_iSum / Math.Max(1.0, Frames);
	}

	int P95()
	{
		int sum = 0;
		for (int i = 0; i <= 100; i++)
		{
			sum += m_aHistogram[i];
			if (sum * 100 >= Frames * 95)
				return i;
		}
		return 100;
	}

	//------------------------------------------------------------------------------------------------
	void Count(int count)
	{
		if (count > 1 && Active < 2)
			Overlaps++;
		Active = count;
		MaxActive = Math.Max(MaxActive, count);
	}

	//------------------------------------------------------------------------------------------------
	void Work(int start)
	{
		int ms = System.GetTickCount(start);
		WorkMs += ms;
		PeakWork = Math.Max(PeakWork, ms);
	}

	//------------------------------------------------------------------------------------------------
	bool Record(bool success)
	{
		if (success)
			Writes++;
		else
			Failed++;
		return success;
	}
}

// Only the normal radio FX branch consumes the live controls. The preview
// controls point to separate variables. Inactive buses always return to unity.
class GRAY_RadioSignalBus
{
	int Tone = -1;
	protected int m_iChain;
	protected int m_iOutput;
	protected bool m_bDigital;
	protected int m_iTxProfile;
	protected int m_iRxModel;
	protected bool m_bAir;
	protected string m_sPrefix;
	protected ResourceName m_Resource;
	protected static const int CONTROL_COUNT = 18;
	protected float m_aValue[CONTROL_COUNT];
	protected bool m_bCircuit = true;
	protected bool m_bExtended = true;
	protected ref GRAY_RadioSignalMeter m_Meter;

	//------------------------------------------------------------------------------------------------
	void GRAY_RadioSignalBus(bool air, GRAY_RadioSignalMeter meter)
	{
		m_bAir = air;
		m_Meter = meter;
		m_sPrefix = "GRAY_Demo";
		m_Resource = "{B774882597167831}sounds/VON/GRAY_SampleLevel.conf";
		if (air)
		{
			m_sPrefix = "GRAY_Air";
			m_Resource = GRAY_RadioTimbre.AIR;
		}
		// Workbench can retain global controls across Play sessions. Never
		// coalesce the first write against a presumed configuration default.
		for (int i = 0; i < CONTROL_COUNT; i++)
			m_aValue[i] = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Set(int i, string suffix, float value)
	{
		// Always write a true zero and exact unity. Cap the dead band on
		// the quieter hardware noise floor at about half a decibel.
		float tolerance = 0.01;
		if (i == 1 && m_iChain == GRAY_RadioResponse.HARDWARE)
			tolerance = Math.Min(tolerance, 0.055 * value);
		if (m_aValue[i] == value || (value > 0 && value != 1 && m_aValue[i] > 0 && Math.AbsFloat(value - m_aValue[i]) < tolerance))
		{
			m_Meter.Skipped++;
			return true;
		}
		if (!m_Meter.Record(AudioSystem.SetVariableByName(m_sPrefix + suffix, value, m_Resource)))
			return false;
		m_aValue[i] = value;
		return true;
	}

#ifdef ENABLE_DIAG
	// The last successful writes include the input pad and coalescing. They
	// are distinct from the desired envelope and from measured audio samples.
	void LastGains(out float voice, out float noise)
	{
		voice = m_aValue[0];
		noise = m_aValue[1];
	}
#endif

	//------------------------------------------------------------------------------------------------
	// Always clear the three external mixes on first use, after the trial
	// and on teardown. No extra graph calls for steady legacy treatments.
	protected bool Mixes(float emphasis, float grain, float noiseTilt)
	{
		bool ok = Set(4, "Emphasis", emphasis);
		ok = Set(5, "Grain", grain) && ok;
		ok = Set(6, "Static", noiseTilt) && ok;
		m_bExtended = !ok || emphasis > 0 || grain > 0 || noiseTilt > 0;
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Stages(GRAY_RadioCircuit circuit = null)
	{
		float lowCut;
		float limit;
		float post;
		float deemphasis;
		float speechHz = 3200;
		float beatHz = 75;
		float roughness;
		float micHz = 230;
		float riseDb = 5;
		float spikes;
		float smear;
		if (circuit)
		{
			lowCut = circuit.LowCut;
			limit = circuit.Limiter;
			post = circuit.Post;
			deemphasis = circuit.Deemphasis;
			speechHz = circuit.SpeechHz;
			beatHz = circuit.BeatHz;
			roughness = circuit.Roughness;
			micHz = circuit.MicHz;
			riseDb = circuit.RiseDb;
			spikes = circuit.Spikes;
			smear = circuit.Smear;
		}
		bool ok = Set(7, "LowCut", lowCut);
		ok = Set(8, "Limit", limit) && ok;
		ok = Set(9, "Post", post) && ok;
		ok = Set(10, "Deemphasis", deemphasis) && ok;
		ok = Set(11, "SpeechHz", speechHz) && ok;
		ok = Set(12, "BeatHz", beatHz) && ok;
		ok = Set(13, "Roughness", roughness) && ok;
		ok = Set(14, "MicHz", micHz) && ok;
		ok = Set(15, "RiseDb", riseDb) && ok;
		ok = Set(16, "Spikes", spikes) && ok;
		ok = Set(17, "Smear", smear) && ok;
		m_bCircuit = !ok || circuit != null;
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	bool Apply(GRAY_RadioResponse response)
	{
		if (m_bAir && (Tone != response.Profile || m_iChain != response.Chain || m_bDigital != response.Digital
			|| m_iOutput != response.Circuit.Output || m_iRxModel != response.RxModel))
		{
			for (int i = 0; i < 4; i++)
				m_aValue[i] = -1;
			Tone = response.Profile;
			m_iChain = response.Chain;
			m_bDigital = response.Digital;
			m_iOutput = response.Circuit.Output;
			m_iRxModel = response.RxModel;
			if (!GRAY_RadioTimbre.Apply(Tone, true, m_Meter, m_iChain, m_bDigital, m_iOutput, m_iRxModel))
				return false;
			m_Meter.Changes++;
		}
		// Send the first clip mix for a different transmitter family even if
		// the old mix is within the ramp tolerance. Leave the receiver EQ alone.
		if (m_iTxProfile != response.TxProfile)
		{
			m_iTxProfile = response.TxProfile;
			m_aValue[2] = -1;
		}
		m_Meter.Controls++;
		if (response.Chain == GRAY_RadioResponse.HARDWARE)
		{
			if (!Stages(response.Circuit))
				return false;
		}
		else if (m_bCircuit && !Stages())
			return false;
		if (response.Chain >= GRAY_RadioResponse.BALANCED)
		{
			if (!Mixes(response.Emphasis, response.Grain, response.StaticMix))
				return false;
		}
		else if (m_bExtended && !Mixes(0, 0, 0))
			return false;
		// Preserve the live level pair. Hardware limits speech upstream
		// at 11 dB and sends zero wet mix to the shared 20 dB clipper.
		float pad = 1;
		if (m_bAir && response.Chain >= GRAY_RadioResponse.LIGHT)
			pad = GRAY_RadioResponse.AIR_PAD;
		return Set(3, "Mic", response.Dynamics) && Set(0, "Voice", response.Voice * pad) && Set(1, "Noise", response.Noise * pad) && Set(2, "Clip", response.Clip);
	}

	//------------------------------------------------------------------------------------------------
	// Same routing, speaker gain and language gates as any radio call.
	// No carrier, FM limiter, deemphasis, bit crusher or erasure clock.
	bool Wired(int equipment, int output)
	{
		if (!m_bAir)
			return false;
		Tone = GRAY_RadioTimbre.STOCK;
		if (!GRAY_RadioTimbre.Apply(Tone, true, m_Meter, GRAY_RadioResponse.HARDWARE, false, output, 0, equipment))
			return false;
		m_Meter.Changes++;
		if (m_bCircuit && !Stages())
			return false;
		if (m_bExtended && !Mixes(0, 0, 0))
			return false;
		return Set(1, "Noise", 0) && Set(2, "Clip", 0) && Set(3, "Mic", 0.32) && Set(0, "Voice", GRAY_RadioResponse.AIR_PAD);
	}

	//------------------------------------------------------------------------------------------------
	// A game client rejects control changes until the voice sound is loaded.
	static bool Load()
	{
		return AudioSystem.PlayEventInitialize("{B4C3941EC8B2AD21}sounds/VON/GRAY_Slider.acp");
	}

	// Close the voice and carrier but keep the receiver tone for the next call.
	bool Mute()
	{
		if (!Load())
			return false;
		bool ok = Set(0, "Voice", 0);
		return Set(1, "Noise", 0) && ok;
	}

	//------------------------------------------------------------------------------------------------
	bool Restore(bool quiet = false)
	{
		bool ok = Set(0, "Voice", 1);
		if (m_bCircuit)
			ok = Stages() && ok;
		if (m_bExtended)
			ok = Mixes(0, 0, 0) && ok;
		ok = Set(3, "Mic", 0) && ok;
		if (quiet || m_bAir)
			ok = Set(1, "Noise", 0) && ok;
		else
			ok = Set(1, "Noise", 1) && ok;
		ok = Set(2, "Clip", 1) && ok;
		if (m_bAir && Tone >= 0)
		{
			if (GRAY_RadioTimbre.Apply(GRAY_RadioTimbre.STOCK, true, m_Meter))
			{
				Tone = -1;
				m_Meter.Changes++;
			}
			else
				ok = false;
		}
		if (!ok)
			GRAY_VoiceLog.Warn("receiver.restore", "Receiver controls could not be restored");
		return ok;
	}
}

// Relative contributions to the existing FM noise power. Optional receiver output.
// Fractions describe the model, never a measured spectrum or an additional loss.
class GRAY_FMParts
{
	bool Valid;
	float Hiss;
	float Clicks;
	float Rival;

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		Valid = false;
		Hiss = 0;
		Clicks = 0;
		Rival = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Set(float continuous, float impulses, float competing)
	{
		float total = continuous + impulses + competing;
		if (total <= 0)
		{
			Clear();
			return;
		}
		Hiss = continuous / total;
		Clicks = impulses / total;
		Rival = competing / total;
		Valid = true;
	}
}

// Published figures of the real sets, and the FM receiver theory that turns them into clarity.
// Sources and gaps are in RADIO-PROPAGATION.md#radio-hardware. The delivery radius never enters this model.
class GRAY_RadioHardware
{
	static const int UNKNOWN = GRAY_ERadioModel.AUTO;
	static const int PRC68 = GRAY_ERadioModel.PRC68;
	static const int PRC77 = GRAY_ERadioModel.PRC77;
	static const int R148 = GRAY_ERadioModel.R148;
	static const int R107M = GRAY_ERadioModel.R107M;
	static const int RF10 = GRAY_ERadioModel.RF10;
	static const int FM25 = GRAY_ERadioModel.FM_25_KHZ;
	static const int FM12 = GRAY_ERadioModel.FM_12_5_KHZ;
	static const int ASIP = GRAY_ERadioModel.RT_1523F;
	static const int COUNT = 9;

	// Four bits on the wire. 0..8 index the existing hardware tables.
	// Other values describe the controls on a particular receiver. Decode
	// them before indexing SENSE, BAND or the antenna tables.
	static const int FALCON_TONE = 9;
	static const int RT841_OPEN = 10;
	static const int FALCON_AM_OPEN = 11;
	static const int FALCON_AM = 12;
	static const int FALCON_OPEN = 13;
	static const int FALCON_NOISE = 14;
	static const int ASIP_NO_TONE = 15;

	//------------------------------------------------------------------------------------------------
	static int PanelCode(GRAY_EPackType kind, int word)
	{
		if (kind == GRAY_EPackType.ASIP)
		{
			if ((word & 15) == GRAY_EASIPFunction.SQ_OFF)
				return ASIP_NO_TONE;
			return ASIP;
		}
		bool monitor = (word & GRAY_PackReceiver.MONITOR) != 0;
		if (kind == GRAY_EPackType.RT841)
		{
			if (monitor)
				return RT841_OPEN;
			return PRC77;
		}
		if (word & GRAY_PackReceiver.AM)
		{
			if (monitor)
				return FALCON_AM_OPEN;
			return FALCON_AM;
		}
		if (monitor)
			return FALCON_OPEN;
		if (word & GRAY_PackReceiver.NO_TONE)
			return FALCON_NOISE;
		return FALCON_TONE;
	}

	//------------------------------------------------------------------------------------------------
	static int Code(int model, BaseTransceiver dial)
	{
		if (model == ASIP || model == PRC77 || model == FM25)
		{
			GRAY_ASIPConsole rt = GRAY_ASIPConsole.From(dial);
			if (rt)
				return PanelCode(rt.Kind(), rt.Controls());
		}
		return model;
	}

	//------------------------------------------------------------------------------------------------
	static bool Amplitude(int code)
	{
		return code == FALCON_AM || code == FALCON_AM_OPEN;
	}

	//------------------------------------------------------------------------------------------------
	static bool OpenMonitor(int code)
	{
		return code == ASIP_NO_TONE || code == RT841_OPEN || code == FALCON_OPEN || code == FALCON_AM_OPEN;
	}

	//------------------------------------------------------------------------------------------------
	// The RT-841 transmits the 150 Hz tone in ON as well as SQUELCH.
	// Distinguish the receive gate from the modulation sent to the net.
	static bool Compatible(int sender, int receiver)
	{
		if (Amplitude(sender) != Amplitude(receiver))
			return false;
		if (sender == ASIP_NO_TONE || sender == FALCON_OPEN || sender == FALCON_NOISE)
			return receiver != ASIP && receiver != PRC77 && receiver != FALCON_TONE;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static int Decode(int code)
	{
		if (code == ASIP_NO_TONE)
			return ASIP;
		if (code == RT841_OPEN)
			return PRC77;
		if (code >= FALCON_TONE && code <= FALCON_NOISE)
			return FM25;
		if (code < 0 || code >= COUNT)
			return UNKNOWN;
		return code;
	}

	// Faction and conversion packs move stock prefabs to other
	// folders. The resource ID stays the same, so check it before the path.
	static int Match(ResourceName prefab)
	{
		if (prefab.Length() > 18)
		{
			string id = prefab.Substring(1, 16);
			switch (id)
			{
				case "73950FBA2D7DB5C5":
					return PRC68;
				case "9B6B61BB3FE3DFB0":
					return PRC77;
				case "E1A5D4B878AA8980":
				case "540C08AD5F21A5FA":
					return R148;
				case "54C68E438DD34265":
				case "4181B1C8B5E56392":
					return R107M;
				case "73EFD7591F4134D3":
				case "B15E9D81210CFC1C":
					return RF10;
			}
		}
		string path = prefab.GetPath();
		path.ToLower();
		switch (path)
		{
			case "prefabs/radio_voiceusset.et":
			case "prefabs/radio_voiceanprc68.et":
			case "prefabs/items/equipment/radios/radio_anprc68.et":
				return PRC68;
			case "prefabs/items/equipment/radios/radio_anprc77.et":
			case "prefabs/items/equipment/radios/radio_anprc77_cok.et":
				return PRC77;
			case "prefabs/radio_voiceeastset.et":
			case "prefabs/radio_voicer148.et":
			case "prefabs/items/equipment/radios/radio_r148.et":
			case "prefabs/items/equipment/radios/radio_r148_fia.et":
				return R148;
			case "prefabs/items/equipment/radios/radio_r107m.et":
			case "prefabs/items/equipment/radios/radio_r107m_fia.et":
				return R107M;
			case "prefabs/items/equipment/radios/radio_rf10/radio_rf10.et":
			case "prefabs/items/equipment/radios/radio_rf10/radio_rf10_base.et":
				return RF10;
		}
		return UNKNOWN;
	}

	static int Resolve(BaseTransceiver dial)
	{
		if (!dial || !dial.GetRadio() || !dial.GetRadio().GetOwner())
			return UNKNOWN;
		EntityPrefabData data = dial.GetRadio().GetOwner().GetPrefabData();
		if (!data)
			return UNKNOWN;
		int model = Match(data.GetPrefabName());
		BaseContainer source = data.GetPrefab();
		while (!model && source)
		{
			source = source.GetAncestor();
			if (source)
				model = Match(source.GetResourceName());
		}
		return model;
	}

	static string Label(int model)
	{
		string labels[COUNT] = {"Proxy", "PRC-68", "PRC-77", "R-148", "R-107M", "RF-10", "FM 25", "FM 12.5", "RT-1523F"};
		return labels[Math.ClampInt(model, 0, COUNT - 1)];
	}

	//------------------------------------------------------------------------------------------------
	// One model determines both ends of a set's voice response. Unknown sets
	// share the PRC-68 defaults. The equipment report already carries this ID.
	static int VoiceFamily(int model)
	{
		if (model == R148 || model == R107M)
			return GRAY_RadioResponse.CLASSIC;
		if (model == FM25 || model == FM12 || model == ASIP)
			return GRAY_RadioResponse.MODERN;
		return GRAY_RadioResponse.PATROL;
	}

	// GRAY_ERadioModel order. Columns 6 and 7 approximate land mobile FM
	// at 25 and 12.5 kHz channel spacing. The prefab supplies its actual power.
	// RT-1523F: TM 11-5820-890-10-8 pp. 2-3/4, 0.35 uV and 6.5 kHz swing.
	// Approximate occupied band with 2*(swing + 3 kHz speech). The manual
	// does not give SINAD or squelch limits, so use the existing FM convention.
	static const float POWER[COUNT] = {1000, 1000, 2000, 1000, 5000, 1000, 1000, 1000, 5000};
	// Terminal microvolts on the common 50 ohm scale. R-148 manual 3.3:
	// 0.8 uV on ordinary channels at 10:1 voltage S/N, or 20 dB.
	static const float SENSE[COUNT] = {0.5, 0.5, 0.5, 0.8, 1.5, 0.5, 0.25, 0.22, 0.35};
	static const float RATED[COUNT] = {10, 10, 10, 20, 20, 12, 12, 12, 12};
	// Receiver bandwidth and test deviation in kHz.
	static const float BAND[COUNT] = {30, 30, 30, 18, 16, 22, 16, 11, 19};
	static const float SWING[COUNT] = {9, 9, 7.2, 5, 5, 5, 3, 1.5, 6.5};
	// Voice over noise that opens the squelch, in dB. Zero is a set without one.
	// The R-148 has switchable squelch. Use a representative open threshold
	// for routine calls, distinct from the sensitivity test's voice ratio.
	static const float SQUELCH[COUNT] = {10, 10, 10, 10, 0, 12, 12, 12, 12};
	// Voice this far over noise is as clean as these sets get. RF-10 manual, items 7 and 15.
	static const float CLEAN = 30;
	// Voice fainter than this under the noise counts as no signal.
	static const float BURIED = 1;
	// Highest speech frequency in kHz.
	static const float SPEECH = 3;
	// TIA-603-E 1.3.3.6 reference response for the two generic land mobile
	// presets. Frequencies in kHz, with unity gain at the SINAD test tone.
	protected static const float SPEECH_LOW = 0.3;
	protected static const float TEST_TONE = 1;
	protected static const float FLAT_HISS = SPEECH * SPEECH * SPEECH / 3;
	protected static const float FM_HISS = TEST_TONE * TEST_TONE * (SPEECH - SPEECH_LOW);
	protected static const float FM_CLICKS = TEST_TONE * TEST_TONE * (1 / SPEECH_LOW - 1 / SPEECH);
	// Historical two-whip reference for the experiment, readout and V16
	// export only. Live propagation uses the installed gains directly.
	static const float PAIR_LOSS = 28.3;
	protected static ref array<float> s_aFigure;
	protected static ref array<float> s_aOpen;
	protected static ref array<float> s_aClean;

	static float Milliwatts(int model)
	{
		return POWER[model];
	}

	//------------------------------------------------------------------------------------------------
	static float Whip(int model, bool rack)
	{
		return GRAY_Antenna.Loss(GRAY_RadioKit.Aerial(0, model, rack), GRAY_Antenna.REFERENCE_MHZ, rack);
	}

	//------------------------------------------------------------------------------------------------
	// Thermal noise in the receiver's bandwidth, in dBm.
	static float Thermal(int model)
	{
		// Fill the tables before a caller nests them in a longer sum. The first such call came out wrong.
		Prepare();
		return -144 + 10 * Math.Log10(BAND[model]);
	}

	//------------------------------------------------------------------------------------------------
	// Noise the receiver adds, over thermal noise in dB. Follows from the rated sensitivity.
	static float Figure(int model)
	{
		Prepare();
		return s_aFigure[model];
	}

	//------------------------------------------------------------------------------------------------
	// Carrier over noise in dB that the set needs before a call is heard.
	static float OpenAt(int model)
	{
		Prepare();
		return s_aOpen[model];
	}

	// ETSI EN 300 698-1 §9.13 gives a 3–6 dB reference for VHF FM.
	// Only an acquired carrier can use the extra margin. Keep cold starts,
	// the demodulator floor and packet expiry independent of this setting.
	static const float NORMAL_BAND_DB = 3;
	static const float ASSISTED_BAND_DB = 6;

	//------------------------------------------------------------------------------------------------
	static float SquelchBand(int model)
	{
		if (SQUELCH[model] <= 0)
			return 0;
		if (SCR_BaseGameMode.GRAY_FeatureOwner() && GRAY_Features.Enabled(GRAY_Features.RADIO_SQUELCH_ASSIST))
			return ASSISTED_BAND_DB;
		return NORMAL_BAND_DB;
	}

	//------------------------------------------------------------------------------------------------
	// Carrier over noise in dB that gives the cleanest voice.
	static float CleanAt(int model)
	{
		Prepare();
		return s_aClean[model];
	}

	//------------------------------------------------------------------------------------------------
	protected static void Prepare()
	{
		if (s_aFigure)
			return;
		s_aFigure = {};
		s_aOpen = {};
		s_aClean = {};
		for (int i = 0; i < COUNT; i++)
		{
			// Microvolts across 50 ohms to dBm.
			float rated = 20 * Math.Log10(SENSE[i]) - 107;
			s_aFigure.Insert(rated - Needed(i, RATED[i]) - Thermal(i));
			s_aOpen.Insert(Needed(i, Math.Max(SQUELCH[i], BURIED)));
			s_aClean.Insert(Needed(i, CLEAN));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Monitor removes the operator's squelch. Speech is still lost at
	// the existing detector floor. Solve only on first use of a given pair.
	protected static ref map<int, float> s_mDetector;

	static float DetectorAt(int txModel, int rxModel)
	{
		if (!s_mDetector)
			s_mDetector = new map<int, float>();
		int key = txModel * COUNT + rxModel;
		float threshold;
		if (!s_mDetector.Find(key, threshold))
		{
			threshold = Needed(rxModel, BURIED, txModel);
			s_mDetector.Set(key, threshold);
		}
		return threshold;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Needed(int model, float voice, int txModel = -1)
	{
		if (txModel < 0)
			txModel = model;
		float low = -15;
		float high = 40;
		for (int i = 0; i < 30; i++)
		{
			float mid = (low + high) * 0.5;
			if (Voice(mid, txModel, model) < voice)
				low = mid;
			else
				high = mid;
		}
		return high;
	}

	//------------------------------------------------------------------------------------------------
	// The wide-channel EN 300 086 test permits a 14 dB result with
	// 8 dB separation. Use that point as our nominal capture curve anchor.
	// The steeper losing side is a gameplay fit, not a receiver specification.
	static const float CAPTURE_AT_TIE = 14 - 8;
	static const float LOSING_SLOPE = 2;

	// Complementary error function for x >= 0 (Abramowitz and Stegun 7.1.25).
	// Both the discriminator and co-channel capture already know exp(-x²).
	static float NoiseTail(float x, float drop)
	{
		float k = 1 / (1 + 0.47047 * x);
		return k * (0.3480242 + k * (0.7478556 * k - 0.0958798)) * drop;
	}

	// Voice over noise and distortion (SINAD, dB) out of an FM receiver, from Rice's click theory.
	// It improves faster than the signal, then collapses in clicks near the threshold.
	// carrier is over noise and lead over the sum of interfering powers, both in dB.
	static float Voice(float carrier, int txModel, int rxModel, float lead = 200, GRAY_FMParts parts = null)
	{
		float ratio = Math.Pow(10, Math.Clamp(carrier, -30, 60) * 0.1);
		float band = BAND[rxModel];
		// The receiver's filter clips a wider transmission.
		float swing = Math.Min(SWING[txModel], band * 0.5 - SPEECH);
		float drop = Math.Pow(2.718282, -Math.Min(ratio, 60));
		float kept = (1 - drop) * (1 - drop);
		// Integrate discriminator noise (f squared) and impulses (flat) through
		// the receiver power response. Six dB/octave de-emphasis contributes
		// (test tone / f) squared. The sensitivity solver uses the same integral.
		float hissBand = FLAT_HISS;
		float clickBand = SPEECH;
		if (rxModel == FM25 || rxModel == FM12 || rxModel == ASIP)
		{
			hissBand = FM_HISS;
			clickBand = FM_CLICKS;
		}
		float hiss = hissBand * kept / (ratio * band);
		float tail = NoiseTail(Math.Sqrt(ratio), drop);
		float clicks = 2 * clickBand * (band * 0.288675 * tail + 0.63662 * swing * drop);
		float wanted = Math.Max(0.000001, swing * swing * 0.5 * kept);
		float noise = (hiss + clicks) / wanted;
		float competing;
		if (lead < 100)
		{
			float over = CAPTURE_AT_TIE + lead;
			if (lead < 0)
				over = CAPTURE_AT_TIE + LOSING_SLOPE * lead;
			competing = Math.Pow(10, Math.Max(over, -60) * -0.1);
			noise += competing;
		}
		if (parts)
			parts.Set(hiss, clicks, competing * wanted);
		return 10 * Math.Log10(1 + 1 / noise);
	}

	// How far a receiver holds off a transmitter on another channel, in dB over one on its own
	// channel that hurts equally. The filter does the work close in, set by its width. Beyond that
	// the limit is overload. ETSI EN 300 086-1 clauses 5.2.4, 5.2.5 and 5.2.8: 8, 70 and 84 dB.
	static float Rejection(int model, float offset)
	{
		float half = BAND[model] * 0.5;
		if (offset <= half)
			return 0;
		// The PRC-77 family is 6 dB down at 32 kHz wide and 60 dB down at 100 kHz.
		float held = 6 + 54 * Math.Log10(offset / half) / Math.Log10(100.0 / 32);
		held = Math.Min(held, 70 + 14 * Math.Clamp(Math.Log10(Math.Max(offset, 50) / 50) / Math.Log10(1000.0 / 50), 0, 1));
		return held + 8;
	}

	//------------------------------------------------------------------------------------------------
	static float PowerDbm(float mw)
	{
		return 10 * Math.Log10(mw);
	}

	//------------------------------------------------------------------------------------------------
	// Preserve the reference-pair convention of existing diagnostic callers.
	static float GroundWave(float mhz, float distance, float tx, float rx)
	{
		return PAIR_LOSS + GRAY_RadioPath.FlatGround(mhz, distance, tx, rx);
	}
}

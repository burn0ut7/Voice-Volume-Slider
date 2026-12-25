// Published figures of the real sets, and the FM receiver theory that turns them into clarity.
// Sources and gaps are in RADIO-PROPAGATION.md#radio-hardware. The delivery radius never enters this model.
class GRAY_RadioHardware
{
	static const int UNKNOWN = 0;
	static const int PRC68 = 1;
	static const int PRC77 = 2;
	static const int R148 = 3;
	static const int R107M = 4;
	static const int RF10 = 5;

	static int Match(string path)
	{
		path.ToLower();
		switch (path)
		{
			case "prefabs/radio_voiceanprc68.et":
			case "prefabs/items/equipment/radios/radio_anprc68.et":
				return PRC68;
			case "prefabs/items/equipment/radios/radio_anprc77.et":
			case "prefabs/items/equipment/radios/radio_anprc77_cok.et":
				return PRC77;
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
		int model = Match(data.GetPrefabName().GetPath());
		BaseContainer source = data.GetPrefab();
		while (!model && source)
		{
			source = source.GetAncestor();
			if (source)
				model = Match(source.GetResourceName().GetPath());
		}
		return model;
	}

	static string Label(int model)
	{
		string labels[6] = {"Proxy", "PRC-68", "PRC-77", "R-148", "R-107M", "RF-10"};
		return labels[Math.ClampInt(model, 0, RF10)];
	}

	// Order of every table: unknown set, PRC-68, PRC-77, R-148, R-107M, RF-10.
	// An unknown set is treated as a PRC-68.
	static const float POWER[6] = {1000, 1000, 2000, 1000, 5000, 1000};
	// Whip length in metres.
	static const float WHIP[6] = {0.71, 0.71, 0.91, 1.5, 1.5, 1.5};
	// Rated sensitivity in microvolts across 50 ohms, and the voice over noise it is rated for, in dB.
	static const float SENSE[6] = {0.5, 0.5, 0.5, 1.5, 1.5, 0.5};
	static const float RATED[6] = {10, 10, 10, 20, 20, 12};
	// Receiver bandwidth and test deviation in kHz.
	static const float BAND[6] = {30, 30, 30, 16, 16, 22};
	static const float SWING[6] = {9, 9, 7.2, 5, 5, 5};
	// Voice over noise that opens the squelch, in dB. Zero is a set without one.
	static const float SQUELCH[6] = {10, 10, 10, 0, 0, 12};
	// Voice this far over noise is as clean as these sets get. RF-10 manual, items 7 and 15.
	static const float CLEAN = 30;
	// Voice fainter than this under the noise counts as no signal.
	static const float BURIED = 1;
	// Highest speech frequency in kHz.
	static const float SPEECH = 3;
	// Loss of a 1.5 m whip on a carried set, from the RF-10's published 5 km. A shorter whip
	// loses 20 dB for each tenfold cut in length.
	static const float WHIP_LOSS = 10.9;
	// Loss of both antennas that the distance fit below already contains.
	static const float PAIR_LOSS = 28.3;
	// Whip on a vehicle rack.
	static const float RACK_WHIP = 3;
	protected static ref array<float> s_aWhipLoss;
	protected static float s_fRackLoss;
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
		if (!s_aWhipLoss)
		{
			s_aWhipLoss = {};
			foreach (float length : WHIP)
				s_aWhipLoss.Insert(WHIP_LOSS + 20 * Math.Log10(1.5 / length));
			s_fRackLoss = WHIP_LOSS + 20 * Math.Log10(1.5 / RACK_WHIP);
		}
		if (rack)
			return s_fRackLoss;
		return s_aWhipLoss[model];
	}

	//------------------------------------------------------------------------------------------------
	// Foreign signal reports use the reference receiver. Both sides use
	// the same correction, even when the actual receiver is a vehicle rack.
	static float ReceiveGain(int model, bool rack)
	{
		float referenceLoss = Whip(UNKNOWN, false);
		return referenceLoss - Whip(model, rack);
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
		for (int i = 0; i < 6; i++)
		{
			// Microvolts across 50 ohms to dBm.
			float rated = 20 * Math.Log10(SENSE[i]) - 107;
			s_aFigure.Insert(rated - Needed(i, RATED[i]) - Thermal(i));
			s_aOpen.Insert(Needed(i, Math.Max(SQUELCH[i], BURIED)));
			s_aClean.Insert(Needed(i, CLEAN));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static float Needed(int model, float voice)
	{
		float low = -15;
		float high = 40;
		for (int i = 0; i < 30; i++)
		{
			float mid = (low + high) * 0.5;
			if (Voice(mid, model, model) < voice)
				low = mid;
			else
				high = mid;
		}
		return high;
	}

	//------------------------------------------------------------------------------------------------
	// Voice over noise and distortion (SINAD, dB) out of an FM receiver, from Rice's click theory.
	// It improves faster than the signal, then collapses in clicks near the threshold.
	// carrier is over noise and lead over the strongest other transmitter, both in dB.
	static float Voice(float carrier, int txModel, int rxModel, float lead = 200)
	{
		float ratio = Math.Pow(10, Math.Clamp(carrier, -30, 60) * 0.1);
		float band = BAND[rxModel];
		// The receiver's filter clips a wider transmission.
		float swing = Math.Min(SWING[txModel], band * 0.5 - SPEECH);
		float drop = Math.Pow(2.718282, -Math.Min(ratio, 60));
		float kept = (1 - drop) * (1 - drop);
		float hiss = SPEECH * SPEECH * SPEECH * kept / (3 * ratio * band);
		// Complementary error function of the root of the ratio, Abramowitz and Stegun 7.1.25.
		float k = 1 / (1 + 0.47047 * Math.Sqrt(ratio));
		float tail = k * (0.3480242 + k * (0.7478556 * k - 0.0958798)) * drop;
		float clicks = 2 * SPEECH * (band * 0.288675 * tail + 0.63662 * swing * drop);
		float noise = (hiss + clicks) / Math.Max(0.000001, swing * swing * 0.5 * kept);
		// EN 300 086 lets another transmitter 8 dB down pull the voice to 14 dB. The slope below
		// an even match is a judgment for FM capture.
		if (lead < 100)
		{
			float over = 6 + lead;
			if (lead < 0)
				over = 6 + 2 * lead;
			noise += Math.Pow(10, Math.Max(over, -60) * -0.1);
		}
		return 10 * Math.Log10(1 + 1 / noise);
	}

	static float PowerDbm(float mw)
	{
		return 10 * Math.Log10(mw);
	}

	// Excess over free space at the 46 MHz reference, including PAIR_LOSS for the two antennas.
	// Fit 1 W / 3.25 km to -113 dBm. A 35 dB/decade total slope gives 5 W / 5.15 km.
	// Borrow the rural mobile-height slope from ITU-R P.1546-6 (28b).
	// Both ends share the 1.5 m reference so reversing the link is reciprocal.
	// Freeze the slope at 30 MHz below the recommendation's frequency domain.
	static float HeightGain(float mhz, float txAGL, float rxAGL)
	{
		float slope = 3.2 + 6.2 * Math.Log10(Math.Max(30, mhz));
		float heightProduct = Math.Max(0.1, txAGL) * Math.Max(0.1, rxAGL);
		return slope * Math.Log10(heightProduct / 2.25);
	}

	static float Excess(float distance, float heightGain)
	{
		return Math.Max(0, Spread(distance, heightGain));
	}

	static float Spread(float distance, float heightGain)
	{
		float referenceFree = 20 * Math.Log10(4 * Math.PI * 3250 * 46 / 299.792458);
		return 143 - referenceFree + 15 * Math.Log10(Math.Max(1, distance) / 3250) - heightGain;
	}

	// Loss that a low antenna keeps on any site. Open-ground height gain below 10 m
	// (ITU-R P.2108 slope) plus the 8.4 dB left between the ITU flat-ground sum and
	// the 3.25 km portable reference.
	static float NearLoss(float mhz, float txAGL, float rxAGL)
	{
		float slope = 3.2 + 6.2 * Math.Log10(Math.Max(30, mhz));
		return 8.4 - slope * (Math.Log10(Math.Clamp(txAGL, 0.1, 10) * 0.1) + Math.Log10(Math.Clamp(rxAGL, 0.1, 10) * 0.1));
	}
}

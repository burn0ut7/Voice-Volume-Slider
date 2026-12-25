// ACRE-inspired low-band portable reference. The delivery radius never enters this model.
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

	// ACRE initializes the PRC-77 at 3500 mW. Trial the high setting on R-107M.
	static float Milliwatts(int model)
	{
		if (model == PRC77)
			return 3500;
		if (model == R107M)
			return 5000;
		return 1000;
	}

	static float PowerDbm(float mw)
	{
		return 10 * Math.Log10(mw);
	}

	// Excess over free space at the 46 MHz reference, including portable pair losses.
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

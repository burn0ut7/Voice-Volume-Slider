#ifdef ENABLE_DIAG
// All settings below are hypothetical. Nothing here changes native delivery or audio.
class GRAY_RadioExperiment
{
	int Tx;
	int Rx;
	int Antenna;
	int Tilt;
	int Clutter;
	int Reflection;
	int Rival;
	int Noise;
	int Duplex;
	int Budget;
	int Model;
	float MHz;
	float PathLoss;
	float Gain;
	float Fade;
	float Margin;
	float Reverse;
	float Received;
	float NoiseFloor;
	float Sensitivity;
	float RivalPower;
	float Capture;
	float Threshold;
	float AntennaLoss;
	float TiltLoss;
	float CoverLoss;
	float Power;
	float Reserve;
	float Quality;
	bool Open;
	string Reason;

	//------------------------------------------------------------------------------------------------
	static string Name(int model)
	{
		string names[5] = {"Hybrid", "Single edge", "Free space", "Deygout", "Bullington"};
		return names[model];
	}

	//------------------------------------------------------------------------------------------------
	int Configure()
	{
		Tx = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_POWER);
		Rx = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RETURN);
		Antenna = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_AERIAL);
		Tilt = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_TILT);
		Clutter = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_COVER);
		Reflection = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_BOUNCE);
		Rival = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_RIVAL);
		Noise = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_NOISE);
		Duplex = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_DUPLEX);
		return Tx + 4 * Rx + 16 * Antenna + 64 * Tilt + 256 * Clutter + 2048 * Reflection + 8192 * Rival + 65536 * Noise + 262144 * Duplex;
	}

	//------------------------------------------------------------------------------------------------
	// Reciprocal two-ray experiment over an idealized plane. Use the stable
	// difference of squares to retain path differences on kilometre-long links.
	protected float ReflectionGain(GRAY_RadioPath path)
	{
		if (!Reflection || path.Clearance <= 0)
			return 0;

		float tx = Math.Max(0, path.Source[1] - path.Ground[0]);
		float rx = Math.Max(0, path.Listener[1] - path.Ground[path.Segments]);
		float span = path.Step * path.Segments;
		float direct = Math.Sqrt(span * span + (tx - rx) * (tx - rx));
		float reflected = Math.Sqrt(span * span + (tx + rx) * (tx + rx));
		float excess = 4 * tx * rx / (direct + reflected);
		float amplitude = 0.45;
		if (Reflection == 2)
			amplitude = 0.7;
		amplitude *= direct / reflected * Math.Clamp(path.Clearance / 1.5, 0, 1);
		amplitude /= 1.0 + path.Roughness / 12.0;
		float phase = Math.PI2 * excess / path.Wavelength;
		return 10 * Math.Log10(1 + amplitude * amplitude - 2 * amplitude * Math.Cos(phase));
	}

	//------------------------------------------------------------------------------------------------
	// Path must already be tuned. A 1 W pair on quiet, ideal equipment
	// recovers the original adjustable 82/92/102 dB gameplay budgets.
	void Evaluate(GRAY_RadioPath path, float mhz, int budget, int model)
	{
		MHz = mhz;
		Budget = budget;
		Model = model;
		PathLoss = path.Loss(model);
		float powers[4] = {30, 20, 36.99, 43.98};
		Power = powers[Tx];
		float centers[4] = {0, 38, 46, 54};
		float center = centers[Antenna];
		AntennaLoss = 0;
		if (center > 0)
		{
			float offset = (mhz - center) / 12.0;
			AntennaLoss = 10 * Math.Log10(1 + offset * offset);
		}
		float tilt[4] = {0, 3.01, 6.02, 18};
		TiltLoss = tilt[Tilt];
		float losses[5] = {0, 4, 8, 14, 24};
		CoverLoss = losses[Clutter];
		Fade = ReflectionGain(path);
		Gain = Fade - AntennaLoss - TiltLoss - CoverLoss;
		Received = Power + Gain - PathLoss;
		NoiseFloor = -110 + 10 * Noise;
		Sensitivity = -100;
		Reserve = 130 - budget;
		Threshold = Math.Max(Sensitivity, NoiseFloor + 10) + Reserve;
		float carriers[5] = {-200, -85, -70, -55, -40};
		RivalPower = carriers[Rival];
		Capture = Received - RivalPower;
		Margin = ModelMargin(PathLoss);
		Reverse = powers[Rx] + Gain - PathLoss - Threshold;
		Reason = "Link budget";
		if (Noise)
			Reason = "Noise floor";
		if (Rival && Capture - 6 < Received - Threshold)
			Reason = "Co-channel";
		if (Duplex)
			Reason = "RX transmitting";
	}

	//------------------------------------------------------------------------------------------------
	float ModelMargin(float loss)
	{
		float margin = Power + Gain - loss - Threshold;
		if (Rival)
			margin = Math.Min(margin, Power + Gain - loss - RivalPower - 6);
		return margin;
	}

	//------------------------------------------------------------------------------------------------
	void Squelch(bool reset)
	{
		if (reset || !Open)
			Open = Margin >= 3;
		else
			Open = Margin >= 0;
		if (Duplex)
			Open = false;
		Quality = 0;
		if (Open)
			Quality = Math.Clamp(Margin / 18, 0, 1);
	}
}
#endif

// Socket names mean compatible feed + matching network, not just the thread.
// Keep IDs stable. Antenna IDs are also used in the hardware CSV.
enum GRAY_ERadioSocket
{
	AUTO,
	PRC68,
	PRC77,
	R148,
	R107M,
	RF10,
	VEHICLE,
	BNC,
	TNC,
	MBITR_TNC,
	PRC117F_VHF,
	AIRCRAFT
}

enum GRAY_EAntenna
{
	AUTO,
	PRC68_TAPE,
	PRC68_SHORT,
	PRC77_AT892,
	PRC77_AT271,
	R148_WHIP,
	R107M_WHIP,
	RF10_LONG,
	RF10_SHORT,
	VEHICLE_WHIP,
	BNC_1M,
	BNC_04M,
	TNC_1M,
	TNC_123M,
	WHIP_CM,
	INSTALLED_DBI,
	MBITR_VHF_BLADE,
	MBITR_BROADBAND,
	MBITR_DUAL_BAND,
	PRC117F_BLADE,
	PRC117F_SECTIONAL,
	AS1729_VRC,
	VEHICLE_4M,
	VEHICLE_LOW_PROFILE,
	AIRCRAFT_BLADE,
	AIRCRAFT_WHIP,
	VEHICLE_240CM,
	R123_3M,
	R123_2M,
	R123_1M,
	R123_WIRE
}

class GRAY_Antenna
{
	// Installed gain has the opposite sign to terminal loss. Keep the server's
	// interference shortcuts conservative for the whole configurable range.
	static const float MIN_LOSS = -10;
	static const float MAX_LOSS = 40;
	// Rate every whip at the same point. Retuning cannot move one whip past
	// the length limit while another still improves.
	static const float REFERENCE_MHZ = 46;
	protected static const float REFERENCE_CM = 7494.8 / REFERENCE_MHZ;
	// Loss of a whip long enough to need no loading coil, on any set or vehicle. Measured gain of a
	// 2.4 m whip near 46 MHz is -5.8 dBi, Comrod VHF30512DB-HG.
	static const float WHIP_LOSS = 5.8;
	// Reserve 0..255 for catalog entries. Other codes are self-contained in
	// the radio report, including for a transmitter outside body replication.
	protected static const int CM_BASE = 255;
	protected static const int MAX_CM = 1000;
	protected static const int ZERO_DBI = 1700;
	// Added to any code while the whip lies flat.
	static const int FLAT = 4096;

	// Keep the two numeric editor choices (14, 15) out of the catalog.
	// First entry per feed is the issued antenna. A feed includes its matching unit.
	protected static const ref array<int> SOCKET = {
		GRAY_ERadioSocket.AUTO,
		GRAY_ERadioSocket.PRC68, GRAY_ERadioSocket.PRC68,
		GRAY_ERadioSocket.PRC77, GRAY_ERadioSocket.PRC77,
		GRAY_ERadioSocket.R148, GRAY_ERadioSocket.R107M,
		GRAY_ERadioSocket.RF10, GRAY_ERadioSocket.RF10, GRAY_ERadioSocket.VEHICLE,
		GRAY_ERadioSocket.BNC, GRAY_ERadioSocket.BNC, GRAY_ERadioSocket.TNC, GRAY_ERadioSocket.TNC,
		GRAY_ERadioSocket.AUTO, GRAY_ERadioSocket.AUTO,
		GRAY_ERadioSocket.MBITR_TNC, GRAY_ERadioSocket.MBITR_TNC, GRAY_ERadioSocket.MBITR_TNC,
		GRAY_ERadioSocket.PRC117F_VHF, GRAY_ERadioSocket.PRC117F_VHF,
		GRAY_ERadioSocket.VEHICLE, GRAY_ERadioSocket.VEHICLE, GRAY_ERadioSocket.VEHICLE,
		GRAY_ERadioSocket.AIRCRAFT, GRAY_ERadioSocket.AIRCRAFT,
		GRAY_ERadioSocket.VEHICLE,
		GRAY_ERadioSocket.VEHICLE, GRAY_ERadioSocket.VEHICLE, GRAY_ERadioSocket.VEHICLE, GRAY_ERadioSocket.VEHICLE
	};
	protected static const ref array<string> NAME = {
		"Reference", "PRC-68 tape", "PRC-68 short", "AT-892", "AT-271", "R-148 whip", "R-107M whip",
		"RF-10 1.5 m", "RF-10 0.5 m", "Rack 3 m", "BNC 1 m", "BNC 0.4 m", "TNC 1 m", "TNC 1.23 m",
		"Reference", "Reference", "VHF 122 cm", "Wide 34 cm", "Dual 51 cm", "Blade 122 cm", "Whip 265 cm",
		"AS-1729/VRC", "R-123M 4 m", "Rack 1.9 m", "Air 37 cm", "Air 147 cm", "Rack 2.4 m",
		"R-123M 3 m", "R-123M 2 m", "R-123M 1 m", "R-123M wire"
	};
	// Zero length means the catalog supplies a response instead of the whip estimate.
	protected static const ref array<int> LENGTH_CM = {
		71, 71, 15, 91, 288, 150, 150, 0, 0, 300, 100, 40, 100, 123,
		0, 0, 0, 0, 0, 122, 265, 320, 0, 0, 0, 147, 0, 0, 0, 0, 0
	};
	protected static ref array<float> s_aShortfall;
	protected static float s_fLastMHz = REFERENCE_MHZ;
	protected static float s_fBandLoss;

	//------------------------------------------------------------------------------------------------
	static int Socket(int model, bool rack)
	{
		if (rack)
			return GRAY_ERadioSocket.VEHICLE;
		// Only named sets have a known matching network. Generic FM models
		// must not acquire a vehicle or BNC socket from their numeric ID.
		if (model > GRAY_RadioHardware.RF10)
			return GRAY_ERadioSocket.AUTO;
		return model;
	}

	//------------------------------------------------------------------------------------------------
	static int Custom(int choice, float value)
	{
		if (choice == GRAY_EAntenna.WHIP_CM && value >= 1 && value <= MAX_CM)
			return CM_BASE + Math.Round(value);
		if (choice == GRAY_EAntenna.INSTALLED_DBI && value >= -MAX_LOSS && value <= -MIN_LOSS)
			return ZERO_DBI + Math.Round(10 * value);
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool Fits(int socket, int antenna)
	{
		if (socket == GRAY_ERadioSocket.AUTO || antenna <= 0 || antenna >= SOCKET.Count())
			return false;
		return SOCKET[antenna] == socket;
	}

	//------------------------------------------------------------------------------------------------
	//! A custom length or net gain describes an antenna already matched to this set.
	static int Option(int socket, int choice, float value)
	{
		if (Fits(socket, choice))
			return choice;
		return Custom(choice, value);
	}

	//------------------------------------------------------------------------------------------------
	static int Next(int socket, int current, int custom = 0)
	{
		if (socket == GRAY_ERadioSocket.AUTO)
			return custom;
		// The authored whip is an extra compatible option on this set alone.
		if (current == custom)
			current = 0;
		for (int step = 1; step <= SOCKET.Count(); step++)
		{
			int id = (current + step) % SOCKET.Count();
			if (!id && custom)
				return custom;
			if (Fits(socket, id))
				return id;
		}
		return GRAY_EAntenna.AUTO;
	}

	//------------------------------------------------------------------------------------------------
	static bool Installed(int id)
	{
		return id >= ZERO_DBI - MAX_LOSS * 10 && id <= ZERO_DBI - MIN_LOSS * 10;
	}

	//------------------------------------------------------------------------------------------------
	// Polarization belongs to the pair, not to either antenna's efficiency.
	// Both flat assumes parallel whips broadside. One flat uses the median
	// cross-polar discrimination estimate. Interpolate in log frequency from
	// ITU-R P.1406 §5.1.1 (35 MHz) to the NTIA Colorado data (101.5 MHz).
	static float PairPattern(bool txFlat, bool rxFlat, float uprightLoss, float mhz)
	{
		if (!txFlat && !rxFlat)
			return uprightLoss;
		if (txFlat && rxFlat)
			return 0;
		// (18 - 12.3) / log10(101.5 / 35)
		return 18 - 12.327043 * Math.Log10(Math.Clamp(mhz, 35, 101.5) / 35);
	}

	//------------------------------------------------------------------------------------------------
	static string Label(int id)
	{
		if (id >= FLAT)
			return Label(id - FLAT) + ", flat";
		if (id > CM_BASE && id <= CM_BASE + MAX_CM)
			return (id - CM_BASE).ToString() + " cm whip";
		if (Installed(id))
		{
			string gain = ((id - ZERO_DBI) * 0.1).ToString(-1, 1) + " dBi";
			if (id > ZERO_DBI)
				return "+" + gain;
			return gain;
		}
		if (id < 0 || id >= NAME.Count())
			return NAME[0];
		return NAME[id];
	}

	//------------------------------------------------------------------------------------------------
	// Radiation resistance falls with length squared, while the coil that tunes a short whip grows
	// and wastes more. Together the loss follows length cubed. See RADIO-PROPAGATION.md#radio-hardware.
	protected static float Shortfall(int cm)
	{
		if (cm >= REFERENCE_CM)
			return 0;
		// Only shorter whips reach the cache, so zero always means uncomputed.
		if (!s_aShortfall)
		{
			s_aShortfall = {};
			s_aShortfall.Resize(Math.Ceil(REFERENCE_CM));
		}
		if (s_aShortfall[cm] == 0)
			s_aShortfall[cm] = 30 * Math.Log10(REFERENCE_CM / cm);
		return s_aShortfall[cm];
	}

	//------------------------------------------------------------------------------------------------
	// The ground path already favours lower channels. One gentle response for
	// all whips offsets most of that bias without any tuning or resonance traps.
	// See RADIO-EXPERIMENTS.md#antenna-channel-sweep.
	protected static float BandLoss(float mhz)
	{
		if (mhz != s_fLastMHz)
		{
			s_fBandLoss = 15 * Math.Log10(REFERENCE_MHZ / Math.Clamp(mhz, 30, 76));
			s_fLastMHz = mhz;
		}
		return s_fBandLoss;
	}

	//------------------------------------------------------------------------------------------------
	// RF-10 technical description, fig. 54. Loss against the same reference
	// dipole at 44..54 MHz in 2 MHz steps. Calibrate only the differences,
	// retaining the game's 1.5 m whip reference at 46 MHz.
	protected static const float RF10_ROD[6] = {3.4, 3.0, 2.5, 2.8, 3.6, 4.9};
	protected static const float RF10_LOADED[6] = {16, 13.3, 9.4, 10, 11.1, 13.3};

	//------------------------------------------------------------------------------------------------
	protected static float RF10Loss(float mhz, bool shortened)
	{
		float step = Math.Clamp((mhz - 44) * 0.5, 0, 5);
		int i = Math.Min(Math.Floor(step), 4);
		float datum = WHIP_LOSS + Shortfall(150) - RF10_ROD[1];
		if (shortened)
			return datum + Math.Lerp(RF10_LOADED[i], RF10_LOADED[i + 1], step - i);
		return datum + Math.Lerp(RF10_ROD[i], RF10_ROD[i + 1], step - i);
	}

	//------------------------------------------------------------------------------------------------
	// Net assembly response. No extra length or band term.
	protected static float MatchedLoss(int id, float mhz)
	{
		switch (id)
		{
			case GRAY_EAntenna.RF10_LONG:
			case GRAY_EAntenna.RF10_SHORT:
				return RF10Loss(mhz, id == GRAY_EAntenna.RF10_SHORT);
			// The R-123M manual, table 1, gives relative planning ranges.
			// Use 20 log10(4 / metres) per end, precomputed. The 0 dBi datum
			// and emergency wire are effective fits, not measured antenna gains.
			case GRAY_EAntenna.VEHICLE_4M:
				return 0;
			case GRAY_EAntenna.R123_3M:
				return 2.498775;
			case GRAY_EAntenna.R123_2M:
				return 6.0206;
			case GRAY_EAntenna.R123_1M:
				return 12.0412;
			case GRAY_EAntenna.R123_WIRE:
				return 30;
			// Prefer the later Thales part-specific dBi data to the older manual.
			case GRAY_EAntenna.MBITR_VHF_BLADE:
				if (mhz <= 60)
					return Math.Lerp(15, 5, Math.Clamp((mhz - 30) / 30, 0, 1));
				if (mhz <= 90)
					return (90 - mhz) / 6;
				// Soft out-of-band falloff, not a hard tuning or delivery limit.
				return Math.Min(MAX_LOSS, 40 * Math.Log10(mhz / 90));
			case GRAY_EAntenna.MBITR_BROADBAND:
				if (mhz <= 90)
					return Math.Lerp(40, 15, Math.Clamp((mhz - 30) / 60, 0, 1));
				if (mhz < 130)
					return 15 - (mhz - 90) * 0.25;
				// Smooth the catalog's step either side of 210 and 310 MHz.
				return 5 - 3 * Math.Clamp((50 - Math.AbsFloat(mhz - 260)) * 0.1, 0, 1);
			case GRAY_EAntenna.MBITR_DUAL_BAND:
				if (mhz <= 90)
					return Math.Lerp(25, 12, Math.Clamp((mhz - 30) / 30, 0, 1));
				if (mhz < 220)
					return Math.Lerp(12, 2, (mhz - 90) / 130);
				return 2 + 3 * Math.Clamp((mhz - 380) / 132, 0, 1);
			case GRAY_EAntenna.AIRCRAFT_BLADE:
				// Representative top-loaded blade, 21-50-02. VHF low band only.
				return Math.Lerp(17.5, 7, Math.Clamp((mhz - 30) / 58, 0, 1));
			case GRAY_EAntenna.VEHICLE_LOW_PROFILE:
				// Smooth the broad trend of the Comrod 1.9 m VHF curve.
				if (mhz <= 42)
					return Math.Lerp(7, 9.5, Math.Clamp((mhz - 30) / 12, 0, 1));
				return Math.Lerp(9.5, 6, Math.Clamp((mhz - 42) / 34, 0, 1));
			case GRAY_EAntenna.VEHICLE_240CM:
				// VHF30512DB-HG, broad horizontal trend across the game band.
				if (mhz <= 50)
					return Math.Lerp(5.8, 6.2, Math.Clamp((mhz - 30) / 20, 0, 1));
				if (mhz < 62)
					return Math.Lerp(6.2, 5.3, (mhz - 50) / 12);
				return Math.Lerp(5.3, 1.5, Math.Clamp((mhz - 62) / 14, 0, 1));
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	// Smooth the edge of the direct path and the near-field transition.
	protected static float Blend(float t)
	{
		return t * t * (3 - 2 * t);
	}

	//------------------------------------------------------------------------------------------------
	// Two vertical short dipoles give cos^4(elevation) in power. Leave a
	// diffuse component (12 dB direct to scattered power) to soften the
	// overhead null. This is a direct-ray term, never a receiver noise loss.
	static float Elevation(GRAY_RadioPath path)
	{
		float span = path.Distance;
		float rise = Math.AbsFloat(path.Listener[1] - path.Source[1]);
		if (span <= 2 || rise <= 0.02 * span)
			return 0;
		float weight = 1;
		// A vertical shot has no terrain profile, even in clear air.
		if (path.Step * path.Segments >= 2)
		{
			float gap = path.FresnelRatio;
			if (path.UseSite)
				gap = path.SiteRatio();
			if (gap <= 0)
				return 0;
			if (gap < 0.6)
				weight = Blend(gap / 0.6);
		}
		if (span < 10)
			weight *= Blend((span - 2) * 0.125);
		float sine = rise / span;
		float transverse = 1 - sine * sine;
		return -10 * weight * Math.Log10(0.059351 + 0.940649 * transverse * transverse);
	}

	//------------------------------------------------------------------------------------------------
	// Apply once per terminal to signals, interference and external noise.
	// Installed gain already includes the mount and feed.
	static float Loss(int id, float mhz, bool rack = false)
	{
		if (id >= FLAT)
			id -= FLAT;
		if (Installed(id))
			return (ZERO_DBI - id) * 0.1;
		int cm = LENGTH_CM[0];
		if (id > CM_BASE && id <= CM_BASE + MAX_CM)
			cm = id - CM_BASE;
		else if (id > 0 && id < LENGTH_CM.Count())
		{
			cm = LENGTH_CM[id];
			if (!cm)
			{
				float loss = MatchedLoss(id, mhz);
				if (loss >= 0)
					return loss;
				cm = LENGTH_CM[0];
			}
		}
		float band = BandLoss(mhz);
		float baseLoss = WHIP_LOSS + band;
		// The raised mount already reduces the low-channel advantage.
		if (rack || id == GRAY_EAntenna.VEHICLE_WHIP)
			baseLoss = WHIP_LOSS + 0.5 * band;
		return Math.Min(MAX_LOSS, baseLoss + Shortfall(cm));
	}
}

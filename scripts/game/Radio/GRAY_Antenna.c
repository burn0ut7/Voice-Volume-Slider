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
	AIRCRAFT = 11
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
	// Keep the IDs used by stock vehicle prefabs and earlier recordings.
	VEHICLE_320CM = 21,
	VEHICLE_4M,
	AIRCRAFT_BLADE = 24,
	AIRCRAFT_WHIP,
	VEHICLE_240CM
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
	// One free-space quarter wavelength in cm, c × 100 / 4 with c
	// expressed in metres per microsecond and the product rounded to 0.1.
	protected static const float REFERENCE_CM = 7494.8 / REFERENCE_MHZ;
	// Gameplay datum for a whip long enough to need no loading coil.
	// Measured or modeled net assemblies use their own curves below.
	static const float WHIP_LOSS = 5.8;
	// Only the generic whip uses these approximations. Convert the cubic
	// length penalty to dB, then keep the existing gentler gameplay slope
	// through the low VHF band. A raised rack uses half that slope again.
	protected static const float LENGTH_DB_PER_DECADE = 10 * 3;
	protected static const float BAND_DB_PER_DECADE = LENGTH_DB_PER_DECADE * 0.5;
	protected static const float RACK_BAND_SHARE = 0.5;
	protected static const float WHIP_LOW_MHZ = 30;
	protected static const float WHIP_HIGH_MHZ = 76;
	// Reserve 0..255 for catalog entries. Other codes are self-contained in
	// the radio report, including for a transmitter outside body replication.
	protected static const int CM_BASE = 255;
	protected static const int MAX_CM = 1000;
	protected static const int ZERO_DBI = 1700;
	// Added to any code while the whip lies flat.
	static const int FLAT = 4096;

	// Keep the two numeric editor choices (14, 15) out of the catalog.
	// First entry per feed is the issued antenna. A feed includes its matching unit.
	protected static const ref array<int> SOCKET = BuildSocket();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildSocket()
	{
		array<int> values = {
			GRAY_ERadioSocket.AUTO,
			GRAY_ERadioSocket.PRC68, GRAY_ERadioSocket.PRC68,
			GRAY_ERadioSocket.PRC77, GRAY_ERadioSocket.PRC77,
			GRAY_ERadioSocket.R148, GRAY_ERadioSocket.R107M,
			GRAY_ERadioSocket.RF10, GRAY_ERadioSocket.RF10, GRAY_ERadioSocket.VEHICLE,
			GRAY_ERadioSocket.BNC, GRAY_ERadioSocket.BNC, GRAY_ERadioSocket.TNC, GRAY_ERadioSocket.TNC,
			GRAY_ERadioSocket.AUTO, GRAY_ERadioSocket.AUTO,
			// Unused IDs cannot match a feed.
			GRAY_ERadioSocket.AUTO, GRAY_ERadioSocket.AUTO, GRAY_ERadioSocket.AUTO, GRAY_ERadioSocket.AUTO, GRAY_ERadioSocket.AUTO,
			GRAY_ERadioSocket.VEHICLE, GRAY_ERadioSocket.VEHICLE, GRAY_ERadioSocket.AUTO,
			GRAY_ERadioSocket.AIRCRAFT, GRAY_ERadioSocket.AIRCRAFT, GRAY_ERadioSocket.VEHICLE
		};
		return values;
	}
	protected static const ref array<string> NAME = BuildName();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<string> BuildName()
	{
		array<string> values = {
			"Reference", "PRC-68 tape", "PRC-68 short", "AT-892", "AT-271", "R-148 whip", "R-107M whip",
			"RF-10 1.5 m", "RF-10 0.5 m", "Rack 3 m", "BNC 1 m", "BNC 0.4 m", "TNC 1 m", "TNC 1.23 m",
			"Reference", "Reference", "Reference", "Reference", "Reference", "Reference", "Reference",
			"Rack 3.2 m", "Rack 4 m", "Reference", "Air 37 cm", "Air 147 cm", "Rack 2.4 m"
		};
		return values;
	}
	// Zero length means the catalog supplies a response instead of the whip estimate.
	protected static const ref array<int> LENGTH_CM = BuildLengthCm();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildLengthCm()
	{
		array<int> values = {
			71, 71, 15, 91, 288, 150, 150, 0, 0, 300, 100, 40, 100, 123,
			0, 0, 0, 0, 0, 0, 0, 320, 0, 0, 0, 147, 0
		};
		return values;
	}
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
			s_aShortfall[cm] = LENGTH_DB_PER_DECADE * Math.Log10(REFERENCE_CM / cm);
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
			s_fBandLoss = BAND_DB_PER_DECADE * Math.Log10(REFERENCE_MHZ / Math.Clamp(mhz, WHIP_LOW_MHZ, WHIP_HIGH_MHZ));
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
			// Installed 4 m assembly. This is an effective reference gain.
			case GRAY_EAntenna.VEHICLE_4M:
				return 0;
			case GRAY_EAntenna.AIRCRAFT_BLADE:
				// Representative top-loaded blade, 21-50-02. VHF low band only.
				return Math.Lerp(17.5, 7, Math.Clamp((mhz - 30) / 58, 0, 1));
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
	// Existing close-range gameplay taper in metres. Do not infer a
	// physical far-field boundary from it. Skip only analytic paths with
	// |sin(elevation)| <= 0.02 (under 0.0035 dB for two short dipoles).
	protected static const float ANGLE_START_M = 2;
	protected static const float ANGLE_FULL_M = 10;
	protected static const float LEVEL_SINE = 0.02;

	// Smooth the edge of the direct path and the near-field transition.
	protected static float Blend(float t)
	{
		return t * t * (3 - 2 * t);
	}

	//------------------------------------------------------------------------------------------------
	// Split the 12 dB direct-to-scatter ratio once, for both direct and
	// reflected elevation patterns. Only the directed fields can cancel.
	// Diffuse fraction = 1 / (1 + 10^(12/10)), rounded once at build time.
	static const float SCATTER_POWER = 0.059351;
	static const float DIRECT_POWER = 1 - SCATTER_POWER;

	//------------------------------------------------------------------------------------------------
	// Comrod VHF3088VM/CEF p.3. Representative of a centre-fed vehicle
	// dipole. Both sides averaged in power. See external/ANTENNA-PATTERNS.md
	// for the source, normalization and uncertainty of this approximation.
	protected static GRAY_VerticalCut VehicleDipole()
	{
		array<float> bands = {30, 60, 88};
		array<float> amplitudes = {
			// 30 MHz
			0.0557, 0.0778, 0.1139, 0.1751, 0.2660, 0.3742, 0.4689, 0.5625, 0.6530, 0.7300, 0.8113,
			0.8663, 0.9143, 0.9553, 0.9858, 0.9933, 1.0000, 1.0000, 1.0000, 0.9841, 0.9549, 0.9186,
			0.8649, 0.8030, 0.6923, 0.5788, 0.4781, 0.3632, 0.2604, 0.1785, 0.1214, 0.0843, 0.0603,
			// 60 MHz
			0.0525, 0.0665, 0.0873, 0.1267, 0.1971, 0.2877, 0.3874, 0.4678, 0.5392, 0.6277, 0.7163,
			0.8176, 0.8826, 0.9408, 0.9767, 0.9941, 1.0000, 1.0000, 0.9946, 0.9853, 0.9653, 0.9110,
			0.8261, 0.7216, 0.6212, 0.5114, 0.4063, 0.3163, 0.2260, 0.1561, 0.1119, 0.0794, 0.0567,
			// 88 MHz
			0.0602, 0.0752, 0.0967, 0.1316, 0.1920, 0.2702, 0.3563, 0.4291, 0.4538, 0.4467, 0.4359,
			0.4603, 0.4891, 0.5937, 0.7472, 0.8899, 1.0000, 1.0000, 1.0000, 1.0000, 1.0000, 1.0000,
			1.0000, 0.9561, 0.8292, 0.7164, 0.5856, 0.4698, 0.3617, 0.2431, 0.1685, 0.0999, 0.0626
		};
		return GRAY_VerticalCut.Create(bands, amplitudes);
	}

	//------------------------------------------------------------------------------------------------
	// Only the installed antenna selects the pattern. An uncharacterized
	// set keeps the analytic short-dipole response at any frequency.
	protected static ref GRAY_VerticalCut s_VehicleDipole;

	static GRAY_VerticalCut Cut(int antenna)
	{
		if (antenna >= FLAT)
			antenna -= FLAT;
		if (antenna != GRAY_EAntenna.VEHICLE_320CM)
			return null;
		if (!s_VehicleDipole)
			s_VehicleDipole = VehicleDipole();
		return s_VehicleDipole;
	}

	//------------------------------------------------------------------------------------------------
	static float Field(GRAY_VerticalCut cut, float band, float run, float rise, float length)
	{
		if (length <= 0)
			return 1;
		if (cut)
			return cut.At(band, run, rise);
		return Math.Min(1, run / length);
	}

	//------------------------------------------------------------------------------------------------
	// Each antenna looks toward the other end. Reversing the entire link
	// preserves the two signed angles and their product.
	static float DirectField(GRAY_VerticalCut txCut, GRAY_VerticalCut rxCut, float txBand, float rxBand, float run, float rise, float length)
	{
		return Field(txCut, txBand, run, rise, length) * Field(rxCut, rxBand, run, -rise, length);
	}

	//------------------------------------------------------------------------------------------------
	// Two vertical short dipoles give cos^4(elevation) in power. Leave a
	// diffuse component (12 dB direct to scattered power) to soften the
	// overhead null. This is a direct-ray term, never a receiver noise loss.
	static float Elevation(GRAY_RadioPath path, GRAY_VerticalCut txCut = null, GRAY_VerticalCut rxCut = null)
	{
		float span = path.Distance;
		float rise = path.Listener[1] - path.Source[1];
		if (span <= ANGLE_START_M || rise == 0 || (!txCut && !rxCut && Math.AbsFloat(rise) <= LEVEL_SINE * span))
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
			if (gap < GRAY_RadioPath.CLEAR_F1)
				weight = Blend(gap / GRAY_RadioPath.CLEAR_F1);
		}
		if (span < ANGLE_FULL_M)
			weight *= Blend((span - ANGLE_START_M) / (ANGLE_FULL_M - ANGLE_START_M));
		float sine = rise / span;
		float transverse = 1 - sine * sine;
		if ((txCut || rxCut) && path.MHz > 0)
		{
			float run = vector.DistanceXZ(path.Source, path.Listener);
			float txBand, rxBand;
			if (txCut)
				txBand = txCut.Band(path.MHz);
			if (rxCut)
				rxBand = rxCut.Band(path.MHz);
			transverse = DirectField(txCut, rxCut, txBand, rxBand, run, rise, span);
		}
		return -10 * weight * Math.Log10(SCATTER_POWER + DIRECT_POWER * transverse * transverse);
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
			baseLoss = WHIP_LOSS + RACK_BAND_SHARE * band;
		return Math.Min(MAX_LOSS, baseLoss + Shortfall(cm));
	}
}

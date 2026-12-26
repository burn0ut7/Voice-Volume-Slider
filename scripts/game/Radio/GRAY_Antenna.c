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
	TNC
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
	INSTALLED_DBI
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

	// Order follows GRAY_EAntenna. Only the first compatible entry is issued by default.
	protected static const ref array<int> SOCKET = {
		GRAY_ERadioSocket.AUTO,
		GRAY_ERadioSocket.PRC68, GRAY_ERadioSocket.PRC68,
		GRAY_ERadioSocket.PRC77, GRAY_ERadioSocket.PRC77,
		GRAY_ERadioSocket.R148, GRAY_ERadioSocket.R107M,
		GRAY_ERadioSocket.RF10, GRAY_ERadioSocket.RF10, GRAY_ERadioSocket.VEHICLE,
		GRAY_ERadioSocket.BNC, GRAY_ERadioSocket.BNC, GRAY_ERadioSocket.TNC, GRAY_ERadioSocket.TNC
	};
	protected static const ref array<string> NAME = {
		"Reference", "PRC-68 tape", "PRC-68 short", "AT-892", "AT-271", "R-148 whip", "R-107M whip",
		"RF-10 1.5 m", "RF-10 0.5 m", "Rack 3 m", "BNC 1 m", "BNC 0.4 m", "TNC 1 m", "TNC 1.23 m"
	};
	// Deployed length uses the same whole centimetres as a custom whip.
	protected static const ref array<int> LENGTH_CM = {71, 71, 15, 91, 288, 150, 150, 150, 50, 300, 100, 40, 100, 123};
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
		return antenna > 0 && antenna < SOCKET.Count() && SOCKET[antenna] == socket;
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
	// Average-ground horizontal penalty at 46 MHz. Keep the same cost on every channel.
	static float FlatLoss(int id)
	{
		if (id < FLAT)
			return 0;
		return 12.09453;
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
	// Apply once per terminal to signals, interference and external noise.
	// Installed gain already includes the mount and feed.
	static float Loss(int id, float mhz, bool rack = false)
	{
		if (id >= FLAT)
			return Loss(id - FLAT, mhz, rack) + FlatLoss(id);
		if (Installed(id))
			return (ZERO_DBI - id) * 0.1;
		float band = BandLoss(mhz);
		float baseLoss = WHIP_LOSS + band;
		// The raised mount already reduces the low-channel advantage.
		if (rack || id == GRAY_EAntenna.VEHICLE_WHIP)
			baseLoss = WHIP_LOSS + 0.5 * band;
		int cm = LENGTH_CM[0];
		if (id > CM_BASE && id <= CM_BASE + MAX_CM)
			cm = id - CM_BASE;
		else if (id > 0 && id < LENGTH_CM.Count())
			cm = LENGTH_CM[id];
		return Math.Min(MAX_LOSS, baseLoss + Shortfall(cm));
	}
}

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
	// Loss of a quarter-wave whip on any carried set, in dB below an ideal point source. One number
	// for every radio. See RADIO-PROPAGATION.md#radio-hardware.
	static const float WHIP_LOSS = 7;
	// Measured gain of a 2.4 m vehicle whip near 46 MHz is -5.8 dBi, Comrod VHF30512DB-HG.
	static const float RACK_LOSS = 5.8;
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
	// Real lengths in metres. With frequency, they are all that separates one carried whip from another.
	protected static const ref array<float> LENGTH = {0.71, 0.71, 0.15, 0.91, 2.88, 1.5, 1.5, 1.5, 0.5, 3, 1, 0.4, 1, 1.23};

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
	// A flat whip still launches a ground wave off its end, weaker by sqrt(e - 1) / e over average
	// ground. See RADIO-EXPERIMENTS.md#antennas-and-stance.
	static float FlatLoss(int id, float mhz)
	{
		if (id < FLAT)
			return 0;
		return 20 * Math.Log10(GRAY_RadioPath.SurfaceHeight(mhz, 15, 0.005) * Math.PI2 * mhz / 299.792458);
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
	// Effective loss at one terminal, including the portable calibration. Use the
	// same value for incoming carriers, interference and outside noise.
	static float Loss(int id, float mhz)
	{
		if (id >= FLAT)
			return Loss(id - FLAT, mhz) + FlatLoss(id, mhz);
		if (Installed(id))
			return (ZERO_DBI - id) * 0.1;
		if (id == GRAY_EAntenna.VEHICLE_WHIP)
			return RACK_LOSS;
		float length = LENGTH[0];
		if (id > CM_BASE && id <= CM_BASE + MAX_CM)
			length = (id - CM_BASE) * 0.01;
		else if (id > 0 && id < LENGTH.Count())
			length = LENGTH[id];
		// Shorter than a quarter wave, a whip radiates in proportion to its length. Longer adds nothing.
		float quarter = 74.948 / mhz;
		return Math.Min(MAX_LOSS, WHIP_LOSS + 20 * Math.Log10(quarter / Math.Clamp(length, 0.01, quarter)));
	}
}

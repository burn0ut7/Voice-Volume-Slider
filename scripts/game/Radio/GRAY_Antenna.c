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
	// Length is only the fallback estimate. Measured trends and paired ranges take priority.
	protected static const ref array<float> LENGTH = {0.71, 0.71, 0.15, 0.91, 2.88, 1.5, 1.5, 1.5, 0.5, 3, 1, 0.4, 1, 1.23};
	protected static ref array<float> s_aLoss;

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
		if (id > CM_BASE && id <= CM_BASE + MAX_CM)
		{
			// Estimate short-whip performance from length / wavelength. Keep
			// the 46 MHz reference calibration and cap the estimate at the
			// stock 3 m rack. Longer elements need real pattern data.
			float cm = Math.Clamp((id - CM_BASE) * mhz / 46, 1, 300);
			return Math.Min(MAX_LOSS, GRAY_RadioHardware.WHIP_LOSS + 20 * Math.Log10(150 / cm));
		}
		if (Installed(id))
			return (ZERO_DBI - id) * 0.1;
		if (!s_aLoss)
		{
			s_aLoss = {};
			foreach (float length : LENGTH)
				s_aLoss.Insert(GRAY_RadioHardware.WHIP_LOSS + 20 * Math.Log10(1.5 / length));

			// The PRC-68 already passes its published 1.6 km, so length does not make it stronger.
			s_aLoss[GRAY_EAntenna.PRC68_TAPE] = 17.4;
			s_aLoss[GRAY_EAntenna.AUTO] = 17.4;
			// Published 3 miles on flat ground with this whip.
			s_aLoss[GRAY_EAntenna.PRC77_AT892] = 11;
			// 300 m vs 1,600 m, two equal ends on the 40 dB/decade ground wave.
			s_aLoss[GRAY_EAntenna.PRC68_SHORT] = s_aLoss[GRAY_EAntenna.PRC68_TAPE] + 20 * Math.Log10(1600.0 / 300);
			// Same pair of whips as the PRC-25. Its planning distances were 3 and 5 miles.
			s_aLoss[GRAY_EAntenna.PRC77_AT271] = s_aLoss[GRAY_EAntenna.PRC77_AT892] - 20 * Math.Log10(5.0 / 3);
		}
		if (id == GRAY_EAntenna.RF10_SHORT || id == GRAY_EAntenna.RF10_LONG)
		{
			// Approximate the trend of Fig. 54, relative to the long whip at 46 MHz.
			// Hold the nearest endpoint outside the published band.
			float low = Math.Clamp((46 - mhz) * 0.5, 0, 1);
			float high = Math.Clamp((mhz - 46) * 0.125, 0, 1);
			if (id == GRAY_EAntenna.RF10_SHORT)
				return GRAY_RadioHardware.WHIP_LOSS + 9 + 5 * low - 2 * high;
			return GRAY_RadioHardware.WHIP_LOSS + 2 * low - high;
		}
		if (id < 0 || id >= s_aLoss.Count())
			return s_aLoss[0];
		return s_aLoss[id];
	}
}

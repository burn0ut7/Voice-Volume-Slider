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
	TNC_123M
}

class GRAY_Antenna
{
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
		// The five stock set IDs and their feed families share the same numbering.
		return model;
	}

	//------------------------------------------------------------------------------------------------
	static bool Fits(int socket, int antenna)
	{
		return antenna > 0 && antenna < SOCKET.Count() && SOCKET[antenna] == socket;
	}

	//------------------------------------------------------------------------------------------------
	static int Next(int socket, int current)
	{
		if (socket == GRAY_ERadioSocket.AUTO)
			return GRAY_EAntenna.AUTO;
		for (int step = 1; step <= SOCKET.Count(); step++)
		{
			int id = (current + step) % SOCKET.Count();
			if (Fits(socket, id))
				return id;
		}
		return GRAY_EAntenna.AUTO;
	}

	//------------------------------------------------------------------------------------------------
	static string Label(int id)
	{
		if (id < 0 || id >= NAME.Count())
			return NAME[0];
		return NAME[id];
	}

	//------------------------------------------------------------------------------------------------
	// Effective loss at one terminal, including the portable calibration. Use the
	// same value for incoming carriers, interference and outside noise.
	static float Loss(int id, float mhz)
	{
		if (!s_aLoss)
		{
			s_aLoss = {};
			foreach (float length : LENGTH)
				s_aLoss.Insert(GRAY_RadioHardware.WHIP_LOSS + 20 * Math.Log10(1.5 / length));

			// 300 m vs 1,600 m, two equal ends on our 35 dB/decade reference.
			s_aLoss[GRAY_EAntenna.PRC68_SHORT] = s_aLoss[GRAY_EAntenna.PRC68_TAPE] + 17.5 * Math.Log10(1600.0 / 300);
			// Same pair of whips as the PRC-25. Its planning distances were 3 and 5 miles.
			s_aLoss[GRAY_EAntenna.PRC77_AT271] = s_aLoss[GRAY_EAntenna.PRC77_AT892] - 17.5 * Math.Log10(5.0 / 3);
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

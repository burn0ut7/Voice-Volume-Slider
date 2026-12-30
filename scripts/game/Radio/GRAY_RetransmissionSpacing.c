// Planning checks. A fault prevents linking the two sets. These limits
// never add a made-up attenuation to a path that was accepted.
enum GRAY_ESiteFault
{
	CONFIG,
	READY,
	OFF,
	STOPPED,
	NO_NET,
	UNSUITABLE,
	ANTENNA,
	CHANNEL,
	ISOLATION,
	IMAGE,
	BAND
}

// Single-channel SINCGARS siting guide, ATP 6-02.53 table 3-3. These
// distances select an installation, never an artificial path-loss curve.
class GRAY_RetransmissionSpacing
{
	// TM 11-5820-667-12, ch 6 and Fig 6-19. A PRC-77 changes oscillator
	// injection side at 53 MHz. Test the primary image and LO, each in
	// one five-channel chart cell. This is not the entire spur chart.
	static const int IF_KHZ = 11500;
	static const int BAND_CHANGE = 53000;
	static const int CELL_HALF = 5 * 50 / 2;
	static const int PRC77_SPREAD = 3000;
	// Proxy for feed separation with external masts. MK-456 uses a 50 ft cable.
	static const float CABLE_SPAN = 50 * 0.3048;

	static bool Image(int receive, int transmit)
	{
		int offset = IF_KHZ;
		if (receive >= BAND_CHANGE)
			offset = -IF_KHZ;
		int local = receive + offset;
		if (Math.AbsInt(transmit - local) < CELL_HALF)
			return true;
		return Math.AbsInt(transmit - local - offset) < CELL_HALF;
	}

	static int Check(int a, int b, int modelA, int modelB, float metres, bool amplified, bool twoWay)
	{
		int spread = Math.AbsInt(a - b);
		if (spread == 0)
			return GRAY_ESiteFault.CHANNEL;
		bool prcA = modelA == GRAY_RadioHardware.PRC77;
		bool prcB = modelB == GRAY_RadioHardware.PRC77;
		if ((prcA || prcB) && spread < PRC77_SPREAD)
			return GRAY_ESiteFault.CHANNEL;
		// On A -> B, B transmits next to the receiver on A.
		if ((prcA && Image(a, b)) || (twoWay && prcB && Image(b, a)))
			return GRAY_ESiteFault.IMAGE;
		float required;
		if (prcA && prcB && !amplified)
			required = CABLE_SPAN;
		else
			required = Metres(spread, amplified);
		if (required < 0)
			return GRAY_ESiteFault.CHANNEL;
		if (metres < required)
			return GRAY_ESiteFault.ISOLATION;
		return GRAY_ESiteFault.READY;
	}

	// Return the next conservative published row. No qualification below 1 MHz.
	static float Metres(int spacingKHz, bool amplified)
	{
		if (spacingKHz >= 10000)
			return 1.5;
		if (spacingKHz >= 7000)
		{
			if (amplified)
				return 18.2;
			return 3;
		}
		if (spacingKHz >= 4000)
		{
			if (amplified)
				return 45.7;
			return 15.2;
		}
		if (spacingKHz >= 2000)
		{
			if (amplified)
				return 121.9;
			return 60.9;
		}
		if (spacingKHz >= 1000)
		{
			if (amplified)
				return 243.8;
			return 106.6;
		}
		return -1;
	}
}

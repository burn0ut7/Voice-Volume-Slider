//! Face markings and power steps. Keep these out of the shared Game module initializer.
class GRAY_PackTables
{
	int KEY_ORDER[18] = {0, 1, 2, 3, 10, 11, 14, 4, 5, 6, 12, 29, 15, 7, 8, 9, 13, 30};
	float FALCON_DETENTS[8] = {-48, 0, 48, 82, 113, 144, 180, 225};
	float RT841_DETENTS[5] = {180, 210, 240, 270, 300};
	int PACK_MW[14] = {1000, 1300, 1600, 2000, 2500, 3000, 4000, 5000, 6300, 8000, 10000, 12600, 16000, 20000};
	int RACK_MW[6] = {5000, 8000, 12600, 20000, 32000, 50000};
	string ALPHABET[10] = {"0", "1ABC", "2DEF", "3GHI", "4JKL", "5MNO", "6PQR", "7STU", "8VWX", "9YZ"};

	protected static ref GRAY_PackTables s_Tables;

	//------------------------------------------------------------------------------------------------
	static GRAY_PackTables Get()
	{
		if (!s_Tables)
			s_Tables = new GRAY_PackTables();

		return s_Tables;
	}
}

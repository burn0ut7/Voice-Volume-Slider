enum GRAY_EFalconSwitch
{
	OFF,
	PT,
	CT,
	TD,
	RV,
	LD,
	Z_ALL,
	CLR
}

enum GRAY_EFalconKey
{
	PAGE,
	CALL,
	LIGHT,
	MODE,
	SQ,
	ZERO,
	UP,
	OPT,
	PGM,
	DOWN,
	LEFT,
	RIGHT,
	CLR,
	ENT,
	LOUDER,
	SOFTER
}

enum GRAY_EFalconPage
{
	HOME,
	BOOT,
	TEST,
	STATUS,
	MODE,
	LIGHT,
	INTENSITY,
	CONTRAST,
	ZERO,
	PGM,
	NORM,
	NET,
	ACTIVE,
	TYPE,
	EDIT,
	RX,
	TX,
	LISTEN,
	NAME,
	MODULATION,
	PORT,
	DEVIATION,
	SYNC,
	RATE,
	DIGITAL,
	SQL,
	NOISE,
	POWER,
	OPTIONS,
	GENERAL,
	CONFIG,
	ALWAYS_LIT,
	SCAN,
	SCAN_NET,
	SCAN_INCLUDE,
	SCAN_TX,
	SCAN_RX_ENABLE,
	SCAN_RX,
	HANG,
	HOLD_ENABLE,
	HOLD,
	OVERRIDE,
	SAVE,
	INFO
}

//! The display frame travels on the existing readout channel. Only visible
//! text and the cursor travel to observers. Presets stay on the server.
class GRAY_FalconFrame
{
	string First;
	string Second;
	string Third;
	string Fourth;
	int Cursor;

	//------------------------------------------------------------------------------------------------
	void Lines(string first, string second = "", string third = "", string fourth = "")
	{
		First = first;
		Second = second;
		Third = third;
		Fourth = fourth;
		Cursor = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Select(int row, int column, int count)
	{
		Cursor = row | (Math.ClampInt(column, 0, 23) << 3) | (Math.ClampInt(count, 0, 24) << 8);
	}

	//------------------------------------------------------------------------------------------------
	void Field(string heading, string prompt, string value, int column = -1)
	{
		Lines(heading, prompt, value, "USE < > TO SELECT ITEM");
		if (column == -1)
			Select(2, 0, value.Length());
		else
			Select(2, column, 1);
	}

	//------------------------------------------------------------------------------------------------
	string Encode()
	{
		return First + "|" + Second + "|" + Third + "|" + Fourth;
	}
}

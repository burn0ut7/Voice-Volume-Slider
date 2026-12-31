//! A local offset from the selected point. Bearing is grid north clockwise.
//! Keep canonical values while the user switches display units.
class GRAY_MWPolar
{
	GRAY_MWPoint Source;
	float Degrees;
	float Metres = 100;
	float Inclination;
	bool Mils;
	bool Kilometres;
	int Field;
	int Kind = 3;
	int Output; // Point, line, both.

	//------------------------------------------------------------------------------------------------
	string Caption()
	{
		if (Field == 0)
		{
			if (Mils)
				return "Bearing (mils)";
			return "Bearing (degrees)";
		}
		if (Field == 1)
		{
			if (Kilometres)
				return "Range (km)";
			return "Range (m)";
		}
		return "Inclination (degrees)";
	}

	//------------------------------------------------------------------------------------------------
	string Value(int field)
	{
		if (field == 0)
		{
			if (Mils)
				return (Degrees * (6400.0 / 360)).ToString(0, 2);
			return Degrees.ToString(0, 2);
		}
		if (field == 1)
		{
			if (Kilometres)
				return (Metres / 1000).ToString(0, 3);
			return Metres.ToString(0, 2);
		}
		return Inclination.ToString(0, 2);
	}

	//------------------------------------------------------------------------------------------------
	static bool ReadNumber(string text, bool signedValue, out float value)
	{
		if (text.IsEmpty() || text.Length() > 10)
			return false;
		bool decimal;
		bool digit;
		for (int i; i < text.Length(); i++)
		{
			if (text.IsDigitAt(i))
				digit = true;
			else if (text[i] == "." && !decimal)
				decimal = true;
			else if (text[i] != "-" || i || !signedValue)
				return false;
		}
		if (!digit)
			return false;
		value = text.ToFloat();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Enter(string text)
	{
		float value;
		if (!ReadNumber(text, Field == 2, value))
			return false;
		switch (Field)
		{
			case 0:
				if (Mils)
					value = value * 360 / 6400;
				if (value < 0 || value > 360)
					return false;
				Degrees = value;
				break;
			case 1:
				if (Kilometres)
					value *= 1000;
				if (value < 0.1 || value > 100000)
					return false;
				Metres = value;
				break;
			case 2:
				if (value < -90 || value > 90)
					return false;
				Inclination = value;
				break;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	vector Destination()
	{
		float yaw = Degrees * Math.DEG2RAD;
		float angle = Inclination * Math.DEG2RAD;
		float flat = Metres * Math.Cos(angle);
		return Source.m_vPosition + Vector(flat * Math.Sin(yaw), Metres * Math.Sin(angle), flat * Math.Cos(yaw));
	}
}

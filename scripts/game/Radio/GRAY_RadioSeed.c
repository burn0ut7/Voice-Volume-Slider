// Separate successive time slots before drawing from a repeatable stream.
// This is the radio circuit's 16-bit permutation. Both odd multipliers and
// the XOR shifts are reversible within the word. Products fit signed ints.
class GRAY_RadioSeed
{
	static int Mix(int value)
	{
		int n = value & 65535;
		n = ((n ^ (n >> 7)) * 1973) & 65535;
		n = ((n ^ (n >> 9)) * 13849) & 65535;
		return n ^ (n >> 8);
	}
}

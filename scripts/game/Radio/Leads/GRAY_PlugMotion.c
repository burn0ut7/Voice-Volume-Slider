//! Normalized withdrawal, zero at the locked detent. Run the same cam backwards
//! for insertion. A keyed U-229 takes axial pressure before it can twist home.
class GRAY_PlugMotion
{
	static const float INSERT = 0.34;
	static const float REMOVE = 0.28;

	//------------------------------------------------------------------------------------------------
	static float Ease(float t)
	{
		t = Math.Clamp(t, 0, 1);
		return t * t * (3 - 2 * t);
	}

	//------------------------------------------------------------------------------------------------
	//! Roll is about the actual socket, so the cable follows the boot at all angles.
	//! Straight friction plugs only slide. Captive glands never enter this motion.
	static float Pose(vector socket[4], float withdrawal, bool locks, out vector pose[4], float travel = 0.054)
	{
		Math3D.MatrixCopy(socket, pose);
		float lift = 0.032 * Ease(withdrawal);
		if (locks)
		{
			// MIL-DTL-55116 five/six-contact bayonet, viewed from the boot.
			float angle = -18 * Math.DEG2RAD * Ease(withdrawal / 0.46);
			float c = Math.Cos(angle);
			float s = Math.Sin(angle);
			pose[0] = socket[0] * c + socket[1] * s;
			pose[1] = socket[1] * c - socket[0] * s;
			float compression = Ease(withdrawal / 0.09) - Ease((withdrawal - 0.43) / 0.12);
			lift = travel * Ease((withdrawal - 0.46) / 0.54) - 0.0014 * compression;
		}
		pose[3] = socket[3] + socket[2] * lift;
		return lift;
	}
}

#ifdef ENABLE_DIAG
// One stationary path can be swept across frequencies without re-reading terrain.
class GRAY_RadioPath
{
	static const int MAX_SEGMENTS = 128;
	vector Source;
	vector Listener;
	vector Edge;
	float Distance;
	float Clearance;
	int Samples;
	protected float m_fGeometry;

	//------------------------------------------------------------------------------------------------
	void Sample(BaseWorld world, vector source, vector listener)
	{
		Source = source;
		Listener = listener;
		Distance = vector.Distance(source, listener);
		Samples = 0;
		vector delta = listener - source;
		delta[1] = 0;
		float span = delta.Length();
		if (span < 2)
			return;

		int segments = Math.ClampInt(Math.Ceil(span / 10.0), 2, MAX_SEGMENTS);
		for (int i = 1; i < segments; i++)
		{
			float t = 1.0 * i / segments;
			vector ray = vector.Lerp(source, listener, t);
			float ground = world.GetSurfaceY(ray[0], ray[2]);
			float height = ground - ray[1];
			// The wavelength factor is common to every candidate on this path.
			float geometry = height * Math.Sqrt(2.0 / (span * t * (1.0 - t)));
			if (!Samples || geometry > m_fGeometry)
			{
				m_fGeometry = geometry;
				Edge = ray;
				Edge[1] = ground;
				Clearance = -height;
			}
			Samples++;
		}
	}

	//------------------------------------------------------------------------------------------------
	float FreeLoss(float mhz)
	{
		return 20.0 * Math.Log10(4.0 * Math.PI * Math.Max(Distance, 1.0) * mhz / 299.792458);
	}

	//------------------------------------------------------------------------------------------------
	// ITU-R P.526 single knife-edge approximation. Includes partial Fresnel obstruction.
	float EdgeLoss(float mhz)
	{
		if (!Samples)
			return 0;

		float v = m_fGeometry * Math.Sqrt(mhz / 299.792458);
		if (v <= -0.78)
			return 0;

		float x = v - 0.1;
		return 6.9 + 20.0 * Math.Log10(Math.Sqrt(x * x + 1.0) + x);
	}
}
#endif

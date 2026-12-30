#ifdef ENABLE_DIAG
// A local, vertical cut through the two-ray field, never an audio or
// terrain update. Gaps are real support limits. Red marks indicate 180
// degrees between directed fields, not necessarily a perfect null.
class GRAY_RayScan
{
	static const int SIDE = 32;
	static const int COUNT = 2 * SIDE + 1;
	bool Valid[COUNT];
	float Level[COUNT];
	ref array<vector> Dips = {};
	int Nearest;
	protected ref GRAY_GroundRay m_Test = new GRAY_GroundRay();

	//------------------------------------------------------------------------------------------------
	void Sweep(GRAY_FieldLink link)
	{
		Dips.Clear();
		Nearest = -1;
		GRAY_GroundRay ray = link.Real.Ground;
		m_Test.Borrow(ray);
		float step = link.Path.Wavelength / SIDE;
		float floor = link.Path.Ground[link.Path.Segments];
		bool connected;
		float prior;
		for (int i = 0; i < COUNT; i++)
		{
			float offset = (i - SIDE) * step;
			if (ray.Listener[1] + offset <= floor)
			{
				Valid[i] = false;
				connected = false;
				continue;
			}
			m_Test.Track(link.Path, ray.Source, ray.Listener + Vector(0, offset, 0));
			Valid[i] = m_Test.Reason == GRAY_GroundRay.CLEAR;
			Level[i] = m_Test.Value;
			if (!Valid[i])
			{
				connected = false;
				continue;
			}
			// Unwrap around the negative real axis. A phase jump at
			// the positive axis is reinforcement, never cancellation.
			float current = Math.Atan2(m_Test.ReturnedY, -m_Test.ReturnedX);
			if (connected && (current >= 0) != (prior >= 0) && Math.AbsFloat(current - prior) < Math.PI)
			{
				float mix = prior / (prior - current);
				float delta = offset + step * (mix - 1);
				m_Test.Track(link.Path, ray.Source, ray.Listener + Vector(0, delta, 0));
				if (m_Test.Reason == GRAY_GroundRay.CLEAR && m_Test.ReturnedX < 0)
				{
					if (Nearest < 0 || Math.AbsFloat(delta) < Math.AbsFloat(Dips[Nearest][0]))
						Nearest = Dips.Count();
					Dips.Insert(Vector(delta, m_Test.Value, i - 1 + mix));
				}
			}
			prior = current;
			connected = true;
		}
	}
}
#endif

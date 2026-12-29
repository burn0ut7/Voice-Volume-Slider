//! One set of logical coordinates for drawing and touching. The physical glass
//! keeps its portrait UVs, including while held diagonally during a turn.
class GRAY_MWViewport
{
	protected int m_iQuarter;
	protected bool m_bMounted;

	void GRAY_MWViewport(int quarter = 0, bool mounted = false)
	{
		m_iQuarter = quarter;
		m_bMounted = mounted;
	}

	//------------------------------------------------------------------------------------------------
	int Quarter()
	{
		return m_iQuarter;
	}

	//------------------------------------------------------------------------------------------------
	bool Landscape()
	{
		return (m_iQuarter & 1) != 0;
	}

	//------------------------------------------------------------------------------------------------
	bool Mounted()
	{
		return m_bMounted;
	}

	//------------------------------------------------------------------------------------------------
	int Width()
	{
		if (Landscape())
			return 1560;
		return 720;
	}

	//------------------------------------------------------------------------------------------------
	int Height()
	{
		if (Landscape())
			return 720;
		return 1560;
	}

	//------------------------------------------------------------------------------------------------
	int Left()
	{
		if (Landscape())
			return 62;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	int Right()
	{
		if (m_bMounted)
			return 1498;
		if (Landscape())
			return 1440;
		return 720;
	}

	//------------------------------------------------------------------------------------------------
	int Top()
	{
		if (m_bMounted)
			return 28;
		return 68;
	}

	//------------------------------------------------------------------------------------------------
	int Bottom()
	{
		if (Landscape())
			return 704;
		return 1458;
	}

	//------------------------------------------------------------------------------------------------
	bool InApp(vector p)
	{
		return p[0] >= Left() && p[0] < Right() && p[1] >= Top() && p[1] < Bottom();
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWRect Content(float margin = 0)
	{
		return new GRAY_MWRect(Left() + margin, Top() + margin, Right() - Left() - 2 * margin, Bottom() - Top() - 2 * margin);
	}

	// A pair stacks in portrait and sits side by side in landscape.
	GRAY_MWRect Pane(int index, float fraction = 0.5, float gap = 24, float margin = 24)
	{
		return Content(margin).Split(Landscape(), index, fraction, gap);
	}

	// Do not clamp relative drags to the glass.
	vector Screen(vector uv)
	{
		switch (m_iQuarter)
		{
			case 1: return Vector(uv[1] * 1560, (1 - uv[0]) * 720, 0);
			case 2: return Vector((1 - uv[0]) * 720, (1 - uv[1]) * 1560, 0);
			case 3: return Vector((1 - uv[1]) * 1560, uv[0] * 720, 0);
		}
		return Vector(uv[0] * 720, uv[1] * 1560, 0);
	}

	//------------------------------------------------------------------------------------------------
	vector Glass(vector p)
	{
		switch (m_iQuarter)
		{
			case 1: return Vector(1 - p[1] / 720, p[0] / 1560, 0);
			case 2: return Vector(1 - p[0] / 720, 1 - p[1] / 1560, 0);
			case 3: return Vector(p[1] / 720, 1 - p[0] / 1560, 0);
		}
		return Vector(p[0] / 720, p[1] / 1560, 0);
	}
}

//! App-facing layout primitives. Use the same rectangles for pictures,
//! camera feeds, text and the associated input regions.
class GRAY_MWRect
{
	float X;
	float Y;
	float W;
	float H;

	void GRAY_MWRect(float x, float y, float width, float height)
	{
		X = x;
		Y = y;
		W = Math.Max(0, width);
		H = Math.Max(0, height);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWRect Split(bool across, int index, float fraction = 0.5, float gap = 24)
	{
		float span = H;
		if (across)
			span = W;
		gap = Math.Clamp(gap, 0, span);
		float length = Math.Round((span - gap) * Math.Clamp(fraction, 0, 1));
		float offset;
		if (index > 0)
		{
			offset = length + gap;
			length = span - offset;
		}
		if (across)
			return new GRAY_MWRect(X + offset, Y, length, H);
		return new GRAY_MWRect(X, Y + offset, W, length);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWRect Fit(float aspect)
	{
		aspect = Math.Max(0.001, aspect);
		float width = Math.Min(W, H * aspect);
		float height = width / aspect;
		return new GRAY_MWRect(X + (W - width) * 0.5, Y + (H - height) * 0.5, width, height);
	}
}

//! The stored angle is independent of the animation and the display's
//! quarter turn. Five degrees of hysteresis avoid flapping at a diagonal.
class GRAY_MWOrientation
{
	ref GRAY_MWViewport View = new GRAY_MWViewport();
	float Roll;
	protected float m_fGoal;
	protected bool m_bMoving;

	//------------------------------------------------------------------------------------------------
	static float Signed(float angle)
	{
		return angle - 360 * Math.Floor((angle + 180) / 360);
	}

	//------------------------------------------------------------------------------------------------
	void Step()
	{
		// A tap advances the visible layout even inside the diagonal
		// dead band, where the nearest axis can already be the next one.
		if (!m_bMoving)
			m_fGoal = Roll + Signed((View.Quarter() + 1) * 90 - Roll);
		else
			m_fGoal = (Math.Round(m_fGoal / 90) + 1) * 90;
		m_bMoving = true;
	}

	//------------------------------------------------------------------------------------------------
	void Drag(float degrees)
	{
		m_fGoal += degrees;
		m_bMoving = true;
	}

	//------------------------------------------------------------------------------------------------
	void Settle()
	{
		float nearest = Math.Round(m_fGoal / 90) * 90;
		if (Math.AbsFloat(nearest - m_fGoal) < 4)
			m_fGoal = nearest;
		m_bMoving = true;
	}

	//------------------------------------------------------------------------------------------------
	bool Moving()
	{
		return m_bMoving;
	}

	//------------------------------------------------------------------------------------------------
	bool Advance(float dt, bool held)
	{
		if (!m_bMoving)
			return false;
		float halfLife = 0.033;
		if (held)
			halfLife = 0.012;
		// Wrap both angles together. Taking the shortest arc to a wrapped
		// target would reverse a fast drag with over half a turn in flight.
		float next = m_fGoal - (m_fGoal - Roll) * Math.Pow(0.5, dt / halfLife);
		if (Math.AbsFloat(m_fGoal - next) < 0.12)
		{
			next = m_fGoal;
			m_bMoving = false;
		}
		Roll = Signed(next);
		m_fGoal += Roll - next;
		if (Math.AbsFloat(Signed(Roll - 90 * View.Quarter())) <= 50)
			return false;
		int nearest = Math.Round(Roll / 90);
		int quarter = (nearest + 4) % 4;
		View = new GRAY_MWViewport(quarter);
		return true;
	}
}

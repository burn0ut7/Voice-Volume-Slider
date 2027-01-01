// One coherent image of the *same* transmitter. Fit only when the radio
// profile changes. A moving antenna can then change phase without a trace
// or a new terrain search. Distances in metres, fields relative to direct.
class GRAY_GroundRay
{
	static const int CLEAR = 0;
	static const int BLOCKED = 1;
	static const int CROSSED = 2;
	static const int BELOW = 3;
	static const int OUTSIDE = 4;
	static const int OBSTACLE = 5;
	static const int SHORT = 6;
	static const int LOW = 7;
	static const int SHORE = 8;
	static const int FOREST = 9;

	// Ordered refresh reasons. A predicted boundary takes priority over fit drift.
	static const int NEAR = 1;
	static const int PATCH = 2;
	static const int GATE = 3;
	static const int CAPTURE = 4;

	// Two to five nominal profile intervals. The short-path taper acts
	// on field amplitude, before the two complex fields are combined.
	static const float START = 20;
	static const float FULL = 50;
	static const float FLOOR_DB = -25;
	int Reason = BLOCKED;
	bool Horizontal;
	protected GRAY_VerticalCut m_TxCut;
	protected GRAY_VerticalCut m_RxCut;
	protected float m_fTxBand, m_fRxBand;
	bool Fitted;
	bool Projected;
	vector Source, Listener;
	vector Origin, Axis, Normal;
	float First, Last;
	float Roughness;
	int Water;
	vector Hit;
	float Direct, LegA, LegB, Excess;
	float Sine;
	float Weight;
	float CoefficientX, CoefficientY;
	float Incident, ReturnedX, ReturnedY;
	float Value;
	float Confirmed;
	protected float m_fWidth;
	protected float m_fReach;
	protected float m_fDistance;
	protected float m_fSensitivity;
	protected float m_fAcross;
	bool Leaving;

	//------------------------------------------------------------------------------------------------
	// Least squares in local coordinates. Fractional edge samples keep the
	// fitted patch centred on the specular point in either direction.
	protected void Plane(GRAY_RadioPath path, float middle)
	{
		int n = path.Segments;
		int half = Math.Max(5, n / 12);
		int first = Math.Max(0, Math.Floor(middle) - half);
		int last = Math.Min(n, Math.Ceil(middle) + half);
		float left = Math.Min(1, 1 + half - (middle - first));
		float right = Math.Min(1, 1 + half - (last - middle));
		float datum = path.Level(first);
		// Keep the operation order of Level() and sum in profile order.
		array<float> profile = path.Ground;
		float bulge = path.Bulge;
		// Only the two endpoints can have a fractional weight. Handle them
		// separately in both the fit and the roughness calculation.
		float firstLevel = profile[first] + bulge * first * (n - first);
		float lastLevel = profile[last] + bulge * last * (n - last);
		float x = first - middle;
		float y = firstLevel - datum;
		float count = left;
		float sumX = left * x;
		float sumY = left * y;
		float xx = left * x * x;
		float xy = left * x * y;
		for (int i = first + 1; i < last; i++)
		{
			x = i - middle;
			y = profile[i] + bulge * i * (n - i) - datum;
			count += 1;
			sumX += x;
			sumY += y;
			xx += x * x;
			xy += x * y;
		}
		x = last - middle;
		y = lastLevel - datum;
		count += right;
		sumX += right * x;
		sumY += right * y;
		xx += right * x * x;
		xy += right * x * y;
		float slope = (xy * count - sumX * sumY) / (xx * count - sumX * sumX);
		float low = datum + (sumY - slope * sumX) / count - slope * middle;
		float off = firstLevel - low - slope * first;
		float square = off * off * left;
		for (int i = first + 1; i < last; i++)
		{
			off = profile[i] + bulge * i * (n - i) - low - slope * i;
			square += off * off;
		}
		off = lastLevel - low - slope * last;
		square += off * off * right;
		Roughness = Math.Sqrt(square / count);
		Origin = path.Source;
		Origin[1] = low;
		float grade = slope / path.Step;
		Normal = Vector(-grade * Axis[0], 1, -grade * Axis[2]) * (1 / Math.Sqrt(1 + grade * grade));
		First = (first + 1 - left) * path.Step;
		Last = (last - 1 + right) * path.Step;
	}

	//------------------------------------------------------------------------------------------------
	// Reflect the source in the tilted plane. The straight line from its
	// image to the listener meets the plane at up / (up + down). Compute
	// the difference of lengths as a quotient to retain sub-metre phase.
	protected bool Image(vector a, vector b, out float along)
	{
		float up = vector.Dot(a - Origin, Normal);
		float down = vector.Dot(b - Origin, Normal);
		if (up <= 0 || down <= 0)
		{
			Reason = BELOW;
			return false;
		}
		vector delta = b - a;
		float sum = up + down;
		float product = 4 * up * down;
		vector leg = (delta - Normal * (2 * down)) * (up / sum);
		Hit = a + leg;
		along = vector.Dot(a - Origin + leg, Axis);
		float plan = delta[0] * delta[0] + delta[2] * delta[2];
		float dot = leg[0] * delta[0] + leg[2] * delta[2];
		if (dot <= 0 || dot >= plan)
		{
			Reason = OUTSIDE;
			return false;
		}
		float distanceSq = plan + delta[1] * delta[1];
		Direct = Math.Sqrt(distanceSq);
		float folded = Math.Sqrt(distanceSq + product);
		Excess = product / (Direct + folded);
		LegA = folded * (up / sum);
		LegB = folded * (down / sum);
		Sine = Math.Min(1, sum / folded);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The scattered floor is already in Elevation(). Divide by that
	// same direct pattern, never add it a second time to the link.
	protected void Combine(GRAY_RadioPath path, float along)
	{
		float span = vector.DistanceXZ(Source, Listener);
		if (span <= START)
		{
			Reason = SHORT;
			return;
		}
		float wave = path.Wavelength;
		// The empirical ground-wave model covers the first sixth wave.
		Weight = Math.Clamp(6 * Excess / wave - 1, 0, 1);
		if (Weight <= 0)
		{
			Reason = LOW;
			return;
		}
		float keep = 1 - path.ForestAt(along / m_fDistance);
		if (keep <= 0)
		{
			Reason = FOREST;
			return;
		}
		Reason = CLEAR;
		GRAY_RadioRealism.Mirror(Sine, wave, Water, CoefficientX, CoefficientY, Horizontal);
		float k = Math.PI2 / wave;
		float rough = k * Roughness * Sine;
		keep *= Math.Pow(2.7182818, -2 * rough * rough) * Direct / (Direct + Excess);
		if (span < FULL)
		{
			float t = (span - START) / (FULL - START);
			keep *= t * t * (3 - 2 * t);
		}
		Incident = 1;
		if (!Horizontal)
		{
			float main = span * span / (Direct * Direct);
			float outRun = vector.DistanceXZ(Source, Hit);
			float inRun = vector.DistanceXZ(Listener, Hit);
			float reflected;
			if (m_TxCut || m_RxCut)
			{
				main = GRAY_Antenna.DirectField(m_TxCut, m_RxCut, m_fTxBand, m_fRxBand, span, Listener[1] - Source[1], Direct);
				reflected = GRAY_Antenna.Field(m_TxCut, m_fTxBand, outRun, Hit[1] - Source[1], LegA);
				reflected *= GRAY_Antenna.Field(m_RxCut, m_fRxBand, inRun, Hit[1] - Listener[1], LegB);
			}
			else
				reflected = outRun * inRun / (LegA * LegB);
			float scale = Math.Sqrt(GRAY_Antenna.DIRECT_POWER / (GRAY_Antenna.SCATTER_POWER + GRAY_Antenna.DIRECT_POWER * main * main));
			Incident = main * scale;
			keep *= Math.Min(1, reflected) * scale;
		}
		float turn = k * Excess;
		float c = Math.Cos(turn) * keep;
		float s = Math.Sin(turn) * keep;
		ReturnedX = CoefficientX * c + CoefficientY * s;
		ReturnedY = CoefficientY * c - CoefficientX * s;
		float power = 1 + ReturnedX * ReturnedX + ReturnedY * ReturnedY + 2 * Incident * ReturnedX;
		Value = Weight * Math.Max(FLOOR_DB, 10 * Math.Log10(Math.Max(power, 0.00001)));
		m_fSensitivity = -1;
	}

	//------------------------------------------------------------------------------------------------
	// Scheduling hint only, never a gain. Approximate uncertainty from
	// moving one profile cell over a surface with this residual height.
	// sigma = 2 k sin(grazing) h. The phase term grows as sigma and the
	// derivative of exp(-sigma^2/2) contributes sigma^2 in quadrature.
	float Uncertainty(GRAY_RadioPath path)
	{
		if (Reason != CLEAR || Roughness == 0)
			return 0;
		if (m_fSensitivity >= 0)
			return m_fSensitivity;
		float moved = Math.Max(vector.DistanceXZ(Source, path.Source), vector.DistanceXZ(Listener, path.Listener));
		float sigma = 2 * Math.PI2 * Sine * Roughness / path.Wavelength;
		float phase = Math.Min(2, sigma * Math.Min(1, moved / path.Step));
		float returned = ReturnedX * ReturnedX + ReturnedY * ReturnedY;
		float power = 1 + returned + 2 * Incident * ReturnedX;
		// Linearized dB change is (10 / ln 10) times relative power.
		float change = 2 * Incident * Math.Sqrt(returned * (1 + sigma * sigma)) * phase;
		m_fSensitivity = Weight * 4.342945 * change / Math.Max(0.001, power);
		return m_fSensitivity;
	}

	//------------------------------------------------------------------------------------------------
	bool LeftPatch()
	{
		return Projected && (Reason == OUTSIDE || Reason == BELOW || Reason == SHORE);
	}

	//------------------------------------------------------------------------------------------------
	// Solve the geometry on the existing profile and reject either leg
	// if an intervening ridge reaches above the fitted rough surface.
	void Solve(GRAY_RadioPath path, bool txFlat, bool rxFlat, GRAY_VerticalCut txCut = null, GRAY_VerticalCut rxCut = null)
	{
		m_TxCut = txCut;
		m_RxCut = rxCut;
		Source = path.Source;
		Listener = path.Listener;
		Horizontal = txFlat;
		Projected = false;
		m_fAcross = 0;
		Leaving = false;
		Fitted = false;
		Value = 0;
		Confirmed = 0;
		Reason = BLOCKED;
		if (!path.IsClear())
			return;
		// The crossed-whip estimate covers depolarized energy. There is
		// no common specular polarization to add coherently.
		if (txFlat != rxFlat)
		{
			Reason = CROSSED;
			return;
		}
		int n = path.Segments;
		m_fDistance = path.Step * n;
		Axis = (Listener - Source) * (1 / m_fDistance);
		Axis[1] = 0;
		// Start from the chord between the terrain endpoints. The reflection
		// from a high aircraft to a handheld is usually very near the latter.
		// Extending a mid-path hillside under both can bury the handheld.
		float start = Source[1] - path.Ground[0];
		float end = Listener[1] - path.Ground[n];
		float along = m_fDistance * 0.5;
		if (start > 0 && end > 0)
		{
			float grade = (path.Ground[n] - path.Ground[0]) / m_fDistance;
			along = (m_fDistance * start + 2 * grade * start * end / (1 + grade * grade)) / (start + end);
			along = Math.Clamp(along, 0, m_fDistance);
		}
		for (int pass = 0; pass < 3; pass++)
		{
			Plane(path, along / path.Step);
			if (!Image(Source, Listener, along))
				return;
			if (n <= 5 || (Roughness == 0 && First == 0 && Last == m_fDistance))
				break;
		}
		if (along < First || along > Last)
		{
			Reason = OUTSIDE;
			return;
		}
		float foot = along / path.Step;
		array<float> profile = path.Ground;
		float bulge = path.Bulge;
		float sourceHeight = Source[1];
		float hitHeight = Hit[1];
		float listenerHeight = Listener[1];
		float tolerance = 2 * Roughness;
		for (int i = 1; i < n; i++)
		{
			float index = i;
			float ray;
			if (index < foot)
				ray = Math.Lerp(sourceHeight, hitHeight, index / foot);
			else
				ray = Math.Lerp(hitHeight, listenerHeight, (index - foot) / (n - foot));
			if (profile[i] + bulge * i * (n - i) > ray + tolerance + 1)
			{
				Reason = OBSTACLE;
				return;
			}
		}
		Water = path.SurfaceAt(along / m_fDistance);
		m_fWidth = path.Step * 0.5;
		m_fReach = Math.Max(FULL, (Last - First) * 0.5);
		if (txCut)
			m_fTxBand = txCut.Band(path.MHz);
		if (rxCut)
			m_fRxBand = rxCut.Band(path.MHz);
		Fitted = true;
		Combine(path, along);
		Confirmed = Value;
	}

	//------------------------------------------------------------------------------------------------
	// Motion only. Hold identical poses exactly. Reject extrapolation across
	// a shoreline, beyond the measured patch, or after a discontinuous move.
	void Track(GRAY_RadioPath path, vector tx, vector rx)
	{
		if (!Fitted || (vector.DistanceSq(tx, Source) == 0 && vector.DistanceSq(rx, Listener) == 0))
			return;
		Source = tx;
		Listener = rx;
		Projected = true;
		Leaving = false;
		Value = 0;
		Reason = OUTSIDE;
		if (vector.DistanceSq(tx, path.Source) > m_fReach * m_fReach || vector.DistanceSq(rx, path.Listener) > m_fReach * m_fReach)
			return;
		float along;
		if (!Image(tx, rx, along))
			return;
		if (along < First || along > Last)
			return;
		vector offset = Hit - Origin;
		float across = Axis[2] * offset[0] - Axis[0] * offset[2];
		// A moving footprint can leave the sampled strip before the next
		// control. Predict one step only. This changes priority, never gain.
		Leaving = Math.AbsFloat(across + (across - m_fAcross)) > m_fWidth;
		m_fAcross = across;
		if (Math.AbsFloat(across) > m_fWidth)
			return;
		if (path.SurfaceAt(along / m_fDistance) != Water)
		{
			Reason = SHORE;
			return;
		}
		Combine(path, along);
	}

#ifdef ENABLE_DIAG
	//------------------------------------------------------------------------------------------------
	// Use a private scratch ray for the height sweep. It borrows only
	// the fit. The live cache, its pose and its deadlines never change.
	void Borrow(GRAY_GroundRay ray)
	{
		Origin = ray.Origin;
		Axis = ray.Axis;
		Normal = ray.Normal;
		First = ray.First;
		Last = ray.Last;
		Roughness = ray.Roughness;
		Horizontal = ray.Horizontal;
		m_TxCut = ray.m_TxCut;
		m_RxCut = ray.m_RxCut;
		m_fTxBand = ray.m_fTxBand;
		m_fRxBand = ray.m_fRxBand;
		Water = ray.Water;
		m_fWidth = ray.m_fWidth;
		m_fDistance = ray.m_fDistance;
		m_fReach = ray.m_fReach;
		Fitted = true;
		Source = ray.Source;
		Listener = ray.Source;
	}

	//------------------------------------------------------------------------------------------------
	string Status()
	{
		switch (Reason)
		{
			case BLOCKED:
				return "No clear ground bounce";
			case CROSSED:
				return "Crossed antennas";
			case BELOW:
				return "Endpoint below plane";
			case OUTSIDE:
				return "Outside fitted patch";
			case OBSTACLE:
				return "Blocked reflection";
			case SHORT:
				return "Below 20 m";
			case LOW:
				return "Ground wave only";
			case SHORE:
				return "Shoreline crossing";
			case FOREST:
				return "Screened by forest";
		}
		// A change below half the displayed 0.1 dB rounds to zero.
		if (Math.AbsFloat(Value) < 0.05)
			return "Negligible return";
		if (Value < 0)
			return "Destructive";
		return "Constructive";
	}

	//------------------------------------------------------------------------------------------------
	string Explanation()
	{
		switch (Reason)
		{
			case CROSSED:
				return "Crossed whips retain their polarization loss.";
			case LOW:
				return "The low-antenna model already includes this effect.";
			case SHORT:
				return "Too little horizontal separation to fit a return.";
			case OBSTACLE:
				return "Terrain crosses one leg of the reflected path.";
			case FOREST:
				return "Forest cover screens the ground return.";
			case BELOW:
			case OUTSIDE:
			case SHORE:
				return "The path falls outside the measured surface.";
		}
		return "A clear direct path is required for a ground return.";
	}

	//------------------------------------------------------------------------------------------------
	string Surface()
	{
		if (Water == 1)
			return "Sea";
		if (Water == 2)
			return "Fresh water";
		return "Land";
	}

	//------------------------------------------------------------------------------------------------
	float Phase()
	{
		return Math.RAD2DEG * Math.Atan2(ReturnedY, ReturnedX);
	}
#endif
}

//! The thin top and the deeper rail below it can be different collision
//! shapes. Cache the support in rack axes. An active span follows its
//! own contacts, including the edge on the far side of the radio.
class GRAY_LeadLedge
{
	protected IEntity m_Support;
	protected vector m_vAt;
	protected vector m_vFacing;
	protected vector m_vNormal;
	protected vector m_vOut;
	protected vector m_vSide;
	protected float m_fTop;
	protected float m_fBottom;
	protected float m_fEdge;
	protected float m_fBack;
	protected float m_fLeft;
	protected float m_fRight;
	vector Upper;
	vector Lower;
	float Prefix;
	bool Under;

	//------------------------------------------------------------------------------------------------
	static GRAY_LeadLedge Find(IEntity mount, vector origin)
	{
		vector at = mount.CoordToParent(origin);
		TraceSphere probe = new TraceSphere();
		probe.Radius = 0.005;
		probe.Start = at + "0 0.02 0";
		probe.End = at - "0 0.48 0";
		probe.LayerMask = EPhysicsLayerDefs.Default;
		probe.Flags = TraceFlags.ENTS;
		probe.Exclude = mount;
		if (mount.GetWorld().TraceMove(probe, null) >= 1 || !probe.TraceEnt || probe.TraceNorm[1] < 0.91)
			return null;
		if (Vehicle.Cast(probe.TraceEnt) || ChimeraCharacter.Cast(probe.TraceEnt))
			return null;
		vector frame[4];
		mount.GetWorldTransform(frame);
		frame[3] = at;
		GRAY_LeadSurface surface = new GRAY_LeadSurface();
		surface.Set(probe, frame);
		if (Math.Min(surface.Width, surface.Height) < 0.09)
			return null;
		GRAY_LeadLedge edge = new GRAY_LeadLedge();
		edge.Set(mount, surface, frame);
		return edge;
	}

	//------------------------------------------------------------------------------------------------
	bool Changed(IEntity mount)
	{
		return !m_Support || vector.DistanceSq(m_vAt, mount.CoordToLocal(m_Support.GetOrigin())) > 0.000025 || vector.Dot(m_vFacing, m_Support.GetTransformAxis(2)) < 0.9999;
	}

	//------------------------------------------------------------------------------------------------
	protected void Set(IEntity mount, GRAY_LeadSurface surface, vector frame[4])
	{
		m_Support = surface.Owner;
		m_vAt = mount.CoordToLocal(m_Support.GetOrigin());
		m_vFacing = m_Support.GetTransformAxis(2);
		m_vNormal = surface.Normal;
		// Choose the exposed side nearest the plug. Stay on that side even
		// if the hand subsequently crawls past the middle of the table.
		float best = 100;
		for (int i = 0; i < 4; i++)
		{
			vector outward = surface.Right;
			float w = surface.Width;
			float h = surface.Height;
			if (i >= 2)
			{
				outward = surface.Up;
				w = surface.Height;
				h = surface.Width;
			}
			if (i & 1)
				outward = -outward;
			float d = vector.Dot(surface.Center, outward) + w;
			float score = d - outward[2] * 0.08;
			if (score >= best)
				continue;
			best = score;
			m_vOut = outward;
			m_vSide = m_vNormal * outward;
			m_fEdge = d + GRAY_LeadSpan.RADIUS + GRAY_LeadSpan.SKIN;
			m_fBack = d - 2 * w - 0.014;
			float side = vector.Dot(surface.Center, m_vSide);
			m_fLeft = side - h;
			m_fRight = side + h;
		}
		float plane = vector.Dot(surface.Center, m_vNormal);
		m_fTop = plane + GRAY_LeadSpan.RADIUS + GRAY_LeadSpan.SKIN;
		m_fBottom = plane - 0.042;
		Physics physics = m_Support.GetPhysics();
		if (!physics)
			return;
		// Include broad rails immediately touching the underside, never legs
		// or the coarse collision hull that encloses the entire table.
		vector vertical = m_vNormal.Multiply3(frame);
		for (int j = 0; j < physics.GetNumGeoms(); j++)
		{
			vector lo, hi, basis[4];
			physics.GetGeomDirectBounds(j, lo, hi);
			physics.GetGeomWorldTransform(j, basis);
			vector half = (hi - lo) * 0.5;
			float thickness = 0;
			for (int k = 0; k < 3; k++)
				thickness += Math.AbsFloat(vector.Dot(basis[k], vertical)) * half[k];
			if (thickness > 0.14 || half.LengthSq() < 0.036)
				continue;
			vector center = ((lo + hi) * 0.5).Multiply4(basis) - frame[3];
			float depth = vector.Dot(center, vertical);
			if (Math.AbsFloat(depth + thickness - plane) < 0.046)
				m_fBottom = Math.Min(m_fBottom, depth - thickness - GRAY_LeadSpan.RADIUS - GRAY_LeadSpan.SKIN);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A first observation can arrive after a caller has gone prone.
	//! Intersect the pull with the measured rim. This is only an initial
	//! contact candidate. The span validates both legs and can slide it
	//! or remove it on the very first solve.
	bool Rim(vector end, out vector bend)
	{
		if (vector.Dot(end, m_vNormal) >= m_fTop || m_fEdge <= 0 || m_fBack >= 0 || m_fLeft >= 0 || m_fRight <= 0)
			return false;
		float x = vector.Dot(end, m_vOut);
		float z = vector.Dot(end, m_vSide);
		float f = 1;
		float padding = GRAY_LeadSpan.RADIUS + GRAY_LeadSpan.SKIN;
		if (x > m_fEdge)
			f = m_fEdge / x;
		else if (x < m_fBack - padding)
			f = (m_fBack - padding) / x;
		if (z > m_fRight + padding)
			f = Math.Min(f, (m_fRight + padding) / z);
		else if (z < m_fLeft - padding)
			f = Math.Min(f, (m_fLeft - padding) / z);
		if (f >= 1 || vector.Dot(end, m_vNormal) * f >= m_fTop)
			return false;
		bend = (m_vOut * x + m_vSide * z) * f + m_vNormal * m_fTop;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Unfold the three faces along the edge. Sliding the two contact points
	//! by distance on that strip gives the shortest route at any pull angle.
	float Route(vector end, bool fullSpan)
	{
		Prefix = 0;
		Under = false;
		// A tracked lead starts at the actual plug. A second prefix
		// here would move the whole line to the socket-side apron as
		// soon as the hand dipped below the height of the table.
		if (fullSpan)
			return 0;
		float y = vector.Dot(end, m_vNormal);
		if (y >= m_fTop)
			return 0;
		float x = vector.Dot(end, m_vOut);
		// Socket is the origin of this measured support frame.
		float fraction = Math.Clamp(-m_fTop / Math.Max(0.0001, -y), 0, 1);
		if (x * fraction >= m_fEdge && x >= m_fEdge)
			return 0;
		float b = Math.Max(0, m_fEdge);
		float low = m_fTop;
		if (x < b)
		{
			// Inside the apron a pinned hand can momentarily be above
			// the underside. The flexible part must still clear the rail.
			low = m_fBottom;
			Under = true;
		}
		float up = Math.Sqrt(m_fTop * m_fTop + b * b);
		float drop = m_fTop - low;
		float away = Math.Sqrt((low - y) * (low - y) + (x - b) * (x - b));
		float slope = vector.Dot(end, m_vSide) / Math.Max(0.0001, up + drop + away);
		float first = Math.Clamp(slope * up, m_fLeft, m_fRight);
		float last = Math.Clamp(slope * (up + drop), m_fLeft, m_fRight);
		Upper = m_vOut * b + m_vNormal * m_fTop + m_vSide * first;
		Lower = m_vOut * b + m_vNormal * low + m_vSide * last;
		Prefix = Upper.Length() + vector.Distance(Upper, Lower);
		return Math.Max(0, Prefix + vector.Distance(Lower, end) - end.Length());
	}

	//------------------------------------------------------------------------------------------------
	//! During an exchange the cosmetic receiver can travel from above the
	//! desk to a hand underneath it. Give the whole case room to round the
	//! two edges. Preserve the lateral component of the original interpolation.
	vector Carry(vector from, vector to, vector point, float f)
	{
		if (f <= 0 || f >= 1)
			return point;
		float high = vector.Dot(from, m_vNormal);
		float low = vector.Dot(to, m_vNormal);
		if (high < m_fTop || low > m_fBottom)
			return point;
		float a = vector.Dot(from, m_vOut);
		float b = vector.Dot(to, m_vOut);
		float edge = m_fEdge + 0.123;
		if (a + (b - a) * ((high - m_fTop) / (high - low)) > edge)
			return point;
		float bottom = Math.Max(low, m_fBottom - 0.123);
		float first = Math.Max(0.001, edge - a);
		float drop = high - bottom;
		float last = Math.Sqrt((b - edge) * (b - edge) + (low - bottom) * (low - bottom));
		float s = f * (first + drop + last);
		float lead = Math.Min(1, s / first);
		float tail = Math.Max(0, (s - first - drop) / Math.Max(0.001, last));
		float x = a + (edge - a) * lead + (b - edge) * tail;
		float y = high - Math.Clamp(s - first, 0, drop) + (low - bottom) * tail;
		return point + m_vNormal * (y - vector.Dot(point, m_vNormal)) + m_vOut * (x - vector.Dot(point, m_vOut));
	}

	//------------------------------------------------------------------------------------------------
	//! Two safe samples on different faces can still cut across the edge.
	//! Insert the corner only when the segment between them enters the slab.
	bool Corner(vector a, vector b, out vector corner)
	{
		if (Under)
			return false;
		float ha = vector.Dot(a, m_vNormal) - m_fTop;
		float hb = vector.Dot(b, m_vNormal) - m_fTop;
		if ((ha >= 0 && hb >= 0) || (ha < 0 && hb < 0))
			return false;
		float f = ha / (ha - hb);
		vector cross = vector.Lerp(a, b, f);
		float inset = m_fEdge - vector.Dot(cross, m_vOut);
		float side = vector.Dot(cross, m_vSide);
		if (inset <= 0 || side < m_fLeft || side > m_fRight)
			return false;
		corner = cross + m_vOut * inset;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A cached contact on the underside must not pull the released loop
	//! back through the board. Choose the accessible face before tessellation.
	vector Project(vector point)
	{
		float y = vector.Dot(point, m_vNormal);
		if (y >= m_fTop)
			return point;
		float x = vector.Dot(point, m_vOut);
		if (x >= m_fEdge || x <= m_fBack)
			return point;
		float side = vector.Dot(point, m_vSide);
		if (side < m_fLeft || side > m_fRight)
			return point;
		if (Under)
			return point - m_vNormal * Math.Max(0, y - m_fBottom);
		if (m_fEdge - x < m_fTop - y)
			return point + m_vOut * (m_fEdge - x);
		return point + m_vNormal * (m_fTop - y);
	}
}

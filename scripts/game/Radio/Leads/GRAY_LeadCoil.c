//! One continuous skinned helix. Each turn is weighted by its centre's distance
//! along the cord. Its inside and outside guides preserve the jacket thickness
//! as the spring changes pitch. All skinning and mesh LODs are native.
class GRAY_LeadCoil : GRAY_LeadSkin
{
	vector ParkedStart;
	protected static const ResourceName COIL = "{FA18D3C3201245F6}Assets/Items/Equipment/Radios/RT1523/Cord_H250.xob";
	protected static const ResourceName LONG_COIL = "{E878BE6ED4334624}Assets/Items/Equipment/Radios/RT1523/Cord_H250_Long.xob";
	// The long vehicle spring has two turns per pair of guides. Its pose
	// uses the same 106 animated joints as the shorter field cord.
	protected static const int BAYS = 46;
	bool Extended;
	bool Seated;
	protected static const int TAIL = 6;
	protected static const int END = BAYS + TAIL * 2;
	protected static const int LIMIT = 232;
	protected static const float MAJOR = 0.0077;
	protected static const float JACKET = 0.00221;
	protected TNodeId m_aArcId[END + 1];
	protected TNodeId m_aWallId[END + 1];
	protected float m_aBind[END + 1];
	protected vector m_aLine[LIMIT];
	protected vector m_aDir[LIMIT];
	protected float m_aArc[LIMIT];
	protected int m_iLast;
	protected vector m_aClearance[END + 1];
	protected bool m_bSupported;
	protected float m_fRadius;
	protected float m_fTail;
	protected float m_fPitch;
	protected vector m_aDrawn[FREE + 1];
	protected float m_aDrawnArc[FREE + 1];
	protected int m_iDrawn;
	protected vector m_vDrawnEnd;
	protected vector m_vDrawnPlug;
	protected vector m_vDrawnKey;
	protected float m_fDrawnFlex;

	//------------------------------------------------------------------------------------------------
	override bool Bind(IEntity model)
	{
		ResourceName coil = COIL;
		if (Extended)
			coil = LONG_COIL;
		Resource res = Resource.Load(coil);
		if (!res || !res.IsValid())
			return false;
		if (!super.Bind(GetGame().SpawnEntity(GenericEntity, model.GetWorld())))
			return false;
		model.AddChild(m_Visual, -1, EAddChildFlags.AUTO_TRANSFORM);
		if (Seated)
			m_Visual.SetFlags(EntityFlags.SET_RENDERED);
		m_Visual.SetObject(res.GetResource().ToMeshObject(), "");
		Animation anim = m_Visual.GetAnimation();
		if (!anim)
			return false;

		vector transform[4];
		for (int i = 0; i <= END; i++)
		{
			m_aArcId[i] = anim.GetBoneIndex("i_arc_" + i.ToString());
			if (m_aArcId[i] == -1 || !anim.GetBoneMatrix(m_aArcId[i], transform))
				return false;
			m_aBind[i] = transform[3][2];
			if (i >= TAIL && i <= END - TAIL)
			{
				m_aWallId[i] = anim.GetBoneIndex("i_wall_" + i.ToString());
				if (m_aWallId[i] == -1)
					return false;
			}
		}
		return m_aBind[END] > 0.01;
	}

	//------------------------------------------------------------------------------------------------
	override bool InView(IEntity frame)
	{
		return InSight(frame, m_aLine, m_iLast);
	}

	//------------------------------------------------------------------------------------------------
	override void Release()
	{
		if (m_Visual)
			delete m_Visual;
	}

	//------------------------------------------------------------------------------------------------
	protected void Add(vector point)
	{
		float d = vector.Distance(m_aLine[m_iLast], point);
		if (d < 0.0001 || m_iLast >= LIMIT - 1)
			return;
		m_iLast++;
		m_aLine[m_iLast] = point;
		m_aArc[m_iLast] = m_aArc[m_iLast - 1] + d;
	}

	//------------------------------------------------------------------------------------------------
	// Clear a bowed span as it will actually be skinned. A valid straight
	// section is also the safe limit if its free swing would touch a face.
	protected vector Bow(GRAY_LeadSpan span, vector origin, vector a, vector b, vector offset, int pieces)
	{
		// Subdivide a quadratic only while its midpoint error exceeds
		// 2 mm. Nearly taut spans need very few checks.
		float bend = offset.Length();
		pieces = Math.Min(pieces, Math.Ceil(Math.Sqrt(bend / 0.002)));
		if (pieces > 1)
		{
			int start = m_iLast;
			for (int pass = 0; pass < 2; pass++)
			{
				int n;
				for (n = 1; n <= pieces; n++)
				{
					float t = n * 1.0 / pieces;
					vector p = vector.Lerp(a, b, t) + offset * (4 * t * (1 - t));
					if (!span.Observer && !span.Clear(origin + m_aLine[m_iLast], origin + p))
						break;
					Add(p);
				}
				if (n > pieces)
					return offset;
				m_iLast = start;
				offset *= 0.36;
			}
		}
		Add(b);
		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	// Carry the freely integrated sag and inertia across the shorter
	// intervals between real contacts. Each interval is free to bow, but
	// its ends land exactly at the current support when the cord is taut.
	protected void Supported(GRAY_LeadPath path, bool wrapped)
	{
		GRAY_LeadSpan span = path.CableSpan;
		vector origin = path.Contacts.Origin;
		vector sag;
		if (!wrapped)
			sag = path.Sag;
		// The winding supplies its own entry tangent. A cached span end
		// beside it would add a short, sometimes backwards, extra link.
		int last = span.Contacts();
		if (!wrapped)
			last++;
		vector a = m_aLine[m_iLast];
		for (int j = 1; j <= last; j++)
		{
			vector b = span.Point(j) - origin;
			// The last contact check has a millimetre-scale dead band.
			// Bind the last leg to the current animated socket throughout it.
			if (j == last && !wrapped)
				b = path.Nodes[GRAY_LeadPath.LINKS];
			float from = span.Paid(j - 1);
			float to = span.Paid(j);
			float fraction = (to - from) / Math.Max(0.001, span.Length);
			int pieces = Math.Ceil(12 * fraction);
			vector bow = Bow(span, origin, a, b, sag * (fraction * fraction), pieces);
			// Record the applied bend, including any narrowing at a collision.
			float mid = span.Length * 0.5;
			if (!wrapped && from <= mid && mid <= to)
			{
				float u = (mid - from) / Math.Max(0.0001, to - from);
				path.DrawnSag = vector.Lerp(a, b, u) + bow * (4 * u * (1 - u)) - (path.Nodes[0] + path.Nodes[GRAY_LeadPath.LINKS]) * 0.5;
			}
			a = b;
		}
		if (!wrapped)
			Add(path.End);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Prepare(GRAY_LeadPath path)
	{
		m_iLast = 0;
		m_aLine[0] = ParkedStart;
		GRAY_LeadWrap wrap = path.Winding();
		// The free chain takes over only when the last support clears.
		m_bSupported = path.CableSpan && path.CableSpan.Ready() && (path.Supported || path.CableSpan.Contacts());
		if (path.Ledge && path.Ledge.Prefix > 0)
		{
			Add(path.Ledge.Upper);
			Add(path.Ledge.Lower);
		}
		if (m_bSupported)
			Supported(path, wrap != null);
		if (wrap)
		{
			int intervals = wrap.Intervals();
			for (int n = 0; n <= intervals; n++)
				Add(wrap.TurnPoint(n * 1.0 / intervals));
		}
		int free = FREE + 1;
		if (!wrap && m_bSupported)
			free = 0;
		for (int i = 0; i < free; i++)
		{
			vector nextPoint = path.Sample(i);
			vector corner;
			if (path.Ledge && path.Ledge.Corner(m_aLine[m_iLast], nextPoint, corner))
				Add(corner);
			Add(nextPoint);
		}

		vector prev, next;
		for (int j = 0; j <= m_iLast; j++)
		{
			if (j < m_iLast)
				next = (m_aLine[j + 1] - m_aLine[j]).Normalized();
			vector axis = prev + next;
			if (axis.LengthSq() < 0.00001)
				axis = next;
			m_aDir[j] = axis.Normalized();
			prev = next;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Each pair of neighbouring skin guides draws a chord. At a kink,
	// offset its ends by the amount the chord cuts inside the supported
	// bend. The offset tends to zero as a guide passes the contact.
	protected void GuideClearance(float lead, float spacing)
	{
		if (spacing < 0.004)
			return;
		for (int j = 1; j < m_iLast; j++)
		{
			float slot = (m_aArc[j] - lead) / spacing;
			int lower = Math.Floor(slot);
			if (lower < 0 || lower >= BAYS)
				continue;
			float t = slot - lower;
			vector incoming = (m_aLine[j] - m_aLine[j - 1]).Normalized();
			vector outgoing = (m_aLine[j + 1] - m_aLine[j]).Normalized();
			vector offset = (incoming - outgoing) * (spacing * t * (1 - t));
			if (offset.LengthSq() < 0.00000004)
				continue;
			int guide = TAIL + lower;
			m_aClearance[guide] = m_aClearance[guide] + offset;
			m_aClearance[guide + 1] = m_aClearance[guide + 1] + offset;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Six native joints per uncoiled end. Concentrate a few near each
	// ferrule and turn their rings along the load-dependent centreline.
	protected float Run(float unit, float length)
	{
		return length * unit * (0.47 + 0.53 * unit * unit);
	}

	//------------------------------------------------------------------------------------------------
	protected void FlexTip(GRAY_LeadPath path, vector pin, vector normal, float reach, inout vector point, inout vector axis)
	{
		if (normal == vector.Zero || vector.DistanceSq(point, pin) >= reach * reach)
			return;

		vector curved = GRAY_LeadFlex.CurvePoint(point, pin, normal, reach);
		vector next = GRAY_LeadFlex.CurvePoint(point + axis * 0.0005, pin, normal, reach);
		if (m_bSupported)
		{
			// The swept coil has more clearance than the bare tail.
			// Keep the thinner jacket inside that same tested envelope.
			vector offset = curved - point;
			if (offset.LengthSq() > 0.000225)
				offset = offset.Normalized() * 0.015;
			point += path.CableSpan.GuideOffset(path.Contacts.Origin + point, offset);
		}
		else
			point = curved;
		if (vector.DistanceSq(next, curved) > 0.000000001)
			axis = (next - curved).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	// A moving sleeve may change which side of a segment is safe without
	// actually changing the curve. Compare the cleared line against the
	// last published mesh, so a slow drift cannot build up unseen.
	protected bool Reuse(GRAY_LeadPath path)
	{
		if (!m_bSupported || m_iLast > FREE)
		{
			m_iDrawn = 0;
			return false;
		}
		float flex = path.FlexLength();
		if (m_iLast == m_iDrawn && Math.AbsFloat(flex - m_fDrawnFlex) < 0.00025
			&& vector.DistanceSq(path.SocketKey, m_vDrawnKey) < 0.0001
			&& vector.DistanceSq(path.SocketAxis, m_vDrawnPlug) < 0.0001 && vector.DistanceSq(path.EndAxis, m_vDrawnEnd) < 0.0001)
		{
			int i;
			for (i = 1; i <= m_iLast; i++)
			{
				if (vector.DistanceSq(m_aLine[i], m_aDrawn[i]) >= 0.00000009 || Math.AbsFloat(m_aArc[i] - m_aDrawnArc[i]) >= 0.0003)
					break;
			}
			if (i > m_iLast)
				return true;
		}
		m_iDrawn = m_iLast;
		m_vDrawnPlug = path.SocketAxis;
		m_vDrawnKey = path.SocketKey;
		m_vDrawnEnd = path.EndAxis;
		m_fDrawnFlex = flex;
		for (int j = 1; j <= m_iLast; j++)
		{
			m_aDrawn[j] = m_aLine[j];
			m_aDrawnArc[j] = m_aArc[j];
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void Draw(GRAY_LeadPath path)
	{
		Prepare(path);
		if (m_iLast < 1 || (Seated && Reuse(path)))
			return;
		float length = m_aArc[m_iLast];
		float turns = BAYS;
		if (Extended)
			turns *= 2;
		m_fTail = Math.Min(0.095, Math.Max(length * 0.08, (length - 0.00474 * turns) * 0.5));
		float lead = m_fTail;
		if (Extended)
			lead += Math.Clamp(length - 0.64, 0, 0.036);
		float spacing = (length - lead - m_fTail) / BAYS;
		if (m_bSupported)
			GuideClearance(lead, spacing);
		m_fPitch = (length - lead - m_fTail) / turns;
		// Wire per turn squared = pitch squared + circumference squared.
		// Keep a small residual curl right up to the breakaway.
		float arc = 2.24 / BAYS;
		float loop = Math.Sqrt(Math.Max(0.000405, arc * arc - m_fPitch * m_fPitch));
		m_fRadius = loop / Math.PI2;
		float outer = (m_fRadius + JACKET) / (MAJOR + JACKET);
		float inner = (m_fRadius - JACKET) / (MAJOR - JACKET);
		// The jacket section is skewed in the bind mesh. Project it onto
		// the current winding normal instead of scaling it by the pitch.
		float wire = Math.Sqrt(loop * loop + m_fPitch * m_fPitch);
		float outerDepth = (wire - 0.76 * outer * m_fPitch) / (0.9212 * loop);
		float innerDepth = (wire - 0.76 * inner * m_fPitch) / (0.9212 * loop);

		// The engine culls against the static bind box. Put its long axis
		// on the diagonal of the entire route, even when the wearer loops
		// back towards the socket and the endpoint chord becomes short.
		vector lo = m_aLine[0];
		vector hi = lo;
		for (int j = 1; j <= m_iLast; j++)
		{
			vector q = m_aLine[j];
			for (int d = 0; d < 3; d++)
			{
				if (q[d] < lo[d])
					lo[d] = q[d];
				if (q[d] > hi[d])
					hi[d] = q[d];
			}
		}
		lo -= "0.016 0.016 0.016";
		hi += "0.016 0.016 0.016";
		vector basis[4], bounds[4];
		GRAY_LeadOutlet.Face(lo, hi - lo, basis);
		float scale = Math.Max(1, vector.Distance(lo, hi) / m_aBind[END]);
		vector origin = (lo + hi - basis[2] * (m_aBind[END] * scale)) * 0.5;
		for (int n = 0; n < 3; n++)
			bounds[n] = basis[n] * scale;
		bounds[3] = origin;
		m_Visual.SetLocalTransform(bounds);

		Animation anim = m_Visual.GetAnimation();
		// Clock the helix to the locked connector before transporting
		// its orientation down the cord, including the bayonet turn.
		vector right = path.SocketKey;
		if (right == vector.Zero)
			right = "1 0 0";
		vector previous, up;
		vector mat[4];
		int k = 1;
		float inverse = 1 / scale;
		inner *= inverse;
		innerDepth *= inverse;
		outer *= inverse;
		outerDepth *= inverse;
		float fromBoot = Math.Min(lead, path.FlexLength());
		float fromHand = Math.Min(m_fTail, path.FlexLength());
		for (int i = 0; i <= END; i++)
		{
			float s = lead + (i - TAIL) * spacing;
			if (i < TAIL)
				s = Run(i * (1.0 / TAIL), lead);
			else if (i > END - TAIL)
				s = length - Run((END - i) * (1.0 / TAIL), m_fTail);
			while (k < m_iLast && m_aArc[k] < s)
				k++;
			float f = (s - m_aArc[k - 1]) / (m_aArc[k] - m_aArc[k - 1]);
			vector p = vector.Lerp(m_aLine[k - 1], m_aLine[k], f);
			if (m_bSupported && m_aClearance[i] != vector.Zero)
			{
				p += path.CableSpan.GuideOffset(path.Contacts.Origin + p, m_aClearance[i]);
				m_aClearance[i] = vector.Zero;
			}
			vector axis = vector.Lerp(m_aDir[k - 1], m_aDir[k], f).Normalized();
			if (i == 0 && path.SocketAxis != vector.Zero)
				axis = path.SocketAxis;
			else if (i == END && path.EndAxis != vector.Zero)
				axis = -path.EndAxis;
			else if (i < TAIL)
				FlexTip(path, ParkedStart, path.SocketAxis, fromBoot, p, axis);
			else if (i > END - TAIL)
				FlexTip(path, path.End, path.EndAxis, fromHand, p, axis);
			// Rotate the ring through the shortest turn from the last
			// tangent. A projection alone can flip near a right angle.
			// Parallel transport preserves length. Rebuild the frame every
			// eight rings and at sharp folds to bound floating-point drift.
			if (i == 0)
			{
				Frame(axis, right, up);
				axis = axis.InvMultiply3(basis);
				right = right.InvMultiply3(basis);
				up = up.InvMultiply3(basis);
			}
			else
			{
				axis = axis.InvMultiply3(basis);
				float align = 1 + vector.Dot(previous, axis);
				if (align > 0.001)
					right -= (previous + axis) * (vector.Dot(right, axis) / align);
				if ((i & 7) == 0 || align < 0.1)
					Frame(axis, right, up);
				else
					up = axis * right;
			}
			previous = axis;
			mat[3] = (p - origin).InvMultiply3(basis) * inverse - Vector(0, 0, m_aBind[i]);
			if (i >= TAIL && i <= END - TAIL)
			{
				mat[0] = right * inner;
				mat[1] = up * inner;
				mat[2] = axis * innerDepth;
				anim.SetBoneMatrix(m_Visual, m_aWallId[i], mat);
				mat[0] = right * outer;
				mat[1] = up * outer;
				mat[2] = axis * outerDepth;
			}
			else
			{
				mat[0] = right * inverse;
				mat[1] = up * inverse;
				mat[2] = axis * inverse;
			}
			anim.SetBoneMatrix(m_Visual, m_aArcId[i], mat);
		}
		m_Visual.Update();
	}
}

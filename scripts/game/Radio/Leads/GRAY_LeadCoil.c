//! One continuous skinned helix. Each turn is weighted by its centre's distance
//! along the cord. Its inside and outside guides preserve the jacket thickness
//! as the spring changes pitch. All skinning and mesh LODs are native.
class GRAY_LeadCoil : GRAY_LeadSkin
{
	protected static const ResourceName COIL = "{FA18D3C3201245F6}Assets/Items/Equipment/Radios/RT1523/Cord_H250.xob";
	protected static const int TURNS = 46;
	protected static const int TAIL = 6;
	protected static const int END = TURNS + TAIL * 2;
	protected static const int LIMIT = 208;
	protected static const float LENGTH = 0.439;
	protected static const float MAJOR = 0.0077;
	protected static const float JACKET = 0.00221;
	protected TNodeId m_aArcId[END + 1];
	protected TNodeId m_aWallId[END + 1];
	protected float m_aBind[END + 1];
	protected vector m_aLine[LIMIT];
	protected vector m_aDir[LIMIT];
	protected float m_aArc[LIMIT];
	protected int m_iLast;
	protected float m_fRadius;
	protected float m_fTail;
	protected float m_fPitch;

	//------------------------------------------------------------------------------------------------
	override bool Bind(IEntity model)
	{
		Resource res = Resource.Load(COIL);
		if (!res || !res.IsValid())
			return false;
		if (!super.Bind(GetGame().SpawnEntity(GenericEntity, model.GetWorld())))
			return false;
		model.AddChild(m_Visual, -1, EAddChildFlags.AUTO_TRANSFORM);
		m_Visual.SetObject(res.GetResource().ToMeshObject(), "");
		Animation anim = m_Visual.GetAnimation();
		if (!anim)
			return false;

		vector transform[4];
		for (int i = 0; i <= END; i++)
		{
			m_aArcId[i] = anim.GetBoneIndex("i_arc_" + i.ToString());
			if (!anim.GetBoneMatrix(m_aArcId[i], transform))
				return false;
			m_aBind[i] = transform[3][2];
			if (i >= TAIL && i <= END - TAIL)
			{
				m_aWallId[i] = anim.GetBoneIndex("i_wall_" + i.ToString());
				if (m_aWallId[i] == -1)
					return false;
			}
		}
		return true;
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
	override protected void Prepare(GRAY_LeadPath path)
	{
		m_iLast = 0;
		m_aLine[0] = vector.Zero;
		GRAY_LeadWrap wrap = path.Winding();
		if (path.Ledge && path.Ledge.Prefix > 0)
		{
			Add(path.Ledge.Tip);
			Add(path.Ledge.Upper);
			Add(path.Ledge.Lower);
		}
		else if (wrap)
			Add(wrap.Exit());
		if (wrap)
		{
			int intervals = wrap.Intervals();
			for (int n = 0; n <= intervals; n++)
				Add(wrap.TurnPoint(n * 1.0 / intervals));
		}
		for (int i = 0; i < RINGS; i++)
		{
			vector nextPoint = path.Sample(i);
			// Keep the last centimetre aligned with the receiver's ferrule.
			if (i == LAST - 1)
				nextPoint = vector.Lerp(path.End, path.Nodes[GRAY_LeadPath.LINKS], 0.62);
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
	override void Draw(GRAY_LeadPath path)
	{
		Prepare(path);
		if (m_iLast < 1)
			return;
		float length = m_aArc[m_iLast];
		m_fTail = Math.Min(0.095, Math.Max(length * 0.08, (length - 0.218) * 0.5));
		m_fPitch = (length - m_fTail * 2) / TURNS;
		// Wire per turn squared = pitch squared + circumference squared.
		// Keep a small residual curl right up to the breakaway.
		float arc = 2.24 / TURNS;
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
		vector lo, hi;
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
		float scale = Math.Max(1, vector.Distance(lo, hi) / LENGTH);
		vector origin = (lo + hi - basis[2] * (LENGTH * scale)) * 0.5;
		for (int n = 0; n < 3; n++)
			bounds[n] = basis[n] * scale;
		bounds[3] = origin;
		m_Visual.SetLocalTransform(bounds);

		Animation anim = m_Visual.GetAnimation();
		vector right = "1 0 0";
		vector up;
		vector mat[4];
		int k = 1;
		for (int i = 0; i <= END; i++)
		{
			float s = m_fTail + (i - TAIL) * m_fPitch;
			if (i < TAIL)
				s = i * (m_fTail / TAIL);
			else if (i > END - TAIL)
				s = length - (END - i) * (m_fTail / TAIL);
			while (k < m_iLast && m_aArc[k] < s)
				k++;
			float f = (s - m_aArc[k - 1]) / (m_aArc[k] - m_aArc[k - 1]);
			vector p = vector.Lerp(m_aLine[k - 1], m_aLine[k], f);
			vector axis = vector.Lerp(m_aDir[k - 1], m_aDir[k], f).Normalized();
			Frame(axis, right, up);
			vector x = right.InvMultiply3(basis) / scale;
			vector y = up.InvMultiply3(basis) / scale;
			vector z = axis.InvMultiply3(basis) / scale;
			mat[3] = (p - origin).InvMultiply3(basis) / scale - Vector(0, 0, m_aBind[i]);
			if (i >= TAIL && i <= END - TAIL)
			{
				mat[0] = x * inner;
				mat[1] = y * inner;
				mat[2] = z * innerDepth;
				anim.SetBoneMatrix(m_Visual, m_aWallId[i], mat);
				x *= outer;
				y *= outer;
				z *= outerDepth;
			}
			mat[0] = x;
			mat[1] = y;
			mat[2] = z;
			anim.SetBoneMatrix(m_Visual, m_aArcId[i], mat);
		}
		m_Visual.Update();
	}
}

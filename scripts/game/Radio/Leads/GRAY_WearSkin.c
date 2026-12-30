//! Shared clamped cubic weights. The socket spacing and the number of
//! rings are properties of the native rig and never change with tension.
class GRAY_WearWeights
{
	static const int FINAL = 44;
	static const int SPANS = GRAY_LeadPath.LINKS + 2;
	// Parameter spacing for the jacket's 44 joints, mirrored at the far end.
	// The clamped cubic barely moves in its first span. Spend more samples
	// where the jacket turns, then ease into two samples per free link.
	protected static const float KNOTS[15] = {0, 0.67, 0.86, 1.02, 1.16, 1.27, 1.37, 1.47, 1.58, 1.72, 1.90, 2.13, 2.42, 2.78, 3.21};
	int Index[FINAL];
	float A[FINAL], B[FINAL], C[FINAL], D[FINAL];

	//------------------------------------------------------------------------------------------------
	void GRAY_WearWeights()
	{
		float stride = (SPANS - 2 * KNOTS[14]) / (FINAL - 28);
		for (int p = 0; p < FINAL; p++)
		{
			float x;
			if (p <= 14)
				x = KNOTS[p];
			else if (p >= FINAL - 14)
				x = SPANS - KNOTS[FINAL - p];
			else
				x = KNOTS[14] + (p - 14) * stride;
			int index = x;
			float a = x - index;
			float b = 1 - a;
			Index[p] = index;
			A[p] = b * b * b / 6;
			B[p] = (4 + a * a * (3 * a - 6)) / 6;
			C[p] = (4 + b * b * (3 * b - 6)) / 6;
			D[p] = a * a * a / 6;
		}
	}
}

//! Each cross-section follows one rigid joint. Keep a conservative bind box
//! around the chest since the renderer uses it for culling at every pose.
class GRAY_WearSkin : GRAY_LeadSkin
{
	protected static const ResourceName COLLAR = "{B76DB55BB2844C8A}Assets/Items/Equipment/Radios/CommsWear/Cord_Collar.xob";
	protected static const int FINAL = GRAY_WearWeights.FINAL;
	protected static const int NECK = GRAY_LeadPath.LINKS;
	protected TNodeId m_aJoint[FINAL + 1];
	protected vector m_aRun[FINAL + 1];
	protected vector m_vClock;
	protected vector m_aBase[4];
	protected float m_fInverse;
	protected float m_fGauge = 1;
	protected float m_fPitch;
	protected int m_iEnd;
	protected static const ResourceName PATCH = "{51201586C8E64F5A}Assets/Items/Equipment/Radios/CommsWear/Cord_Patch.xob";
	protected static const int SPANS = GRAY_WearWeights.SPANS;
	protected static ref GRAY_WearWeights s_Weights;
	protected vector m_aSpline[SPANS + 3];

	//------------------------------------------------------------------------------------------------
	protected bool Attach(IEntity model, ResourceName name, int end, vector low, vector high)
	{
		if (!super.Bind(model))
			return false;
		Resource res = Resource.Load(name);
		if (!res || !res.IsValid())
			return false;
		m_Visual.SetObject(res.GetResource().ToMeshObject(), "");
		Animation anim = m_Visual.GetAnimation();
		if (!anim)
			return false;
		m_iEnd = end;
		if (end == FINAL && !s_Weights)
			s_Weights = new GRAY_WearWeights();
		for (int i = 0; i <= end; i++)
		{
			m_aJoint[i] = anim.GetBoneIndex("i_run_" + i.ToString());
			if (m_aJoint[i] == -1)
				return false;
		}
		vector last[4], bounds[4];
		if (!anim.GetBoneMatrix(m_aJoint[end], last) || !(last[3][2] > 0.01))
			return false;
		m_fPitch = last[3][2] / end;
		m_fInverse = last[3][2] / vector.Distance(low, high);
		GRAY_LeadOutlet.Face(low, high - low, m_aBase);
		for (int k = 0; k < 3; k++)
			bounds[k] = m_aBase[k] / m_fInverse;
		bounds[3] = low;
		m_Visual.SetLocalTransform(bounds);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Assign one skeleton per visual. Both resolutions follow the
	//! same particles and have the same 2.1 mm jacket.
	bool BindCollar(IEntity model, bool close)
	{
		ResourceName rig = COLLAR;
		int rings = NECK;
		if (close)
		{
			rig = PATCH;
			rings = FINAL;
			m_fGauge = 0.875;
		}
		return Attach(model, rig, rings, "-0.22 0.11 -0.13", "0.14 0.53 0.31");
	}

	//------------------------------------------------------------------------------------------------
	override protected void Prepare(GRAY_LeadPath path)
	{
		// A clamped cubic interpolates the actual boot tips. Its tangent
		// follows the adjacent free particles, including on short patches.
		m_aSpline[0] = path.Start;
		m_aSpline[1] = path.Start;
		m_aSpline[SPANS + 1] = path.End;
		m_aSpline[SPANS + 2] = path.End;
		for (int k = 0; k <= GRAY_LeadPath.LINKS; k++)
			m_aSpline[k + 2] = path.Nodes[k];

		Resample(path.End);
	}

	//------------------------------------------------------------------------------------------------
	protected void Resample(vector end)
	{
		GRAY_WearWeights weights = s_Weights;
		for (int p = 0; p < FINAL; p++)
		{
			int index = weights.Index[p];
			m_aRun[p] = m_aSpline[index] * weights.A[p] + m_aSpline[index + 1] * weights.B[p]
				+ m_aSpline[index + 2] * weights.C[p] + m_aSpline[index + 3] * weights.D[p];
		}
		m_aRun[FINAL] = end;
		// The solver already constrains the control points. Reprojecting
		// individual rings onto short contact patches introduces sharp folds.
	}

	//------------------------------------------------------------------------------------------------
	bool Detailed()
	{
		return m_iEnd == FINAL;
	}

	//------------------------------------------------------------------------------------------------
	override void Draw(GRAY_LeadPath path)
	{
		if (m_iEnd == FINAL)
			Prepare(path);
		else
			Distant(path);
		Flex(path, 0.82);
		PoseRings();
	}

	//------------------------------------------------------------------------------------------------
	protected void Distant(GRAY_LeadPath path)
	{
		// Keep the ends fine enough to follow the bend on the collar's
		// twelve joints. The middle can span more than one free link.
		for (int i = 0; i <= NECK; i++)
		{
			float t = i * (1.0 / NECK);
			float x = t * (0.30 + 0.70 * t * (3 - 2 * t)) * NECK;
			int k = Math.Min(NECK - 1, Math.Floor(x));
			m_aRun[i] = vector.Lerp(path.Nodes[k], path.Nodes[k + 1], x - k);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Flex(GRAY_LeadPath path, float scale)
	{
		m_vClock = path.SocketKey;
		float length = path.FlexLength() * scale;
		GRAY_LeadFlex.End(m_aRun, m_iEnd, false, path.PlugAxis, length);
		GRAY_LeadFlex.End(m_aRun, m_iEnd, true, path.EndAxis, length);
	}

	//------------------------------------------------------------------------------------------------
	protected void PoseRings(int through = FINAL)
	{
		Animation anim = m_Visual.GetAnimation();
		vector right = "1 0 0";
		if (m_vClock != vector.Zero)
			right = m_vClock.InvMultiply3(m_aBase).Normalized();
		vector point = (m_aRun[0] - m_aBase[3]).InvMultiply3(m_aBase) * m_fInverse;
		vector previous = point;
		vector next = point;
		float gauge = m_fInverse * m_fGauge;
		vector delta[4], up;
		for (int i = 0; i <= m_iEnd && i <= through; i++)
		{
			if (i < m_iEnd)
				next = (m_aRun[i + 1] - m_aBase[3]).InvMultiply3(m_aBase) * m_fInverse;
			vector tangent = next - previous;
			if (tangent.LengthSq() < 0.000000001)
				tangent = vector.Up;
			else
				tangent.Normalize();
			Frame(tangent, right, up);
			delta[0] = right * gauge;
			delta[1] = up * gauge;
			delta[2] = tangent * m_fInverse;
			delta[3] = point - Vector(0, 0, m_fPitch * i);
			anim.SetBoneMatrix(m_Visual, m_aJoint[i], delta);
			previous = point;
			point = next;
		}
		m_Visual.Update();
	}
}

//! Use every joint for the physics span, including the jacket beside each connector.
class GRAY_WearTube : GRAY_WearSkin
{
	bool Seated;
	protected bool m_bPosed;
	protected bool m_bSettling;
	protected vector m_vLastPlug;
	protected vector m_vLastEnd;

	//------------------------------------------------------------------------------------------------
	override bool InView(IEntity frame)
	{
		// The last twelve simulated links contain the smooth curve.
		return !m_bPosed || InSight(frame, m_aSpline, NECK + 2, 2);
	}

	//------------------------------------------------------------------------------------------------
	// Between solver ticks carry the boot and ease the displacement
	// out over the first three links. Leave the far end, contact nodes
	// and velocity history untouched. Draw rebuilds from the next solve.
	void Pin(vector tip)
	{
		if (!m_bPosed)
			return;
		vector shift = tip - m_aRun[0];
		if (shift.LengthSq() < 0.0000000225)
			return;
		for (int i = 0; i < 14; i++)
		{
			float t = i * (1.0 / 14);
			m_aRun[i] = m_aRun[i] + shift * ((1 - t) * (1 - t) * (1 + 2 * t));
		}
		PoseRings(14);
	}

	//------------------------------------------------------------------------------------------------
	// Carry the endpoint displacement on both sides of the interpolation.
	// Only the free bend trails the solved pose. The tip always follows the plug.
	void Follow(GRAY_LeadPath path, vector tip, float dt, bool solved)
	{
		if (!m_bPosed || dt <= 0 || vector.DistanceSq(m_aRun[0], tip) > 0.01)
		{
			Draw(path);
			return;
		}
		if (!solved && !m_bSettling)
		{
			Pin(tip);
			return;
		}
		vector carry = tip - m_aRun[0];
		vector gap = tip - path.Start;
		float keep = 1 / (1 + 24.0 * dt);
		float peak;
		m_aSpline[0] = tip;
		m_aSpline[1] = tip;
		m_aSpline[2] = tip;
		for (int i = 1; i < NECK; i++)
		{
			float w = 1.0 - i * (1.0 / NECK);
			w *= w * (3 - 2 * w);
			vector target = path.Nodes[i] + gap * w;
			vector offset = (m_aSpline[i + 2] + carry * w - target) * keep;
			float sq = offset.LengthSq();
			peak = Math.Max(peak, sq);
			// Ease out large contact changes too. Clamping the gap to the
			// new target would put the entire excess into one frame.
			m_aSpline[i + 2] = target + offset;
		}
		m_bSettling = peak > 0.00000009;
		m_aSpline[SPANS] = path.End;
		m_aSpline[SPANS + 1] = path.End;
		m_aSpline[SPANS + 2] = path.End;
		Resample(path.End);
		Flex(path, 1);
		PoseRings();
	}

	//------------------------------------------------------------------------------------------------
	bool Rendered()
	{
		return m_Visual && m_Visual.IsRendered();
	}

	//------------------------------------------------------------------------------------------------
	// Compare against the last mesh, so a succession of small movements
	// still accumulates. The spline already contains every control point.
	protected bool Shifted(GRAY_LeadPath path)
	{
		if (vector.DistanceSq(m_vLastPlug, path.PlugAxis) > 0.0001 || vector.DistanceSq(m_vLastEnd, path.EndAxis) > 0.0001 || vector.DistanceSq(m_vClock, path.SocketKey) > 0.0001)
			return true;
		for (int i = 0; i <= GRAY_LeadPath.LINKS; i++)
		{
			if (vector.DistanceSq(path.Nodes[i], m_aSpline[i + 2]) > 0.00000016)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool Bind(IEntity model)
	{
		IEntity run = GetGame().SpawnEntity(GenericEntity, model.GetWorld());
		if (!run)
			return false;
		model.AddChild(run, -1, EAddChildFlags.AUTO_TRANSFORM);
		if (Seated)
		{
			run.SetFlags(EntityFlags.SET_RENDERED);
			m_fGauge = 1.5;
			return Attach(run, PATCH, FINAL, "-0.84 -0.65 -0.84", "0.84 0.79 0.84");
		}
		return Attach(run, PATCH, FINAL, "-0.51 -0.39 -0.14", "0.42 0.54 0.74");
	}

	//------------------------------------------------------------------------------------------------
	override void Release()
	{
		if (m_Visual)
			delete m_Visual;
	}

	//------------------------------------------------------------------------------------------------
	override void Draw(GRAY_LeadPath path)
	{
		if (Seated && m_bPosed && !Shifted(path))
			return;
		Prepare(path);
		Flex(path, 1);
		PoseRings();
		m_vLastPlug = path.PlugAxis;
		m_vLastEnd = path.EndAxis;
		m_bPosed = true;
		m_bSettling = false;
	}
}

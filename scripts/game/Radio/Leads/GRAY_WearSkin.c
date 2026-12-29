//! Each cross-section follows one rigid joint. Keep a conservative bind box
//! around the chest since the renderer uses it for culling at every pose.
class GRAY_WearSkin : GRAY_LeadSkin
{
	protected static const ResourceName COLLAR = "{B76DB55BB2844C8A}Assets/Items/Equipment/Radios/CommsWear/Cord_Collar.xob";
	protected static const int FINAL = 44;
	protected static const int NECK = 12;
	protected TNodeId m_aJoint[FINAL + 1];
	protected vector m_aRun[FINAL + 1];
	protected vector m_aBase[4];
	protected float m_fInverse;
	protected float m_fGauge = 1;
	protected float m_fPitch;
	protected int m_iEnd;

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
		for (int i = 0; i <= end; i++)
		{
			m_aJoint[i] = anim.GetBoneIndex("i_run_" + i.ToString());
			if (m_aJoint[i] == -1)
				return false;
		}
		vector last[4], bounds[4];
		if (!anim.GetBoneMatrix(m_aJoint[end], last) || last[3][2] <= 0.01)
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
	override bool Bind(IEntity model)
	{
		return Attach(model, COLLAR, NECK, "-0.22 0.11 -0.13", "0.14 0.53 0.31");
	}

	//------------------------------------------------------------------------------------------------
	void Drape(vector start, vector handle1, vector handle2, vector end)
	{
		for (int i = 0; i <= NECK; i++)
		{
			float t = i * (1.0 / NECK);
			float u = 1 - t;
			m_aRun[i] = start * (u * u * u) + handle1 * (3 * u * u * t) + handle2 * (3 * u * t * t) + end * (t * t * t);
		}
		PoseRings();
	}

	//------------------------------------------------------------------------------------------------
	protected void PoseRings()
	{
		Animation anim = m_Visual.GetAnimation();
		vector right = "1 0 0";
		vector point = (m_aRun[0] - m_aBase[3]).InvMultiply3(m_aBase) * m_fInverse;
		vector previous = point;
		vector next = point;
		float gauge = m_fInverse * m_fGauge;
		vector delta[4], up;
		for (int i = 0; i <= m_iEnd; i++)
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

//! Ease around the side of the set and keep the free span tangent at each boot.
class GRAY_WearTube : GRAY_WearSkin
{
	bool Seated;
	protected bool m_bPosed;
	protected static const ResourceName PATCH = "{51201586C8E64F5A}Assets/Items/Equipment/Radios/CommsWear/Cord_Patch.xob";
	protected vector m_vStart;
	protected vector m_vHandle;
	protected vector m_vReturn;
	protected bool m_bGuide;
	protected bool m_bReturn;
	protected vector m_vSwitch;
	protected vector m_vRise;
	protected vector m_vLoop;
	protected static const int TURN = 11;
	protected static const int GUIDE = 12;
	protected static const int SPANS = GRAY_LeadPath.LINKS + 4;
	protected vector m_aSpline[SPANS + 3];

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
		if (vector.DistanceSq(path.End, m_aSpline[SPANS]) > 0.00000016 || vector.DistanceSq(path.Start, m_aSpline[0]) > 0.00000016)
			return true;
		for (int i = 0; i <= GRAY_LeadPath.LINKS; i++)
		{
			if (vector.DistanceSq(path.Nodes[i], m_aSpline[i + 3]) > 0.00000016)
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
		PoseRings();
		m_bPosed = true;
	}

	//------------------------------------------------------------------------------------------------
	void Guide(vector side, bool sideJack, inout vector start, inout vector exit)
	{
		m_bGuide = side.LengthSq() > 0.1;
		if (!m_bGuide)
			return;
		m_vStart = start;
		if (sideJack)
		{
			m_vHandle = start + exit * 1.55;
			m_vReturn = start + side * 0.019 + exit * 1.9;
			start += side * 0.054 + exit * 1.82;
		}
		else
		{
			m_vHandle = start + exit * 1.85;
			m_vReturn = start + side * 0.067 + exit * 1.3;
			start += side * 0.078 - exit * 1.9;
		}
		exit = (start - m_vReturn).Normalized() * 0.026;
	}

	//------------------------------------------------------------------------------------------------
	//! A top-entry switch needs room to turn before the free length hangs down.
	//! Keep this first bend in front of the second lead and clear of the selector.
	void SwitchTurn(inout vector point, inout vector exit)
	{
		m_bReturn = exit[1] > 0.012;
		if (!m_bReturn)
			return;
		m_vSwitch = point;
		m_vRise = point + exit * 1.8;
		m_vLoop = point + "-0.028 0.055 0.049";
		point += "-0.045 0.01 0.059";
		exit = (point - m_vLoop).Normalized() * 0.023;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Prepare(GRAY_LeadPath path)
	{
		int first;
		if (m_bGuide)
			first = GUIDE;
		for (int i = 0; i < first; i++)
		{
			float t = i * (1.0 / GUIDE);
			t -= 0.48 * t * (1 - t) * (1 - t);
			float u = 1 - t;
			m_aRun[i] = m_vStart * (u * u * u) + m_vHandle * (3 * u * u * t) + m_vReturn * (3 * u * t * t) + path.Start * (t * t * t);
		}

		int last = FINAL;
		if (m_bReturn)
		{
			last -= TURN;
			for (int n = 0; n < TURN; n++)
			{
				float v = n * (1.0 / TURN);
				float w = 1 - v;
				m_aRun[FINAL - n] = m_vSwitch * (w * w * w) + m_vRise * (3 * w * w * v) + m_vLoop * (3 * w * v * v) + path.End * (v * v * v);
			}
		}
		// Clamp the free cubic B-spline at the two strain reliefs.
		for (int j = 0; j < 3; j++)
		{
			m_aSpline[j] = path.Start;
			m_aSpline[SPANS + j] = path.End;
		}
		for (int k = 0; k <= GRAY_LeadPath.LINKS; k++)
			m_aSpline[k + 3] = path.Nodes[k];

		float stride = SPANS * 1.0 / (last - first);
		for (int p = first; p < last; p++)
		{
			float x = (p - first) * stride;
			int index = x;
			float a = x - index;
			float b = 1 - a;
			vector left = m_aSpline[index] * (b * b * b) + m_aSpline[index + 1] * (4 + a * a * (3 * a - 6));
			vector right = m_aSpline[index + 3] * (a * a * a) + m_aSpline[index + 2] * (4 + b * b * (3 * b - 6));
			m_aRun[p] = (left + right) * (1.0 / 6);
		}
		m_aRun[last] = path.End;
		// The solver already constrains the control points. Reprojecting
		// individual rings onto short contact patches introduces sharp folds.
	}
}

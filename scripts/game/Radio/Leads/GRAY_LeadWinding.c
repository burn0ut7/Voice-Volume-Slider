//! Non-coiled leads render a taut section and the turns around a post
//! separately from the free moving chain. The handset uses one continuous coil.
class GRAY_LeadWinding : GRAY_LeadTube
{
	//------------------------------------------------------------------------------------------------
	override protected void Prepare(GRAY_LeadPath path)
	{
		// Wind supplies the centerline directly.
	}

	//------------------------------------------------------------------------------------------------
	bool Attach(IEntity root, float radius)
	{
		IEntity visual = GetGame().SpawnEntity(GenericEntity, root.GetWorld());
		Radius = radius;
		if (!visual || !Bind(visual))
		{
			if (visual)
				delete visual;
			return false;
		}
		root.AddChild(visual, -1, EAddChildFlags.AUTO_TRANSFORM);
		vector identity[4];
		Math3D.MatrixIdentity4(identity);
		visual.SetLocalTransform(identity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Release()
	{
		if (m_Visual)
			delete m_Visual;
	}

	//------------------------------------------------------------------------------------------------
	void Wind(GRAY_LeadTurn turn, vector root[4], vector normal, float first, float last, GRAY_LeadCover cover)
	{
		int from;
		if (first == 0 && turn.Before > 0.001)
		{
			m_aPoints[0] = vector.Zero;
			from = EXTRA + 1;
		}
		for (int i = from; i <= LAST; i++)
		{
			float t = first + (last - first) * ((i - from) * 1.0 / (LAST - from));
			m_aPoints[i] = (turn.OnPost(t) - root[3]).InvMultiply3(root);
			if (cover)
				m_aPoints[i] = cover.Project(m_aPoints[i]);
		}
		// A recessed feed can lie slightly inside the shaft's clearance radius.
		if (first == 0)
			m_aPoints[0] = vector.Zero;
		if (from)
		{
			// The winding is taut. Only shape the approach before contact.
			vector tangent = m_aPoints[from];
			float distance = tangent.Length();
			float reach = Math.Min(0.045, distance * 0.9);
			for (int k = 1; k < from; k++)
			{
				float u = k * (1.0 / (from - 1));
				vector p = tangent * (u * u * reach / Math.Max(distance, 0.0001));
				m_aPoints[k] = GRAY_LeadFlex.CurvePoint(p, vector.Zero, normal, reach);
				if (cover)
					m_aPoints[k] = cover.Project(m_aPoints[k]);
			}
		}
		Draw(null);
	}
}

//! Created only after a real catch. The full analytic length still applies
//! when tightly coincident windings exceed the visual tessellation budget.
class GRAY_LeadWrap
{
	protected ref array<ref GRAY_LeadWinding> m_Parts = {};
	protected ref GRAY_LeadTurn m_Turn = new GRAY_LeadTurn();
	protected vector m_vEnd;
	protected vector m_vStart;
	protected vector m_vNormal;
	protected vector m_vState;
	protected vector m_aFrame[4];
	vector Pivot;
	float Prefix;
	float Length;

	//------------------------------------------------------------------------------------------------
	int Intervals()
	{
		return Math.ClampInt(Math.Ceil(m_Turn.Angle * 4), 1, 172);
	}

	//------------------------------------------------------------------------------------------------
	vector TurnPoint(float t)
	{
		return (m_Turn.OnPost(t) - m_aFrame[3]).InvMultiply3(m_aFrame);
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		foreach (GRAY_LeadWinding part : m_Parts)
			part.Release();
		m_Parts.Clear();
	}

	//------------------------------------------------------------------------------------------------
	bool Update(IEntity root, vector state, vector end, vector normal, float radius, bool coiled, GRAY_LeadCover cover)
	{
		vector frame[4];
		root.GetWorldTransform(frame);
		vector worldEnd = end.Multiply4(frame);
		// The coil is already skinned each time it moves. Keep the
		// analytic tangent within the same submillimetre tolerance.
		float tolerance = 0.000016;
		if (coiled)
			tolerance = 0.00000009;
		if (Prefix > 0 && state == m_vState && vector.DistanceSq(normal, m_vNormal) < 0.0004
			&& vector.DistanceSq(m_vStart, frame[3]) < 0.000004 && vector.DistanceSq(m_vEnd, worldEnd) < tolerance)
			return true;
		m_Turn.Read(state, frame[3], worldEnd);
		if (m_Turn.Angle <= 0)
		{
			Release();
			return false;
		}

		m_vState = state;
		m_vNormal = normal;
		m_vStart = frame[3];
		m_vEnd = worldEnd;
		Pivot = (m_Turn.OnPost(1) - frame[3]).InvMultiply3(frame);
		Length = m_Turn.Length;
		Prefix = Length - vector.Distance(Pivot, end);
		if (cover)
			Pivot = cover.Project(Pivot);

		Math3D.MatrixCopy(frame, m_aFrame);
		if (coiled)
			return true;
		int count = Math.ClampInt(Math.Ceil(m_Turn.Angle / (1.25 * Math.PI2)), 1, 8);
		while (m_Parts.Count() > count)
		{
			m_Parts[m_Parts.Count() - 1].Release();
			m_Parts.Remove(m_Parts.Count() - 1);
		}
		while (m_Parts.Count() < count)
		{
			GRAY_LeadWinding section = new GRAY_LeadWinding();
			if (!section.Attach(root, radius))
			{
				Release();
				return false;
			}
			m_Parts.Insert(section);
		}
		for (int i = 0; i < count; i++)
			m_Parts[i].Wind(m_Turn, frame, normal, i * 1.0 / count, (i + 1.0) / count, cover);
		return true;
	}
}

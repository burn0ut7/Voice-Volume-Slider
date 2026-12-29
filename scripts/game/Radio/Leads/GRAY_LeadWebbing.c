//! The clothes offset gives armor thickness, but a belt may also carry a
//! rigid ammunition bag. Measure the attached loadout pieces on fitting and
//! on kit changes only. The result stays in the same Spine5 frame as the run.
class GRAY_LeadWebbing
{
	protected vector m_vLow;
	protected vector m_vHigh;
	float Base = -0.037;
	float Front;
	protected bool m_bSecond;

	//------------------------------------------------------------------------------------------------
	static float Rise(float padding)
	{
		return Math.Clamp(padding - 0.019, 0, 0.025);
	}

	//------------------------------------------------------------------------------------------------
	//! Skinned chest rigs have one continuous mesh and supply an inflated
	//! clothes offset. Ease the lead out over their curved magazine flaps.
	static float Forward(vector p, float front)
	{
		if (!front || p[2] < 0.086 || p[1] >= 0.194 || p[1] < -0.093)
			return p[2];
		float drop = Math.Clamp((0.194 - p[1]) * 17, 0, 1);
		float depth = front - 1.65 * p[0] * p[0];
		return Math.Max(p[2], 0.185 + (depth - 0.185) * drop);
	}

	//------------------------------------------------------------------------------------------------
	void Fit(IEntity body, IEntity mount, float padding, bool second = false)
	{
		m_bSecond = second;
		if (Rise(padding) > 0.008)
			Front = 0.247 + padding;
		vector world[4], part[4], local[4];
		mount.GetWorldTransform(world);
		for (IEntity piece = body.GetChildren(); piece; piece = piece.GetSibling())
		{
			if (!piece.GetVObject() || !(piece.GetFlags() & EntityFlags.VISIBLE))
				continue;
			if (!piece.FindComponent(BaseLoadoutClothComponent))
				continue;
			piece.GetWorldTransform(part);
			Math3D.MatrixInvMultiply4(world, part, local);
			// Reject distant pieces here and full-body bounds below.
			vector origin = local[3];
			if (origin[1] < -0.36 || origin[1] > 0.13 || origin[2] < 0.04)
				continue;
			vector low, high;
			piece.GetBounds(low, high);
			vector half = (high - low) * 0.5;
			vector center = origin + ((high + low) * 0.5).Multiply3(local);
			vector radius;
			for (int axis = 0; axis < 3; axis++)
			{
				radius[axis] = Math.AbsFloat(local[0][axis]) * half[0]
					+ Math.AbsFloat(local[1][axis]) * half[1] + Math.AbsFloat(local[2][axis]) * half[2];
			}
			low = center - radius;
			high = center + radius;
			if (second)
			{
				if (low[0] > 0.235 || high[0] < 0.11)
					continue;
			}
			else if (high[0] < -0.235 || low[0] > -0.11)
				continue;
			if (high[2] < 0.139 || low[1] > 0.04 || high[1] > 0.17)
				continue;
			if (high[1] + 0.005 <= Base)
				continue;
			Base = Math.Min(0.105, high[1] + 0.005);
			m_vLow = low - "0.005 0 0.005";
			m_vHigh = high + "0.005 0 0.005";
		}
	}

	//------------------------------------------------------------------------------------------------
	vector Mount(float scale, float padding)
	{
		// Follow the taper of the shoulder strap as the pocket moves up.
		float rise = Base + 0.037;
		float side = -0.198 - 0.012 * (scale - 1) + rise * 0.21;
		if (m_bSecond)
			side = -side;
		return Vector(side, Base, 0.175 + padding + 0.027 * (scale - 1) - rise * 0.22);
	}

	//------------------------------------------------------------------------------------------------
	vector Project(vector p)
	{
		if (Front > 0)
			p[2] = Forward(p, Front);
		if (p[1] >= Base || p[0] < m_vLow[0] || p[0] > m_vHigh[0] || p[2] < m_vLow[2] || p[2] > m_vHigh[2])
			return p;
		// Allow the lead to slide down the front face over the lip.
		if (Base - p[1] < m_vHigh[2] - p[2])
			p[1] = Base;
		else
			p[2] = m_vHigh[2];
		return p;
	}
}

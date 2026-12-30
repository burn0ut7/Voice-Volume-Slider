//! One vertex per physical, powered set. EUD sessions, monitored dials,
//! speaker returns and players never become extra RF sites.
class GRAY_MeshNode
{
	GRAY_MeshNetwork Network;
	GRAY_MPU5Component Radio;
	IEntity Anchor;
	string Key;
	int Net;
	vector Point;
	float Height;
	float Wave;
	float Budget;
	float Gain;
	int Cover;
	bool Active;
	bool Dirty;
	int Section;
	int Reachable;
	ref map<GRAY_MeshNode, ref GRAY_MeshEdge> Neighbors = new map<GRAY_MeshNode, ref GRAY_MeshEdge>();

	// Scratch labels for one source's least-airtime tree. Only sets
	// originating nontrivial routes retain an answer across calls.
	ref GRAY_MeshTable Routes;
	int Slot;
	float Cost, Margin;
	int Hops;
	int QueueIndex;

	protected vector m_vSurvey;
	protected float m_fSurveyAt;
	protected float m_fHousing;
	protected int m_iFit;
	protected float m_fGain;

	//------------------------------------------------------------------------------------------------
	void GRAY_MeshNode(GRAY_MeshNetwork service, GRAY_MPU5Component device)
	{
		Network = service;
		Radio = device;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity Housing(IEntity item)
	{
		IEntity root = item;
		while (root && !ChimeraCharacter.Cast(root) && root.GetParent())
			root = root.GetParent();
		return root;
	}

	//------------------------------------------------------------------------------------------------
	bool Compatible(GRAY_MeshNode other)
	{
		return Active && other.Active && Net == other.Net && Key == other.Key;
	}

	//------------------------------------------------------------------------------------------------
	void Disconnect()
	{
		foreach (GRAY_MeshNode other, GRAY_MeshEdge link : Neighbors)
		{
			if (other)
				other.Neighbors.Remove(this);
		}
		Neighbors.Clear();
		Routes = null;
		Active = false;
		Section = 0;
		Reachable = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Use the physical radio's configured aggregate output and installed
	// gain. The three chains do not each get the entire power budget.
	protected void Configure(int fit, int model)
	{
		m_iFit = fit;
		float mhz = Radio.CentreMHz();
		Wave = GRAY_RadioPath.LIGHT / mhz;
		int aerial = GRAY_RadioKit.Aerial(fit, model, false);
		m_fGain = -GRAY_Antenna.Loss(aerial, mhz);
		Budget = GRAY_RadioHardware.PowerDbm(GRAY_RadioKit.Power(fit, model)) - GRAY_MeshPath.Sensitivity(Radio.WidthMHz());
	}

	//------------------------------------------------------------------------------------------------
	// Recheck enclosure and immersion at the endpoint, once for all its
	// neighbors. A carried set follows its bearer rather than a stowed mesh.
	bool Sample(float now, GRAY_MeshWindow stats)
	{
		IEntity item;
		if (Radio && Radio.OnNetwork())
			item = Radio.GetOwner();
		if (!item || item.IsDeleted())
			return false;
		IEntity body = Housing(item);
		if (!body || body.IsDeleted() || (ChimeraCharacter.Cast(body) && GRAY_SpectatorVoice.Active(body)))
			return false;
		BaseWorld world = body.GetWorld();
		vector origin = body.GetOrigin();
		float lift = GRAY_FieldLink.Height(body);
		vector point = origin + Vector(0, lift, 0);
		if (body != item && ChimeraCharacter.Cast(body))
			Radio.CheckIssue();
		int net = Radio.Network();
		string key = Radio.MeshKey();
		// A server-side native key write need not notify the local
		// invoker. Remove old adjacencies before publishing the new key.
		if (Active && (net != Net || key != Key || body != Anchor))
			Network.Invalidate(this);
		int model;
		int fit = Radio.GRAY_Fit(Radio.Dial(), model);
		bool changed = !Active || Anchor != body || net != Net || Key != key || m_iFit != fit;
		if (changed)
		{
			Key = key;
			Net = net;
			Anchor = body;
			Configure(fit, model);
		}
		bool moved = changed || vector.DistanceSq(point, Point) >= 1 || Math.AbsFloat(point[1] - Point[1]) >= 0.2;
		if (moved)
		{
			int water;
			float surface = GRAY_RadioPath.Surface(world, point[0], point[2], water);
			if (water && point[1] < surface - GRAY_RadioPath.SWELL)
				return false;
			Height = Math.Max(0.1, point[1] - surface);
			Point = point;
		}
		if (changed || now >= m_fSurveyAt || vector.DistanceSq(point, m_vSurvey) >= 16)
		{
			m_vSurvey = point;
			m_fSurveyAt = now + 1000;
			GRAY_RadioCover probe = new GRAY_RadioCover();
			probe.Probe(body, point, true, Radio.CentreMHz());
			Cover = probe.State;
			float loss = GRAY_FieldCover.Loss(Cover, world, point, Radio.CentreMHz());
			if (Math.AbsFloat(loss - m_fHousing) >= 0.1)
			{
				m_fHousing = loss;
				changed = true;
			}
			if (stats)
				stats.Housings++;
		}
		Gain = m_fGain - m_fHousing;
		Dirty = Dirty || moved || changed;
		Active = true;
		return true;
	}
}

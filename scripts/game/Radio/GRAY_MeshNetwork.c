//! A single service per mission. Registration and hard disconnects are
//! event driven. A quiet, settled collection of sets has no repeating tick.
modded class SCR_BaseGameMode
{
	protected ref GRAY_MeshNetwork m_GRAYMesh;

	//------------------------------------------------------------------------------------------------
	GRAY_MeshNetwork GRAY_Mesh(bool create = false)
	{
		if (create && !m_GRAYMesh && Replication.IsServer())
			m_GRAYMesh = new GRAY_MeshNetwork(this);
		return m_GRAYMesh;
	}
}

class GRAY_MeshEdge
{
	float Margin;
	float Cost;
}

class GRAY_MeshTable
{
	int Version;
	ref array<int> Hops = {};
	ref array<float> Margin = {};
}

class GRAY_MeshNetwork
{
	// Reuse the receiver's motion interval. Bound the work of a cold
	// inventory or a simultaneous deployment independently of population.
	static const int INTERVAL = GRAY_FieldLink.REFRESH_MS;
	static const int MAX_READS = 1024;
	static const int MAX_PAIRS = 192;
	// A housing probe may include a roof and eight wall traces.
	// Keep a new platoon's enclosure checks off a single server frame.
	static const int MAX_SITES = 16;
	SCR_BaseGameMode Mode;
	int Version;
	int Edges;
	protected ref array<ref GRAY_MeshNode> m_Nodes = {};
	protected ref array<GRAY_MeshNode> m_Survey = {};
	protected ref array<GRAY_MeshNode> m_Queue = {};
	protected int m_iRow;
	protected int m_iSample, m_iLive;
	protected bool m_bSurvey;
	protected int m_iColumn;
	protected int m_iFrame = -1;
	protected float m_fNext = -1;
	protected bool m_bQueued;
	protected bool m_bDiscovery;
	protected bool m_bSections;
	protected ref array<GRAY_MeshNode> m_Unsettled = {};
	protected int m_iEpoch;

	//------------------------------------------------------------------------------------------------
	void GRAY_MeshNetwork(SCR_BaseGameMode mode)
	{
		Mode = mode;
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_MeshNetwork Get(bool create = false)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (mode && Replication.IsServer())
			return mode.GRAY_Mesh(create);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MeshNode Register(GRAY_MPU5Component radio)
	{
		GRAY_MeshNode node = new GRAY_MeshNode(this, radio);
		node.Slot = m_Nodes.Insert(node);
		Rejoin(node);
		return node;
	}

	//------------------------------------------------------------------------------------------------
	// Discover neighbors as a batch when equipment comes online. This
	// pays cold acquisition during issue instead of on the first PTT.
	// A change during a survey requests one follow-up, never a poll.
	void Rejoin(GRAY_MeshNode node)
	{
		Invalidate(node);
		if (m_bDiscovery || !Mode || !node.Radio || !node.Radio.OnNetwork())
			return;
		m_bDiscovery = true;
		if (!Pending())
			GetGame().GetCallqueue().CallLater(Discover, 1, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Discover()
	{
		if (!m_bDiscovery || Pending() || !Mode || GetGame().GetGameMode() != Mode || !Replication.IsServer())
			return;
		Refresh(GetGame().GetWorld().GetWorldTime());
	}

	//------------------------------------------------------------------------------------------------
	void Invalidate(GRAY_MeshNode node)
	{
		Edges -= node.Neighbors.Count();
		node.Disconnect();
		m_bSections = true;
		m_iEpoch++;
		m_fNext = -1;
		Version++;
	}

	//------------------------------------------------------------------------------------------------
	void Remove(GRAY_MeshNode node)
	{
		Invalidate(node);
		node.Network = null;
		int index = node.Slot;
		m_Nodes.Remove(index);
		if (index < m_Nodes.Count())
			m_Nodes[index].Slot = index;
	}

	//------------------------------------------------------------------------------------------------
	int Count()
	{
		return m_Nodes.Count();
	}

	//------------------------------------------------------------------------------------------------
	bool Pending()
	{
		return m_iRow < m_Survey.Count();
	}

	//------------------------------------------------------------------------------------------------
	// One entry is shared by both directions. Neither high power alone
	// nor a strong downlink establishes the return path.
	protected void Connect(GRAY_MeshNode a, GRAY_MeshNode b, float margin)
	{
		GRAY_MeshEdge edge = a.Neighbors.Get(b);
		if (margin < 0)
		{
			if (!edge)
				return;
			a.Neighbors.Remove(b);
			b.Neighbors.Remove(a);
			Edges--;
			m_bSections = true;
		}
		else
		{
			if (!edge)
			{
				edge = new GRAY_MeshEdge();
				a.Neighbors.Set(b, edge);
				b.Neighbors.Set(a, edge);
				Edges++;
				m_bSections = true;
			}
			else if (edge.Margin == margin)
				return;
			edge.Margin = margin;
			edge.Cost = GRAY_MeshPath.Airtime(margin);
		}
		m_iEpoch++;
	}

	//------------------------------------------------------------------------------------------------
	// Keep a weak snapshot while a deployment is being measured.
	// Removal can swap live slot numbers without shifting this cursor.
	protected void Start(float now, GRAY_MeshWindow stats)
	{
		m_bDiscovery = false;
		m_fNext = now + INTERVAL;
		m_iRow = 0;
		m_iColumn = 0;
		m_iSample = 0;
		m_iLive = 0;
		m_bSurvey = false;
		m_Survey.Clear();
		foreach (GRAY_MeshNode node : m_Nodes)
			m_Survey.Insert(node);
		if (stats)
			stats.Cycles++;
	}

	//------------------------------------------------------------------------------------------------
	protected void Endpoints(float now, GRAY_MeshWindow stats)
	{
		int stop = Math.Min(m_Survey.Count(), m_iSample + MAX_SITES);
		while (m_iSample < stop)
		{
			GRAY_MeshNode node = m_Survey[m_iSample++];
			if (!node || node.Network != this)
				continue;
			if (!node.Sample(now, stats))
			{
				if (node.Active)
					Invalidate(node);
				continue;
			}
			m_iLive++;
			m_bSurvey = m_bSurvey || node.Dirty;
			if (!node.Section)
				m_bSections = true;
		}
		if (m_iSample == m_Survey.Count() && !m_bSurvey)
			m_iRow = m_Survey.Count();
		if (stats)
			stats.Nodes = Math.Max(stats.Nodes, m_iLive);
	}

	//------------------------------------------------------------------------------------------------
	// Visit one unordered pair per changed endpoint, with the cursor
	// retained across frames. A power or key edge cuts existing paths
	// immediately, even during a large survey.
	protected void Measure(BaseWorld world, GRAY_MeshWindow stats)
	{
		int pairs, reads;
		int count = m_Survey.Count();
		if (m_iSample < count)
		{
			int start;
			if (stats)
				start = System.GetTickCount();
			Endpoints(world.GetWorldTime(), stats);
			if (stats)
				stats.EndpointMs += System.GetTickCount(start);
		}
		while (m_iSample == count && m_iRow < count && pairs < MAX_PAIRS && reads + GRAY_MeshPath.MAX_SEGMENTS - 1 <= MAX_READS)
		{
			GRAY_MeshNode a = m_Survey[m_iRow];
			if (!a || !a.Active || !a.Dirty || m_iColumn >= count)
			{
				m_iRow++;
				m_iColumn = 0;
				continue;
			}
			int index = m_iColumn++;
			GRAY_MeshNode b = m_Survey[index];
			if (!b || !b.Active || a == b || (b.Dirty && index < m_iRow))
				continue;
			pairs++;
			if (!a.Compatible(b))
				continue;
			float margin = GRAY_MeshPath.Reserve(world, a, b, reads, true);
			Connect(a, b, margin);
		}
		if (!Pending())
		{
			foreach (GRAY_MeshNode done : m_Survey)
			{
				if (done && done.Active)
					done.Dirty = false;
			}
			if (m_bDiscovery)
				GetGame().GetCallqueue().CallLater(Discover, 1, false);
		}
		else if (!m_bQueued)
		{
			m_bQueued = true;
			GetGame().GetCallqueue().CallLater(Drain, 1, false);
		}
		if (stats)
		{
			stats.Pairs += pairs;
			stats.Reads += reads;
			stats.Slices++;
			if (Pending())
				stats.Split++;
			stats.Links = Math.Max(stats.Links, Edges);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Drain()
	{
		m_bQueued = false;
		if (!Mode || GetGame().GetGameMode() != Mode || !Replication.IsServer() || !Pending())
			return;
		BaseWorld world = GetGame().GetWorld();
		if (m_iFrame == world.GetFrameNumber())
		{
			m_bQueued = true;
			GetGame().GetCallqueue().CallLater(Drain, 1, false);
			return;
		}
		GRAY_MeshWindow stats = GRAY_MeshWindow.Begin();
		m_iFrame = world.GetFrameNumber();
		Measure(world, stats);
		if (stats)
			stats.End();
	}

	//------------------------------------------------------------------------------------------------
	// Membership is enough for ATAK and floor ownership. Never run a
	// per-recipient route search just to broadcast the position list.
	// Visit every newly connected set once. In a dense section there
	// are soon fewer unvisited sets than direct links on the next node.
	protected void Sections()
	{
		m_bSections = false;
		Version++;
		m_Unsettled.Clear();
		foreach (GRAY_MeshNode item : m_Nodes)
		{
			item.Section = 0;
			if (item.Active)
				item.QueueIndex = m_Unsettled.Insert(item);
		}
		int section;
		while (!m_Unsettled.IsEmpty())
		{
			section++;
			m_Queue.Clear();
			Include(m_Unsettled[m_Unsettled.Count() - 1], section);
			for (int i; i < m_Queue.Count() && !m_Unsettled.IsEmpty(); i++)
			{
				GRAY_MeshNode a = m_Queue[i];
				if (a.Neighbors.Count() < m_Unsettled.Count())
				{
					foreach (GRAY_MeshNode b, GRAY_MeshEdge edge : a.Neighbors)
					{
						if (!b.Section)
							Include(b, section);
					}
					continue;
				}
				for (int j = m_Unsettled.Count() - 1; j >= 0; j--)
				{
					GRAY_MeshNode next = m_Unsettled[j];
					if (a.Neighbors.Contains(next))
						Include(next, section);
				}
			}
			int reach = m_Queue.Count() - 1;
			foreach (GRAY_MeshNode member : m_Queue)
				member.Reachable = reach;
		}
		m_Queue.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void Include(GRAY_MeshNode item, int section)
	{
		item.Section = section;
		int index = item.QueueIndex;
		m_Unsettled.Remove(index);
		if (index < m_Unsettled.Count())
			m_Unsettled[index].QueueIndex = index;
		m_Queue.Insert(item);
	}

	//------------------------------------------------------------------------------------------------
	bool Changed(int previous)
	{
		return m_bSections || previous != Version;
	}

	//------------------------------------------------------------------------------------------------
	void Refresh(float now)
	{
		if (!m_bSections && (Pending() || now < m_fNext))
			return;
		GRAY_MeshWindow stats = GRAY_MeshWindow.Begin();
		if (!Pending() && now >= m_fNext)
		{
			BaseWorld world = GetGame().GetWorld();
			Start(now, stats);
			if (Pending())
			{
				if (m_iFrame != world.GetFrameNumber())
				{
					m_iFrame = world.GetFrameNumber();
					Measure(world, stats);
				}
				else if (!m_bQueued)
				{
					m_bQueued = true;
					GetGame().GetCallqueue().CallLater(Drain, 1, false);
				}
			}
		}
		if (m_bSections)
			Sections();
		if (stats)
		{
			stats.Plans++;
			stats.End();
		}
	}

	//------------------------------------------------------------------------------------------------
	// Each source retains its own solution until a cost or topology
	// changes. Positive hop costs give a lower bound for the unvisited
	// routes. A settled distance can still help other nodes as a relay.
	protected void BuildRoutes(GRAY_MeshNode source)
	{
		if (GRAY_RadioWindow.Active && GRAY_RadioWindow.Active.Mesh)
			GRAY_RadioWindow.Active.Mesh.Trees++;
		if (!source.Routes)
			source.Routes = new GRAY_MeshTable();
		GRAY_MeshTable table = source.Routes;
		table.Version = m_iEpoch;
		table.Hops.Resize(m_Nodes.Count());
		table.Margin.Resize(m_Nodes.Count());
		m_Queue.Clear();
		m_Unsettled.Clear();
		source.Cost = 0;
		foreach (GRAY_MeshNode item : m_Nodes)
		{
			if (item.Section != source.Section || item == source)
				continue;
			GRAY_MeshEdge direct = source.Neighbors.Get(item);
			if (direct)
			{
				item.Cost = direct.Cost;
				item.Margin = direct.Margin;
				item.Hops = 1;
				m_Queue.Insert(item);
				if (direct.Cost <= 2 * GRAY_MeshPath.FASTEST)
					continue;
			}
			else
			{
				item.Cost = float.MAX;
				item.Margin = GRAY_MeshPath.LOST;
				item.Hops = 0;
			}
			m_Unsettled.Insert(item);
		}
		while (!m_Unsettled.IsEmpty() && !m_Queue.IsEmpty())
		{
			int lowest;
			float cost = m_Queue[0].Cost;
			int count = m_Queue.Count();
			for (int i = 1; i < count; i++)
			{
				if (m_Queue[i].Cost < cost)
				{
					lowest = i;
					cost = m_Queue[i].Cost;
				}
			}
			GRAY_MeshNode current = m_Queue[lowest];
			m_Queue.Remove(lowest);
			// In a sparse field, iterate the few actual links. In a dense
			// field there are fewer destinations that can still improve.
			if (current.Neighbors.Count() < m_Unsettled.Count())
			{
				foreach (GRAY_MeshNode peer, GRAY_MeshEdge link : current.Neighbors)
				{
					if (cost + link.Cost < peer.Cost)
						Improve(current, peer, link);
				}
				continue;
			}
			float bound = cost + GRAY_MeshPath.FASTEST;
			for (int j = m_Unsettled.Count() - 1; j >= 0; j--)
			{
				GRAY_MeshNode next = m_Unsettled[j];
				if (next.Cost > bound)
				{
					GRAY_MeshEdge edge = current.Neighbors.Get(next);
					if (!edge)
						continue;
					if (cost + edge.Cost >= next.Cost)
						continue;
					Improve(current, next, edge);
				}
				if (next.Cost <= bound)
					m_Unsettled.Remove(j);
			}
		}
		foreach (GRAY_MeshNode member : m_Nodes)
		{
			if (member.Section != source.Section || member == source)
				continue;
			table.Hops[member.Slot] = member.Hops;
			table.Margin[member.Slot] = member.Margin;
		}
		m_Queue.Clear();
		m_Unsettled.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void Improve(GRAY_MeshNode current, GRAY_MeshNode next, GRAY_MeshEdge edge)
	{
		if (!next.Hops)
			m_Queue.Insert(next);
		next.Cost = current.Cost + edge.Cost;
		next.Margin = Math.Min(current.Margin, edge.Margin);
		next.Hops = current.Hops + 1;
	}

	//------------------------------------------------------------------------------------------------
	bool Route(GRAY_MeshNode source, GRAY_MeshNode target, out int hops, out float margin)
	{
		hops = 0;
		margin = GRAY_MeshPath.LOST;
		// A relay can switch off between the call timer and a simulated
		// sound event. Resolve any split before consulting a cached tree.
		if (m_bSections)
			Sections();
		if (!source || !target || source.Network != this || target.Network != this || source == target || !source.Section || source.Section != target.Section || !source.Compatible(target))
			return false;
		GRAY_MeshEdge direct = source.Neighbors.Get(target);
		// No two transmissions can beat one leg at >= 3 bits/symbol.
		if (direct && (direct.Cost <= 2 * GRAY_MeshPath.FASTEST || source.Neighbors.Count() == 1))
		{
			hops = 1;
			margin = direct.Margin;
			return true;
		}
		if (!source.Routes || source.Routes.Version != m_iEpoch)
		{
			GRAY_MeshWindow stats = GRAY_MeshWindow.Begin();
			int start;
			if (stats)
				start = System.GetTickCount();
			BuildRoutes(source);
			if (stats)
			{
				stats.SearchMs += System.GetTickCount(start);
				stats.End();
			}
		}
		hops = source.Routes.Hops[target.Slot];
		margin = source.Routes.Margin[target.Slot];
		return hops > 0 && margin >= 0;
	}
}

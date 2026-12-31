//! Server call state. Native delivery finds the actual subscribers, even
//! beyond body replication. No sound, speech packets or positions travel
//! in these announcements.
class GRAY_MeshAnnouncement : ScriptedRadioMessage
{
	GRAY_MeshCall Call;
	int Round;

	//------------------------------------------------------------------------------------------------
	override void OnDelivery(BaseTransceiver receiver, int freq, float quality)
	{
		if (Call && Call.Round == Round && Call.Frequency == freq && Replication.IsServer())
			Call.Deliver(receiver);
	}
}

class GRAY_MeshLeg
{
	SCR_PlayerController Listener;
	BaseTransceiver Dial;
	RplId Device;
	int Index, Hops, QuarterDb, Round;
	float Renew;
}

class GRAY_MeshCall
{
	SCR_PlayerController Caller;
	IEntity Body;
	GRAY_MeshNode Source;
	BaseTransceiver Dial;
	int Sender, Frequency, Serial, Round;
	protected float m_fNow;
	protected ref array<ref GRAY_MeshLeg> m_Legs = {};
	// Weak lookup keys in the same order as m_Legs. Insert and remove together.
	protected ref array<BaseTransceiver> m_Dials = {};

	//------------------------------------------------------------------------------------------------
	bool Valid(float now)
	{
		return Caller && Caller.GetControlledEntity() == Body && Body && !Body.IsDeleted()
			&& Source && Source.Network && Source.Radio && Source.Radio.Subscribed(Dial, Frequency)
			&& Caller.GRAY_HoldsMesh(this, now);
	}

	//------------------------------------------------------------------------------------------------
	bool Contends(GRAY_MeshNode other, int khz)
	{
		return Source && Source.Section && Source.Section == other.Section && khz == Frequency;
	}

	//------------------------------------------------------------------------------------------------
	bool Path(BaseTransceiver dial, out int hops, out float margin)
	{
		if (!dial || !dial.GetRadio() || !dial.GetRadio().IsPowered() || dial.IsMuted() || dial.GetFrequency() != Frequency)
			return false;
		GRAY_MPU5Component receiver = GRAY_MeshReceiver.Physical(dial);
		if (!Source || !Source.Network || !Source.Radio || !Source.Radio.Subscribed(Dial, Frequency)
			|| !receiver || !receiver.Listens(Frequency) || receiver.MeshKey() != Source.Key || !receiver.Node())
			return false;
		return Source.Network.Route(Source, receiver.Node(), hops, margin);
	}

	//------------------------------------------------------------------------------------------------
	void Deliver(BaseTransceiver dial)
	{
		if (!dial || !dial.GetRadio() || dial == Dial)
			return;
		BaseRadioComponent radio = dial.GetRadio();
		IEntity item = radio.GetOwner();
		IEntity root = item;
		while (root && !ChimeraCharacter.Cast(root))
			root = root.GetParent();
		if (!root)
			return;
		PlayerManager players = GetGame().GetPlayerManager();
		int id = players.GetPlayerIdFromControlledEntity(root);
		if (id <= 0 || id == Sender)
			return;
		SCR_PlayerController listener = SCR_PlayerController.Cast(players.GetPlayerController(id));
		if (!listener || !listener.GRAY_CanHearMesh(dial, Frequency))
			return;
		int hops;
		float margin;
		bool found = Path(dial, hops, margin);
		if (GRAY_RadioWindow.Active && GRAY_RadioWindow.Active.Mesh)
			GRAY_RadioWindow.Active.Mesh.Check(hops, margin);
		if (!found)
			return;
		GRAY_MeshLeg leg = LegFor(listener, dial, radio, item);
		if (!leg)
			return;
		leg.Round = Round;
		// Suppress changes above the highest modeled modulation. Refresh
		// before expiry so a missing replication parent can recover.
		int level = Math.Round(Math.Min(20, margin) * 4);
		if (m_fNow < leg.Renew && leg.Hops == hops && leg.QuarterDb == level)
			return;
		leg.Renew = m_fNow + GRAY_HardwareHint.LIFE * 0.5;
		leg.Hops = hops;
		leg.QuarterDb = level;
		listener.GRAY_SendRoute(Sender, Frequency, leg, true);
	}

	//------------------------------------------------------------------------------------------------
	// The native lookup can find a former owner during a transfer.
	// Always match the controller too, including multiple deliveries.
	protected GRAY_MeshLeg LegFor(SCR_PlayerController listener, BaseTransceiver dial, BaseRadioComponent radio, IEntity item)
	{
		int slot = m_Dials.Find(dial);
		if (slot >= 0)
		{
			if (m_Legs[slot].Listener == listener)
				return m_Legs[slot];
			foreach (GRAY_MeshLeg current : m_Legs)
			{
				if (current.Dial == dial && current.Listener == listener)
					return current;
			}
		}

		RplId device = GRAY_SpeakerReceiver.DeviceId(item);
		if (device == RplId.Invalid())
			return null;
		int index;
		while (index < radio.TransceiversCount() && radio.GetTransceiver(index) != dial)
			index++;
		if (index >= radio.TransceiversCount())
			return null;
		GRAY_MeshLeg leg = new GRAY_MeshLeg();
		leg.Dial = dial;
		leg.Listener = listener;
		leg.Index = index;
		leg.Device = device;
		m_Legs.Insert(leg);
		m_Dials.Insert(dial);
		return leg;
	}

	//------------------------------------------------------------------------------------------------
	void Release(bool all)
	{
		for (int i = m_Legs.Count() - 1; i >= 0; i--)
		{
			GRAY_MeshLeg leg = m_Legs[i];
			if (!all && leg.Round == Round)
				continue;
			if (leg.Listener)
				leg.Listener.GRAY_SendRoute(Sender, Frequency, leg, false);
			m_Legs.Remove(i);
			m_Dials.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Announce(float now)
	{
		Round++;
		m_fNow = now;
		if (Source.Active && !Source.Neighbors.IsEmpty())
		{
			GRAY_MeshAnnouncement message = new GRAY_MeshAnnouncement();
			message.Call = this;
			message.Round = Round;
			message.SetEncryptionKey(Source.Key);
			Dial.BeginTransmission(message);
		}
		Release(false);
	}
}

//! One talker per group per connected component. A split creates
//! independent floors. On reunion the earlier still-held key survives.
modded class GRAY_MeshNetwork
{
	protected ref array<ref GRAY_MeshCall> m_Calls = {};
	protected bool m_bClock;
	protected ref array<GRAY_MeshCall> m_Send = {};
	protected bool m_bResume;
	protected int m_iSendFrame = -1;
	protected int m_iSendMs;
	protected int m_iFloorVersion;
	// Yield between callers, never in the middle of one native message.
	static const int SEND_BUDGET_MS = 1;

	//------------------------------------------------------------------------------------------------
	bool Key(SCR_PlayerController pc, GRAY_MPU5Component radio, BaseTransceiver dial, int serial, float now)
	{
		GRAY_MeshNode node = radio.Node();
		int freq = dial.GetFrequency();
		if (!node || node.Network != this || !radio.Subscribed(dial, freq))
			return false;
		Refresh(now);
		if (m_iFloorVersion != Version && !m_Calls.IsEmpty())
			Reconcile(now, false);
		foreach (GRAY_MeshCall held : m_Calls)
		{
			if (held.Contends(node, freq) && held.Valid(now))
				return false;
		}
		GRAY_MeshCall call = new GRAY_MeshCall();
		call.Caller = pc;
		call.Source = node;
		call.Frequency = freq;
		call.Serial = serial;
		call.Sender = pc.GetPlayerId();
		call.Body = pc.GetControlledEntity();
		call.Dial = dial;
		m_Calls.Insert(call);
		pc.GRAY_HoldMesh(call);
		if (!m_bClock)
		{
			GetGame().GetCallqueue().CallLater(UpdateCalls, INTERVAL, true);
			m_bClock = true;
		}
		m_Send.Insert(call);
		Serve(now);
		if (GRAY_RadioWindow.Active && GRAY_RadioWindow.Active.Mesh)
			GRAY_RadioWindow.Active.Mesh.Calls = Math.Max(GRAY_RadioWindow.Active.Mesh.Calls, m_Calls.Count());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Drop(GRAY_MeshCall call)
	{
		m_Send.RemoveItemOrdered(call);
		call.Release(true);
		m_Calls.RemoveItemOrdered(call);
		if (m_bClock && m_Calls.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(UpdateCalls);
			GetGame().GetCallqueue().Remove(ResumeCalls);
			m_bResume = false;
			m_bClock = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Serve(float now)
	{
		int frame = GetGame().GetWorld().GetFrameNumber();
		if (frame != m_iSendFrame)
		{
			m_iSendFrame = frame;
			m_iSendMs = 0;
		}
		int started = System.GetTickCount();
		while (!m_Send.IsEmpty() && m_iSendMs + System.GetTickCount(started) < SEND_BUDGET_MS)
		{
			GRAY_MeshCall current = m_Send[0];
			m_Send.RemoveOrdered(0);
			if (current && current.Valid(now))
				current.Announce(now);
		}
		m_iSendMs += System.GetTickCount(started);
		if (!m_Send.IsEmpty() && !m_bResume)
		{
			if (GRAY_RadioWindow.Active && GRAY_RadioWindow.Active.Mesh)
				GRAY_RadioWindow.Active.Mesh.Deferred += m_Send.Count();
			m_bResume = true;
			GetGame().GetCallqueue().CallLater(ResumeCalls, 1, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ResumeCalls()
	{
		m_bResume = false;
		if (!Replication.IsServer() || !Mode || GetGame().GetGameMode() != Mode || m_Send.IsEmpty())
			return;
		GRAY_MeshWindow stats = GRAY_MeshWindow.Begin();
		float now = GetGame().GetWorld().GetWorldTime();
		if (m_bSections)
			Sections();
		if (m_iFloorVersion != Version)
			Reconcile(now, false);
		Serve(now);
		if (stats)
			stats.End();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateCalls()
	{
		if (!Replication.IsServer() || !Mode || GetGame().GetGameMode() != Mode)
		{
			GetGame().GetCallqueue().Remove(UpdateCalls);
			m_bClock = false;
			m_Send.Clear();
			m_Calls.Clear();
			return;
		}
		GRAY_MeshWindow stats = GRAY_MeshWindow.Begin();
		float now = GetGame().GetWorld().GetWorldTime();
		Refresh(now);
		if (stats)
			stats.Calls = Math.Max(stats.Calls, m_Calls.Count());
		Reconcile(now, true);
		Serve(now);
		if (stats)
			stats.End();
	}

	//------------------------------------------------------------------------------------------------
	// A survey may reconnect two islands while their announcements
	// are queued. Settle the floor before either sends on the joined net.
	protected void Reconcile(float now, bool renew)
	{
		m_iFloorVersion = Version;
		for (int i = m_Calls.Count() - 1; i >= 0; i--)
		{
			GRAY_MeshCall call = m_Calls[i];
			bool live = call.Valid(now);
			bool busy;
			if (live)
			{
				for (int j = 0; j < i; j++)
				{
					GRAY_MeshCall first = m_Calls[j];
					if (first.Contends(call.Source, call.Frequency) && first.Valid(now))
					{
						busy = true;
						break;
					}
				}
			}
			if (!live || busy)
			{
				if (call.Caller)
					call.Caller.GRAY_LoseMesh(call, busy);
				if (m_Calls.Contains(call))
					Drop(call);
				continue;
			}
			if (renew && !m_Send.Contains(call))
				m_Send.Insert(call);
		}
	}
}

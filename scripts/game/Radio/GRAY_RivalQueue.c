// Shared server budget for undecodable signals. Ordinary voice and same-key
// hardware reports never wait on this queue.
class GRAY_RivalQueue
{
	static const int LIMIT = 512;
	static const int PER_FRAME = 24;
	static const int BUDGET_MS = 2;
	protected static ref GRAY_RivalQueue s_Queue;
	protected BaseWorld m_World;
	protected ref GRAY_RivalTask m_aTasks[LIMIT];
	protected int m_iHead;
	protected int m_iCount;
	protected int m_iFrame = -1;
	protected int m_iUsed;
	protected int m_iShared;
	protected int m_iStart;
	protected int m_iHigh;
	protected int m_iPeak;
	protected int m_iDropped;
	protected int m_iCancelled;
	protected int m_iMerged;
	protected int m_iDeferred;

	//------------------------------------------------------------------------------------------------
	static GRAY_RivalQueue Get(BaseWorld world)
	{
		if (!s_Queue || s_Queue.m_World != world)
		{
			s_Queue = new GRAY_RivalQueue();
			s_Queue.m_World = world;
		}
		return s_Queue;
	}

	//------------------------------------------------------------------------------------------------
	static int Waiting(BaseWorld world)
	{
		if (s_Queue && s_Queue.m_World == world)
			return s_Queue.m_iCount;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Available()
	{
		int frame = m_World.GetFrameNumber();
		if (m_iFrame != frame)
		{
			m_iFrame = frame;
			m_iUsed = 0;
			m_iShared = 0;
			m_iStart = System.GetTickCount();
		}
		// A single path often takes less than one clock tick. Summing its
		// rounded times can miss the cost of a whole burst.
		return m_iUsed < PER_FRAME + m_iShared && System.GetTickCount(m_iStart) < BUDGET_MS;
	}

	//------------------------------------------------------------------------------------------------
	protected void Run(GRAY_RivalTask task, bool delayed)
	{
		m_iUsed++;
		bool solved = task.Solve(delayed);
		// A completed, identical antenna path used no new terrain solve.
		// Keep the same time and fresh-path limits, with at most one
		// additional batch of recipient work. A rejection earns no credit.
		if (solved && task.ReusedPath && m_iShared < PER_FRAME)
			m_iShared++;
		if (!solved)
			m_iCancelled++;
		if (GRAY_RadioWindow.Active)
		{
			if (solved)
				GRAY_RadioWindow.Active.Solved++;
			else
				GRAY_RadioWindow.Active.Cancelled++;
		}
		m_iPeak = Math.Max(m_iPeak, System.GetTickCount(m_iStart));
	}

	//------------------------------------------------------------------------------------------------
	// Keep an older position in line but solve only its latest report.
	void Submit(GRAY_RivalTask task)
	{
		if (!m_iCount && Available())
		{
			Run(task, false);
			return;
		}

		GRAY_RivalTask pending = task.Path.Pending;
		if (pending && pending.Listener == task.Listener && pending.Radio == task.Radio && pending.Index == task.Index)
		{
			task.Slot = pending.Slot;
			m_aTasks[task.Slot] = task;
			task.Path.Pending = task;
			m_iMerged++;
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.Merged++;
			return;
		}

		if (m_iCount >= LIMIT)
		{
			m_iDropped++;
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.Dropped++;
			return;
		}

		task.Slot = (m_iHead + m_iCount) % LIMIT;
		task.Path.Pending = task;
		m_aTasks[task.Slot] = task;
		m_iCount++;
		m_iDeferred++;
		if (GRAY_RadioWindow.Active)
			GRAY_RadioWindow.Active.Enqueued(m_iCount);
		m_iHigh = Math.Max(m_iHigh, m_iCount);
		if (m_iCount == 1)
			GetGame().GetCallqueue().CallLater(Drain, 1, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Drain()
	{
		if (s_Queue != this || !m_World || GetGame().GetWorld() != m_World)
			return;

		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		int started;
		if (window)
			started = System.GetTickCount();
		while (m_iCount && Available())
		{
			GRAY_RivalTask task = m_aTasks[m_iHead];
			m_aTasks[m_iHead] = null;
			m_iHead = (m_iHead + 1) % LIMIT;
			m_iCount--;
			if (task.Path && task.Path.Pending == task)
				task.Path.Pending = null;
			Run(task, true);
		}
		if (window)
			window.DrainMs += window.Measure(started);
		if (m_iCount)
			GetGame().GetCallqueue().CallLater(Drain, 1, false);
	}

#ifdef ENABLE_DIAG
	//------------------------------------------------------------------------------------------------
	static string Stats()
	{
		GRAY_RivalQueue queue = s_Queue;
		if (!queue || queue.m_World != GetGame().GetWorld())
			return "idle";

		return string.Format("waiting=%1 max_waiting=%2 deferred=%3 merged=%4 cancelled=%5 dropped=%6 peak_ms=%7",
			queue.m_iCount, queue.m_iHigh, queue.m_iDeferred, queue.m_iMerged, queue.m_iCancelled, queue.m_iDropped, queue.m_iPeak);
	}
#endif
}

// The queue owns this task. The report and path are weak. Release or a new
// report invalidates the old work even if the same radio is keyed again.
class GRAY_RivalTask
{
	static const int EXPIRY_MS = 500;
	GRAY_RivalReport Report;
	GRAY_RivalPath Path;
	SCR_PlayerController Listener;
	IEntity Body;
	RplId Radio;
	int Index;
	// The listener's own channel, and what its receiver holds off when that differs.
	int Tuned;
	float Held;
	string Key;
	vector Position;
	float Height;
	bool ReceiverFlat;
	GRAY_VerticalCut ReceiverCut;
	IEntity Mount;
	bool ReusedPath;
	int Slot;

	//------------------------------------------------------------------------------------------------
	bool Solve(bool delayed)
	{
		if (!Report || !Path || !Listener || !Body || !Report.Sender || !GRAY_RivalMessage.Enabled)
			return false;

		BaseWorld world = Body.GetWorld();
		float now = world.GetWorldTime();
		if (delayed)
		{
			float age = now - Report.Stamp;
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.Age(age);
			if (age >= EXPIRY_MS || !Report.Sender.GRAY_CurrentRival(Report))
				return false;
			if (Listener.GetControlledEntity() != Body || !Listener.GRAY_RivalDial(Radio, Index, Tuned, Key))
				return false;
		}

		float power = Received(world, now);
		Report.Sender.GRAY_RivalSent(Listener, Radio, Index, Tuned, power);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected float Received(BaseWorld world, float now)
	{
		GRAY_RivalPath shared;
		if (Mount)
			shared = Report.Previous(Mount, now, Path);
		float power = Path.Strength(world, Report.Position, Position, Report.Height, Height, Report.KHz, Report.Model,
			Report.Cover, now, Report.Rack, Report.Fit, ReceiverFlat, ReceiverCut, shared, ReusedPath);
		return power - Held;
	}
}

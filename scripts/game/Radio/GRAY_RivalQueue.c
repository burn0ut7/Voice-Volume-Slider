// Shared server budget for undecodable signals. Ordinary voice and same-key
// hardware reports never wait on this queue.
class GRAY_RivalQueue
{
	static const int LIMIT = 768;
	static const int PER_FRAME = 24;
	static const int BUDGET_MS = 2;
	// Allow for late frames and the millisecond resolution of GetTickCount.
	protected static const int RESERVE_FRAMES = 4;
	protected static const int CATCH_UP_MS = 6;
	protected static const int MAX_STARTS = 96;
	protected static const int RETIRE_LIMIT = 384;
	protected static ref GRAY_RivalQueue s_Queue;
	protected BaseWorld m_World;
	protected ref GRAY_RivalTask m_aTasks[LIMIT];
	protected int m_iHead;
	protected int m_iCount;
	protected int m_iFrame = -1;
	protected int m_iUsed;
	protected int m_iShared;
	protected int m_iStart;
	protected float m_fFrameTime;
	protected int m_iDue;
	protected bool m_bPressure;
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
	protected void BeginFrame(int frame)
	{
		m_iFrame = frame;
		m_iUsed = 0;
		m_iShared = 0;
		m_iStart = System.GetTickCount();
		bool pressed = m_bPressure;
		m_bPressure = false;
		m_iDue = 0;
		if (!m_iCount)
			return;

		float now = m_World.GetWorldTime();
		float step = now - m_fFrameTime;
		m_fFrameTime = now;
		if (step <= 0)
			return;

		// Pace the slot even if the weak report was released or replaced.
		// Solve checks the actual report, its age and its recipient independently.
		// Once the original slot has expired, a replacement still has its
		// own delivery window. Only use it while that report remains live.
		float left = m_aTasks[m_iHead].PaceUntil - now;
		if (left <= 0)
		{
			GRAY_RivalTask head = m_aTasks[m_iHead];
			if (!head.Report)
				return;
			left = head.Report.Stamp + GRAY_RivalTask.EXPIRY_MS - now;
			if (left <= 0)
				return;
		}

		// Include this frame. Normally only the starts needed to stay on
		// pace can go beyond one batch, up to two batches total.
		int remaining = Math.Ceil(left / step);
		int frames = Math.Max(1, remaining - RESERVE_FRAMES);
		m_iDue = Math.Min(2 * PER_FRAME, Math.Ceil(m_iCount * 1.0 / frames));
		if (m_iDue == 2 * PER_FRAME)
		{
			// Only widen the allowance if two consecutive frames cannot
			// clear the queue with one frame to spare. An isolated hitch
			// should not cause a second spike. Keep the same time limit.
			int needed = Math.Ceil(m_iCount * 1.0 / Math.Max(1, remaining - 1));
			m_bPressure = needed > 2 * PER_FRAME;
			if (pressed && m_bPressure)
				m_iDue = Math.Min(MAX_STARTS, needed);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool Available()
	{
		int frame = m_World.GetFrameNumber();
		if (m_iFrame != frame)
			BeginFrame(frame);

		// A single path often takes less than one clock tick. Summing its
		// rounded times can miss the cost of a whole burst.
		if (m_iUsed < m_iDue)
			return System.GetTickCount(m_iStart) < CATCH_UP_MS;
		if (m_iUsed < PER_FRAME + m_iShared)
			return System.GetTickCount(m_iStart) < BUDGET_MS;

		// A slow frame can strand already expired slots ahead of a new
		// transmission. Only retire these within the ordinary clock budget.
		// A merged report in the same slot may still be current.
		if (m_iDue || !m_iCount || m_iUsed >= RETIRE_LIMIT)
			return false;
		GRAY_RivalTask next = m_aTasks[m_iHead];
		if (next.Report && m_World.GetWorldTime() - next.Report.Stamp < GRAY_RivalTask.EXPIRY_MS)
			return false;
		return System.GetTickCount(m_iStart) < BUDGET_MS;
	}

	//------------------------------------------------------------------------------------------------
	protected void Run(GRAY_RivalTask task, bool delayed)
	{
		m_iUsed++;
		bool solved = task.Solve(delayed);
		// A completed, identical antenna path used no new terrain solve.
		// Credit only the ordinary allowance. The deadline target already
		// counts all attempts, including shared paths and rejections.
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
			task.PaceUntil = pending.PaceUntil;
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
		if (task.Report)
			task.PaceUntil = task.Report.Stamp + GRAY_RivalTask.EXPIRY_MS;
		task.Path.Pending = task;
		m_aTasks[task.Slot] = task;
		m_iCount++;
		m_iDeferred++;
		// A full frame of fresh paths can bring the queue within one batch
		// of capacity. Use the submitting frame as the first pressure sample
		// only if even three batches per frame would miss a full lifetime.
		// BeginFrame must still confirm pressure on the next world frame.
		if (m_iCount == LIMIT - PER_FRAME && m_iFrame == m_World.GetFrameNumber()
			&& m_iCount * (1000 * m_World.GetTimeSlice()) > 3 * PER_FRAME * GRAY_RivalTask.EXPIRY_MS)
			m_bPressure = true;
		if (GRAY_RadioWindow.Active)
			GRAY_RadioWindow.Active.Enqueued(m_iCount);
		m_iHigh = Math.Max(m_iHigh, m_iCount);
		if (m_iCount == 1)
		{
			m_bPressure = false;
			m_fFrameTime = m_World.GetWorldTime();
			GetGame().GetCallqueue().CallLater(Drain, 1, false);
		}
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
	float PaceUntil;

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

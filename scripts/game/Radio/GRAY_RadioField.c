// A request is owned by one endpoint. Ignore late completions if its
// player, room or seat changed during a long break in reception.
class GRAY_FieldCover
{
	protected ref GRAY_RadioCover m_Request;
	protected IEntity m_Body;
	protected float m_Due;
	protected vector m_At;
	int State;
	int Probes;

	void Reset()
	{
		m_Request = null;
		m_Body = null;
		m_Due = 0;
		State = 0;
	}

	int Sample(IEntity body, float now)
	{
		if (body != m_Body || now > m_Due + 600)
			Reset();
		if (!body)
			return 0;
		m_Body = body;
		vector pos = body.GetOrigin();
		if (m_Request)
		{
			if (m_Request.State == GRAY_RadioCover.PENDING && now < m_Due + 250)
				return State;
			if (vector.DistanceSq(pos, m_At) < 16)
				State = m_Request.State;
			m_Request = null;
		}
		if (now >= m_Due)
		{
			m_Due = now + 400;
			m_At = pos;
			Probes++;
			m_Request = new GRAY_RadioCover();
			m_Request.Probe(body, pos + Vector(0, GRAY_FieldLink.Height(body), 0));
			if (m_Request.State != GRAY_RadioCover.PENDING)
			{
				State = m_Request.State;
				m_Request = null;
			}
		}
		return State;
	}

	static float Loss(int state)
	{
		if (state == GRAY_RadioCover.ROOM)
			return 14;
		if (state == GRAY_RadioCover.ROOF)
			return 8;
		return 0;
	}
}

// Optional receive-side propagation for normal radio VON. Only active
// transmissions are sampled. No discovery traffic or delivery changes.
class GRAY_FieldLink
{
	int Sender;
	int KHz;
	BaseTransceiver Dial;
	float Native;
	float Last;
	float Due;
	float RangeQ;
	// ACRE2 PRC-77 receiver window and default squelch (-116 + 3).
	static const float FM_MIN = -118;
	static const float FM_MAX = -50;
	static const float FM_SQUELCH = -113;
	// Direct term in ACRE2's multipath model, separate from antenna losses.
	static const float DIRECT_LOSS = 10;
	float ReferenceRange;
	float BuildingLoss;
	float Separation;
	float ReceivedDbm;
	int Measures;
	ref GRAY_FieldCover Transmitter = new GRAY_FieldCover();
	float Level;
	float StanceLoss;
	float MotionLoss;
	int Reads;
	bool Ready;
	ref GRAY_RadioPath Path = new GRAY_RadioPath();
	ref GRAY_RadioExperiment Link = new GRAY_RadioExperiment();

	static float Height(IEntity body)
	{
		ChimeraCharacter soldier = ChimeraCharacter.Cast(body);
		if (!soldier || !soldier.GetCharacterController())
			return 1.5;
		int stance = soldier.GetCharacterController().GetStance();
		if (stance == ECharacterStance.PRONE)
			return 0.38;
		if (stance == ECharacterStance.CROUCH)
			return 1.05;
		return 1.5;
	}

	static float Orientation(IEntity a, IEntity b, float tx, float rx)
	{
		// Approximate a prone aerial along the back, a standing one upright.
		if (tx > 0.5 && rx > 0.5)
			return 0;
		if (tx > 0.5 || rx > 0.5)
			return 5;
		vector forward = a.GetTransformAxis(2);
		float aligned = vector.Dot(forward, b.GetTransformAxis(2));
		return 5 * Math.Clamp(1 - aligned * aligned, 0, 1);
	}

	static float Ripple(vector a, vector b, float wavelength)
	{
		// Spatial phase only. Stationary endpoints never wander with wall time.
		float phase = (a[0] - b[0]) * 0.62 + (a[2] - b[2]) * 0.78;
		return 1.2 * (1 - Math.Cos(phase * Math.PI2 / wavelength));
	}

	void Measure(IEntity txBody, IEntity rxBody, int cover, float now, bool digital)
	{
		Measures++;
		Due = now + 250;
		BuildingLoss = GRAY_FieldCover.Loss(cover);
		Separation = 0;
		ReceivedDbm = 0;
		int originCover = Transmitter.Sample(txBody, now);
		Ready = false;
		if (!txBody || !Dial || !Dial.GetRadio() || KHz <= 0)
			return;
		float tx = Height(txBody);
		float rx = Height(rxBody);
		bool rack = GRAY_VehicleEndpoint.From(Dial) != null;
		if (rack)
			rx = 2.6;
		Evaluate(rxBody.GetWorld(), txBody.GetOrigin(), rxBody.GetOrigin(), tx, rx, Orientation(txBody, rxBody, tx, rx), cover, rack || Dial.GetRange() >= 2000, originCover);
		if (!Ready)
			return;
		// Native quality normally follows 1 - (d/r)^2. Establish a reference
		// only for a plausible direct link, never retune the receiving dial.
		if (digital && !ReferenceRange && Native > 0 && Native <= 1)
		{
			float nominal = Dial.GetRange();
			if (Native < 0.98)
			{
				float implied = Separation / Math.Sqrt(1 - Native);
				if (implied >= 100 && implied <= 50000)
					ReferenceRange = implied;
			}
			else if (nominal > 0 && Separation < nominal * 0.2)
				ReferenceRange = nominal;
		}
	}

	// Isolate the link calculation so field trials can replay the same poses.
	void Evaluate(BaseWorld world, vector a, vector b, float tx, float rx, float tilt, int cover, bool extended, int originCover = 0)
	{
		Ready = false;
		Separation = vector.Distance(a, b);
		BuildingLoss = Math.Min(20, GRAY_FieldCover.Loss(cover) + GRAY_FieldCover.Loss(originCover));
		vector span = a - b;
		span[1] = 0;
		if (KHz <= 0 || span.LengthSq() < 4)
			return;
		StanceLoss = tilt;
		bool moved = Path.NeedsTerrain(a, b, 64, 2);
		if (moved)
		{
			Path.Sample(world, a, b, 64, false);
			Reads++;
		}
		float txY = a[1] + tx;
		float rxY = b[1] + rx;
		bool heights = Math.AbsFloat(Path.Source[1] - txY) > 0.05 || Math.AbsFloat(Path.Listener[1] - rxY) > 0.05;
		if (moved || heights)
			Path.Analyze(txY, rxY);
		if (moved || heights || Link.MHz != KHz * 0.001)
			Path.Tune(KHz * 0.001);
		// Use the local transceiver only for RX. Native Q already carries
		// the remote TX range, and the callback supplies no TX equipment ID.
		Link.Efficiency = 1;
		Link.ReceiverFloor = 0;
		float floorDbm = -110;
		if (extended)
		{
			Link.Efficiency = 0;
			Link.ReceiverFloor = 2;
			// A 2 dB quieter receiver still benefits from the higher sensitivity.
			floorDbm = -112;
		}
		Link.Reflection = 1;
		Link.Clutter = GRAY_RadioCover.AUTO_RX;
		Link.AutoCover = cover;
		Link.Evaluate(Path, KHz * 0.001, 86, 0, false, floorDbm);
		MotionLoss = Ripple(a, b, Path.Wavelength);
		Level = Link.Received - StanceLoss - (BuildingLoss - Link.CoverLoss);
		ReceivedDbm = Level - DIRECT_LOSS;
		Ready = true;
	}

	static float Fade(float margin)
	{
		float x = Math.Clamp((margin + 6) / 24, 0, 1);
		return x * x * (3 - 2 * x);
	}

	// ACRE2 sys_signal maps received dBm linearly across the radio window.
	// Apply the PRC-77 squelch separately. See RADIO-PROPAGATION.md.
	static float Analog(float dbm)
	{
		if (dbm < FM_SQUELCH)
			return 0;
		return Math.Clamp((dbm - FM_MIN) / (FM_MAX - FM_MIN), 0, 1);
	}

	float Quality(bool digital = false)
	{
		if (!digital)
		{
			// The native audio graph still processes TransmissionQuality. Avoid
			// imposing another distance curve on a known radio path.
			RangeQ = Native;
			if (Ready)
				RangeQ = Analog(ReceivedDbm);
			else if (BuildingLoss > 0 && Native > 0)
				RangeQ = Analog(FM_MIN + Native * (FM_MAX - FM_MIN) - BuildingLoss);
			return RangeQ;
		}

		RangeQ = Native;
		if (Ready && ReferenceRange > 0)
		{
			float x = Separation / ReferenceRange;
			RangeQ = Math.Min(Native, Math.Max(0, 1 - x * x));
		}
		// Even close to the transmitter a room should be perceptible.
		// Apply one cap alongside the budget instead of stacking dB twice.
		RangeQ *= 1 - BuildingLoss * 0.0175;
		if (!Ready)
			return RangeQ;
		float margin = Level - MotionLoss - Link.Threshold;
		float ceiling = Fade(margin + Path.Hybrid);
		if (ceiling <= 0)
			return 0;
		return Math.Min(RangeQ, ceiling) * Math.Min(1, Fade(margin) / ceiling);
	}
}

class GRAY_RadioField
{
	static const int LIMIT = 4;
	ref array<ref GRAY_FieldLink> Links = {};
	ref GRAY_RadioSignalMeter Meter = new GRAY_RadioSignalMeter();
	ref GRAY_RadioResponse Response = new GRAY_RadioResponse();
	protected ref GRAY_RadioSignalBus m_Bus;
	protected ref GRAY_FieldCover m_Receiver = new GRAY_FieldCover();
	protected float m_QuietUntil;
	protected float m_LastPacket;
	protected float m_Untracked;
	protected float m_Next;
	protected float m_Tick;
	protected int m_Cursor;
	protected bool m_On;
	protected bool m_Error;
	protected GRAY_FieldLink m_Owner;
	int Cover;
	float Lead;
	int Scans;
	int Fallback;
	int Collisions;
	bool Collision;
	bool Busy;

	void GRAY_RadioField()
	{
		m_Bus = new GRAY_RadioSignalBus(true, Meter);
	}

	void Clear()
	{
		if ((m_On || m_QuietUntil > 0) && !m_Bus.Restore())
			m_Error = true;
		m_QuietUntil = 0;
		m_On = false;
		m_Owner = null;
		Collision = false;
	}

	void Observe(int sender, BaseTransceiver dial, int freq, float quality, float now)
	{
		if (m_Error || sender <= 0 || !dial || !dial.GetRadio() || freq <= 0)
			return;
		m_LastPacket = now;
		GRAY_FieldLink entry;
		foreach (GRAY_FieldLink row : Links)
		{
			if (now - row.Last >= 150)
				entry = row;
			else if (row.Sender == sender && row.Dial == dial && row.KHz == freq)
			{
				row.Native = Math.Clamp(quality, 0, 1);
				row.Last = now;
				return;
			}
		}
		Busy = true;
		if (!entry)
		{
			if (Links.Count() >= LIMIT)
			{
				m_Untracked = now + 150;
				return;
			}
			entry = new GRAY_FieldLink();
			Links.Insert(entry);
		}
		if (m_Owner == entry)
			m_Owner = null;
		entry.ReferenceRange = 0;
		entry.Transmitter.Reset();
		entry.Sender = sender;
		entry.Dial = dial;
		entry.KHz = freq;
		entry.Native = Math.Clamp(quality, 0, 1);
		entry.Ready = false;
		entry.Last = now;
		entry.Due = 0;
	}

	protected void Sample(IEntity body, float now, bool digital)
	{
		Cover = m_Receiver.Sample(body, now);
		for (int i = 0; i < Links.Count(); i++)
		{
			m_Cursor = (m_Cursor + 1) % Links.Count();
			GRAY_FieldLink row = Links[m_Cursor];
			if (now - row.Last >= 150 || now < row.Due - 150)
				continue;
			IEntity tx = GetGame().GetPlayerManager().GetPlayerControlledEntity(row.Sender);
			if (now < row.Due)
			{
				// Allow a fast vehicle to trigger a refresh at 10 Hz. Walking
				// still uses the 4 Hz budget and reuses the terrain samples.
				if (!row.Ready || !tx || (vector.DistanceSq(tx.GetOrigin(), row.Path.Source) < 36 && vector.DistanceSq(body.GetOrigin(), row.Path.Listener) < 36))
					continue;
			}
			int reads = row.Reads;
			row.Measure(tx, body, Cover, now, digital);
			Scans += row.Reads - reads;
			break;
		}
	}

	// Only reduce the radio contribution of a speaker whose direct path is
	// already silent. Match a current competitor, never other player gains.
	int CapturePercent(int sender, float direct, int percent, float now)
	{
		if (!Collision || !m_Owner || Lead <= 0 || direct > 0 || sender == m_Owner.Sender || now - m_Owner.Last >= 150)
			return percent;
		foreach (GRAY_FieldLink row : Links)
		{
			if (row.Sender != sender || !row.Ready || now - row.Last >= 150 || row.Dial != m_Owner.Dial || row.KHz != m_Owner.KHz)
				continue;
			float lead = m_Owner.Level - row.Level;
			float u = Math.Clamp(lead / 12, 0, 1);
			return Math.Round(percent * (1 - u * u * (3 - 2 * u)));
		}
		return percent;
	}

	static float Capture(float lead)
	{
		float u = Math.Clamp(lead / 12, 0, 1);
		return 0.16 + 0.84 * u * u * (3 - 2 * u);
	}

	void Update(IEntity body, float now, bool digital)
	{
		if (!Busy || m_Error || now < m_Next)
			return;
		m_Next = now + 25;
		int start = System.GetTickCount();
		Run(body, now, digital);
		Meter.Work(start);
	}

	protected void Run(IEntity body, float now, bool digital)
	{
		// Native noise continues after the last callback. Gate it independently
		// of the 150 ms overlap window. Do not reopen it during voice drain.
		if (now - m_LastPacket >= 70)
		{
			if (!m_QuietUntil)
			{
				m_QuietUntil = now + 900;
				if (!m_Bus.Restore(true))
					m_Error = true;
				m_On = false;
				m_Owner = null;
				Collision = false;
				Meter.Count(0);
			}
			if (now >= m_QuietUntil || m_Error)
			{
				Clear();
				Busy = false;
			}
			return;
		}
		Sample(body, now, digital);
		GRAY_FieldLink best;
		float next = -10000;
		bool bypass = now < m_Untracked;
		bool unresolved;
		int active = 0;
		foreach (GRAY_FieldLink row : Links)
		{
			if (now - row.Last >= 150)
				continue;
			active++;
			if (!row.Ready)
				unresolved = true;
			if (!row.Dial || !row.Dial.GetRadio() || row.Dial.GetFrequency() != row.KHz || row.Dial.IsMuted() || !row.Dial.GetRadio().IsPowered())
				bypass = true;
			if (best && (best.Dial != row.Dial || best.KHz != row.KHz))
				bypass = true;
			if (!best || row.Level > best.Level)
			{
				if (best)
					next = best.Level;
				best = row;
			}
			else
				next = Math.Max(next, row.Level);
		}
		Meter.Count(active);
		if (unresolved && active > 1)
			bypass = true;
		Busy = active > 0 || now < m_Untracked;
		if (!best || bypass)
		{
			if (bypass)
				Fallback++;
			Clear();
			return;
		}
		m_QuietUntil = 0;
		if (m_Owner != best || !m_On)
		{
			Response.Start(GRAY_RadioResponse.Device(best.Dial), digital, 1, true, 0);
			Response.PowerFM = !digital;
			m_Owner = best;
			m_Tick = now;
			m_On = true;
		}
		if (active > 1 && !Collision)
			Collisions++;
		Collision = active > 1;
		float q = best.Quality(digital);
		Lead = 0;
		// One shared bus. Apply collision noise and masking only on the same
		// receiver and frequency. No claim of isolating individual talkers.
		if (Collision)
		{
			Lead = best.Level - next;
			q *= Capture(Lead);
		}
		int ms = Math.ClampInt(now - m_Tick, 0, 100);
		m_Tick = now;
		Response.Tick(q, ms, best.Native);
		if (!m_Bus.Apply(Response))
		{
			Clear();
			m_Error = true;
			GRAY_VoiceLog.Warn("field.audio", "Radio field processing disabled after an audio control error");
		}
	}
#ifdef ENABLE_DIAG
	void Export(float now)
	{
		string file = "$profile:RadioFieldPower.csv";
		bool header = !FileIO.FileExists(file);
		FileHandle outFile = FileIO.OpenFile(file, FileMode.APPEND);
		if (!outFile)
		{
			GRAY_VoiceLog.Warn("field.export", "Cannot open RadioFieldPower.csv");
			return;
		}
		if (header)
			outFile.WriteLine("world_ms,age_ms,khz,native_q,ready,range_m,terrain_db,posture_db,digital_motion_db,cover_db,pair_db,digital_sensitivity_dbm,q,mode,profile,active,peak,overlap,collisions,lead_db,bypass_ticks,terrain_reads,writes,failed,peak_ms,tx_cover,rx_cover,total_cover_db,link_q,digital_ref_m,updates,tx_probes,rx_probes,fm_dbm,fm_squelch_dbm");
		foreach (GRAY_FieldLink row : Links)
		{
			string line = string.Format("%1,%2,%3,%4,%5,", now, now-row.Last, row.KHz, row.Native, row.Ready);
			if (row.Ready)
			{
				line += string.Format("%1,%2,%3,%4,",row.Path.Distance,row.Path.Hybrid,row.StanceLoss,row.MotionLoss);
				line += string.Format("%1,%2,%3,",row.Link.CoverLoss,row.Link.EfficiencyLoss,row.Link.Sensitivity);
			}
			else
				line += ",,,,,,,";
			line += string.Format("%1,%2,%3,%4,%5,%6,", Response.Input,Response.Digital,Response.Profile,Meter.Active,Meter.MaxActive,Meter.Overlaps);
			line += string.Format("%1,%2,%3,%4,%5,%6,%7,",Collisions,Lead,Fallback,Scans,Meter.Writes,Meter.Failed,Meter.PeakWork);
			line += string.Format("%1,%2,%3,%4,%5,%6,%7,%8,",row.Transmitter.State,Cover,row.BuildingLoss,row.Quality(Response.Digital),row.ReferenceRange,row.Measures,row.Transmitter.Probes,m_Receiver.Probes);
			if (row.Ready)
				line += row.ReceivedDbm.ToString();
			outFile.WriteLine(line + "," + string.Format("%1", GRAY_FieldLink.FM_SQUELCH));
		}
		outFile.Close();
	}
#endif
}

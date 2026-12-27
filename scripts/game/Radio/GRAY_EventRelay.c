// Audio projects publish event levels. The return projects never publish them.
class GRAY_EventCode
{
	// Low 16 bits hold a one-based catalog index. Bits 16-21 hold gain, 22-27 are motor motion.
	static int Index(int code)
	{
		if (code <= 0 || code >= 268435456)
			return -1;
		return (code & 65535) - 1;
	}

	static bool Valid(GRAY_EventCatalog catalog, int code)
	{
		int i = Index(code);
		if (!catalog.Accepts(i) || GRAY_RelayBatch.Rank(code) == 0)
			return false;
		return (code >> 22) == 0 || catalog.Kind[i] == GRAY_RelayRouting.MOTOR;
	}
}

// Position is available for vehicle simulation and muzzle callbacks.
// Native one-shots already include game attenuation in their measured peak.
class GRAY_RadioExposure
{
	static const float MAX_DISTANCE = 50;
	static const float BLAST_ONSET = 0.065;

	static float Ramp(float value)
	{
		float t = Math.Clamp(value, 0, 1);
		return t * t * (3 - 2 * t);
	}

	static float DistanceGain(float distance, float radius)
	{
		return Ramp((radius - distance) / (radius - 5));
	}

	static float MotorGain(float distance, float strength)
	{
		float radius = 30 + 20 * Ramp((strength - 0.60) / 0.40);
		return DistanceGain(distance, radius);
	}

	static float AttackGain(float level, float onset)
	{
		return Ramp((level - onset) / (onset * 1.5));
	}
}

class GRAY_EventPickup
{
	protected const float ATTACK_LEVEL = 0.0085;
	protected const float IMPACT_LEVEL = 0.055;
	protected float m_RetryAt;
	protected int m_MissingChecks;
	protected ref array<float> m_Previous = {};
	protected ref array<float> m_Peak = {};
	protected ref array<float> m_Minimum = {};
	protected ref array<int> m_Ids = {};
	protected ref array<float> m_Release = {};
	protected ref array<float> m_Refresh = {};
	protected ref array<float> m_Valley = {};
	protected ref GRAY_EventCatalog m_SourceCatalog;

	protected float Onset(int kind)
	{
		switch (kind)
		{
			case GRAY_RelayRouting.SHOTS: return IMPACT_LEVEL;
			case GRAY_RelayRouting.BLASTS: return GRAY_RadioExposure.BLAST_ONSET;
			case GRAY_RelayRouting.PASSES: return 0.095;
			case GRAY_RelayRouting.STRIKES: return 0.050;
			case GRAY_RelayRouting.CRASHES: return 0.075;
			case GRAY_RelayRouting.SPLASH: return 0.035;
			case GRAY_RelayRouting.STRUCTURES: return 0.24;
			case GRAY_RelayRouting.FLYBYS: return 0.045;
		}
		return ATTACK_LEVEL;
	}

	void GRAY_EventPickup(GRAY_EventCatalog catalog)
	{
		m_SourceCatalog = catalog;
		int count = catalog.Events.Count();
		m_Ids.Resize(count);
		m_Minimum.Resize(count);
		foreach (int i : catalog.Keys)
		{
			m_Ids[i] = AudioSystem.GetVariableIDByName("Played" + i, GRAY_EventCatalog.METERS);
			m_Minimum[i] = Onset(catalog.Kind[i]);
		}
		m_Release.Resize(count);
		m_Peak.Resize(count);
		m_Previous.Resize(count);
		m_Refresh.Resize(count);
		m_Valley.Resize(count);
	}

	// A fresh voice window must not replay a dying one-shot as a new impact.
	// Cancel uncommitted attacks, keep only recent audible tails.
	void Resume(float now)
	{
		foreach (int i : m_SourceCatalog.Keys)
		{
			m_Peak[i] = 0;
			m_Valley[i] = 0;
			if (m_Release[i] == 0)
				continue;
			if (m_Previous[i] < ATTACK_LEVEL || now > m_Release[i] + 3000)
				m_Release[i] = 0;
		}
	}

	void Poll(float now, array<int> messages)
	{
		messages.Clear();
		int missing;
		bool retry = now >= m_RetryAt;
		if (retry)
			m_RetryAt = now + 1000;
		foreach (int i : m_SourceCatalog.Keys)
		{
			if (retry && m_Ids[i] < 0)
				m_Ids[i] = AudioSystem.GetVariableIDByName("Played" + i, GRAY_EventCatalog.METERS);
			if (m_Ids[i] < 0)
			{
				if (retry)
					missing++;
				continue;
			}
			float level = AudioSystem.GetVariableByID(m_Ids[i], GRAY_EventCatalog.METERS);
			if (level < ATTACK_LEVEL && m_Peak[i] == 0 && m_Release[i] == 0)
				continue;
			// A new attack can arrive while the previous sample's tail is still metered.
			float previous = m_Previous[i];
			m_Previous[i] = level;
			// A fresh shot can interrupt the previous tail without ever returning
			// to silence. Require a measured dip and recovery, never a timed loop.
			if (m_Release[i] > 0 && m_SourceCatalog.Kind[i] == GRAY_RelayRouting.SHOTS)
			{
				if (level < previous * 0.94)
					m_Valley[i] = level;
				if (now >= m_Release[i] && level >= m_Minimum[i] && (previous < ATTACK_LEVEL || (m_Valley[i] > 0 && level > m_Valley[i] * 1.025)))
				{
					m_Release[i] = 0;
					m_Valley[i] = 0;
				}
			}
			else if (m_Release[i] > 0 && now >= m_Refresh[i] && level > previous * 3)
			{
				bool afterGap = previous < ATTACK_LEVEL && now >= m_Release[i] - 235;
				if (level >= 0.060 || (afterGap && level >= ATTACK_LEVEL))
					m_Release[i] = 0;
			}
			bool pending = m_Peak[i] > 0;
			if (pending)
				level = Math.Max(level, m_Peak[i]);
			if (level < ATTACK_LEVEL)
			{
				if (now >= m_Release[i])
					m_Release[i] = 0;
				continue;
			}
			// Use the authored player-shot route even when several simultaneous
			// sounds change the aggregate level of the weapons bus.
			int kind = m_SourceCatalog.Kind[i];
			bool transient = kind == GRAY_RelayRouting.SHOTS || kind == GRAY_RelayRouting.PASSES || kind == GRAY_RelayRouting.STRIKES || kind == GRAY_RelayRouting.FLYBYS;
			if (m_Release[i] != 0 || level < m_Minimum[i])
				continue;
			// Hold one poll for the attack. Keep a one-frame event if it ends meanwhile.
			if (!pending && m_Release[i] == 0)
			{
				m_Peak[i] = level;
				continue;
			}
			m_Peak[i] = 0;
			float scale = level / 0.14;
			if (kind == GRAY_RelayRouting.SHOTS)
				scale = level / 0.295;
			else if (kind == GRAY_RelayRouting.BLASTS)
				scale = level / 0.90;
			else if (kind == GRAY_RelayRouting.CRASHES)
				scale = Math.Sqrt(level / 0.36);
			else if (kind == GRAY_RelayRouting.SPLASH)
				scale = Math.Sqrt(level / 0.27);
			else if (kind == GRAY_RelayRouting.STRUCTURES)
				scale = level / 0.48;
			// Fade weak attacks into the noise floor without reducing strong peaks.
			scale *= GRAY_RadioExposure.AttackGain(level, m_Minimum[i]);
			int step = Math.ClampInt(Math.Round(63 * scale), 0, 63);
			if (!step)
				continue;
			messages.Insert((i + 1) | (step << 16));
			m_Valley[i] = 0;
			m_Refresh[i] = now + 650;
			m_Release[i] = now + 335;
			if (transient)
				m_Release[i] = now + 65;
			if (kind == GRAY_RelayRouting.SHOTS)
				m_Release[i] = now + 48;
		}

		if (!retry)
			return;
		if (!missing)
		{
			m_MissingChecks = 0;
			return;
		}

		m_MissingChecks++;
		if (m_MissingChecks == 3)
			GRAY_VoiceLog.Warn("relay.meters", string.Format("%1 of %2 event meters unavailable after three checks. Check EventMeters.conf and audio packs.", missing, m_SourceCatalog.Keys.Count()));
	}
}

// All radio routes on this listener share a fixed number of playback handles.
class GRAY_RelaySlot
{
	GRAY_EventReturn Owner;
	int Key;
	int Priority;
	int Command;
	float Started;

	int Score(float now)
	{
		if (Key < 0 && now > Started + 350)
			return 0;
		return Priority;
	}
}

class GRAY_RelayPool
{
	ref array<ref GRAY_RelaySlot> Slots = {};

	bool Reserve(GRAY_EventReturn owner, int key, int command, float now)
	{
		int priority = GRAY_RelayBatch.Rank(command);
		if (Slots.Count() >= 12)
		{
			int weakest = 0;
			int matching = 0;
			foreach (int i, GRAY_RelaySlot slot : Slots)
			{
				// A busy net may report the same nearby attack on several mics.
				// Only limit exact simultaneous repeats when all slots are occupied.
				if (key < 0 && slot.Key < 0 && slot.Owner != owner && slot.Command == command && now - slot.Started < 35)
				{
					matching++;
					if (matching >= 2)
						return false;
				}
				int candidate = slot.Score(now);
				int current = Slots[weakest].Score(now);
				if (candidate < current || (candidate == current && slot.Started < Slots[weakest].Started))
					weakest = i;
			}
			GRAY_RelaySlot victim = Slots[weakest];
			// Old one-shots may already be finished. Only protect recent attacks.
			if (victim.Score(now) > priority)
				return false;
			if (victim.Owner)
				victim.Owner.Drop(victim.Key);
			else
				Slots.Remove(weakest);
		}
		GRAY_RelaySlot next = new GRAY_RelaySlot();
		next.Owner = owner;
		next.Key = key;
		next.Priority = priority;
		next.Command = command;
		next.Started = now;
		Slots.Insert(next);
		return true;
	}

	void Release(GRAY_EventReturn owner, int key)
	{
		foreach (int i, GRAY_RelaySlot slot : Slots)
		{
			if (slot.Owner == owner && slot.Key == key)
			{
				Slots.Remove(i);
				return;
			}
		}
	}
}

class GRAY_EventReturn
{
	// Apply after microphone limiting so the same lift reaches every effect.
	protected static const float RETURN_GAIN = 1.25;
	ref GRAY_RelayPool Pool;
	ref GRAY_RelayReceiver Receiver = new GRAY_RelayReceiver();
	protected int m_iMotorCode;
	GRAY_EarRouting Ear;
	GRAY_SpeakerReceiver Speaker;
	protected int m_NextShot;
	protected int m_PlayFailures;
	// Only a successful start or a renewed loop counts as incoming audio.
	bool BatchPlayed;
	// One continuous motor per transmitting player, sharing the ordinary pool.
	protected static const int MOTOR_KEY = 1;
	protected int m_MotorIndex, m_MotorStep;
	protected float m_MotorUntil, m_MotorGain;
	protected float m_RefreshAt, m_Motion;
	protected GRAY_EarRouting m_MotorEar;
	protected AudioHandle m_Tail = AudioHandle.Invalid;
	protected float m_TailUntil;

	protected void CutTail()
	{
		if (m_Tail != AudioHandle.Invalid)
		{
			AudioSystem.TerminateSound(m_Tail);
			m_Tail = AudioHandle.Invalid;
		}
	}

	protected void FadeMotor(float now, float durationMs)
	{
		CutTail();
		if (m_Active.Contains(MOTOR_KEY))
		{
			m_Tail = m_Active.Get(MOTOR_KEY);
			m_TailUntil = now + durationMs;
			AudioSystem.TerminateSoundFadeOut(m_Tail, true, durationMs);
			m_Active.Remove(MOTOR_KEY);
		}
	}

	bool HasMotor()
	{
		return m_MotorUntil > 0;
	}

	//------------------------------------------------------------------------------------------------
	// PlayEvent has no per-handle signal setter. End old-ear tails and
	// rebuild a running loop without prolonging its original network lease.
	void SetEar(GRAY_EarRouting ear)
	{
		if (ear == Ear)
			return;
		Ear = ear;
		for (int i = m_Active.Count() - 1; i >= 0; i--)
		{
			int key = m_Active.GetKey(i);
			if (key != MOTOR_KEY)
				Drop(key);
		}
	}

	//------------------------------------------------------------------------------------------------
	void CheckMix(GRAY_EventCatalog catalog, IEntity body, float now, float gain, GRAY_EarRouting ear)
	{
		SetEar(ear);
		if (!HasMotor() || (gain == m_MotorGain && ear == m_MotorEar))
			return;
		float until = m_MotorUntil;
		bool restart = m_Active.Contains(MOTOR_KEY) && now < until;
		Drop(MOTOR_KEY);
		if (!restart)
			return;
		Apply(catalog, m_iMotorCode, body, now, gain);
		if (HasMotor())
			m_MotorUntil = until;
	}

	void ApplyBatch(GRAY_EventCatalog catalog, int a, int b, int c, int d, IEntity body, float now, float gain)
	{
		BatchPlayed = false;
		if (!GRAY_RelayBatch.Valid(catalog, a, b, c, d))
			return;
		Apply(catalog, a, body, now, gain);
		if (b != 0)
			Apply(catalog, b, body, now, gain);
		if (c != 0)
			Apply(catalog, c, body, now, gain);
		if (d != 0)
			Apply(catalog, d, body, now, gain);
	}
	protected ref map<int, AudioHandle> m_Active = new map<int, AudioHandle>();
	protected ref map<int, float> m_Started = new map<int, float>();

	// The sender's attenuated peak drives clipping independently of listening volume.
	protected float MicOverload(int step)
	{
		return Math.Clamp(step / 32.0, 0.0, 1.0);
	}

	void Apply(GRAY_EventCatalog catalog, int code, IEntity body, float now, float receiverGain = 1)
	{
		if (!body || !GRAY_EventCode.Valid(catalog, code))
			return;

		int i = GRAY_EventCode.Index(code);
		if (receiverGain <= 0)
			return;
		float left = 1;
		float right = 1;
		if (Speaker && !Speaker.Channels(body, left, right))
			return;
		int step = GRAY_RelayBatch.Rank(code);
		bool motor = catalog.Kind[i] == GRAY_RelayRouting.MOTOR;
		int key;
		if (motor)
		{
			key = MOTOR_KEY;
			if (step == 1)
			{
				if ((code >> 22) == 1 && m_Active.Contains(key))
				{
					FadeMotor(now, 800);
					m_MotorUntil = m_TailUntil;
				}
				else
					Drop(key);
				return;
			}

			m_iMotorCode = code;
			int quantized = code >> 22;
			float motion = Math.Max(0, quantized - 1) / 62.0;
			if (HasMotor() && (receiverGain != m_MotorGain || Ear != m_MotorEar))
				Drop(key);
			if (m_Active.Contains(key))
			{
				m_MotorUntil = now + 950;
				if (i == m_MotorIndex && Math.AbsInt(step - m_MotorStep) <= Math.Min(5, step * 0.12) && Math.AbsFloat(motion - m_Motion) < 0.13 && now < m_RefreshAt)
				{
					BatchPlayed = true;
					return;
				}
				// Crossfade consecutive takes, including adjacent RPM banks.
				// At most one outgoing take can coexist with the current motor.
				float fade = 360;
				if (motion < m_Motion)
					fade = 450;
				else if (motion > m_Motion)
					fade = 300;
				FadeMotor(now, fade);
			}
			m_Motion = motion;
			m_RefreshAt = now + Math.RandomFloat(1700, 3400);
		}
		else
		{
			m_NextShot--;
			key = m_NextShot;
		}
		if (!Pool)
			Pool = new GRAY_RelayPool();
		int priorityCode = code;
		if (motor)
			priorityCode = 2 << 16;
		if ((!motor || !HasMotor()) && !Pool.Reserve(this, key, priorityCode, now))
			return;
		vector mat[4];
		// This return is stereo. The listener's ear choice or the box sets its balance.
		CameraBase listener;
		if (GetGame().GetCameraManager())
			listener = GetGame().GetCameraManager().CurrentCamera();
		if (listener)
			listener.GetWorldTransform(mat);
		else
			body.GetWorldTransform(mat);
		AudioSystem.PlayEventInitialize(catalog.Files[i]);
		array<string> names = {"RelayEventGain"};
		// Vary each playback once, before receiver settings and ear routing.
		// Even consecutive impacts at the same encoded peak can sound different.
		float overload = MicOverload(step) * Math.RandomFloat(0.88, 1.0);
		float amplitude = (step / 63.0) * 0.70 * Math.RandomFloat(0.92, 1.08);
		if (motor)
		{
			amplitude = (0.15 * Math.Min(1.0, step / 36.0) + step * 0.0078) * Math.RandomFloat(0.92, 1.08);
		}
		else if (catalog.Kind[i] == GRAY_RelayRouting.BUMP)
			amplitude *= 0.95;
		else if (catalog.Kind[i] == GRAY_RelayRouting.SPLASH)
		{
			amplitude *= 1.9;
		}
		else if (catalog.Kind[i] == GRAY_RelayRouting.CRASHES || catalog.Events[i] == "SOUND_VEHICLE_DESTRUCTION")
		{
			// Short body strikes and vehicle destruction were buried by
			// the radio bandpass. Lift moderate hits, retaining the peak cap.
			amplitude *= 1.75;
		}
		else if (catalog.Kind[i] == GRAY_RelayRouting.BLASTS)
			amplitude *= 1.0 + 0.45 * Math.Clamp((step - 32.0) / 31.0, 0.0, 1.0);

		// Speaker pan can exceed unity near a loud box. The per-ear signal
		// only accepts 0..1, so put the common boost on the main level.
		float peak = Math.Max(1, Math.Max(left, right));
		if (peak > 1)
		{
			left /= peak;
			right /= peak;
		}
		// The event bus takes linear amplitude. Limit only the source.
		float eventGain = Math.Min(amplitude, 0.96) * RETURN_GAIN * receiverGain * Gray_VoiceSlider.EarGain(Ear) * peak;
		if (Ear == GRAY_EarRouting.RIGHT)
			left = 0;
		if (Ear == GRAY_EarRouting.LEFT)
			right = 0;
		array<float> values = {eventGain};
		if (i < GRAY_EventCatalog.BUILTIN_COUNT)
		{
			eventGain *= Receiver.Prepare(left, right, overload, !Speaker && Ear == GRAY_EarRouting.CENTER);
			if (eventGain <= 0)
			{
				Drop(key);
				return;
			}
			values[0] = eventGain;
		}
		else
		{
			// Companion audio projects still own their original signal pins.
			names.Insert("GRAY_ReturnLeft");
			names.Insert("GRAY_ReturnRight");
			names.Insert("GRAY_MicOverload");
			values.Insert(left);
			values.Insert(right);
			values.Insert(overload);
		}
		if (motor && catalog.Files[i] == GRAY_MotorSounds.FILE)
		{
			// A pitch multiplier follows revs within each recording's range.
			float center = 0.5;
			int bank;
			if (i >= 186)
			{
				bank = (i - 186) % 2;
				center = bank;
			}
			else if (i >= 147 && i <= 182)
			{
				bank = (i - 147) % 3;
				center = bank * 0.46;
			}
			names.Insert("GRAY_MotorPitch");
			values.Insert(1 + (m_Motion - center) * 0.18 + Math.RandomFloat(-0.027, 0.027));
		}
		// Native sample selection needs signals the event meter cannot export.
		// Use representative values and retain the measured event gain.
		switch (catalog.Kind[i])
		{
			case GRAY_RelayRouting.PASSES:
			case GRAY_RelayRouting.FLYBYS:
				names.Insert("Speed");
				values.Insert(800);
				break;
			case GRAY_RelayRouting.STRIKES:
				names.Insert("Surface");
				values.Insert(7310);
				names.Insert("impactSpeed");
				values.Insert(824.5);
				break;
			case GRAY_RelayRouting.CRASHES:
				names.Insert("CollisionDM");
				// Native banks have different light / medium / heavy thresholds.
				float damage = step * Math.RandomFloat(1000, 1100);
				if (i >= 100 && i <= 103)
					damage *= 0.18;
				else if (i >= 104 && i <= 111)
					damage *= 1.35;
				values.Insert(damage);
				names.Insert("ImpactSurface");
				// The relay has no material ID. Use the hard-contact bank.
				// 9000 is the native silence/flesh boundary.
				values.Insert(1000);
				break;
			case GRAY_RelayRouting.STRUCTURES:
				names.Insert("EntitySize");
				values.Insert(40000);
				break;
		}
		AudioHandle h = AudioSystem.PlayEvent(catalog.Files[i], catalog.Events[i], mat, names, values);
		if (h != AudioHandle.Invalid)
		{
			BatchPlayed = true;
			m_PlayFailures = 0;
			if (motor)
			{
				m_MotorIndex = i;
				m_MotorStep = step;
				m_MotorUntil = now + 950;
				m_MotorGain = receiverGain;
				m_MotorEar = Ear;
			}
			m_Started.Set(key, now);
			m_Active.Set(key, h);
		}
		else
		{
			// Very quiet returns can be culled normally by the engine.
			if (eventGain >= 0.01)
			{
				m_PlayFailures++;
				if (m_PlayFailures == 3)
				{
					GRAY_VoiceLog.Warn("relay.playback", string.Format("Three audible playback requests failed. Last event=%1 index=%2 step=%3. Check audio resources and voice limits.", catalog.Events[i], i, step));
					m_PlayFailures = 0;
				}
			}
			Drop(key);
		}
	}

	void Drop(int i)
	{
		if (i == MOTOR_KEY)
		{
			CutTail();
			m_MotorUntil = 0;
		}
		if (Pool)
			Pool.Release(this, i);
		if (m_Active.Contains(i))
		{
			AudioHandle h = m_Active.Get(i);
			if (i == MOTOR_KEY)
				AudioSystem.TerminateSoundFadeOut(h, true, 45);
			else
				AudioSystem.TerminateSound(h);
			m_Active.Remove(i);
		}
		m_Started.Remove(i);
	}

	bool Playing()
	{
		return HasMotor() || !m_Active.IsEmpty();
	}

	void Tick(float now, bool audible)
	{
		if (HasMotor())
		{
			if (now >= m_TailUntil)
				CutTail();
			if (!audible || now >= m_MotorUntil)
				Drop(MOTOR_KEY);
			else if (GetGame().GetCameraManager())
			{
				CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
				if (camera)
				{
					vector transform[4];
					camera.GetWorldTransform(transform);
					if (m_Active.Contains(MOTOR_KEY))
						AudioSystem.SetSoundTransformation(m_Active.Get(MOTOR_KEY), transform);
					if (m_Tail != AudioHandle.Invalid)
						AudioSystem.SetSoundTransformation(m_Tail, transform);
				}
			}
		}
		for (int p = m_Active.Count()-1; p >= 0; --p)
		{
			int key = m_Active.GetKey(p);
			if (key == MOTOR_KEY)
				continue;
			// IsSoundPlayed means playback has finished, including an expired handle.
			// A live gunshot can still have a long audible tail after 250 ms.
			float elapsed = now - m_Started.Get(key);
			if (!audible || elapsed > 8000 || (elapsed > 250 && AudioSystem.IsSoundPlayed(m_Active.Get(key))))
				Drop(key);
		}
	}
}

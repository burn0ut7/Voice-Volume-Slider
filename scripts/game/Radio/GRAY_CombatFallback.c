// The native firing callback has no global invoker. These two script subclasses
// implement OnFired without forwarding to the native base. Keep their behavior
// and feed the single local PTT observer only while an ordinary radio is keyed.
modded class SCR_MuzzleEffectComponent
{
	override void OnFired(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)
	{
		super.OnFired(effectEntity, muzzle, projectileEntity);
		if (GRAY_CombatFallback.Active)
			GRAY_CombatFallback.Active.Fired(muzzle, effectEntity);
	}
}

modded class SCR_OptimizedMuzzleEffectComponent
{
	override void OnFired(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)
	{
		super.OnFired(effectEntity, muzzle, projectileEntity);
		if (GRAY_CombatFallback.Active)
			GRAY_CombatFallback.Active.Fired(muzzle, effectEntity);
	}
}

class GRAY_CombatFallback
{
	static GRAY_CombatFallback Active;
	protected IEntity m_Body;
	protected int m_Shot, m_Blast;
	protected float m_ShotAt, m_BlastAt, m_LastShot, m_LastBlast;
	protected bool m_BlastReady;
	protected bool m_ImpactReady;
	protected int m_Impact;
	protected float m_ImpactAt, m_LastImpact;

	void Begin(IEntity body)
	{
		m_Body = body;
		m_Shot = 0;
		m_Blast = 0;
		m_LastShot = -1000;
		m_LastBlast = -1000;
		// Ignore an explosion already decaying when the radio opens.
		m_BlastReady = ExplosionMeter() < 0.055;
		m_Impact = 0;
		m_LastImpact = -1000;
		m_ImpactReady = ImpactMeter() < 0.06;
		Active = this;
	}

	void End()
	{
		if (Active == this)
			Active = null;
		m_Body = null;
	}

	// A hit can arrive via physics, the shared mix and a specific sound.
	// Keep one pending fallback until the native attack has had time to win.
	void ChassisImpact(int eventIndex, int step, float now)
	{
		if (now - m_LastImpact < 300)
			return;
		if (!m_Impact)
			m_ImpactAt = now;
		m_Impact = (eventIndex + 1) | (Math.ClampInt(m_Impact >> 16, step, 63) << 16);
		m_ImpactReady = false;
	}

	protected float ImpactMeter()
	{
		return AudioSystem.GetVariableValue("Vehicles_Impacts", GRAY_MotorPickup.GLOBALS);
	}

	protected float ExplosionMeter()
	{
		return AudioSystem.GetVariableValue("Explosions_SubMix", GRAY_MotorPickup.GLOBALS);
	}

	void Fired(BaseMuzzleComponent muzzle, IEntity source)
	{
		if (!m_Body || !muzzle)
			return;
		if (!source)
			source = muzzle.GetOwner();
		if (!source)
			return;
		float distance = vector.Distance(source.GetOrigin(), m_Body.GetOrigin());
		int index = 25;
		float radius = 38;
		float strength = 0.87;
		if (muzzle.IsMuzzleSuppressed())
		{
			index = 34;
			radius = 9;
			strength = 0.38;
		}
		if (distance >= radius)
			return;
		int step = Math.ClampInt(Math.Round(63 * strength * (1 - distance / radius)), 1, 63);
		if (step < 6 || step <= (m_Shot >> 16))
			return;
		if (!m_Shot)
			m_ShotAt = GetGame().GetWorld().GetWorldTime();
		m_Shot = (index + 1) | (step << 16);
	}

	void Poll(GRAY_EventCatalog catalog, float now, array<int> codes)
	{
		// A measured native attack takes priority over the fallback. Coalesce
		// muzzle attachments and use a short grace period for sound propagation.
		foreach (int code : codes)
		{
			int kind = catalog.Kind[GRAY_EventCode.Index(code)];
			if (kind == GRAY_RelayRouting.SHOTS)
				m_LastShot = now;
			if (kind == GRAY_RelayRouting.CRASHES)
				m_LastImpact = now;
			if (kind == GRAY_RelayRouting.BLASTS)
				m_LastBlast = now;
		}
		if (m_Shot && now >= m_ShotAt + 95)
		{
			if (m_LastShot < m_ShotAt - 55)
				codes.Insert(m_Shot);
			m_Shot = 0;
		}

		// Unmapped vehicle projects can still feed the native impact bus.
		// Prefer a measured vehicle-specific attack over a generic body hit.
		float impact = ImpactMeter();
		if (impact < 0.06)
			m_ImpactReady = true;
		if (m_ImpactReady && impact >= 0.16 && !m_Impact)
		{
			ChassisImpact(100, Math.ClampInt(Math.Round(impact * 80), 1, 63), now);
		}
		if (m_Impact && now >= m_ImpactAt + 110)
		{
			if (m_LastImpact < m_ImpactAt - 300 && m_LastBlast < m_ImpactAt - 150)
			{
				codes.Insert(m_Impact);
				m_LastImpact = now;
			}
			m_Impact = 0;
		}

		float level = ExplosionMeter();
		if (level < 0.055)
			m_BlastReady = true;
		if (m_BlastReady && level >= 0.19 && !m_Blast)
		{
			m_BlastAt = now;
			m_BlastReady = false;
			m_Blast = 37 | (Math.ClampInt(Math.Round(level * 70), 1, 63) << 16);
		}
		if (m_Blast && now >= m_BlastAt + 100)
		{
			if (m_LastBlast < m_BlastAt - 180)
				codes.Insert(m_Blast);
			m_Blast = 0;
		}
	}
}

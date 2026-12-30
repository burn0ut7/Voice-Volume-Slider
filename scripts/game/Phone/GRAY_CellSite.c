//! Optional cellular infrastructure. Placing the first site opts this world into
//! coverage checks. Removing the last one is an outage, never a global fallback.
[ComponentEditorProps(category: "Voice Slider", description: "GSM 900 serving site")]
class GRAY_CellSiteClass : ScriptComponentClass
{
}

class GRAY_CellSite : ScriptComponent
{
	[Attribute("30", UIWidgets.EditBox, "Antenna height above the site origin in metres (30 to 200).")]
	protected float m_fHeight;

	[Attribute("43", UIWidgets.EditBox, "Base station transmit EIRP in dBm, including feed and antenna gain.")]
	protected float m_fEIRP;

	[Attribute("9", UIWidgets.EditBox, "Net receive antenna gain at the base in dBi.")]
	protected float m_fReceiveGain;

	[Attribute("10", UIWidgets.EditBox, "Link reserve in dB for penetration, shadow and interference.")]
	protected float m_fReserve;

	[Attribute("1", UIWidgets.CheckBox, "Site starts powered.")]
	protected bool m_bOnline;

	[Attribute("", UIWidgets.EditBox, "Optional named tower or power source. Losing it disables this site.")]
	protected string m_sSupply;

	protected GRAY_CellNetwork m_Network;
	protected IEntity m_Supply;
	protected DamageManagerComponent m_Damage;
	protected DamageManagerComponent m_Power;
	protected float m_fMarginKm;
	protected float m_fSlope;
	protected float m_fMast;
	protected vector m_Point;
	static const float UPLINK_MHZ = 902.5;
	static const float DOWNLINK_MHZ = 947.5;
	static const float MOBILE_DBM = 33;
	static const float MOBILE_SENSITIVITY = -102;
	static const float BASE_SENSITIVITY = -104;
	static const float MAX_METRES = 20000;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer())
			GetGame().GetCallqueue().Call(Register);
	}

	//------------------------------------------------------------------------------------------------
	protected void Register()
	{
		GRAY_PhoneExchange exchange = GRAY_PhoneExchange.Get();
		if (exchange && GetOwner() && !GetOwner().IsDeleted())
			Connect(exchange.Cells);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Register);
		if (m_Network)
			m_Network.Remove(this);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Median loss at one kilometre, small/medium-city Hata with a 1.5 m mobile.
	static float ReferenceLoss(float mhz, float height)
	{
		float band = Math.Log10(mhz);
		float correction = (1.1 * band - 0.7) * 1.5 - (1.56 * band - 0.8);
		return 69.55 + 26.16 * band - 13.82 * Math.Log10(height) - correction;
	}

	//------------------------------------------------------------------------------------------------
	protected void Connect(GRAY_CellNetwork network)
	{
		if (!network || m_Network || !Replication.IsServer())
			return;
		IEntity owner = GetOwner();
		m_Point = owner.GetOrigin();
		m_Damage = DamageManagerComponent.Cast(owner.FindComponent(DamageManagerComponent));
		if (!m_sSupply.IsEmpty())
		{
			m_Supply = owner.GetWorld().FindEntityByName(m_sSupply);
			if (m_Supply)
				m_Power = DamageManagerComponent.Cast(m_Supply.FindComponent(DamageManagerComponent));
		}
		m_fMast = Math.Clamp(m_fHeight, 30, 200);
		float up = MOBILE_DBM + m_fReceiveGain - BASE_SENSITIVITY - ReferenceLoss(UPLINK_MHZ, m_fMast);
		float down = m_fEIRP - MOBILE_SENSITIVITY - ReferenceLoss(DOWNLINK_MHZ, m_fMast);
		m_fMarginKm = Math.Min(up, down) - Math.Max(0, m_fReserve);
		m_fSlope = 44.9 - 6.55 * Math.Log10(m_fMast);
		m_Network = network;
		network.Add(this);
	}

	//------------------------------------------------------------------------------------------------
	void SetOnline(bool online)
	{
		if (!Replication.IsServer() || m_bOnline == online)
			return;
		m_bOnline = online;
		if (m_Network)
			m_Network.Changed();
	}

	//------------------------------------------------------------------------------------------------
	bool Online()
	{
		if (!m_bOnline || !GetOwner() || GetOwner().IsDeleted() || (m_Damage && m_Damage.IsDestroyed()))
			return false;
		if (m_sSupply.IsEmpty())
			return true;
		return m_Supply && !m_Supply.IsDeleted() && (!m_Power || !m_Power.IsDestroyed());
	}

	//------------------------------------------------------------------------------------------------
	//! Link budget only. The network selects powered towers once per survey
	//! time. Join the free-space slope to Hata at one kilometre.
	float OpenMargin(vector at)
	{
		float d2 = vector.DistanceSq(m_Point + Vector(0, m_fMast, 0), at);
		if (d2 > MAX_METRES * MAX_METRES)
			return -1000;
		float slope = m_fSlope;
		if (d2 < 1000000)
			slope = 20;
		return m_fMarginKm - 0.5 * slope * Math.Log10(Math.Max(1, d2) * 0.000001);
	}

	//------------------------------------------------------------------------------------------------
	//! Use the dominant terrain obstruction only on competitive links.
	float Ridge(vector at)
	{
		BaseWorld world = GetOwner().GetWorld();
		vector mast = m_Point + Vector(0, m_fMast, 0);
		vector delta = at - mast;
		float distance = delta.Length();
		int steps = Math.ClampInt(Math.Ceil(distance / 100), 2, 32);
		float peak = GRAY_RadioPath.KNIFE_CLEAR;
		float scale = 2 * DOWNLINK_MHZ / (299.792458 * Math.Max(1, distance));
		for (int i = 1; i < steps; i++)
		{
			float fraction = i * 1.0 / steps;
			vector sample = mast + delta * fraction;
			float height = world.GetSurfaceY(sample[0], sample[2]) - sample[1];
			// Keep partial Fresnel obstruction below the sight line. KnifeLoss
			// is already zero once the path has enough clearance.
			peak = Math.Max(peak, height * Math.Sqrt(scale / (fraction * (1 - fraction))));
		}
		return GRAY_RadioPath.KnifeLoss(peak);
	}
}

//! Owned by a physical line. No terrain sampler, timers or RPCs for idle phones.
class GRAY_CellAttachment
{
	GRAY_CellSite Serving;
	vector Last;
	float Margin;
	float Next;
	int SiteRevision;
	bool Covered;
}

class GRAY_CellNetwork
{
	protected ref array<GRAY_CellSite> m_Sites = {};
	protected ref array<GRAY_CellSite> m_Online = {};
	protected float m_fSurveyTime = -1;
	protected bool m_bRequired;
	protected int m_iRevision;
	static const float HANDOVER_DB = 3;
	static const float STATIONARY_MS = 1000;
	static const float MOVEMENT_SQ = 4 * 4;
	int Surveys, Candidates, Profiles, Handovers, Outages;

	//------------------------------------------------------------------------------------------------
	void Add(GRAY_CellSite site)
	{
		if (!site || m_Sites.Contains(site))
			return;
		m_bRequired = true;
		m_Sites.Insert(site);
		Changed();
	}

	//------------------------------------------------------------------------------------------------
	void Remove(GRAY_CellSite site)
	{
		m_Sites.RemoveItem(site);
		Changed();
	}

	//------------------------------------------------------------------------------------------------
	void Changed()
	{
		m_iRevision++;
		m_fSurveyTime = -1;
	}

	//------------------------------------------------------------------------------------------------
	bool Available(GRAY_PhoneLine line, float now, bool immediate = false)
	{
		if (!m_bRequired)
			return true;
		if (!line || !line.Device)
			return false;
		if (!line.Cell)
			line.Cell = new GRAY_CellAttachment();
		return SelectSite(line.Cell, line.Position(), now, immediate);
	}

	//------------------------------------------------------------------------------------------------
	bool SelectSite(GRAY_CellAttachment state, vector at, float now, bool immediate = false)
	{
		if (!m_bRequired)
			return true;
		if (!immediate && state.SiteRevision == m_iRevision && now < state.Next
			&& (!state.Covered || (state.Serving && state.Serving.Online())) && vector.DistanceSq(at, state.Last) < MOVEMENT_SQ)
			return state.Covered;

		Surveys++;
		int previousCandidates = Candidates;
		int previousProfiles = Profiles;
		GRAY_CellSite serving = state.Serving;
		GRAY_CellSite best;
		float margin = -1000;
		// All lines in the exchange share one world timestamp. Power, damage
		// and supply are site properties. Never share the handset's RF result.
		if (immediate || m_fSurveyTime != now)
		{
			m_Online.Clear();
			foreach (GRAY_CellSite tower : m_Sites)
			{
				if (tower && tower.Online())
					m_Online.Insert(tower);
			}
			m_fSurveyTime = now;
		}
		bool evaluateServing = serving && m_Online.Contains(serving) && serving.Online();
		if (evaluateServing)
		{
			margin = serving.OpenMargin(at);
			if (margin >= 0)
			{
				Profiles++;
				margin -= serving.Ridge(at);
				if (margin >= 0)
					best = serving;
			}
		}
		foreach (GRAY_CellSite site : m_Online)
		{
			if (!site || site == serving)
				continue;
			Candidates++;
			float candidate = site.OpenMargin(at);
			float threshold;
			if (best)
			{
				threshold = margin;
				if (best == serving)
					threshold += HANDOVER_DB;
			}
			if (candidate < threshold)
				continue;
			Profiles++;
			candidate -= site.Ridge(at);
			// A supply may have been destroyed later in this same frame.
			if (candidate >= threshold && site.Online())
			{
				best = site;
				margin = candidate;
			}
		}
		if (state.Covered && !best)
			Outages++;
		if (best && serving && best != serving)
			Handovers++;
		GRAY_ServiceWindow window = GRAY_ServiceWindow.Get();
		if (window)
		{
			window.Surveys++;
			window.Candidates += Candidates - previousCandidates;
			window.Profiles += Profiles - previousProfiles;
			if (best && serving && best != serving)
				window.Handovers++;
			if (state.Covered && !best)
				window.Outages++;
		}
		state.Last = at;
		state.SiteRevision = m_iRevision;
		state.Next = now + STATIONARY_MS;
		state.Serving = best;
		state.Margin = margin;
		state.Covered = best != null;
		return state.Covered;
	}
}

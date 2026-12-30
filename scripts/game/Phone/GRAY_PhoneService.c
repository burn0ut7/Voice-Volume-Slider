enum GRAY_EPhoneService
{
	DISPATCH,
	LISTENING_POST
}

//! A mission number is a routing address, never a password. Server policy
//! admits a particular holder and handset for the life of their connection.
[ComponentEditorProps(category: "Voice Slider", description: "Private dispatch or a listen-only field receiver")]
class GRAY_PhoneServiceClass : ScriptComponentClass
{
}

class GRAY_PhoneService : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, "Unique service number, 1 to 6 digits. Dial from a V60.")]
	protected string m_sNumber;

	[Attribute("DISPATCH", UIWidgets.EditBox, "Label on the connected phone.")]
	protected string m_sLabel;

	[Attribute("0", UIWidgets.ComboBox, "Conference or listen-only monitoring", "", ParamEnumArray.FromEnum(GRAY_EPhoneService))]
	protected int m_iKind;

	[Attribute("", UIWidgets.EditBox, "Required faction key. With no faction or SIM list, only explicit server grants work.")]
	protected string m_sFaction;

	[Attribute("", UIWidgets.EditBox, "Optional comma-separated SIM numbers. If faction is set, both checks apply.")]
	protected string m_sNumbers;

	[Attribute("8", UIWidgets.EditBox, "Concurrent connections (1 to 128).")]
	protected int m_iCapacity;

	[Attribute("", UIWidgets.EditBox, "Listening post only. Exact world name of a standalone field radio, or leave empty for this entity.")]
	protected string m_sRadio;

	[Attribute("1", UIWidgets.EditBox, "Listening post dial, counting from 1.")]
	protected int m_iChannel;

	[Attribute("1", UIWidgets.CheckBox, "Service starts online.")]
	protected bool m_bOnline;

	protected GRAY_PhoneExchange m_Exchange;
	protected ref set<string> m_Numbers = new set<string>();
	protected ref map<int, ref GRAY_ServiceGrant> m_Grants = new map<int, ref GRAY_ServiceGrant>();
	protected BaseRadioComponent m_Radio;
	protected ref GRAY_MonitorSample m_Sample;
	protected DamageManagerComponent m_Damage, m_RadioDamage;
	protected bool m_bRestricted;
	protected bool m_bValid;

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
		if (m_Exchange || !GetOwner() || GetOwner().IsDeleted() || !Replication.IsServer())
			return;
		m_bValid = GRAY_PhoneText.Number(m_sNumber) && m_sNumber.Length() <= 6;
		m_bRestricted = !m_sNumbers.IsEmpty();
		if (m_bRestricted)
		{
			array<string> numbers = {};
			m_sNumbers.Split(",", numbers, false);
			foreach (string number : numbers)
			{
				number.TrimInPlace();
				if (!GRAY_PhoneText.Number(number))
					m_bValid = false;
				else
					m_Numbers.Insert(number);
			}
			if (m_Numbers.IsEmpty())
				m_bValid = false;
		}
		m_Damage = DamageManagerComponent.Cast(GetOwner().FindComponent(DamageManagerComponent));
		if (Monitor())
		{
			IEntity site = GetOwner();
			if (!m_sRadio.IsEmpty())
				site = site.GetWorld().FindEntityByName(m_sRadio);
			if (site)
			{
				m_Radio = BaseRadioComponent.Cast(site.FindComponent(BaseRadioComponent));
				m_RadioDamage = DamageManagerComponent.Cast(site.FindComponent(DamageManagerComponent));
			}
		}
		m_Exchange = GRAY_PhoneExchange.Get();
		if (m_Exchange && GRAY_PhoneText.Number(m_sNumber) && m_sNumber.Length() <= 6)
			m_Exchange.RegisterService(this);
		if (!m_bValid || (Monitor() && !m_Radio))
			GRAY_VoiceLog.Warn("services.config", "Unavailable phone service. Check the short number, SIM list and receiver name.");
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Register);
		if (m_Exchange)
			m_Exchange.RemoveService(this);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	bool Monitor()
	{
		return m_iKind == GRAY_EPhoneService.LISTENING_POST;
	}

	//------------------------------------------------------------------------------------------------
	string Number()
	{
		return m_sNumber;
	}

	//------------------------------------------------------------------------------------------------
	string Label()
	{
		return GRAY_PhoneText.Clean(m_sLabel, GRAY_PhoneText.MAX_NAME);
	}

	//------------------------------------------------------------------------------------------------
	int Capacity()
	{
		return Math.ClampInt(m_iCapacity, 1, 128);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MonitorSample Sample()
	{
		if (!m_Sample)
			m_Sample = new GRAY_MonitorSample();
		return m_Sample;
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver Receiver()
	{
		if (!Monitor() || !m_Radio || !m_Radio.GetOwner() || m_Radio.GetOwner().IsDeleted()
			|| (m_RadioDamage && m_RadioDamage.IsDestroyed()) || m_iChannel < 1 || m_iChannel > m_Radio.TransceiversCount())
			return null;
		IEntity item = m_Radio.GetOwner();
		InventoryItemComponent inventory = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (item.GetParent() || (inventory && inventory.GetParentSlot()))
			return null;
		BaseTransceiver dial = m_Radio.GetTransceiver(m_iChannel - 1);
		if (GRAY_MonitorReceiver.FieldDial(dial) && m_Radio.IsPowered() && !dial.IsMuted())
			return dial;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	void SetOnline(bool online)
	{
		if (!Replication.IsServer() || m_bOnline == online)
			return;
		m_bOnline = online;
		if (!online && m_Exchange)
			m_Exchange.CloseService(this);
	}

	//------------------------------------------------------------------------------------------------
	//! Membership decisions are server-side only. A grant is scoped to this
	//! controller and this life. Negative entries also override faction access.
	void SetMember(SCR_PlayerController pc, bool allow)
	{
		if (!Replication.IsServer() || !pc || pc.GetPlayerId() <= 0 || !pc.GetControlledEntity())
			return;
		// Prune expired lives on administrative changes, never on every
		// member's call tick. An ID alone cannot transfer a grant on rejoin.
		for (int i = m_Grants.Count() - 1; i >= 0; i--)
		{
			GRAY_ServiceGrant prior = m_Grants.GetElement(i);
			if (!prior.Player || !prior.Body || prior.Player.GetControlledEntity() != prior.Body)
				m_Grants.Remove(m_Grants.GetKey(i));
		}
		GRAY_ServiceGrant grant = new GRAY_ServiceGrant();
		grant.Player = pc;
		grant.Body = pc.GetControlledEntity();
		grant.Allow = allow;
		m_Grants.Set(pc.GetPlayerId(), grant);
		if (!allow && m_Exchange)
			m_Exchange.CloseService(this, pc);
	}

	//------------------------------------------------------------------------------------------------
	bool Permits(SCR_PlayerController pc, GRAY_PhoneLine line)
	{
		if (!Replication.IsServer() || !m_bOnline || !m_bValid || !pc || !line || !GetOwner()
			|| GetOwner().IsDeleted() || (m_Damage && m_Damage.IsDestroyed()))
			return false;
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(pc.GetControlledEntity());
		if (!body || GRAY_SpectatorVoice.Active(body) || !body.GetCharacterController()
			|| body.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return false;
		GRAY_ServiceGrant grant = m_Grants.Get(pc.GetPlayerId());
		if (grant && grant.Player == pc && grant.Body == body)
			return grant.Allow;
		if (!m_sFaction.IsEmpty() && (!body.GetFaction() || body.GetFaction().GetFactionKey() != m_sFaction))
			return false;
		if (m_bRestricted)
			return m_Numbers.Contains(line.Number);
		return !m_sFaction.IsEmpty();
	}
}

class GRAY_ServiceGrant
{
	SCR_PlayerController Player;
	IEntity Body;
	bool Allow;
}

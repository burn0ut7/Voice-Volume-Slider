//! The V60 is an alternative held item for the existing charge action.
//! The action keeps the stock context, duration, reach, alignment and use animation.
modded class SCR_ArmExplosiveChargeWithRemoteFuzeAction
{
	protected GRAY_V60Component m_GRAYSelectedPhone;
	protected GRAY_V60Component m_GRAYPendingPhone;

	//------------------------------------------------------------------------------------------------
	protected GRAY_V60Component GRAY_HeldPhone(IEntity user)
	{
		ChimeraCharacter body = ChimeraCharacter.Cast(user);
		if (!body)
			return null;
		CharacterControllerComponent cc = body.GetCharacterController();
		if (!cc || cc.IsChangingItem())
			return null;
		IEntity item = cc.GetAttachedGadgetAtLeftHandSlot();
		if (!item)
			return null;
		return GRAY_V60Component.Cast(item.FindComponent(GRAY_V60Component));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		m_GRAYSelectedPhone = null;
		if (super.CanBeShownScript(user))
			return true;
		if (m_bInProgress || !m_ChargeComp || !m_ChargeComp.GetTrigger())
			return false;
		GRAY_V60Component phone = GRAY_HeldPhone(user);
		if (!phone || !phone.CanConnect() || SCR_ScriptedUserAction.IsUserPlayingBlockingAnimation(ChimeraCharacter.Cast(user)))
			return false;
		m_GRAYSelectedPhone = phone;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_GRAYSelectedPhone)
			return super.GetActionNameScript(outName);
		UIInfo info = GetUIInfo();
		if (!info)
			return false;
		outName = WidgetManager.Translate(info.GetName(), "Motovola V60");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		GRAY_V60Component phone = GRAY_HeldPhone(user);
		if (!phone)
			return super.CanBePerformedScript(user);
		if (!phone.CanConnect() || m_bInProgress || !m_ChargeComp || !m_ChargeComp.GetRplId().IsValid())
			return false;
		if (m_ChargeComp.GetUsedFuzeType() != SCR_EFuzeType.NONE)
		{
			SetCannotPerformReason(m_sDifferentFuzeInUseText);
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GRAY_V60Component phone = GRAY_HeldPhone(pUserEntity);
		if (!phone)
		{
			super.PerformAction(pOwnerEntity, pUserEntity);
			return;
		}
		if (m_bInProgress || !m_ChargeComp || pOwnerEntity != GetOwner() || m_ChargeComp.GetUsedFuzeType() != SCR_EFuzeType.NONE)
			return;
		m_ActionUser = ChimeraCharacter.Cast(pUserEntity);
		m_HeldDetonatorComp = null;
		m_GRAYPendingPhone = phone;
		if (m_sUseItemCommandName.IsEmpty())
			ProcesFinished(GetOwner(), true, null);
		else
			AnimateUsage(pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override void ProcesFinished(IEntity item, bool successful, ItemUseParameters animParams)
	{
		GRAY_V60Component phone = m_GRAYPendingPhone;
		m_GRAYPendingPhone = null;
		super.ProcesFinished(item, successful, animParams);
		if (!phone || !successful || !Replication.IsServer() || !m_ActionUser || !m_ChargeComp)
			return;
		PlayerManager players = GetGame().GetPlayerManager();
		int id = players.GetPlayerIdFromControlledEntity(m_ActionUser);
		SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
		GRAY_PhoneExchange exchange = GRAY_PhoneExchange.Get();
		if (exchange && pc)
			exchange.Attach(pc, phone.Line(), m_ChargeComp);
	}
}

// Bind one action per service to exterior door, trunk or custom contexts.
class GRAY_ExternalRadioAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.CheckBox, "Connect the rack instead of the intercom")]
	protected bool m_bRack;

	protected GRAY_VehicleStation m_Station;

	//------------------------------------------------------------------------------------------------
	protected bool UsingHeadset(IEntity user)
	{
		SCR_VoNComponent voice = GRAY_AudioLead.Wearer(user);
		if (!voice || !m_Station || voice.GRAY_ExternalStation() != m_Station)
			return false;
		return voice.GRAY_PluggedInto(voice.GRAY_ResolveVehicleRadio(true, user));
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Station = GRAY_VehicleStation.Resolve(pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		bool connected;
		PlayerController pc = GetGame().GetPlayerController();
		if (pc && pc.GetControlledEntity())
		{
			SCR_VoNComponent voice = SCR_VoNComponent.Cast(pc.GetControlledEntity().FindComponent(SCR_VoNComponent));
			if (voice && voice.GRAY_ExternalStation() == m_Station)
			{
				connected = voice.GRAY_OnIntercom();
				if (m_bRack)
					connected = voice.GRAY_ExternalRack();
			}
		}
		outName = "Connect to ";
		if (connected)
			outName = "Disconnect from ";
		if (m_bRack)
			outName += "vehicle rack";
		else
			outName += "intercom";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !m_Station || CompartmentAccessComponent.GetVehicleIn(user) || GRAY_SpectatorVoice.Active(user))
			return false;
		if (user == SCR_PlayerController.GetLocalControlledEntity() && GRAY_FixedPanel.AtSocket(GetOwner()))
			return false;
		if (m_bRack)
			return m_Station.AllowsExternalRack() && !UsingHeadset(user);
		return m_Station.AllowsExternalIntercom();
	}

	protected UserActionContext NearestPoint(IEntity user)
	{
		ActionsManagerComponent manager = GetActionsManager();
		if (!manager || !m_Station || !user)
			return null;
		array<UserActionContext> contexts = {};
		manager.GetContextList(contexts);
		UserActionContext best;
		float limit = Math.Min(m_Station.CableLength, 2.5);
		foreach (UserActionContext point : contexts)
		{
			if (!point || GetContextIndex(point.GetContextName()) < 0)
				continue;
			float distance = vector.Distance(user.GetOrigin(), point.GetOrigin());
			if (distance > limit)
				continue;
			limit = distance;
			best = point;
		}
		return best;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user) && NearestPoint(user) != null;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || pOwnerEntity != GetOwner() || !CanBeShownScript(pUserEntity))
			return;
		UserActionContext point = NearestPoint(pUserEntity);
		if (!point)
			return;
		PlayerManager players = GetGame().GetPlayerManager();
		int id = players.GetPlayerIdFromControlledEntity(pUserEntity);
		if (id <= 0)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(id));
		if (pc && pc.GetControlledEntity() == pUserEntity)
			pc.GRAY_ConnectOutside(m_Station, point, m_bRack);
	}

	override bool CheckOnServerFirstScript()
	{
		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}

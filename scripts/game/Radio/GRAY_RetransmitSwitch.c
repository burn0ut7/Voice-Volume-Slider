// One physical switch on the paired station. Native user-action replication
// identifies the operator. Server validation also protects stale actions.
class GRAY_RetransmitSwitch : ScriptedUserAction
{
	protected BaseRadioComponent Radio()
	{
		IEntity owner = GetOwner();
		if (!owner || !owner.FindComponent(GRAY_Retransmitter))
			return null;
		return BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
	}

	static string Label(int reason)
	{
		switch (reason)
		{
			case GRAY_ESiteFault.READY: return "linked";
			case GRAY_ESiteFault.OFF: return "off";
			case GRAY_ESiteFault.STOPPED: return "set unavailable";
			case GRAY_ESiteFault.UNSUITABLE: return "simulation disabled";
			case GRAY_ESiteFault.NO_NET: return "no network";
			case GRAY_ESiteFault.ANTENNA: return "check cables";
			case GRAY_ESiteFault.CHANNEL: return "check frequencies";
			case GRAY_ESiteFault.ISOLATION: return "separate antennas";
			case GRAY_ESiteFault.IMAGE: return "receiver interference";
			case GRAY_ESiteFault.BAND: return "outside antenna or radio band";
		}
		return "check installation";
	}

	override bool GetActionNameScript(out string outName)
	{
		BaseRadioComponent radio = Radio();
		if (!radio || radio.TransceiversCount() != 2)
			return false;
		string verb = "Turn on";
		if (radio.IsPowered())
			verb = "Turn off";
		GRAY_Retransmitter site = GRAY_Retransmitter.Cast(GetOwner().FindComponent(GRAY_Retransmitter));
		string status = Label(site.Fault());
		if (site.Fault() == GRAY_ESiteFault.READY)
		{
			if (site.Direction() == 1)
				status = "A to B";
			else if (site.Direction() == 2)
				status = "B to A";
		}
		outName = string.Format("%1 relay (%2 / %3 MHz, %4)", verb, GRAY_FrequencyEntry.TunedMHz(radio.GetTransceiver(0).GetFrequency()),
			GRAY_FrequencyEntry.TunedMHz(radio.GetTransceiver(1).GetFrequency()), status);
		return true;
	}

	static bool OperatorReady(IEntity user)
	{
		ChimeraCharacter person = ChimeraCharacter.Cast(user);
		return person && person.GetCharacterController() && person.GetCharacterController().GetLifeState() == ECharacterLifeState.ALIVE
			&& !CompartmentAccessComponent.GetVehicleIn(user) && !GRAY_SpectatorVoice.Active(user);
	}

	static bool AtControls(IEntity user, IEntity owner)
	{
		return owner && OperatorReady(user) && !GRAY_Retransmitter.Destroyed(owner)
			&& vector.DistanceSq(user.GetOrigin(), owner.CoordToParent("0.25 0.3 0")) <= 4;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return OperatorReady(user) && Radio() && !GRAY_Retransmitter.Destroyed(GetOwner());
	}

	override bool CheckOnServerFirstScript() { return true; }
	override bool CanBroadcastScript() { return false; }

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || pOwnerEntity != GetOwner() || !AtControls(pUserEntity, pOwnerEntity))
			return;
		BaseRadioComponent radio = Radio();
		if (radio)
			radio.SetPower(!radio.IsPowered());
	}
}

// The selected G-menu dial is local state. Send its identity rather than
// trusting a requested frequency or trying to infer selection on the server.
class GRAY_SetRelayChannel : GRAY_RetransmitSwitch
{
	[Attribute("0", UIWidgets.EditBox, "0 for A, 1 for B")]
	protected int m_iSide;

	protected BaseTransceiver Selected()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return null;
		SCR_VONController controls = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		if (!controls)
			return null;
		return controls.GRAY_TargetTransceiver();
	}

	override bool GetActionNameScript(out string outName)
	{
		BaseRadioComponent radio = Radio();
		if (!radio || radio.TransceiversCount() != 2 || m_iSide < 0 || m_iSide > 1)
			return false;
		string side = "A";
		if (m_iSide)
			side = "B";
		outName = "Tune " + side + " from selected radio";
		BaseTransceiver dial = Selected();
		if (dial && !GRAY_VehicleEndpoint.IsChannel(dial.GetFrequency()))
			outName += " (" + GRAY_FrequencyEntry.TunedMHz(dial.GetFrequency()) + " MHz)";
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		BaseRadioComponent station = Radio();
		BaseTransceiver dial = Selected();
		if (!station || !station.IsPowered())
			SetCannotPerformReason("Turn the relay on first");
		else if (!dial || !dial.GetRadio() || !dial.GetRadio().IsPowered())
			SetCannotPerformReason("Select a powered radio");
		else if (!GRAY_Retransmitter.Compatible(station, dial, m_iSide))
			SetCannotPerformReason("Different net or unsupported frequency");
		else if (dial.GetFrequency() == station.GetTransceiver(m_iSide).GetFrequency())
			SetCannotPerformReason("Already tuned");
		else
			return true;
		return false;
	}

	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CheckOnServerFirstScript() { return false; }

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || pc.GetControlledEntity() != pUserEntity || pOwnerEntity != GetOwner() || !AtControls(pUserEntity, pOwnerEntity))
			return;
		pc.GRAY_CopyRelayChannel(pOwnerEntity, Selected(), m_iSide);
	}
}

// The cable first plugs into a carried radio at the mast. At the site
// transfer just that cable. A stale connect must never unplug another set.
class GRAY_PatchRelay : GRAY_RetransmitSwitch
{
	[Attribute("0", UIWidgets.EditBox, "0 for A, 1 for B")]
	protected int m_iSide;

	[Attribute("0", UIWidgets.CheckBox, "Remove the cable instead of plugging it in")]
	protected bool m_bRemove;

	protected GRAY_Retransmitter Site()
	{
		if (!GetOwner())
			return null;
		return GRAY_Retransmitter.Cast(GetOwner().FindComponent(GRAY_Retransmitter));
	}

	override bool GetActionNameScript(out string outName)
	{
		string side = "A";
		if (m_iSide == 1)
			side = "B";
		if (m_bRemove)
			outName = "Disconnect antenna " + side;
		else
			outName = "Move antenna cable to " + side;
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		GRAY_Retransmitter site = Site();
		return site && site.FieldCables() && site.Connected(m_iSide) == m_bRemove && super.CanBeShownScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!CanBeShownScript(user))
			return false;
		if (m_bRemove)
			return true;
		SCR_VoNComponent voice = SCR_VoNComponent.Cast(user.FindComponent(SCR_VoNComponent));
		GRAY_GroundAntenna mast;
		if (voice)
			mast = GRAY_GroundAntenna.Of(voice.GRAY_MastEntity());
		if (!mast)
			SetCannotPerformReason("Connect a carried radio to an antenna first");
		else if (!mast.ReachesStation(GetOwner().GetOrigin()))
			SetCannotPerformReason("Cable too short");
		else if (!Site().Accepts(m_iSide, mast))
			SetCannotPerformReason("Incompatible connection");
		else
			return true;
		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || pOwnerEntity != GetOwner() || !AtControls(pUserEntity, pOwnerEntity)
			|| !CanBePerformedScript(pUserEntity))
			return;
		if (m_bRemove)
		{
			Site().Unplug(m_iSide);
			return;
		}
		SCR_VoNComponent voice = SCR_VoNComponent.Cast(pUserEntity.FindComponent(SCR_VoNComponent));
		if (voice)
			Site().Connect(m_iSide, GRAY_GroundAntenna.Of(voice.GRAY_MastEntity()), pUserEntity);
	}
}

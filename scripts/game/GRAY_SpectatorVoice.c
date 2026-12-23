// The integrating mode decides when a controlled body is observing.
class GRAY_SpectatorVoice
{
	static const ResourceName RADIO = "{865CA57DF60013AE}Prefabs/Radio_VoiceSpectator.et";
	static const string KEY = "GRAY_SPECTATOR";

	static bool Active(IEntity body)
	{
		if (!body)
			return false;
		SCR_VoNComponent voice = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		return voice && voice.GRAY_IsSpectator();
	}
}

modded class SCR_VoNComponent
{
	// The binding stays valid even if the item streams out. Never fall back to
	// direct voice just because a client cannot resolve inventory yet.
	[RplProp(onRplName: "GRAY_RouteChanged")]
	protected RplId m_GRAYRadioId = RplId.Invalid();
	protected IEntity m_GRAYIssued;

	bool GRAY_IsSpectator()
	{
		return m_GRAYRadioId != RplId.Invalid();
	}

	BaseRadioComponent GRAY_SpectatorRadio()
	{
		if (!GRAY_IsSpectator())
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(m_GRAYRadioId));
		if (!node || !node.GetEntity())
			return null;
		IEntity item = node.GetEntity();
		IEntity parent = item.GetParent();
		while (parent && parent.FindComponent(SCR_VoNComponent) != this)
			parent = parent.GetParent();
		if (!parent)
			return null;
		BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
		if (!radio || radio.GetEncryptionKey() != GRAY_SpectatorVoice.KEY)
			return null;
		return radio;
	}

	bool GRAY_EnableSpectator(notnull IEntity body, ResourceName prefab = GRAY_SpectatorVoice.RADIO)
	{
		if (!Replication.IsServer() || body.FindComponent(SCR_VoNComponent) != this)
			return false;
		if (GRAY_IsSpectator())
			return GRAY_SpectatorRadio() != null;

		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		Resource resource = Resource.Load(prefab);
		if (!inventory || !resource || !resource.IsValid())
			return false;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = body.GetOrigin();
		IEntity item = GetGame().SpawnEntityPrefab(resource, body.GetWorld(), params);
		if (!item)
			return false;
		BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
		RplComponent node = RplComponent.Cast(item.FindComponent(RplComponent));
		if (!radio || !node || node.Id() == RplId.Invalid() || radio.TransceiversCount() < 1)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(item);
			return false;
		}

		// The native menu snapshots power on insertion.
		radio.SetEncryptionKey(GRAY_SpectatorVoice.KEY);
		radio.SetPower(true);
		if (!inventory.TryInsertItem(item))
		{
			SCR_EntityHelper.DeleteEntityAndChildren(item);
			return false;
		}

		m_GRAYIssued = item;
		m_GRAYRadioId = node.Id();
		GRAY_RouteChanged();
		Replication.BumpMe();
		for (int i = 0; i < radio.TransceiversCount(); i++)
			radio.GetTransceiver(i).SetMuteState(false);
		GetGame().GetCallqueue().CallLater(GRAY_CheckIssued, 500, true);
		return true;
	}

	protected void GRAY_CheckIssued()
	{
		if (!GRAY_SpectatorRadio())
		{
			// Dropping the device never grants direct speech.
			GRAY_RemoveIssued();
		}
	}

	protected void GRAY_RemoveIssued()
	{
		GetGame().GetCallqueue().Remove(GRAY_CheckIssued);
		if (!m_GRAYIssued)
			return;
		BaseRadioComponent radio = BaseRadioComponent.Cast(m_GRAYIssued.FindComponent(BaseRadioComponent));
		if (radio)
			radio.SetPower(false);
		SCR_EntityHelper.DeleteEntityAndChildren(m_GRAYIssued);
		m_GRAYIssued = null;
	}

	void GRAY_DisableSpectator()
	{
		if (!Replication.IsServer() || !GRAY_IsSpectator())
			return;
		GRAY_RemoveIssued();
		m_GRAYRadioId = RplId.Invalid();
		GRAY_RouteChanged();
		Replication.BumpMe();
	}

	bool GRAY_TuneSpectator(int channel, int frequency)
	{
		if (!Replication.IsServer())
			return false;
		BaseRadioComponent radio = GRAY_SpectatorRadio();
		if (!radio || channel < 0 || channel >= radio.TransceiversCount())
			return false;
		BaseTransceiver tx = radio.GetTransceiver(channel);
		if (!tx || frequency < tx.GetMinFrequency() || frequency > tx.GetMaxFrequency())
			return false;
		if (tx.GetFrequencyResolution() > 1 && (frequency - tx.GetMinFrequency()) % tx.GetFrequencyResolution() != 0)
			return false;
		tx.SetFrequency(frequency);
		return tx.GetFrequency() == frequency;
	}

	protected void GRAY_RouteChanged()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
		if (slider)
			slider.GRAY_RefreshRoute();
		if (!pc.GetControlledEntity() || pc.GetControlledEntity().FindComponent(SCR_VoNComponent) != this)
			return;
		SCR_VONController control = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		if (control)
			control.GRAY_StopForRouteChange();
	}
}

modded class Gray_VoiceSlider
{
	void GRAY_RefreshRoute()
	{
		m_NextMix = 0;
	}
}

modded class SCR_VONController
{
	void GRAY_StopForRouteChange()
	{
		if (m_bIsActive || m_bIsToggledDirect || m_bIsLongRangeToggled)
			ResetVON();
	}

	// Both ordinary PTT and long-range switching can change the transmitter.
	protected bool GRAY_AllowedEntry(SCR_VONEntry entry)
	{
		SCR_VONEntryRadio candidate = SCR_VONEntryRadio.Cast(entry);
		BaseTransceiver tx;
		if (candidate)
			tx = candidate.GetTransceiver();
		if (!m_VONComp || !m_VONComp.GRAY_IsSpectator())
			return !tx || !tx.GetRadio() || tx.GetRadio().GetEncryptionKey() != GRAY_SpectatorVoice.KEY;
		return candidate && candidate.GetVONMethod() == ECommMethod.SQUAD_RADIO && tx && tx.GetRadio() && tx.GetRadio().IsPowered() && tx.GetRadio() == m_VONComp.GRAY_SpectatorRadio();
	}

	override protected void SetVONProximityToggle(bool activate)
	{
		if (activate && m_VONComp && m_VONComp.GRAY_IsSpectator())
			return;
		super.SetVONProximityToggle(activate);
	}

	// A server-issued spectator radio belongs to its own voice group. Stock
	// ActivateVON otherwise falls back to proximity on faction-locked servers.
	override protected void InitEncryptionKey()
	{
		if (m_VONComp && m_VONComp.GRAY_SpectatorRadio())
			m_sLocalEncryptionKey = GRAY_SpectatorVoice.KEY;
		else
			super.InitEncryptionKey();
	}

	override protected bool ActivateVON(notnull SCR_VONEntry entry, EVONTransmitType transmitType = EVONTransmitType.NONE)
	{
		if (!GRAY_AllowedEntry(entry))
			return false;
		if (!m_VONComp || !m_VONComp.GRAY_IsSpectator())
			return super.ActivateVON(entry, transmitType);

		string savedKey = m_sLocalEncryptionKey;
		bool activated = super.ActivateVON(entry, transmitType);
		m_sLocalEncryptionKey = savedKey;
		return activated;
	}

	override protected void SetActiveTransmit(notnull SCR_VONEntry entry)
	{
		if (GRAY_AllowedEntry(entry))
			super.SetActiveTransmit(entry);
	}

	bool GRAY_BeginSpectatorTransmission(int channel)
	{
		if (!m_VONComp || m_bIsActive || m_bIsDisabled || m_bIsUnconscious || m_bIsPauseDisabled)
			return false;
		BaseRadioComponent radio = m_VONComp.GRAY_SpectatorRadio();
		if (!radio || channel < 0 || channel >= radio.TransceiversCount())
			return false;
		foreach (SCR_VONEntry entry : m_aEntries)
		{
			SCR_VONEntryRadio candidate = SCR_VONEntryRadio.Cast(entry);
			if (candidate && candidate.GetTransceiver() == radio.GetTransceiver(channel) && candidate.IsUsable())
				return ActivateVON(entry, EVONTransmitType.CHANNEL);
		}
		return false;
	}

	void GRAY_EndSpectatorTransmission()
	{
		if (m_VONComp && m_VONComp.GRAY_IsSpectator() && m_bIsActive)
			DeactivateVON();
	}
}

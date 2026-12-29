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
		{
			GRAY_VoiceLog.Warn("spectator.inventory-or-resource", prefab);
			return false;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = body.GetOrigin();
		IEntity item = GetGame().SpawnEntityPrefab(resource, body.GetWorld(), params);
		if (!item)
		{
			GRAY_VoiceLog.Warn("spectator.spawn", prefab);
			return false;
		}
		BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
		RplComponent node = RplComponent.Cast(item.FindComponent(RplComponent));
		if (!radio || !node || node.Id() == RplId.Invalid() || radio.TransceiversCount() < 1)
		{
			GRAY_VoiceLog.Warn("spectator.invalid-radio", prefab);
			SCR_EntityHelper.DeleteEntityAndChildren(item);
			return false;
		}

		// The native menu snapshots power on insertion.
		radio.SetEncryptionKey(GRAY_SpectatorVoice.KEY);
		radio.SetPower(true);
		if (!inventory.TryInsertItem(item))
		{
			GRAY_VoiceLog.Warn("spectator.insert", prefab);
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
		// Spectator transitions always reset both ordinary and latched speech.
		GRAY_RefreshBinding(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RefreshBinding(bool crew)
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
		if (control && (!crew || !control.GRAY_KeepProximity(this)))
			control.GRAY_StopForRouteChange();
	}
}

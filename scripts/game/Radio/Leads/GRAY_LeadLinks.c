// Local presentation of the same connections the radio menu uses. A streamed ID may
// arrive before its device, its seat, or the exterior station. Retry only active links.
modded class SCR_VoNComponent
{
	protected GRAY_LeadView m_aGRAYLeads[4];
	protected bool m_bGRAYWatchingLeads;
	protected IEntity m_GRAYLeadBody;
	protected GRAY_WearView m_GRAYWear;

	[RplProp(onRplName: "GRAY_LeadChanged")]
	protected RplId m_GRAYAudioPort = RplId.Invalid();

	[RplProp(onRplName: "GRAY_LeadChanged")]
	protected int m_iGRAYHeadgear;

	// Only the plugged handheld's exterior. Inventory replication can hide the
	// actual gadget from observers while it is stowed.
	[RplProp(onRplName: "GRAY_LeadChanged")]
	protected ResourceName m_sGRAYHandheld;
	protected RplId m_GRAYLastPlug = RplId.Invalid();
	protected bool m_bGRAYSeatPlug;

	protected SCR_GadgetManagerComponent m_GRAYPlugInventory;
	protected SCR_RadioComponent m_GRAYPlugDevice;
	protected SCR_CharacterControllerComponent m_GRAYPlugCharacter;

	//------------------------------------------------------------------------------------------------
	IEntity GRAY_Wearer()
	{
		return m_GRAYLeadBody;
	}

	//------------------------------------------------------------------------------------------------
	void SCR_VoNComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_GRAYLeadBody = ent;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GRAY_StopPlugEvents();
		GRAY_RemoveWear();
		GRAY_StopLeads();
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadsChanged()
	{
		if (System.IsConsoleApp() || !GetGame().InPlayMode())
			return;
		if (!m_iGRAYHeadgear && !GRAY_HasVehicleRadios() && m_GRAYMastId == RplId.Invalid())
		{
			GRAY_StopLeads();
			return;
		}
		if (m_bGRAYWatchingLeads)
			GetGame().GetCallqueue().Remove(GRAY_WatchLeads);
		m_bGRAYWatchingLeads = true;
		GetGame().GetCallqueue().CallLater(GRAY_WatchLeads, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_DropLead(int service)
	{
		GRAY_LeadView view = m_aGRAYLeads[service];
		if (!view)
			return;
		view.Release();
		delete view;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_ShowsHandset(GRAY_VehicleEndpoint terminal)
	{
		return m_bGRAYWatchingLeads && terminal && (terminal.Handset() == GRAY_EHandsetPose.HELD || terminal.Handset() == GRAY_EHandsetPose.HEADSET)
			&& GRAY_SpeakerReceiver.Resolve(m_GRAYRackNode) == terminal.GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StopLeads()
	{
		if (!m_bGRAYWatchingLeads)
			return;
		m_bGRAYWatchingLeads = false;
		GetGame().GetCallqueue().Remove(GRAY_WatchLeads);
		GRAY_RemoveWear();
		for (int i = 0; i < 4; i++)
			GRAY_DropLead(i);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckLead(int service, RplId id, IEntity mount, BaseCompartmentSlot seat, bool close)
	{
		IEntity device = GRAY_SpeakerReceiver.Resolve(id);
		GRAY_VehicleEndpoint terminal;
		if (device && service != GRAY_ELead.FEED)
			terminal = GRAY_VehicleEndpoint.Cast(device.FindComponent(GRAY_VehicleEndpoint));
		if (service != GRAY_ELead.FEED && (!terminal || (terminal.m_bRack && !terminal.Handset())
			|| (!terminal.m_bRack && id != m_GRAYAudioPort)))
		{
			GRAY_DropLead(service);
			return;
		}
		if (service == GRAY_ELead.RACK && !seat)
		{
			GRAY_HandsetRack rack = GRAY_HandsetRack.Cast(mount.FindComponent(GRAY_HandsetRack));
			if (rack)
			{
				GRAY_DropLead(service);
				rack.Use(m_GRAYLeadBody, this, terminal);
				return;
			}
		}

		GRAY_LeadView view = m_aGRAYLeads[service];
		if (view && !view.Matches(mount, seat, device, terminal))
		{
			GRAY_DropLead(service);
			view = null;
		}
		if (!view)
		{
			view = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, m_GRAYLeadBody.GetWorld()));
			if (!view)
				return;
			m_aGRAYLeads[service] = view;
			if (!view.Bind(service, m_GRAYLeadBody, mount, seat, device, terminal))
			{
				GRAY_DropLead(service);
				return;
			}
			if (service == GRAY_ELead.RACK)
				view.Pair(m_aGRAYLeads[GRAY_ELead.SECOND]);
			else if (service == GRAY_ELead.SECOND)
				view.Pair(m_aGRAYLeads[GRAY_ELead.RACK]);
		}
		vector turn = m_vGRAYFeedTurn;
		if (terminal)
			turn = terminal.Turn();
		view.Check(close, turn);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_WatchLeads()
	{
		IEntity body = m_GRAYLeadBody;
		if (!m_iGRAYHeadgear)
			GRAY_RemoveWear();
		if (!body || (!m_iGRAYHeadgear && !GRAY_HasVehicleRadios() && m_GRAYMastId == RplId.Invalid()))
		{
			GRAY_StopLeads();
			return;
		}

		vector eye[4];
		body.GetWorld().GetCurrentCamera(eye);
		vector origin = body.GetOrigin();
		float distance = vector.DistanceSq(eye[3], origin);
		bool visible = m_GRAYWear || m_aGRAYLeads[0] || m_aGRAYLeads[1] || m_aGRAYLeads[2];
		bool inRange = distance < 144 || (visible && distance < 196);
		IEntity mast = GRAY_MastEntity();
		float feedDistance;
		if (mast)
		{
			// The feed can pass the camera well beyond the wearer streaming radius.
			vector span = mast.GetOrigin() - origin;
			float along = Math.Clamp(vector.Dot(eye[3] - origin, span) / Math.Max(0.01, span.LengthSq()), 0, 1);
			feedDistance = vector.DistanceSq(eye[3], origin + span * along);
			if (feedDistance >= 196 || (feedDistance >= 144 && !m_aGRAYLeads[GRAY_ELead.FEED]))
				mast = null;
		}
		if ((inRange || mast) && !GRAY_RadioSpeaker.Alive(body))
		{
			inRange = false;
			mast = null;
		}
		int interval = 480;
		IEntity mount;
		BaseCompartmentSlot seat;
		if (inRange)
		{
			if (GRAY_HasVehicleRadios())
			{
				CompartmentAccessComponent access = CompartmentAccessComponent.Cast(body.FindComponent(CompartmentAccessComponent));
				if (access)
					seat = access.GetCompartment();
				if (seat && seat.GetOccupant() == body)
					mount = seat.GetVehicle();
				else
				{
					seat = null;
					GRAY_VehicleStation station = GRAY_ExternalStation();
					if (station)
						mount = station.GetOwner();
				}
			}
			bool close = distance < 25;
			if (m_iGRAYHeadgear)
				GRAY_CheckWear(close);
			if (mount)
			{
				GRAY_CheckLead(GRAY_ELead.HEADSET, m_GRAYICNode, mount, seat, close);
				GRAY_CheckLead(GRAY_ELead.RACK, m_GRAYRackNode, mount, seat, close);
				GRAY_CheckLead(GRAY_ELead.SECOND, m_GRAYAuxNode, mount, seat, close);
			}
			if (mount || (m_GRAYWear && m_GRAYWear.TrackingHand()))
				interval = 90;
		}
		else
			GRAY_RemoveWear();

		if (!mount)
		{
			for (int i = 0; i < GRAY_ELead.FEED; i++)
				GRAY_DropLead(i);
		}
		if (mast)
		{
			GRAY_CheckLead(GRAY_ELead.FEED, m_GRAYFeedRadio, mast, null, feedDistance < 25);
			interval = 90;
		}
		else
			GRAY_DropLead(GRAY_ELead.FEED);
		GetGame().GetCallqueue().CallLater(GRAY_WatchLeads, interval);
	}

	//------------------------------------------------------------------------------------------------
	RplId GRAY_AudioPort()
	{
		return m_GRAYAudioPort;
	}

	//------------------------------------------------------------------------------------------------
	int GRAY_Headgear()
	{
		return m_iGRAYHeadgear;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_PluggedInto(BaseRadioComponent radio)
	{
		return m_GRAYAudioPort != RplId.Invalid() && radio && GRAY_SpeakerReceiver.DeviceId(radio.GetOwner()) == m_GRAYAudioPort;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_KeyButton(bool active)
	{
		if (!m_GRAYWear)
			return;
		BaseTransceiver dial = GetTransmitRadio();
		m_GRAYWear.Key(active && GetCommMethod() == ECommMethod.SQUAD_RADIO && dial && GRAY_PluggedInto(dial.GetRadio()));
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_ButtonMissing(BaseTransceiver dial)
	{
		return (m_iGRAYHeadgear & GRAY_AudioLead.LISTEN_ONLY) && dial && GRAY_PluggedInto(dial.GetRadio());
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_LeadChanged()
	{
		if (System.IsConsoleApp() || !GetGame().InPlayMode())
			return;
		PlayerController pc = GetGame().GetPlayerController();
		if (pc && pc.GetControlledEntity() == m_GRAYLeadBody)
		{
			if (m_GRAYLastPlug != m_GRAYAudioPort)
			{
				m_bGRAYSeatPlug = m_iGRAYHeadgear != 0;
				m_GRAYLastPlug = m_GRAYAudioPort;
			}
			SCR_VONController control = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
			if (control)
				control.GRAY_CheckButton(this);
		}
		if (!m_iGRAYHeadgear && m_GRAYWear && pc && pc.GetControlledEntity() == m_GRAYLeadBody && m_GRAYWear.Withdraw())
		{
			GetGame().GetCallqueue().Remove(GRAY_WatchLeads);
			GetGame().GetCallqueue().CallLater(GRAY_WatchLeads, 185);
			return;
		}
		GRAY_LeadsChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StopPlugEvents()
	{
		if (m_GRAYPlugInventory)
			m_GRAYPlugInventory.m_OnGadgetRemoved.Remove(GRAY_GadgetLeft);
		if (m_GRAYPlugCharacter)
			m_GRAYPlugCharacter.GetOnPlayerDeath().Remove(GRAY_DetachAudio);
		GetGame().GetCallqueue().Remove(GRAY_CheckGadget);
		m_GRAYPlugInventory = null;
		m_GRAYPlugDevice = null;
		m_GRAYPlugCharacter = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_GadgetLeft(SCR_GadgetComponent gadget)
	{
		if (!gadget || gadget != m_GRAYPlugDevice)
			return;
		// Stowing can remove and re-add the same gadget during one inventory transaction.
		GetGame().GetCallqueue().Remove(GRAY_CheckGadget);
		GetGame().GetCallqueue().Call(GRAY_CheckGadget);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckGadget()
	{
		if (!Replication.IsServer() || !m_GRAYPlugInventory || !m_GRAYLeadBody)
			return;
		if (!m_GRAYPlugDevice || !GRAY_AudioLead.Carried(m_GRAYLeadBody, m_GRAYPlugDevice.GetOwner()))
			GRAY_DetachAudio();
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_DetachAudio()
	{
		GRAY_SetAudioLead(null, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Issue, disconnect and re-route all use this transition. No per-player inventory checks.
	void GRAY_SetAudioLead(BaseRadioComponent radio, int fit)
	{
		if (!Replication.IsServer())
			return;
		RplId id = RplId.Invalid();
		if (radio)
			id = GRAY_SpeakerReceiver.DeviceId(radio.GetOwner());
		if (id == RplId.Invalid())
			fit = 0;
		if (id == m_GRAYAudioPort && fit == m_iGRAYHeadgear)
			return;

		if (id != m_GRAYAudioPort)
		{
			GRAY_StopPlugEvents();
			m_sGRAYHandheld = "";
			if (fit)
			{
				IEntity body = m_GRAYLeadBody;
				m_GRAYPlugCharacter = SCR_CharacterControllerComponent.Cast(body.FindComponent(SCR_CharacterControllerComponent));
				if (m_GRAYPlugCharacter)
					m_GRAYPlugCharacter.GetOnPlayerDeath().Insert(GRAY_DetachAudio);
				m_GRAYPlugDevice = SCR_RadioComponent.Cast(radio.GetOwner().FindComponent(SCR_RadioComponent));
				if (m_GRAYPlugDevice)
				{
					if (m_GRAYPlugDevice.GetType() == EGadgetType.RADIO && radio.GetOwner().GetPrefabData())
						m_sGRAYHandheld = radio.GetOwner().GetPrefabData().GetPrefabName();
					m_GRAYPlugInventory = SCR_GadgetManagerComponent.GetGadgetManager(body);
					if (m_GRAYPlugInventory)
						m_GRAYPlugInventory.m_OnGadgetRemoved.Insert(GRAY_GadgetLeft);
				}
			}
		}
		m_GRAYAudioPort = id;
		m_iGRAYHeadgear = fit;
		Replication.BumpMe();
		GRAY_LeadChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RemoveWear()
	{
		if (!m_GRAYWear)
			return;
		m_GRAYWear.Release();
		delete m_GRAYWear;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckWear(bool close)
	{
		IEntity device = GRAY_SpeakerReceiver.Resolve(m_GRAYAudioPort);
		bool portable = m_GRAYAudioPort != m_GRAYICNode && m_GRAYAudioPort != m_GRAYRackNode && m_GRAYAudioPort != m_GRAYAuxNode;
		if (portable && !device && m_sGRAYHandheld.IsEmpty())
		{
			GRAY_RemoveWear();
			return;
		}
		if (device && device.FindComponent(GRAY_VehicleEndpoint))
			portable = false;

		if (m_GRAYWear && !m_GRAYWear.Matches(device, m_iGRAYHeadgear, portable, m_sGRAYHandheld))
			GRAY_RemoveWear();
		if (!m_GRAYWear)
		{
			m_GRAYWear = GRAY_WearView.Cast(GetGame().SpawnEntity(GRAY_WearView, m_GRAYLeadBody.GetWorld()));
			if (m_GRAYWear && !m_GRAYWear.Bind(m_GRAYLeadBody, device, m_iGRAYHeadgear, portable, m_sGRAYHandheld, m_bGRAYSeatPlug))
				GRAY_RemoveWear();
		}
		m_bGRAYSeatPlug = false;
		if (m_GRAYWear)
			m_GRAYWear.Inspect(close);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_AudioExit(IEntity mount, out vector point, out vector exit, GRAY_LeadTorso torso, vector start)
	{
		return m_GRAYWear && m_GRAYWear.TerminateAt(mount, point, exit, torso, start);
	}
}

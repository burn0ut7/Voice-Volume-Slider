// Local presentation of the same connections the radio menu uses. A streamed ID may
// arrive before its device, its seat, or the exterior station. Retry only active links.
modded class SCR_VoNComponent
{
	protected GRAY_LeadView m_aGRAYLeads[4];
	protected bool m_bGRAYWatchingLeads;
	protected IEntity m_GRAYLeadBody;

	//------------------------------------------------------------------------------------------------
	void SCR_VoNComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_GRAYLeadBody = ent;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GRAY_StopLeads();
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_LeadsChanged()
	{
		if (System.IsConsoleApp() || !GetGame().InPlayMode())
			return;
		if (!GRAY_HasVehicleRadios() && m_GRAYMastId == RplId.Invalid())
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
		return m_bGRAYWatchingLeads && terminal && terminal.Handset() == GRAY_EHandsetPose.HELD
			&& GRAY_SpeakerReceiver.Resolve(m_GRAYRackNode) == terminal.GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StopLeads()
	{
		if (!m_bGRAYWatchingLeads)
			return;
		m_bGRAYWatchingLeads = false;
		GetGame().GetCallqueue().Remove(GRAY_WatchLeads);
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
		if (service != GRAY_ELead.FEED && (!terminal || (terminal.m_bRack && !terminal.Handset())))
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
		if (!body || (!GRAY_HasVehicleRadios() && m_GRAYMastId == RplId.Invalid()))
		{
			GRAY_StopLeads();
			return;
		}

		vector eye[4];
		body.GetWorld().GetCurrentCamera(eye);
		vector near = body.GetOrigin();
		IEntity mast = GRAY_MastEntity();
		if (mast)
		{
			// A long coax run can be visible beside the mast while the operator is far away.
			vector span = mast.GetOrigin() - near;
			near += span * Math.Clamp(vector.Dot(eye[3] - near, span) / Math.Max(0.01, span.LengthSq()), 0, 1);
		}
		float distance = vector.DistanceSq(eye[3], near);
		bool visible = m_aGRAYLeads[0] || m_aGRAYLeads[1] || m_aGRAYLeads[2] || m_aGRAYLeads[3];
		int interval = 480;
		IEntity mount;
		BaseCompartmentSlot seat;
		if ((distance < 144 || (visible && distance < 196)) && GRAY_RadioSpeaker.Alive(body))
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
			if (mount)
			{
				GRAY_CheckLead(GRAY_ELead.HEADSET, m_GRAYICNode, mount, seat, close);
				GRAY_CheckLead(GRAY_ELead.RACK, m_GRAYRackNode, mount, seat, close);
				GRAY_CheckLead(GRAY_ELead.SECOND, m_GRAYAuxNode, mount, seat, close);
			}
			if (mast)
				GRAY_CheckLead(GRAY_ELead.FEED, m_GRAYFeedRadio, mast, null, close);
			interval = 90;
		}
		else
			mast = null;

		if (!mount)
		{
			for (int i = 0; i < GRAY_ELead.FEED; i++)
				GRAY_DropLead(i);
		}
		if (!mast)
			GRAY_DropLead(GRAY_ELead.FEED);
		GetGame().GetCallqueue().CallLater(GRAY_WatchLeads, interval);
	}
}

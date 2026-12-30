// Local presentation of the same connections the radio menu uses. A streamed ID may
// arrive before its device, its seat, or the exterior station. Retry only active links.
modded class SCR_VoNComponent
{
	protected GRAY_LeadView m_aGRAYLeads[4];
	protected GRAY_LeadView m_aGRAYPatches[3];
	protected ref GRAY_CabinPort m_aGRAYPorts[3];
	protected bool m_bGRAYWatchingLeads;
	protected bool m_bGRAYNearby;
	protected IEntity m_GRAYLeadBody;
	protected ref GRAY_LeadGrip m_GRAYDistantGrip;
	protected IEntity m_GRAYDistantHandset;
	protected GRAY_WearView m_GRAYWear;
	protected GRAY_LeadView m_GRAYMountedPlug;
	protected GRAY_WearView m_GRAYSecondWear;

	[RplProp(onRplName: "GRAY_LeadChanged")]
	protected RplId m_GRAYAudioPort = RplId.Invalid();

	[RplProp(onRplName: "GRAY_LeadChanged")]
	protected int m_iGRAYHeadgear;

	// Only the plugged handheld's exterior. Inventory replication can hide the
	// actual gadget from observers while it is stowed.
	[RplProp(onRplName: "GRAY_LeadChanged")]
	protected ResourceName m_sGRAYHandheld;

	[RplProp(onRplName: "GRAY_LeadsChanged")]
	protected ref array<RplId> m_aGRAYBranches = {};

	[RplProp(onRplName: "GRAY_LeadsChanged")]
	protected ResourceName m_sGRAYSpare;

	protected RplId m_GRAYLastPlug = RplId.Invalid();
	protected bool m_bGRAYSeatPlug;

	protected SCR_GadgetManagerComponent m_GRAYPlugInventory;
	protected SCR_RadioComponent m_GRAYPlugDevice;
	protected SCR_CharacterControllerComponent m_GRAYPlugCharacter;
	ref GRAY_HeadsetPair GRAY_Kit;

	//------------------------------------------------------------------------------------------------
	bool GRAY_HasPortable()
	{
		return m_GRAYPlugDevice != null;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_WatchKit(SCR_PlayerController pc)
	{
		if (GRAY_Kit)
			GRAY_Kit.Bind(null, null);
		GRAY_Kit = null;
		if (pc && Replication.IsServer())
		{
			GRAY_Kit = new GRAY_HeadsetPair();
			GRAY_Kit.Bind(pc, this);
		}
	}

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
		GRAY_WatchKit(null);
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
		GRAY_FreeRun(m_aGRAYLeads[service]);
		if (service >= GRAY_ELead.FEED)
			return;
		GRAY_FreeRun(m_aGRAYPatches[service]);
		if (m_aGRAYPorts[service])
			m_aGRAYPorts[service].Release();
		m_aGRAYPorts[service] = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_FreeRun(GRAY_LeadView view)
	{
		if (!view)
			return;
		if (m_GRAYLeadBody && !m_GRAYLeadBody.IsDeleted() && view.LowerToHook())
		{
			// The installation keeps the returning receiver. Detach the
			// wearer's references immediately, including the second jack.
			for (int i = 0; i < 3; i++)
			{
				if (m_aGRAYLeads[i] == view)
					m_aGRAYLeads[i] = null;
				if (m_aGRAYPatches[i] == view)
					m_aGRAYPatches[i] = null;
			}
			return;
		}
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
	protected bool GRAY_RaisedAt(RplId id)
	{
		IEntity device = GRAY_SpeakerReceiver.Resolve(id);
		return device && GRAY_LeadView.RaisedBy(GRAY_VehicleEndpoint.Cast(device.FindComponent(GRAY_VehicleEndpoint)));
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_ClearDistantPhone()
	{
		if (m_GRAYDistantGrip)
			m_GRAYDistantGrip.Clear();
		m_GRAYDistantGrip = null;
		if (m_GRAYDistantHandset && !m_GRAYDistantHandset.IsDeleted())
			delete m_GRAYDistantHandset;
	}

	//------------------------------------------------------------------------------------------------
	// The endpoint already publishes the loan. Outside cable range the existing
	// watcher only needs to maintain the wrist pose and its native child.
	protected void GRAY_CheckDistantPhone(IEntity body)
	{
		if (!GRAY_HasVehicleRadios() || (!GRAY_RaisedAt(m_GRAYICNode) && !GRAY_RaisedAt(m_GRAYRackNode) && !GRAY_RaisedAt(m_GRAYAuxNode)))
		{
			if (m_GRAYDistantGrip)
				GRAY_ClearDistantPhone();
			return;
		}
		CharacterControllerComponent controller = CharacterControllerComponent.Cast(body.FindComponent(CharacterControllerComponent));
		if (!GRAY_RadioSpeaker.Alive(body) || !body.GetAnimation() || !GRAY_HandsetRack.CanCarry(controller))
		{
			GRAY_ClearDistantPhone();
			return;
		}
		if (!m_GRAYDistantGrip)
			m_GRAYDistantGrip = new GRAY_LeadGrip(body);
		m_GRAYDistantGrip.Pose(m_GRAYDistantGrip.GripDuration());
		if (!m_GRAYDistantHandset)
			m_GRAYDistantHandset = GRAY_LeadOutlet.Part(body, GRAY_LeadView.PHONE);
		if (!m_GRAYDistantHandset || !m_GRAYDistantGrip.Attach(m_GRAYDistantHandset))
		{
			GRAY_ClearDistantPhone();
			return;
		}
		// Keep this small visual in the character's scene hierarchy. The
		// character still uses normal engine visibility and streaming.
		if (!(m_GRAYDistantHandset.GetFlags() & EntityFlags.PROXY))
		{
			m_GRAYDistantHandset.SetFlags(EntityFlags.PROXY);
			m_GRAYDistantHandset.SetVComponentFlags(VCFlags.INHERIT_PARENT_VISIBILITY);
			m_GRAYDistantHandset.Update();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_StopLeads()
	{
		if (!m_bGRAYWatchingLeads)
			return;
		m_bGRAYWatchingLeads = false;
		GRAY_ClearDistantPhone();
		m_bGRAYNearby = false;
		GetGame().GetCallqueue().Remove(GRAY_WatchLeads);
		GRAY_RemoveWear();
		for (int i = 0; i < 4; i++)
			GRAY_DropLead(i);
	}

	//------------------------------------------------------------------------------------------------
	//! Audio switches on authority immediately. A nearby viewer sees one
	//! physical patch at a time, even when the two stations update in
	//! different orders. A deleted or unstreamed run never stalls a transfer.
	void GRAY_MountedPlug(GRAY_LeadView view)
	{
		m_GRAYMountedPlug = view;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_PlugReady(GRAY_VehicleEndpoint terminal)
	{
		if (m_GRAYMountedPlug && m_GRAYMountedPlug.Leaving(m_GRAYLeadBody, terminal))
			return false;
		if (!terminal || m_GRAYLeadBody != SCR_PlayerController.GetLocalControlledEntity())
			return true;
		bool moving = m_GRAYWear && m_GRAYWear.WithdrawIfFree(this);
		if (m_GRAYSecondWear && m_GRAYSecondWear.WithdrawIfFree(this))
			moving = true;
		return !moving;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckLead(int service, RplId id, IEntity mount, BaseCompartmentSlot seat, bool close)
	{
		IEntity device = GRAY_SpeakerReceiver.Resolve(id);
		if (service == GRAY_ELead.FEED)
		{
			GRAY_CheckRun(service, mount, null, device, null, close, null, true);
			return;
		}
		GRAY_VehicleEndpoint terminal;
		if (device)
			terminal = GRAY_VehicleEndpoint.Cast(device.FindComponent(GRAY_VehicleEndpoint));
		if (!terminal)
		{
			GRAY_DropLead(service);
			return;
		}
		int pose = terminal.Handset();
		bool wired = id == m_GRAYAudioPort;
		if (!seat)
		{
			if (m_aGRAYPorts[service] || (!pose && (terminal.m_bRack || !wired)))
				GRAY_DropLead(service);
			if (terminal.m_bRack && !pose)
				return;
			if (!terminal.m_bRack && !wired && pose != GRAY_EHandsetPose.HELD)
				return;
			if (service == GRAY_ELead.RACK)
			{
				GRAY_HandsetRack rack = GRAY_HandsetRack.Cast(mount.FindComponent(GRAY_HandsetRack));
				if (rack)
				{
					GRAY_DropLead(service);
					rack.Use(m_GRAYLeadBody, this, terminal);
					return;
				}
			}
			GRAY_CheckRun(service, mount, null, device, terminal, close, null, true);
			return;
		}

		GRAY_CabinPort cabin = m_aGRAYPorts[service];
		if (cabin && !cabin.Matches(mount, seat, terminal))
		{
			GRAY_DropLead(service);
			cabin = null;
		}
		if (!cabin)
		{
			cabin = new GRAY_CabinPort();
			if (!cabin.Bind(service, m_GRAYLeadBody, mount, seat, terminal, m_GRAYICNode != RplId.Invalid()))
			{
				cabin.Release();
				return;
			}
			m_aGRAYPorts[service] = cabin;
		}
		if (!cabin.Receiver(true))
			return;
		if (wired && close && !GRAY_PlugReady(terminal))
			wired = false;
		cabin.Check();
		bool held = pose == GRAY_EHandsetPose.HELD;
		if (!terminal.m_bRack)
		{
			if (cabin.SharedPhone())
				held = false;
			// The VIC-1 has two live sockets. A borrowed H-250 keeps its
			// own lead while the operator continues listening on the other.
			if (cabin.Separate())
			{
				GRAY_CheckRun(service, mount, seat, device, terminal, close, cabin, wired, true);
				GRAY_CheckRun(service, mount, seat, device, terminal, close, cabin, held, false, true);
			}
			else
				GRAY_CheckRun(service, mount, seat, device, terminal, close, cabin, wired || held, wired && !held);
			cabin.Present(m_aGRAYLeads[service]);
			return;
		}
		if (service == GRAY_ELead.RACK)
		{
			GRAY_CabinPort station;
			if (pose == GRAY_EHandsetPose.STATION)
			{
				station = m_aGRAYPorts[GRAY_ELead.HEADSET];
				held = true;
			}
			cabin.PhonePanel(station);
		}
		// The desk and vehicle RT-1523 both have two jacks. The lower one
		// stays with the handset even when someone plugs into the upper one.
		// A remote jack is not a second cradle. Only a real hook can
		// display a parked phone. The borrowed handset still follows the hand.
		bool onHook = pose && cabin.Definition && cabin.Definition.Cradle && GRAY_HullPhone.RackFitted(mount)
			&& (service == GRAY_ELead.SECOND || !GRAY_HullPhone.Managed(mount, true));
		if (!cabin.Separate())
		{
			// A single outlet serves either the lead or the H-250. Withdraw
			// the wearable first and restore it on return if still selected.
			GRAY_CheckRun(service, mount, seat, device, terminal, close, cabin, held || wired || onHook, wired && !held);
			cabin.Present(m_aGRAYLeads[service]);
			return;
		}
		GRAY_CheckRun(service, mount, seat, device, terminal, close, cabin, held || onHook);
		GRAY_CheckRun(service, mount, seat, device, terminal, close, cabin, wired, true, true);
		cabin.Present(m_aGRAYPatches[service]);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckRun(int service, IEntity mount, BaseCompartmentSlot seat, IEntity device, GRAY_VehicleEndpoint terminal,
		bool close, GRAY_CabinPort cabin, bool show, bool wired = false, bool additional = false)
	{
		GRAY_LeadView view = m_aGRAYLeads[service];
		if (additional)
			view = m_aGRAYPatches[service];
		if (view && !view.Matches(mount, seat, device, terminal))
		{
			GRAY_FreeRun(view);
			view = null;
		}
		if (view && (!show || view.ChangingJack() || (cabin && view.Wired() != wired)))
		{
			if (close && cabin && view.Wired() && view.WithdrawPlug())
				return;
			GRAY_FreeRun(view);
			view = null;
		}
		if (!show)
			return;
		if (!view)
		{
			GRAY_VehicleComms hardware;
			if (!wired && mount && GRAY_LeadView.RaisedBy(terminal))
				hardware = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
			if (!hardware || (service == GRAY_ELead.HEADSET && hardware.LocalPort(m_GRAYLeadBody) >= 0) || !hardware.InstalledReceiver(service, view))
				view = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, m_GRAYLeadBody.GetWorld()));
			if (!view)
				return;
			if (!view.Bind(service, m_GRAYLeadBody, mount, seat, device, terminal, cabin, wired))
			{
				GRAY_FreeRun(view);
				return;
			}
			if (m_GRAYDistantGrip && view.ResumeGrip(m_GRAYDistantGrip))
				m_GRAYDistantGrip = null;
			if (additional)
				m_aGRAYPatches[service] = view;
			else
				m_aGRAYLeads[service] = view;
			if (wired && close)
				view.InsertPlug();
			if (!additional && service == GRAY_ELead.RACK)
				view.Pair(m_aGRAYLeads[GRAY_ELead.SECOND]);
			else if (!additional && service == GRAY_ELead.SECOND)
				view.Pair(m_aGRAYLeads[GRAY_ELead.RACK]);
		}
		else if (wired)
			view.ResumePlug();
		vector turn = m_vGRAYFeedTurn;
		if (terminal)
			turn = terminal.Turn();
		view.Check(close, turn);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_WatchLeads()
	{
		IEntity body = m_GRAYLeadBody;
		if (!body || (!m_iGRAYHeadgear && !GRAY_HasVehicleRadios() && m_GRAYMastId == RplId.Invalid()))
		{
			GRAY_StopLeads();
			return;
		}

		vector eye[4];
		body.GetWorld().GetCurrentCamera(eye);
		vector origin = body.GetOrigin();
		float distance = vector.DistanceSq(eye[3], origin);
		// Only the first check outside the release radius has anything to
		// retire. The antenna feed may still cross the camera at this range.
		bool inRange = distance < 144 || (m_bGRAYNearby && distance < GRAY_LeadView.RELEASE_DISTANCE_SQ);
		if (!inRange && !m_bGRAYNearby && m_GRAYMastId == RplId.Invalid() && !m_aGRAYLeads[GRAY_ELead.FEED])
		{
			GRAY_CheckDistantPhone(body);
			int delay = 480;
			if (distance > 625)
				delay = 700;
			if (distance > 1600)
				delay = 1100;
			GetGame().GetCallqueue().CallLater(GRAY_WatchLeads, delay);
			return;
		}
		IEntity mast = GRAY_MastEntity();
		float feedDistance;
		if (mast)
		{
			// The feed can pass the camera well beyond the wearer streaming radius.
			vector span = mast.GetOrigin() - origin;
			float along = Math.Clamp(vector.Dot(eye[3] - origin, span) / Math.Max(0.01, span.LengthSq()), 0, 1);
			feedDistance = vector.DistanceSq(eye[3], origin + span * along);
			if (feedDistance >= GRAY_LeadView.RELEASE_DISTANCE_SQ || (feedDistance >= 144 && !m_aGRAYLeads[GRAY_ELead.FEED]))
				mast = null;
		}
		if ((inRange || mast) && !GRAY_RadioSpeaker.Alive(body))
		{
			inRange = false;
			mast = null;
		}
		m_bGRAYNearby = inRange;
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
			bool close = distance < GRAY_LeadView.FULL_DISTANCE_SQ;
			if (m_iGRAYHeadgear)
				GRAY_CheckWear(close);
			else if (m_GRAYWear || m_GRAYSecondWear)
				GRAY_RemoveWear();
			if (mount)
			{
				GRAY_CheckLead(GRAY_ELead.HEADSET, m_GRAYICNode, mount, seat, close);
				GRAY_CheckLead(GRAY_ELead.RACK, m_GRAYRackNode, mount, seat, close);
				GRAY_CheckLead(GRAY_ELead.SECOND, m_GRAYAuxNode, mount, seat, close);
			}
			if (m_GRAYDistantGrip || m_GRAYDistantHandset)
				GRAY_ClearDistantPhone();
			if (mount || m_bGRAYSeatPlug || (m_GRAYWear && m_GRAYWear.TrackingHand()) || (m_GRAYSecondWear && m_GRAYSecondWear.TrackingHand()))
				interval = 90;
		}
		else
			GRAY_RemoveWear();

		if (!mount)
		{
			for (int i = 0; i < GRAY_ELead.FEED; i++)
				GRAY_DropLead(i);
		}
		if (!inRange)
			GRAY_CheckDistantPhone(body);
		if (mast)
		{
			GRAY_CheckLead(GRAY_ELead.FEED, m_GRAYFeedRadio, mast, null, feedDistance < GRAY_LeadView.FULL_DISTANCE_SQ);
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
	//! Only IDs change on inventory events. Remote viewers need one extra
	//! case mesh at most, even for a large inventory of private radios.
	void GRAY_SetBranches(array<IEntity> devices)
	{
		if (!Replication.IsServer())
			return;
		array<RplId> ids = {};
		ResourceName spare;
		foreach (IEntity item : devices)
		{
			RplId id = GRAY_SpeakerReceiver.DeviceId(item);
			if (id == RplId.Invalid() || id == m_GRAYAudioPort)
				continue;
			if (ids.IsEmpty() && item.GetPrefabData())
			{
				SCR_RadioComponent radio = SCR_RadioComponent.Cast(item.FindComponent(SCR_RadioComponent));
				if (radio && radio.GetType() == EGadgetType.RADIO)
					spare = item.GetPrefabData().GetPrefabName();
			}
			ids.Insert(id);
		}
		bool changed = m_aGRAYBranches.Count() != ids.Count() || m_sGRAYSpare != spare;
		if (!changed)
		{
			foreach (int i, RplId id : ids)
			{
				if (id != m_aGRAYBranches[i])
				{
					changed = true;
					break;
				}
			}
		}
		if (!changed)
			return;
		m_aGRAYBranches.Copy(ids);
		m_sGRAYSpare = spare;
		Replication.BumpMe();
		GRAY_LeadsChanged();
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_Primary(BaseRadioComponent radio)
	{
		return m_GRAYAudioPort != RplId.Invalid() && radio && GRAY_SpeakerReceiver.DeviceId(radio.GetOwner()) == m_GRAYAudioPort;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_PluggedInto(BaseRadioComponent radio)
	{
		if (!radio || m_GRAYAudioPort == RplId.Invalid())
			return false;
		RplId id = GRAY_SpeakerReceiver.DeviceId(radio.GetOwner());
		return id == m_GRAYAudioPort || m_aGRAYBranches.Contains(id);
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_LeadView m_GRAYKeyPhone;

	void GRAY_FitHandsetKey(GRAY_LeadView view, bool attached)
	{
		if (attached)
			m_GRAYKeyPhone = view;
		else if (m_GRAYKeyPhone == view)
			m_GRAYKeyPhone = null;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_KeyButton(bool active)
	{
		if (!m_GRAYWear && !m_GRAYKeyPhone)
			return;
		BaseTransceiver dial = GetTransmitRadio();
		bool keyed = active && GetCommMethod() == ECommMethod.SQUAD_RADIO && dial;
		bool handset = keyed && GRAY_HeldPhone(dial);
		if (m_GRAYKeyPhone)
			m_GRAYKeyPhone.HandsetKey(handset);
		if (!m_GRAYWear)
			return;
		keyed = keyed && !handset && GRAY_PluggedInto(dial.GetRadio());
		bool main = keyed && GRAY_Primary(dial.GetRadio());
		m_GRAYWear.Key(main);
		if (m_GRAYSecondWear)
			m_GRAYSecondWear.Key(keyed && !main);
	}

	//------------------------------------------------------------------------------------------------
	//! A handset has its own key. A separate listen-only downlead cannot
	//! take that key away, nor can someone else's handset confer one here.
	bool GRAY_HeldPhone(BaseTransceiver dial)
	{
		GRAY_VehicleEndpoint phone = GRAY_VehicleEndpoint.From(dial);
		if (!phone || !phone.Attached(m_GRAYLeadBody))
			return false;
		if (phone.Handset() == GRAY_EHandsetPose.STATION)
			return true;
		if (phone.Handset() == GRAY_EHandsetPose.HELD)
		{
			if (phone.m_bRack)
				return phone.DialIndex(dial) == 0;
			// Only the C-2298 has an alternate socket. A separate headset
			// can speak to the crew while the J802 handset is set to radio.
			int settings = phone.HandsetSettings(m_GRAYLeadBody);
			return !GRAY_CrewBox.Value(settings, GRAY_ECrewControl.JACK) || GRAY_CrewBox.HandsetLine(GRAY_ECrewModel.C2298, settings) == 0;
		}
		// The C-2298 can key the rack via J802 while the wearer's
		// separate rack downlead remains listen-only.
		if (!phone.m_bRack || !phone.Routes(dial, true))
			return false;
		// A command truck has two independent rack endpoints and a single
		// receiver. Only its first endpoint presents the borrowed handset.
		if (phone.Slot() == 1 && m_GRAYICNode == RplId.Invalid() && m_GRAYAuxNode != RplId.Invalid()
			&& GRAY_SpeakerReceiver.Resolve(m_GRAYAuxNode) == phone.GetOwner())
		{
			IEntity first = GRAY_SpeakerReceiver.Resolve(m_GRAYRackNode);
			if (!first)
				return false;
			GRAY_VehicleEndpoint common = GRAY_VehicleEndpoint.Cast(first.FindComponent(GRAY_VehicleEndpoint));
			return common && common.Attached(m_GRAYLeadBody) && common.Handset() == GRAY_EHandsetPose.HELD;
		}
		GRAY_VehicleEndpoint crew = GRAY_CrewBox.Panel(m_GRAYLeadBody);
		if (!crew || crew.Handset() != GRAY_EHandsetPose.HELD)
			return false;
		int phoneSettings = crew.HandsetSettings(m_GRAYLeadBody);
		return GRAY_CrewBox.Value(phoneSettings, GRAY_ECrewControl.JACK)
			&& GRAY_CrewBox.HandsetLine(GRAY_ECrewModel.C2298, phoneSettings) == phone.DialIndex(dial) + 1;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_ButtonMissing(BaseTransceiver dial)
	{
		return (m_iGRAYHeadgear & GRAY_AudioLead.LISTEN_ONLY) && dial && GRAY_PluggedInto(dial.GetRadio()) && !GRAY_HeldPhone(dial);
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
			if (m_GRAYSecondWear)
				m_GRAYSecondWear.Withdraw();
			GetGame().GetCallqueue().Remove(GRAY_WatchLeads);
			GetGame().GetCallqueue().CallLater(GRAY_WatchLeads, Math.Round(1000 * GRAY_PlugMotion.REMOVE) + 35);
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
		{
			GRAY_DetachAudio();
			if (GRAY_Kit)
				GRAY_Kit.RecheckKit();
		}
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
			m_sGRAYSpare = "";
			m_aGRAYBranches.Clear();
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
	protected void GRAY_RemoveSecond()
	{
		if (!m_GRAYSecondWear)
			return;
		m_GRAYSecondWear.Release();
		delete m_GRAYSecondWear;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_RemoveWear()
	{
		GRAY_RemoveSecond();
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

		if (portable && close && !GRAY_PlugReady(null))
			return;
		bool twin = portable && !m_aGRAYBranches.IsEmpty();
		IEntity second;
		ResourceName spare = m_sGRAYSpare;
		if (twin)
		{
			second = GRAY_SpeakerReceiver.Resolve(m_aGRAYBranches[0]);
			if (m_aGRAYBranches.Count() > 1)
			{
				SCR_GadgetManagerComponent manager = SCR_GadgetManagerComponent.GetGadgetManager(m_GRAYLeadBody);
				if (manager)
				{
					IEntity active = manager.GetHeldGadget();
					if (active && active != device && active != second && active.GetPrefabData()
						&& m_aGRAYBranches.Contains(GRAY_SpeakerReceiver.DeviceId(active)))
					{
						second = active;
						spare = active.GetPrefabData().GetPrefabName();
					}
				}
			}
		}
		bool replace = m_GRAYWear && (m_GRAYWear.Dual != twin || !m_GRAYWear.Matches(device, m_iGRAYHeadgear, portable, m_sGRAYHandheld));
		bool change = m_GRAYSecondWear && !m_GRAYSecondWear.Matches(second, m_iGRAYHeadgear, true, spare);
		// Retire a removed jack before swapping a dual harness for a single one.
		// The audio change is immediate. Only the nearby owner's geometry waits.
		if ((replace || change) && close && m_GRAYLeadBody == SCR_PlayerController.GetLocalControlledEntity())
		{
			bool hold = m_GRAYWear && m_GRAYWear.WithdrawIfFree(this);
			if (m_GRAYSecondWear && m_GRAYSecondWear.WithdrawIfFree(this))
				hold = true;
			if (hold)
				return;
		}
		if (replace)
			GRAY_RemoveWear();
		if (!m_GRAYWear)
		{
			m_GRAYWear = GRAY_WearView.Cast(GetGame().SpawnEntity(GRAY_WearView, m_GRAYLeadBody.GetWorld()));
			if (m_GRAYWear && !m_GRAYWear.Bind(m_GRAYLeadBody, device, m_iGRAYHeadgear, portable, m_sGRAYHandheld, m_bGRAYSeatPlug, twin))
				GRAY_RemoveWear();
		}
		m_bGRAYSeatPlug = false;
		if (!m_GRAYWear)
			return;
		m_GRAYWear.Inspect(close);
		if (!twin)
			return;

		// One collar and one dual PTT, even when the player carries spare sets.
		if (change)
			GRAY_RemoveSecond();
		if (!m_GRAYSecondWear && (second || !spare.IsEmpty()))
		{
			m_GRAYSecondWear = GRAY_WearView.Cast(GetGame().SpawnEntity(GRAY_WearView, m_GRAYLeadBody.GetWorld()));
			if (m_GRAYSecondWear && !m_GRAYSecondWear.Bind(m_GRAYLeadBody, second, m_iGRAYHeadgear, true, spare, false, true, m_GRAYWear.Headset()))
				GRAY_RemoveSecond();
		}
		if (m_GRAYSecondWear)
			m_GRAYSecondWear.Inspect(close);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_AudioExit(IEntity mount, out vector point, out vector exit, GRAY_LeadTorso torso, vector start)
	{
		return m_GRAYWear && m_GRAYWear.TerminateAt(mount, point, exit, torso, start);
	}
}

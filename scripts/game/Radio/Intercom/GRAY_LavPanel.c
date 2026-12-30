//! The hull and turret meshes already include the C-2298 guards, leads and
//! controls. Both observers use the same thin moving face over the stock rim.
class GRAY_LavPanel
{
	static const vector PASSAGE = "-0.29 1.42 -2.69";
	static const string REAR = "Passenger_l03";
	static const string CONTEXT = "gray_audio_Passenger_l03";

	static bool DoorPhone(IEntity car, string context)
	{
		return context == CONTEXT && car && car.GetPrefabData() && car.GetPrefabData().GetPrefabName().Contains("/LAV25/");
	}

	static bool BuiltIn(IEntity car, BaseCompartmentSlot seat)
	{
		if (!car || !seat || !car.GetPrefabData() || !car.GetPrefabData().GetPrefabName().Contains("/LAV25/"))
			return false;
		string name = seat.GetCompartmentName();
		return name == REAR || name == "PilotCompartment" || name == "TurretCompartment" || name == "Commander";
	}

	static const ResourceName FACE = "{FC6712C4E838402A}Assets/Items/Equipment/Radios/Intercom/Intercom_C2298_Face.xob";
	protected static ref array<GRAY_LavPanel> s_Fitted = {};
	protected BaseCompartmentSlot m_Seat;
	IEntity Plate;
	// Both hit targets share the same skeleton. The seat drives it while
	// occupied, including for observers who can also reach the rear face.
	GRAY_CrewDials SeatedDials;

	static GRAY_LavPanel ForPlate(IEntity plate)
	{
		foreach (GRAY_LavPanel face : s_Fitted)
		{
			if (face && face.Plate == plate)
				return face;
		}
		return null;
	}
	bool FullCase;

	// Weak registry. The port and the exterior sight share the same rear
	// face. Whichever is released last removes the presentation.
	static GRAY_LavPanel Fit(BaseCompartmentSlot seat, TNodeId node, vector site[4], bool full = false)
	{
		foreach (GRAY_LavPanel mounted : s_Fitted)
		{
			if (mounted && mounted.m_Seat == seat && mounted.Plate)
				return mounted;
		}
		ResourceName mesh = FACE;
		if (full)
			mesh = GRAY_CrewMount.LEGACY;
		IEntity plate = GRAY_LeadOutlet.Part(seat.GetOwner(), mesh, node);
		if (!plate)
			return null;
		plate.SetLocalTransform(site);
		GRAY_LavPanel fit = new GRAY_LavPanel();
		fit.Plate = plate;
		fit.FullCase = full;
		fit.m_Seat = seat;
		s_Fitted.Insert(fit);
		return fit;
	}

	void ~GRAY_LavPanel()
	{
		if (s_Fitted)
			s_Fitted.RemoveItem(this);
		if (Plate)
			delete Plate;
	}

	static void Jacks(out vector primary[4], out vector secondary[4])
	{
		GRAY_LeadOutlet.Face("-0.029 -0.054 -0.037", "0 -1 0", primary);
		Math3D.MatrixCopy(primary, secondary);
		secondary[3] = "0.029 -0.054 -0.037";
	}

	static BaseCompartmentSlot RearSeat(IEntity car)
	{
		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(car.FindComponent(BaseCompartmentManagerComponent));
		if (!mgr)
			return null;
		array<BaseCompartmentSlot> seats = {};
		mgr.GetCompartments(seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (seat && seat.GetCompartmentName() == REAR && BuiltIn(car, seat))
				return seat;
		}
		return null;
	}

	//! An open left leaf and a clear reach through the opening are both required.
	static bool Open(IEntity car)
	{
		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(car.FindComponent(BaseCompartmentManagerComponent));
		return mgr && mgr.GetDoorInfo(2) && mgr.IsDoorOpen(2) && !mgr.GetDoorUser(2);
	}

	//! The same panel can be worked from the bench or through the open door.
	//! Leave the assigned operator on the station with both live headset jacks.
	static bool Controls(IEntity car, IEntity user)
	{
		if (!car || !user)
			return false;
		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(user.FindComponent(CompartmentAccessComponent));
		if (!access)
			return false;
		BaseCompartmentSlot seat = access.GetCompartment();
		if (!seat)
			return Reach(car, user);
		GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(car.FindComponent(GRAY_VehicleComms));
		return kit && kit.HandsetSeat == REAR && !kit.PhoneAt(seat) && kit.CanReachPhone(user, seat);
	}

	static bool Reach(IEntity car, IEntity user)
	{
		SCR_ChimeraCharacter actor = SCR_ChimeraCharacter.Cast(user);
		if (!car || !actor || CompartmentAccessComponent.GetVehicleIn(actor) || !GRAY_RadioSpeaker.Alive(actor)
			|| actor.GetCharacterController().IsUnconscious() || GRAY_SpectatorVoice.Active(actor))
			return false;
		vector eye = car.CoordToLocal(actor.EyePosition());
		if (eye[2] > -2.83 || eye[2] < -4.12 || eye[0] < -0.98 || eye[0] > 0.48 || eye[1] < 0.68 || eye[1] > 2.25)
			return false;
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(car);
		if (!station || !station.AllowsExternalIntercom() || station.Wrecked())
			return false;
		if (!Open(car))
			return false;
		TraceParam ray = new TraceParam();
		ray.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		ray.Exclude = actor;
		ray.Start = actor.EyePosition();
		// The plate sits around the corner of the jamb. Reach through
		// the opening, then across to the selector.
		ray.End = car.CoordToParent(PASSAGE);
		if (car.GetWorld().TraceMove(ray, null) < 1)
			return false;
		ray.Start = ray.End;
		ray.End = car.CoordToParent("-0.635 1.629 -2.731");
		return car.GetWorld().TraceMove(ray, null) >= 1;
	}
}

class GRAY_LavTarget : GRAY_InstalledTarget
{
	override bool Available(IEntity user)
	{
		return Owner && GRAY_LavPanel.Controls(Station, user);
	}
}

modded class GRAY_VehicleComms
{
	protected ref GRAY_FixedPanel m_LavRear;
	protected ref GRAY_LavPanel m_RearFace;
	[RplProp()]
	protected int m_iRearSettings = -1;

	int PhoneSettings()
	{
		return GRAY_CrewBox.Set(RearSettings(), GRAY_ECrewControl.JACK, FreeJack());
	}

	int RearSettings()
	{
		if (m_iRearSettings < 0)
			return GRAY_CrewBox.Defaults(GRAY_ECrewModel.C2298);
		return m_iRearSettings;
	}

	void ShowRearSettings(int settings)
	{
		if (!Replication.IsServer() || m_iRearSettings == settings)
			return;
		m_iRearSettings = settings;
		Replication.BumpMe();
	}

	override protected void CrewPhoneChanged()
	{
		super.CrewPhoneChanged();
		if (m_LavRear)
			m_LavRear.RefreshRearPlug(this);
	}

	GRAY_FixedPanel RearPanel()
	{
		return m_LavRear;
	}

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if ((ExternalIntercom || HasPhoneBox()) && GetGame().InPlayMode() && !System.IsConsoleApp() && owner.GetPrefabData()
			&& owner.GetPrefabData().GetPrefabName().Contains("/LAV25/"))
			GetGame().GetCallqueue().CallLater(CheckRearPanel, 350);
	}

	protected void CheckRearPanel()
	{
		IEntity car = GetOwner();
		if (!car || car.IsDeleted())
			return;
		IEntity user = SCR_PlayerController.GetLocalControlledEntity();
		int interval = 1200;
		bool close = user && vector.DistanceSq(car.GetOrigin(), user.GetOrigin()) < 49;
		if (close)
			interval = 250;
		if (!close || !GRAY_Features.Enabled(GRAY_Features.VEHICLE_INTERCOM))
			DropRearPanel();
		else if (m_LavRear)
			m_LavRear.RefreshPlate();
		else
		{
			BaseCompartmentSlot seat = GRAY_LavPanel.RearSeat(car);
			vector site[4];
			if (seat && GRAY_CrewMount.Location(car, seat, site))
			{
				m_RearFace = GRAY_LavPanel.Fit(seat, -1, site);
				if (m_RearFace)
					m_LavRear = GRAY_FixedPanel.Rear(car, m_RearFace.Plate);
			}
		}
		if (m_LavRear)
			m_LavRear.RefreshRearPlug(this);
		GetGame().GetCallqueue().CallLater(CheckRearPanel, interval);
	}

	protected void DropRearPanel()
	{
		if (!m_LavRear)
			return;
		m_LavRear.Remove();
		m_LavRear = null;
		m_RearFace = null;
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(CheckRearPanel);
		DropRearPanel();
		super.OnDelete(owner);
	}
}

modded class SCR_PlayerController
{
	void GRAY_TurnRear(IEntity car, int control, int delta)
	{
		if (!car || !delta || !GetControlledEntity())
			return;
		RplId actor = GRAY_SpeakerReceiver.DeviceId(GetControlledEntity());
		RplId vehicle = GRAY_SpeakerReceiver.DeviceId(car);
		int step = 1;
		if (delta < 0)
			step = -1;
		if (Replication.IsServer())
			RpcAsk_GRAYRearDial(actor, vehicle, control, step);
		else
			Rpc(RpcAsk_GRAYRearDial, actor, vehicle, control, step);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYRearDial(RplId actor, RplId vehicle, int control, int step)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !body || !actor.IsValid() || !vehicle.IsValid() || actor != GRAY_SpeakerReceiver.DeviceId(body)
			|| (step != 1 && step != -1) || (control != GRAY_ECrewControl.MONITOR && control != GRAY_ECrewControl.VOLUME) || !GRAY_AdmitCrewKnob())
			return;
		GRAY_AdjustRear(GRAY_SpeakerReceiver.Resolve(vehicle), body, control, step);
	}

	// The wheel may request an absolute work line. Both paths require
	// reach to this same box and publish through its current occupant.
	protected void GRAY_AdjustRear(IEntity car, IEntity body, int control, int step, int position = -1)
	{
		if (!car || !car.FindComponent(GRAY_VehicleComms) || !GRAY_LavPanel.Controls(car, body))
			return;
		BaseCompartmentSlot seat = GRAY_LavPanel.RearSeat(car);
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(car);
		if (!seat || !station || station.ModelForSeat(seat) != GRAY_ECrewModel.C2298)
			return;
		IEntity occupant = seat.GetOccupant();
		GRAY_VehicleEndpoint panel;
		if (occupant)
		{
			panel = GRAY_CrewBox.Panel(occupant);
			if (!panel || !panel.Attached(occupant))
				return;
		}
		int settings = station.Settings(seat);
		if (panel)
			settings = panel.CrewSettings();
		int value = position;
		if (position < 0)
			value = GRAY_CrewBox.Value(settings, control) + step;
		if (value < 0 || value > GRAY_CrewBox.LastDetent(GRAY_ECrewModel.C2298, control))
			return;
		settings = GRAY_CrewBox.Set(settings, control, value);
		station.Remember(seat, settings);
		if (panel)
			panel.SetCrewSettings(settings);
	}
}

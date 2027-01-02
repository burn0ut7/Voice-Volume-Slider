[EntityEditorProps(category: "Voice Slider/Radio", description: "Visible controls on a mounted receiver-transmitter")]
class GRAY_ASIPHousingClass : GRAY_ASIPConsoleClass
{
}

//! The installed face is a visual and control surface on the same set.
//! It provides no radio audio, transmission route or new inventory item.
class GRAY_ASIPHousing : GRAY_ASIPConsole
{
	static const int HARDWARE = 15 | (1 << 18) | (1 << 19) | GRAY_ASIPSet.LIFTED;

	protected int m_iKnobs = -1;
	protected ref GRAY_ASIPLSMotion m_SpeakerMotion;
	protected IEntity m_Accessory;
	protected vector m_Joints;
	protected vector m_Goal;
	protected float m_fLift;
	protected float m_fPull;
	protected GRAY_RackUnit m_Unit;
	protected bool m_bReadout;
	protected int m_iPressed = -1;
	protected int m_iEcho;

	[RplProp()]
	protected int m_iRack;

	[RplProp(onRplName: "Attach")]
	protected RplId m_Vehicle = RplId.Invalid();
	protected IEntity m_FittedVehicle;

	protected void CoverShelf(IEntity vehicle)
	{
		if (System.IsConsoleApp() || m_FittedVehicle == vehicle)
			return;
		if (m_FittedVehicle)
			GRAY_MountedSet.ReceiverFitted(m_FittedVehicle, false);
		m_FittedVehicle = vehicle;
		if (vehicle)
			GRAY_MountedSet.ReceiverFitted(vehicle, true);
	}

	void Fasten(IEntity car)
	{
		CoverShelf(car);
		m_Vehicle = GRAY_SpeakerReceiver.DeviceId(car);
		Replication.BumpMe();
	}

	protected void Attach()
	{
		if (Replication.IsServer() || m_Vehicle == RplId.Invalid())
			return;

		IEntity vehicle = GRAY_SpeakerReceiver.Resolve(m_Vehicle);
		if (GRAY_ASIPPosition.Secure(vehicle, GetOwner()))
		{
			CoverShelf(vehicle);
			Pose();
		}
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer())
			GetGame().GetCallqueue().Call(Attach);
	}

	override void OnDelete(IEntity owner)
	{
		CoverShelf(null);
		if (GetGame())
		{
			GetGame().GetCallqueue().Remove(Attach);
			GetGame().GetCallqueue().Remove(Raise);
		}
		super.OnDelete(owner);
	}

	void Mirror(GRAY_RackUnit owner, GRAY_ASIPMachine machine, bool supply)
	{
		m_Unit = owner;
		m_iRack = owner.Slot();
		Show(machine, supply);
	}

	bool HasReadout()
	{
		return Replication.IsServer() || m_bReadout;
	}

	void ForgetReadout()
	{
		if (Replication.IsServer())
			return;
		m_bReadout = false;
		m_sDisplay = "";
		m_iPage = 0;
		m_iClockShift = 0;
		m_iStroke = 0;
		Echo(false);
	}

	void ReceivePage(int page, string label, int shift, int stroke)
	{
		if (Replication.IsServer())
			return;
		m_iPage = page;
		m_sDisplay = label;
		m_iClockShift = shift;
		m_iStroke = stroke;
		Echo(m_bReadout);
		m_bReadout = true;
		RefreshGlass();
	}

	void SendPage(SCR_PlayerController pc, RplId id)
	{
		if (!Replication.IsServer() || !pc || !Machine() || !GRAY_ASIPGlass.Nearby(pc.GetControlledEntity(), GetOwner()))
			return;
		pc.GRAY_RackPage(id, m_iPage, m_sDisplay, m_iClockShift, m_iStroke);
	}

	// Mirrors are optional. Lookers never own the dial or get command
	// permission. Send the active page on changes, never the memory bank.
	override protected void PublishReadout()
	{
		super.PublishReadout();
		Echo(true);
		RplId id = GRAY_SpeakerReceiver.DeviceId(GetOwner());
		if (id == RplId.Invalid() || !Replication.IsServer())
			return;
		PlayerManager players = GetGame().GetPlayerManager();
		array<int> ids = {};
		players.GetPlayers(ids);
		foreach (int player : ids)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(player));
			if (pc && pc != GetGame().GetPlayerController())
				SendPage(pc, id);
		}
	}

	// Mirrors have one physical cap per digit. A newcomer sees a held key
	// immediately, without replaying the last tap on a previously idle set.
	protected void Echo(bool taps)
	{
		if (System.IsConsoleApp() || m_iEcho == m_iStroke)
			return;
		m_iEcho = m_iStroke;
		GetGame().GetCallqueue().Remove(Raise);
		int key = -1;
		bool held = (m_iStroke & GRAY_ASIPMachine.HELD) != 0;
		if (m_iStroke && (taps || held))
			key = m_iStroke & 15;
		if (key != m_iPressed)
		{
			MoveCap(m_iPressed, false);
			m_iPressed = key;
			MoveCap(key, true);
			GetOwner().Update();
		}
		if (key >= 0 && !held)
			GetGame().GetCallqueue().CallLater(Raise, 180);
	}

	protected void MoveCap(int key, bool down)
	{
		if (Kind() == GRAY_EPackType.RT1796)
			GRAY_PackFace.Echo(GetOwner(), key, down);
		else if (Kind() == GRAY_EPackType.ASIP)
			GRAY_ASIPFace.Cap(GetOwner(), key, down);
	}

	protected void Raise()
	{
		if (m_iPressed < 0 || !GetOwner() || GetOwner().IsDeleted())
			return;
		MoveCap(m_iPressed, false);
		m_iPressed = -1;
		GetOwner().Update();
	}

	override protected void Changed()
	{
		super.Changed();
		int next = Controls() & HARDWARE;
		if (System.IsConsoleApp())
			return;
		if (Kind() != GRAY_EPackType.ASIP)
		{
			Pose();
			return;
		}
		if (!m_SpeakerMotion)
			m_SpeakerMotion = new GRAY_ASIPLSMotion();
		if (!m_SpeakerMotion.Changed(Circuit()) && m_iKnobs == next)
			return;
		// One writer for the physical joints. Changing two or more detents in
		// one frame only changes the destination. No interim snap to a stop.
		bool first = m_iKnobs < 0;
		m_iKnobs = next;
		m_Goal = Vector(GRAY_ASIPFace.DetentAngle(next & 15), GRAY_ASIPFace.Breaker(next), GRAY_ASIPFace.Remote(next));
		m_fPull = 0;
		if (next & GRAY_ASIPSet.LIFTED)
			m_fPull = 1;
		if (first)
		{
			m_fLift = m_fPull;
			m_Joints = m_Goal;
			Pose();
		}
		else
			SetEventMask(GetOwner(), EntityEvent.FRAME);
	}

	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		float travel = timeSlice * 420;
		for (int i; i < 3; ++i)
		{
			float remaining = m_Goal[i] - m_Joints[i];
			if (Math.AbsFloat(remaining) <= travel)
				m_Joints[i] = m_Goal[i];
			else
				m_Joints[i] = m_Joints[i] + Math.Clamp(remaining, -travel, travel);
		}
		m_fLift += Math.Clamp(m_fPull - m_fLift, -timeSlice * 7, timeSlice * 7);
		m_SpeakerMotion.Advance(timeSlice);
		Pose();
		if (m_Joints == m_Goal && m_fLift == m_fPull && !m_SpeakerMotion.Moving())
			ClearEventMask(owner, EntityEvent.FRAME);
	}

	override GRAY_ASIPMachine Machine()
	{
		if (m_Unit && m_Unit.Housing() == GetOwner())
			return m_Unit.ASIPMachine();
		return null;
	}

	int Rack()
	{
		return m_iRack;
	}

	IEntity Accessory()
	{
		if (Kind() != GRAY_EPackType.ASIP)
			return null;
		if (m_Accessory)
			return m_Accessory;
		for (IEntity part = GetOwner().GetChildren(); part; part = part.GetSibling())
		{
			if (part.GetAnimation() && part.GetAnimation().GetBoneIndex("i_ls_switch") != -1)
			{
				m_Accessory = part;
				break;
			}
		}
		return m_Accessory;
	}

	IEntity Adapter()
	{
		for (IEntity base = GetOwner().GetChildren(); base; base = base.GetSibling())
		{
			if (base.GetAnimation() && base.GetAnimation().GetBoneIndex("i_breaker") != -1)
				return base;
		}
		return null;
	}

	static GRAY_ASIPHousing Station(IEntity car, int index)
	{
		if (!car)
			return null;
		for (IEntity part = car.GetChildren(); part; part = part.GetSibling())
		{
			GRAY_ASIPHousing panel = GRAY_ASIPHousing.Cast(part.FindComponent(GRAY_ASIPHousing));
			if (panel && panel.Rack() == index)
				return panel;
		}
		return null;
	}

	// Use the character's eyes, never the close-up camera. The same limit
	// applies to the fitted receiver and to the ordinary shelf on the hull.
	static bool InRange(SCR_ChimeraCharacter body, vector panel)
	{
		return body && vector.DistanceSq(body.EyePosition(), panel) <= 2.65 * 2.65;
	}

	override bool WithinReach(SCR_ChimeraCharacter body, bool trace)
	{
		IEntity panel = GetOwner();
		return panel && panel.GetParent() && Mounted() && InRange(body, panel.CoordToParent("0 0 0.044"));
	}

	override bool Authorized(SCR_PlayerController pc)
	{
		if (!pc || !Replication.IsServer() || !Machine() || !m_Unit)
			return false;
		SCR_ChimeraCharacter person = SCR_ChimeraCharacter.Cast(pc.GetControlledEntity());
		if (!person || !GRAY_RadioSpeaker.Alive(person) || person.GetCharacterController().IsUnconscious() || GRAY_SpectatorVoice.Active(person) || !WithinReach(person, true))
			return false;
		GRAY_VehicleStation car = GRAY_VehicleStation.Resolve(GetOwner().GetParent());
		return car && car.GetOwner() == m_Unit.VehicleOwner() && car.AllowsRack() && !car.Wrecked() && car.HasSupply();
	}

	GRAY_ASIPConsole Source(SCR_ChimeraCharacter body, bool trace)
	{
		if (!WithinReach(body, trace))
			return null;
		// Keep the actual crew handset for operators who already have it.
		// Everyone else can still use the hardware without a voice endpoint.
		if (CompartmentAccessComponent.GetVehicleIn(body) == GetOwner().GetParent())
		{
			GRAY_ASIPConsole terminal = CrewRadio(body, m_iRack);
			if (terminal)
				return terminal;
		}
		return this;
	}

	static GRAY_ASIPConsole CrewRadio(IEntity body, int slot)
	{
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		if (!mic)
			return null;
		BaseRadioComponent device = mic.GRAY_ResolveVehicleRadio(true, body, slot);
		if (!device)
			return null;
		GRAY_ASIPConsole radio = GRAY_ASIPConsole.Find(device.GetOwner());
		if (radio && radio.Terminal() && radio.Terminal().Attached(body) && radio.Mounted())
			return radio;
		return null;
	}

	override bool Command(SCR_PlayerController pc, int key, int step)
	{
		// A walk-up operator has the front panel, but no ownership of the
		// carrier, antenna, dock or another player's microphone.
		if (Kind() != GRAY_EPackType.ASIP)
		{
			if (key == GRAY_EASIPKey.DOCK || key == GRAY_EASIPKey.BEND || key == GRAY_EASIPKey.SOCKET || key == GRAY_EPackKey.HIGH_SOCKET)
				return false;
			return super.Command(pc, key, step);
		}
		if (key > GRAY_EASIPKey.SELECTOR && key != GRAY_EASIPKey.BREAKER && key != GRAY_EASIPKey.LOCAL
			&& key != GRAY_EASIPKey.LIFT && key != GRAY_EASIPKey.LS_POWER && key != GRAY_EASIPKey.LS_VOLUME
			&& key != GRAY_EASIPKey.CHANNEL && key != GRAY_EASIPKey.POWER && key != GRAY_EASIPKey.LEVEL)
			return false;
		return super.Command(pc, key, step);
	}

	void Pose()
	{
		IEntity body = GetOwner();
		if (Kind() != GRAY_EPackType.ASIP)
		{
			if (body && !body.IsDeleted())
				GRAY_PackFace.Pose(this, body, Adapter());
			return;
		}
		if (m_iKnobs < 0 || System.IsConsoleApp() || !body || body.IsDeleted())
			return;

		GRAY_ASIPFace.Joint(body, "i_selector", Vector(0, 0, m_Joints[0]), Vector(0, 0, -m_fLift * GRAY_ASIPSet.PULL_METRES));
		body.Update();
		IEntity tray = Adapter();
		if (!tray)
			return;
		GRAY_ASIPFace.Joint(tray, "i_breaker", Vector(0, 0, m_Joints[1]));
		GRAY_ASIPFace.Joint(tray, "i_remote", Vector(m_Joints[2], 0, 0));
		tray.Update();
		if (m_SpeakerMotion)
			m_SpeakerMotion.Apply(Accessory(), true);
	}
}

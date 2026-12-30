//! LS-671/VRC on the primary shelf. One set of controls and one handset
//! socket per installation, shared even when nobody occupies a seat.
class GRAY_LS671Target : GRAY_InstalledTarget
{
	GRAY_LS671Panel Face;

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (!Face)
			return;
		if (phase == GRAY_EPanelEvent.PRESS)
		{
			if (id == GRAY_ELSControl.VOLUME)
				id = GRAY_ELSControl.PULL;
			Face.Operate(id, 0);
		}
		else if (phase == GRAY_EPanelEvent.TURN && delta)
			Face.Operate(id, delta);
	}
}

class GRAY_LS671Panel : GRAY_FixedPanel
{
	static const ResourceName MODEL = "{B806F60FC7C85D89}Assets/Items/Equipment/Radios/Intercom/Speaker_LS671.xob";

	protected GRAY_VehicleComms m_Kit;
	protected GRAY_PanelControl m_Power;
	protected GRAY_PanelControl m_Level;
	protected TNodeId m_Lamp;
	protected int m_iPower = -1;
	protected int m_iLevel = -1;
	protected int m_iPull = -1;
	protected int m_iLamp = -1;
	protected bool m_bMoving;
	protected float m_fLast;

	//------------------------------------------------------------------------------------------------
	static GRAY_LS671Panel CopySpeaker(IEntity model, IEntity actor, GRAY_VehicleStation station)
	{
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(actor);
		if (!mic || !station || !station.Loudspeaker)
			return null;
		BaseRadioComponent endpoint = mic.GRAY_ResolveVehicleRadio(true, actor);
		if (!endpoint)
			return null;
		GRAY_LS671Panel copy = Install(model, station.Loudspeaker);
		if (copy)
		{
			copy.m_bPrivate = true;
			copy.m_Jack.Endpoint = endpoint;
			copy.m_Jack.Wearer = actor;
		}
		return copy;
	}

	override bool CanLean(IEntity user)
	{
		return m_Kit && m_Jack.Wearer == user && m_Jack.Available(user) && GRAY_LS671.Installation(user) == GRAY_VehicleStation.Resolve(m_Jack.Station);
	}

	override void RefreshPlate()
	{
		Sync();
	}

	override void EndLean()
	{
		super.EndLean();
		GetGame().GetCallqueue().Remove(Advance);
	}

	static GRAY_LS671Panel Install(IEntity speaker, GRAY_VehicleComms fit)
	{
		vector lever[4], knob[4];
		if (!speaker || !fit || !GRAY_LeadOutlet.Bone(speaker, "i_ls_switch", lever) || !GRAY_LeadOutlet.Bone(speaker, "i_ls_volume", knob))
			return null;

		GRAY_LS671Target item = new GRAY_LS671Target(speaker);
		GRAY_LS671Panel face = new GRAY_LS671Panel(item);
		item.Station = fit.GetOwner();
		item.Face = face;
		face.m_Kit = fit;
		face.m_Jack = item;
		face.m_Lamp = speaker.GetAnimation().GetBoneIndex("i_ls_lamp");
		face.m_Highlight.Quiet = true;
		face.m_vCentre = (lever[3] + knob[3]) * 0.5;
		face.m_vOut = knob[2];
		face.m_fRadius = 0.105;
		face.m_Power = face.Control(GRAY_ELSControl.POWER, "i_ls_switch", lever, 0.012, 0.017, "0 1 0");
		face.m_Level = face.Control(GRAY_ELSControl.VOLUME, "i_ls_volume", knob, 0.015, 0.018, "0 0 -1");
		face.Sync(true);
		return face;
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_PanelControl Control(int id, string joint, vector pose[4], float radius, float length, vector axis)
	{
		GRAY_PanelControl part = Add(id, GRAY_EPanelPart.KNOB, pose[3] + pose[2] * (length * 0.5),
			-pose[0] * radius, -pose[1] * radius, 1, -1, joint);
		part.ConfigureMotion(vector.Zero, axis);
		part.MechanicalStops = true;
		part.PushPull = true;
		part.Profile(pose[3], pose[2], {Vector(-0.003, radius, 0), Vector(length, radius, 0)});
		return part;
	}

	//------------------------------------------------------------------------------------------------
	// Only a local front seat gets a pointer target. Observers see the same
	// controls without a per-frame aim test or a second copy of the box.
	void Seat(IEntity body, BaseRadioComponent endpoint)
	{
		if (!body || !endpoint || !GRAY_LS671.Available(body))
			return;
		m_Jack.Endpoint = endpoint;
		m_Jack.Wearer = body;
		if (!s_Nearby.Contains(this))
			s_Nearby.Insert(this);
		Sync();
	}

	//------------------------------------------------------------------------------------------------
	void Unseat(IEntity body)
	{
		if (body != m_Jack.Wearer)
			return;
		Remove();
		m_Jack.Endpoint = null;
		m_Jack.Wearer = null;
	}

	//------------------------------------------------------------------------------------------------
	// Reuse the installed geometry and joints during a physical close-up.
	// The shelf and the normal cabin sight never take input simultaneously.
	void ShareControls(array<ref GRAY_PanelControl> parts)
	{
		parts.Insert(m_Power);
		parts.Insert(m_Level);
	}

	//------------------------------------------------------------------------------------------------
	void Operate(int control, int delta)
	{
		if (!m_bPrivate && GRAY_ASIPView.Current())
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (!pc || !m_Kit)
				return;
			int key = GRAY_EASIPKey.LS_VOLUME;
			if (control == GRAY_ELSControl.POWER)
				key = GRAY_EASIPKey.LS_POWER;
			pc.GRAY_StepShelf(m_Jack.Station, key, delta, m_Kit.LSPull() != 0);
			return;
		}
		IEntity body = m_Jack.Wearer;
		if (!body || body != SCR_PlayerController.GetLocalControlledEntity() || !m_Jack.Available(body))
			return;
		int previous = GRAY_LS671.Read(body, control);
		if (previous < 0)
			return;
		if (control == GRAY_ELSControl.VOLUME)
		{
			if (delta && GRAY_LS671.Change(body, control, previous, delta))
				Sync();
			return;
		}
		int value = 1 - previous;
		if (delta)
			value = delta > 0;
		if (value != previous && GRAY_LS671.Change(body, control, value))
			Sync();
	}

	//------------------------------------------------------------------------------------------------
	void Sync(bool snap = false)
	{
		IEntity owner = m_Jack.Owner;
		if (!owner || !m_Kit)
			return;
		int power = m_Kit.LSOn();
		int pull = m_Kit.LSPull();
		int volume = m_Kit.LSLevel(pull != 0);
		GRAY_VehicleStation station = GRAY_VehicleStation.Resolve(m_Jack.Station);
		int lamp = power && station && station.HasSupply() && station.SupplySwitch() == GRAY_EIntercomPower.NORMAL;
		if (m_iLamp != lamp && m_Lamp != -1 && owner.GetAnimation())
		{
			m_iLamp = lamp;
			vector lens[4];
			Math3D.MatrixIdentity4(lens);
			lens[3] = Vector(0, 0, 0.00128 * lamp);
			owner.GetAnimation().SetBoneMatrix(owner, m_Lamp, lens);
		}
		if (power == m_iPower && pull == m_iPull && volume == m_iLevel)
			return;
		m_iPower = power;
		m_iPull = pull;
		m_iLevel = volume;
		m_Power.SetAngle(power * 50);
		m_Level.SetStroke("0 0 0.0033", pull, 13.5 * (volume - 10), "0 0 0.0033");
		if (snap)
		{
			m_Power.Animate(owner, 1);
			m_Level.Animate(owner, 1);
		}
		else if (!m_bMoving)
		{
			m_fLast = owner.GetWorld().GetWorldTime();
			m_bMoving = true;
			GetGame().GetCallqueue().CallLater(Advance, 16, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Advance()
	{
		IEntity owner = m_Jack.Owner;
		if (!owner || owner.IsDeleted() || (m_Power.StrokeComplete(0) && m_Level.StrokeComplete(m_iPull)))
		{
			GetGame().GetCallqueue().Remove(Advance);
			m_bMoving = false;
			return;
		}
		float now = owner.GetWorld().GetWorldTime();
		float dt = (now - m_fLast) * 0.001;
		m_fLast = now;
		m_Power.Animate(owner, dt);
		m_Level.Animate(owner, dt);
	}

	//------------------------------------------------------------------------------------------------
	void Detach()
	{
		GetGame().GetCallqueue().Remove(Advance);
		Remove();
	}
}

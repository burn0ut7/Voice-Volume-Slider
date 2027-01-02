class GRAY_ASIPTarget : GRAY_PanelTarget
{
	GRAY_ASIPConsole Console;
	protected SCR_VONController m_VON;
	protected BaseTransceiver m_PTT;

	void EndPTT()
	{
		if (m_VON && m_PTT)
			m_VON.GRAY_PanelPTT(m_PTT, false);
		m_PTT = null;
		m_VON = null;
	}

	// The physical microphone belongs to the existing crew VON entry. An
	// observer at the door cannot create a new radio route by pressing it.
	protected void Handset(GRAY_EPanelEvent phase)
	{
		if (phase == GRAY_EPanelEvent.RELEASE || phase == GRAY_EPanelEvent.CANCEL)
		{
			EndPTT();
			return;
		}
		if (phase != GRAY_EPanelEvent.PRESS || m_PTT || !Console || !Console.Terminal())
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !Console.Terminal().Attached(pc.GetControlledEntity()))
			return;
		BaseTransceiver dial = Console.Dial();
		if (!dial || !dial.GetRadio() || !dial.GetRadio().IsPowered())
			return;
		m_VON = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		if (m_VON)
		{
			m_PTT = dial;
			m_VON.GRAY_PanelPTT(dial, true);
		}
	}

	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (id == GRAY_EASIPKey.HANDSET_PTT)
		{
			Handset(phase);
			return;
		}
		if (id == GRAY_EASIPKey.LS_VOLUME && Console)
		{
			if (phase == GRAY_EPanelEvent.PRESS)
				Console.Request(id);
			else if (phase == GRAY_EPanelEvent.TURN)
			{
				int direction = Math.ClampInt(delta, -1, 1);
				for (int i; i < Math.Min(4, Math.AbsInt(delta)); ++i)
					Console.Request(id, direction);
			}
			return;
		}
		if (id == GRAY_EASIPKey.SOCKET)
		{
			if (!Console || Console.Turning())
				return;
			if (phase == GRAY_EPanelEvent.TURN && delta < 0)
			{
				if (Console.Whip())
					Console.Request(GRAY_EASIPKey.SOCKET, -1);
				else
					Console.Request(GRAY_EASIPKey.SOCKET, 1);
			}
			else if (phase == GRAY_EPanelEvent.PRESS)
			{
				if (Console.Whip())
					Console.Request(GRAY_EASIPKey.BEND);
				else
					Console.Request(GRAY_EASIPKey.SOCKET, 0);
			}
			return;
		}
		if (Console && Console.Kind() != GRAY_EPackType.ASIP)
			GRAY_PackFace.Input(Console, id, phase, delta);
		else
			GRAY_ASIPFace.Event(Console, id, phase, delta);
	}
}

class GRAY_ASIPPanel : GRAY_RadioPanel
{
	protected ref GRAY_ASIPFace m_Face;
	protected GRAY_ASIPConsole m_Console;
	protected GRAY_PanelControl m_Breaker, m_Remote;
	protected ref GRAY_ASIPTarget m_Audio;
	protected ref GRAY_ASIPLSMotion m_LocalMotion;
	protected int m_iStroke;
	protected int m_iPeerKey = -1;
	protected float m_fPeerLift;
	protected int m_iLastPose = -1;
	protected float m_fSettle;
	protected bool m_bFixed;
	protected GRAY_AudioStorage m_Ports;
	protected ref array<ref GRAY_InstalledTarget> m_Sockets;

	protected void BindSockets(IEntity audio)
	{
		IEntity actor = SCR_PlayerController.GetLocalControlledEntity();
		IEntity vehicle = CompartmentAccessComponent.GetVehicleIn(actor);
		GRAY_ASIPHousing housing = GRAY_ASIPHousing.Cast(m_Console);
		if (housing)
			vehicle = housing.GetOwner().GetParent();
		else if (!vehicle || !m_Console.Terminal() || !m_Console.Dial() || !m_Console.Terminal().Attached(actor))
			return;
		m_Ports = GRAY_AudioStorage.Find(vehicle);
		if (!m_Ports || !m_Ports.Shared())
			return;
		m_Sockets = {};
		for (int i; i < m_Ports.GetSlotsCount(); i++)
		{
			IEntity part = m_Device.Owner;
			if (i == GRAY_AudioStorage.SPEAKER)
				part = audio;
			vector pin[4];
			if (!part || !GRAY_AudioStorage.JackPose(part, i, pin))
				continue;
			GRAY_InstalledTarget jack = new GRAY_InstalledTarget(part);
			jack.Wearer = actor;
			jack.Station = vehicle;
			if (!housing)
				jack.Endpoint = m_Console.Dial().GetRadio();
			jack.SocketIndex = i;
			jack.Action = GRAY_EPlugAction.LEAD;
			jack.Attach(this, pin, GRAY_LeadOutlet.U229);
			m_Sockets.Insert(jack);
		}
	}

	void Bind(GRAY_ASIPConsole console, IEntity adapter, bool fixed = false, IEntity audio = null)
	{
		m_bFixed = fixed;
		m_Console = console;
		m_Face = GRAY_PackFace.Panel(console);
		m_Face.Build(this, adapter != null, fixed);
		if (!(console.Stroke() & GRAY_ASIPMachine.HELD))
			m_iStroke = console.Stroke();
		SetGripViews(vector.Zero, -45, 45, -34, 0);
		if (adapter)
		{
			GRAY_ASIPTarget supply = new GRAY_ASIPTarget(adapter);
			supply.Console = console;
			UseTarget(supply);
			GRAY_PackFace pack = GRAY_PackFace.Cast(m_Face);
			if (pack)
			{
				pack.Adapter(this);
				UseTarget();
				return;
			}
			m_Breaker = Add(GRAY_EASIPKey.BREAKER, GRAY_EPanelPart.KEY, "0.043 -0.075 0.036", "-0.0033 0 0", "0 -0.0033 0", 1, 0, "i_breaker");
			m_Breaker.RiggedShape(GRAY_ASIPSkins.Toggle("0.043 -0.075 0.0274"), "-90 0 0");
			m_Remote = Add(GRAY_EASIPKey.LOCAL, GRAY_EPanelPart.KEY, "-0.006 -0.087 0.036", "-0.0033 0 0", "0 -0.0033 0", 1, 0, "i_remote");
			m_Remote.RiggedShape(GRAY_ASIPSkins.Toggle("-0.006 -0.087 0.0274"), "-90 0 0");
			m_Remote.ConfigureMotion(vector.Zero, "1 0 0");
			m_Breaker.FollowJoint = fixed;
			m_Remote.FollowJoint = fixed;
			UseTarget();
		}
		if (audio)
		{
			BindAudio(audio);
			BindSockets(audio);
		}
	}

	protected void BindAudio(IEntity audio)
	{
		m_Audio = new GRAY_ASIPTarget(audio);
		m_Audio.Console = m_Console;
		if (!m_bFixed)
			m_LocalMotion = new GRAY_ASIPLSMotion();
		UseTarget(m_Audio);
		GRAY_PanelControl toggle = Add(GRAY_EASIPKey.LS_POWER, GRAY_EPanelPart.KEY, "0.0705 -0.188 0.0548", "-0.0022 0 0", "0 -0.0022 0", 1, 0, "i_ls_switch");
		toggle.RiggedShape(GRAY_ASIPSkins.LSwitch("0.0705 -0.188 0.04555"), "-90 0 0");
		toggle.FollowJoint = true;
		GRAY_PanelControl volume = Add(GRAY_EASIPKey.LS_VOLUME, GRAY_EPanelPart.KNOB, "-0.01035 -0.287 0.055", "-0.00888 0 0", "0 -0.00888 0", 1, 0, "i_ls_volume");
		volume.RiggedShape(GRAY_ASIPSkins.LVolume("-0.01035 -0.287 0.04379"), "180 0 0");
		volume.FollowJoint = true;
		volume.PushPull = true;
		if (!m_bFixed && m_Console.Terminal() && m_Console.Dial())
		{
			GRAY_PanelControl mic = Add(GRAY_EASIPKey.HANDSET_PTT, GRAY_EPanelPart.KEY, "-0.0627 -0.2486 0.0981", "-0.005 0 0", "0 -0.009 0", 0.3, 0, "i_ptt", 0.00135);
			mic.RiggedShape(GRAY_ASIPSkins.HandsetPTT("-0.0646921 -0.249433 0.0964862"), "-90 0 0");
			mic.ConfigureMotion("-0.574 -0.320 0.754", vector.Zero);
		}
		UseTarget();
	}

	void HighFitting(IEntity aerial)
	{
		GRAY_PackFace pack = GRAY_PackFace.Cast(m_Face);
		if (pack)
			pack.HighFitting(aerial);
	}

	void ResumeLook()
	{
		m_bSnapped = false;
	}

	override protected int Buttons(InputManager input)
	{
		int keys = super.Buttons(input);
		// Wrist rotation applies only to a free model, never a bolted rack.
		if (m_bFixed || GRAY_ASIPView.Viewing(SCR_PlayerController.GetLocalControlledEntity()))
			keys &= ~(128 | 1024);
		return keys;
	}

	// Reuse the held radio's centre sight, click, drag and key animation.
	void Refresh(float dt, IEntity aerial = null)
	{
		if (!m_Console)
			return;
		m_Face.Update(m_Console, aerial);
		if (m_Sockets && m_Ports)
		{
			foreach (GRAY_InstalledTarget jack : m_Sockets)
			{
				IEntity device = m_Ports.Get(jack.SocketIndex);
				jack.Fitted(device != null, GRAY_AudioStorage.Phone(device));
			}
		}
		if (m_LocalMotion && (m_LocalMotion.Changed(m_Console.Circuit()) || m_LocalMotion.Moving()))
		{
			m_LocalMotion.Advance(dt);
			m_LocalMotion.Apply(m_Audio.Owner);
		}
		int pulse = m_Console.Stroke();
		if (pulse != m_iStroke)
		{
			m_iStroke = pulse;
			if (!pulse || (pulse >> 12) == SCR_PlayerController.GetLocalPlayerId())
				ReleasePeerKey();
			else
			{
				if (m_iPeerKey != (pulse & 15))
				{
					ReleasePeerKey();
					m_iPeerKey = pulse & 15;
					ShowKey(m_iPeerKey, true);
				}
				m_fPeerLift = 0.18;
			}
		}
		if (m_iPeerKey >= 0 && !(pulse & GRAY_ASIPMachine.HELD))
		{
			m_fPeerLift -= dt;
			if (m_fPeerLift <= 0)
				ReleasePeerKey();
		}
		int word = m_Console.Controls();
		if (!m_bFixed && word != m_iLastPose)
		{
			m_iLastPose = word;
			if (m_Breaker)
			{
				m_Breaker.SetAngle(GRAY_ASIPFace.Breaker(word));
				m_Remote.SetAngle(GRAY_ASIPFace.Remote(word));
			}
			// The panel animator turns through the arc at 420 degrees/s.
			m_fSettle = 0.6;
		}
		Update(dt, true);
		if (m_fSettle > 0)
		{
			m_fSettle -= dt;
			m_Device.Owner.Update();
			if (m_Breaker)
				m_Breaker.Target.Owner.Update();
		}
	}

	protected void ReleasePeerKey()
	{
		// A local press on the same cap can outlive the remote pulse.
		if (m_iPeerKey >= 0 && (!m_Captured || m_Captured.Id != m_iPeerKey))
			ShowKey(m_iPeerKey, false);
		m_iPeerKey = -1;
	}

	int Focused()
	{
		if (m_Captured)
			return m_Captured.Id;
		if (m_Focus && m_Focus.Enabled && m_Focus.Visible)
			return m_Focus.Id;
		return -1;
	}

	void Finish()
	{
		Close();
		if (m_Audio)
			m_Audio.EndPTT();
		ResetMotion();
	}
}

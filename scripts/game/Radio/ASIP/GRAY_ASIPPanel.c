class GRAY_ASIPTarget : GRAY_PanelTarget
{
	GRAY_ASIPConsole Console;

	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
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
		GRAY_ASIPFace.Event(Console, id, phase, delta);
	}
}

class GRAY_ASIPPanel : GRAY_RadioPanel
{
	protected ref GRAY_ASIPFace m_Face;
	protected GRAY_ASIPConsole m_Console;
	protected GRAY_PanelControl m_Breaker, m_Remote;
	protected int m_iStroke;
	protected int m_iPeerKey = -1;
	protected float m_fPeerLift;
	protected int m_iLastPose = -1;
	protected float m_fSettle;
	protected bool m_bFixed;

	void Bind(GRAY_ASIPConsole console, IEntity adapter, bool fixed = false)
	{
		m_bFixed = fixed;
		m_Console = console;
		m_Face = new GRAY_ASIPFace();
		m_Face.Build(this, adapter != null, fixed);
		if (!(console.Stroke() & GRAY_ASIPMachine.HELD))
			m_iStroke = console.Stroke();
		SetGripViews(vector.Zero, -45, 45, -34, 0);
		if (adapter)
		{
			GRAY_ASIPTarget supply = new GRAY_ASIPTarget(adapter);
			supply.Console = console;
			UseTarget(supply);
			m_Breaker = Add(GRAY_EASIPKey.BREAKER, GRAY_EPanelPart.KEY, "0.043 -0.075 0.036", "-0.0033 0 0", "0 -0.0033 0", 1, 0, "i_breaker");
			m_Breaker.RiggedShape(GRAY_ASIPSkins.Toggle("0.043 -0.075 0.0274"), "-90 0 0");
			m_Remote = Add(GRAY_EASIPKey.LOCAL, GRAY_EPanelPart.KEY, "-0.006 -0.087 0.036", "-0.0033 0 0", "0 -0.0033 0", 1, 0, "i_remote");
			m_Remote.RiggedShape(GRAY_ASIPSkins.Toggle("-0.006 -0.087 0.0274"), "-90 0 0");
			m_Remote.ConfigureMotion(vector.Zero, "1 0 0");
			m_Breaker.FollowJoint = fixed;
			m_Remote.FollowJoint = fixed;
			UseTarget();
		}
	}

	void ResumeLook()
	{
		m_bSnapped = false;
	}

	override protected int Buttons(InputManager input)
	{
		int keys = super.Buttons(input);
		// Wrist rotation applies only to a free model, never a bolted rack.
		if (m_bFixed)
			keys &= ~1024;
		return keys;
	}

	// Reuse the held radio's centre sight, click, drag and key animation.
	void Refresh(float dt, IEntity aerial = null)
	{
		if (!m_Console)
			return;
		m_Face.Update(m_Console, aerial);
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
		ResetMotion();
	}
}

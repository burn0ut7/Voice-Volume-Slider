//! The same gesture as the wheel, selected by touching the actual connector.
//! Each socket owns its own target, so it cannot reinterpret a keypad ID.
class GRAY_AudioTarget : GRAY_PanelTarget
{
	protected GRAY_HandheldRadioComponent m_Radio;
	protected GRAY_PanelControl m_Control;
	protected vector m_vFace;
	protected vector m_vOut;
	protected bool m_bCollar;
	protected bool m_bBoot;

	//------------------------------------------------------------------------------------------------
	static void Install(GRAY_HandheldRadioComponent radio, GRAY_RadioPanel panel)
	{
		if (!radio.m_GRAYRadioKit || !radio.m_GRAYRadioKit.Audio)
			return;
		GRAY_AudioSocket jack = radio.m_GRAYRadioKit.Audio;
		vector pose[4];
		if (!jack.Pose(radio.GetOwner(), pose))
			return;
		GRAY_AudioTarget target = new GRAY_AudioTarget(radio.GetOwner());
		target.m_Radio = radio;
		target.m_vFace = pose[3];
		target.m_vOut = pose[2];
		target.m_bCollar = jack.Plug == GRAY_LeadOutlet.U229;
		target.m_bBoot = !jack.Plug.IsEmpty() && !target.m_bCollar;
		float radius = 0.006;
		if (target.m_bCollar)
			radius = 0.010;
		panel.UseTarget(target);
		target.m_Control = panel.Add(0, GRAY_EPanelPart.FITTING, pose[3], -pose[0] * radius, -pose[2] * radius, 0.76, -1);
		panel.UseTarget();
		radio.m_GRAYJackTarget = target;
		target.Fitted(radio.GRAY_WornView != null);
	}

	//------------------------------------------------------------------------------------------------
	void Fitted(bool plugged)
	{
		if (!m_Control)
			return;
		float radius = 0.006;
		if (m_bCollar)
			radius = 0.010;
		if (plugged && m_bCollar)
		{
			m_Control.Center = m_vFace + m_vOut * 0.022;
			m_Control.Profile(m_vFace, m_vOut, {"-0.005 0.010 0", "0.022 0.0117 0", "0.033 0.008 0", "0.055 0.004 0"});
			return;
		}
		if (plugged && m_bBoot)
		{
			m_Control.Center = m_vFace + m_vOut * 0.011;
			m_Control.Profile(m_vFace, m_vOut, {"-0.003 0.006 0", "0.012 0.006 0", "0.022 0.003 0"});
			return;
		}
		m_Control.Center = m_vFace;
		m_Control.Profile(m_vFace, m_vOut, {Vector(-radius, radius, 0), Vector(0.003, radius, 0)});
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (phase != GRAY_EPanelEvent.PRESS || !m_Radio)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !m_Radio.HeldBy(pc))
			return;
		BaseRadioComponent radio = m_Radio.GetRadioComponent();
		if (radio && radio.TransceiversCount() > 0)
			pc.GRAY_RequestPlug(radio.GetTransceiver(0), GRAY_EPlugAction.LEAD);
	}
}

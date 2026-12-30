//! One plain view per visible viewfinder, aligned to the rear camera aperture.
class GRAY_PhoneCamera
{
	static const vector LENS = "-0.01315 0.08007 -0.00665";
	protected static const int FIRST = 16;
	protected static const int LIMIT = 24;
	protected static ref map<int, GRAY_PhoneCamera> s_Views = new map<int, GRAY_PhoneCamera>();
	protected int m_iIndex = -1;
	protected IEntity m_Item;
	protected RenderTargetWidget m_View;
	protected vector m_Pose[4];
	protected bool m_bFrozen;

	//------------------------------------------------------------------------------------------------
	bool Open(IEntity owner, RTTextureWidget glass)
	{
		if (!owner || !glass || !GetGame().GetWorkspace())
			return false;
		m_View = RenderTargetWidget.Cast(glass.FindAnyWidget("Viewfinder"));
		if (!m_View)
			return false;
		BaseWorld world = owner.GetWorld();
		for (int i = FIRST; i < LIMIT; i++)
		{
			if (!s_Views.Get(i) && i != world.GetCurrentCameraId())
			{
				m_iIndex = i;
				s_Views.Set(i, this);
				break;
			}
		}
		if (m_iIndex < 0)
			return false;
		m_Item = owner;
		world.SetCameraType(m_iIndex, CameraType.PERSPECTIVE);
		world.SetCameraPostProcessEffect(m_iIndex, 10, PostProcessEffectType.HDR, "{3E84F60A12B7CF10}Assets/Items/Equipment/Phones/V60/Data/V60_Camera.emat");
		world.SetCameraVerticalFOV(m_iIndex, 38);
		world.SetCameraNearPlane(m_iIndex, 0.026);
		world.SetCameraFarPlane(m_iIndex, Math.Clamp(world.GetCameraFarPlane(world.GetCurrentCameraId()), 150, 1600));
		Update();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		FrameSlot.SetPos(m_View, workspace.DPIUnscale(12), workspace.DPIUnscale(12));
		FrameSlot.SetSize(m_View, workspace.DPIUnscale(576), workspace.DPIUnscale(324));
		m_View.SetMaxFPS(18);
		m_View.SetResolutionScale(0.75, 0.75);
		m_View.SetWorld(world, m_iIndex);
		m_View.SetVisible(true);
		GetGame().GetCallqueue().CallLater(Update, 33, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Update()
	{
		if (!m_Item || m_iIndex < 0 || m_bFrozen)
			return;
		vector body[4];
		m_Item.GetWorldTransform(body);
		m_Pose[0] = -body[0];
		m_Pose[1] = body[1];
		m_Pose[2] = -body[2];
		m_Pose[3] = body[3] + body[0] * LENS[0] + body[1] * LENS[1] + body[2] * LENS[2];
		BaseWorld world = m_Item.GetWorld();
		world.SetCameraEx(m_iIndex, m_Pose);
		// Track ambient exposure while the LCD backlight stays independent of surface lighting.
		float exposure = world.GetCameraHDRBrightness(world.GetCurrentCameraId());
		world.SetCameraHDRBrightness(m_iIndex, exposure * Compensation());
	}

	//------------------------------------------------------------------------------------------------
	protected float Compensation()
	{
		return 1.0;
	}

	//------------------------------------------------------------------------------------------------
	void Freeze(bool frozen)
	{
		m_bFrozen = frozen;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Update);
		if (m_View)
		{
			m_View.SetVisible(false);
			m_View.SetWorld(null, 0);
		}
		if (m_iIndex >= 0)
		{
			if (m_Item && !m_Item.IsDeleted())
				m_Item.GetWorld().SetCameraPostProcessEffect(m_iIndex, 10, PostProcessEffectType.HDR, "");
			s_Views.Remove(m_iIndex);
		}
		m_iIndex = -1;
		m_Item = null;
		m_View = null;
	}
}

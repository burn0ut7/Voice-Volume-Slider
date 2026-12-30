//! Only the local mesh moves. Keep the actual player camera, listener,
//! seat and vehicle parts untouched, including in a moving vehicle.
class GRAY_PrivatePanelPose
{
	protected CameraManager m_Manager;
	protected CameraBase m_Return;
	protected IEntity m_Plate;
	protected IEntity m_Frame;
	protected vector m_Centre;
	protected float m_fExtent;

	bool Open(IEntity plate, IEntity frame, vector centre, float extent)
	{
		m_Manager = GetGame().GetCameraManager();
		if (!m_Manager || !plate)
			return false;
		m_Return = m_Manager.CurrentCamera();
		if (!m_Return)
			return false;
		m_Plate = plate;
		m_Frame = frame;
		m_fExtent = extent;
		m_Centre = centre;
		Place();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the face parallel to the screen at constant apparent size.
	void Place(IEntity adapter = null, IEntity audio = null)
	{
		if (!Active())
			return;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return;
		vector camera[4], world[4];
		m_Plate.GetWorld().GetCurrentCamera(camera);
		float width, height;
		workspace.GetScreenSize(width, height);
		float focal = GRAY_PanelProjection.FocalLength(workspace, m_Plate.GetWorld(), camera);
		if (height <= 0 || focal <= 0)
			return;
		// Stay in front of nearby sights and use the rendered projection during zoom.
		float depth = 0.063;
		float scale = depth * height / (2 * focal * m_fExtent);
		world[0] = -camera[0] * scale;
		world[1] = camera[1] * scale;
		// Keep each raised control at a fixed fraction of the camera depth.
		world[2] = -camera[2] * (depth * 0.45 / m_fExtent);
		vector centre = camera[3] + camera[2] * depth;
		world[3] = centre - world[0] * m_Centre[0] - world[1] * m_Centre[1] - world[2] * m_Centre[2];
		m_Plate.SetWorldTransform(world);
		m_Plate.Update();
		if (adapter)
		{
			adapter.SetWorldTransform(world);
			adapter.Update();
		}
		if (audio)
		{
			audio.SetWorldTransform(world);
			audio.Update();
		}
	}

	bool Active()
	{
		return m_Frame && m_Plate && m_Return && m_Manager && m_Manager.CurrentCamera() == m_Return;
	}

	void Close()
	{
		m_Return = null;
		m_Manager = null;
		m_Plate = null;
	}
}

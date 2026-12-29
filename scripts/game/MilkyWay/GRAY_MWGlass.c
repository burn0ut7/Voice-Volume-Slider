//! Direct in portrait. When rolled, turn the entire composited display in
//! one pass, including the provider's native widgets and camera texture.
class GRAY_MWGlass : GRAY_RadioSurface
{
	protected IEntity m_Phone;
	protected RTTextureWidget m_Output;
	protected ImageWidget m_Turned;
	protected int m_iBound;
	protected int m_iRefresh;
	protected int m_iLastPaint;
	protected float m_fUnit;
	protected ref GRAY_MWViewport m_View = new GRAY_MWViewport();

	//------------------------------------------------------------------------------------------------
	override bool Open(IEntity owner, ResourceName layout = "")
	{
		if (!super.Open(owner, layout))
			return false;
		m_Phone = owner;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Close(IEntity owner)
	{
		if (m_iBound && m_Output && owner && !owner.IsDeleted())
			m_Output.RemoveRenderTarget(owner);
		m_Output = null;
		m_Turned = null;
		m_Phone = null;
		m_iBound = 0;
		m_iRefresh = 0;
		m_fUnit = 0;
		super.Close(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CreateOutput(WorkspaceWidget workspace)
	{
		if (m_Output)
			return true;
		m_Output = RTTextureWidget.Cast(workspace.CreateWidget(WidgetType.RTTextureWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 0, m_Root));
		if (!m_Output)
			return false;
		m_Turned = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.STRETCH, Color.White, 0, m_Output));
		if (!m_Turned)
		{
			m_Output.RemoveFromHierarchy();
			m_Output = null;
			return false;
		}
		m_Output.SetMaxFPS(60);
		m_Turned.SetPivot(0.5, 0.5);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Bind(GRAY_MWViewport view)
	{
		WorkspaceWidget work = GetGame().GetWorkspace();
		int turn = view.Quarter();
		float width = work.DPIUnscale(720);
		bool change = width != m_fUnit || turn != m_iBound;
		if (change)
		{
			if (turn && !CreateOutput(work))
				return false;

			m_View = view;
			m_fUnit = width;
			float height = work.DPIUnscale(1560);
			float x = work.DPIUnscale(view.Width());
			float y = work.DPIUnscale(view.Height());
			FrameSlot.SetSize(m_Glass, x, y);
			if (turn)
			{
				FrameSlot.SetSize(m_Output, width, height);
				FrameSlot.SetSize(m_Turned, x, y);
				FrameSlot.SetPos(m_Turned, (width - x) * 0.5, (height - y) * 0.5);
				m_Turned.SetRotation(turn * 90);
				if (!m_iBound)
				{
					m_Glass.RemoveRenderTarget(m_Phone);
					m_Output.SetVisible(true);
					m_Output.SetRenderTarget(m_Phone);
				}
				m_Output.SetEnabled(true);
				m_Root.Update();
				m_iRefresh = 2;
			}
			else if (m_iBound)
			{
				m_Output.RemoveRenderTarget(m_Phone);
				m_Output.SetEnabled(false);
				m_Output.SetVisible(false);
				m_Glass.SetRenderTarget(m_Phone);
				m_iRefresh = 0;
			}
			m_iBound = turn;
		}

		// Enfusion replaces the render texture on resize. Rebind once
		// after allocation so the image cannot retain the previous frame.
		if (m_iRefresh)
		{
			m_iRefresh--;
			Present();
		}
		return change;
	}

	//------------------------------------------------------------------------------------------------
	// A texture changing inside an image does not invalidate its parent.
	// Relay a few frames after a paint and keep streaming only for a native
	// surface. A static launcher needs no continuous texture copies.
	protected void Present()
	{
		m_Output.SetEnabled(true);
		m_Turned.SetImageTexture(0, m_Glass);
		m_Turned.SetImage(0);
		m_Output.SetEnabled(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void Pump(bool streaming)
	{
		if (!m_iBound)
			return;
		if (streaming || System.GetTickCount(m_iLastPaint) < 85)
			Present();
	}

	//------------------------------------------------------------------------------------------------
	override void EndFrame()
	{
		super.EndFrame();
		if (m_iBound)
		{
			m_iLastPaint = System.GetTickCount();
			Present();
		}
	}
}

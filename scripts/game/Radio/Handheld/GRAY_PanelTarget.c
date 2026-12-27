//! One target per physical module. A rack can share a dot across several targets, each with
//! its own owner transform, keypad IDs and action policy. The panel never grants permission.
class GRAY_PanelTarget
{
	IEntity Owner;
	// Weak references. The panel owns the controls, each control identifies its module.
	GRAY_PanelControl BackKey;
	GRAY_PanelControl AltKey;

	//------------------------------------------------------------------------------------------------
	void GRAY_PanelTarget(IEntity entity)
	{
		Owner = entity;
	}

	//------------------------------------------------------------------------------------------------
	vector SecondaryView()
	{
		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	int PanelView(vector turn)
	{
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	void FocusScreen(int id, vector uv, out vector minimum, out vector maximum)
	{
		minimum = vector.Zero;
		maximum = "1 1 0";
	}

	//------------------------------------------------------------------------------------------------
	void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
	}
}

//! Adapter for local inspection. Fixed panels can supply a target without a hand or gadget.
class GRAY_HandheldTarget : GRAY_PanelTarget
{
	protected GRAY_HandheldRadioComponent m_Radio;

	//------------------------------------------------------------------------------------------------
	void GRAY_HandheldTarget(IEntity entity)
	{
		m_Radio = GRAY_HandheldRadioComponent.Cast(entity.FindComponent(GRAY_HandheldRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	override vector SecondaryView()
	{
		return m_Radio.SecondaryView();
	}

	//------------------------------------------------------------------------------------------------
	override int PanelView(vector turn)
	{
		return m_Radio.PanelView(turn);
	}

	//------------------------------------------------------------------------------------------------
	override void FocusScreen(int id, vector uv, out vector minimum, out vector maximum)
	{
		m_Radio.FocusScreen(id, uv, minimum, maximum);
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_Radio)
			m_Radio.PanelEvent(id, phase, uv, delta);
	}
}

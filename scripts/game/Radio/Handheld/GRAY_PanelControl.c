enum GRAY_EPanelPart
{
	KEY,
	KNOB,
	SCREEN,
	FITTING,
	HANDLE,
	ROCKER
}

enum GRAY_EPanelEvent
{
	PRESS,
	DRAG,
	RELEASE,
	CANCEL,
	TURN
}

//! Local half-axes point right and down as seen by the operator, independent of model orientation.
class GRAY_PanelControl
{
	ref GRAY_PanelTarget Target;
	int Id;
	GRAY_EPanelPart Kind;
	int View;
	bool Enabled = true;
	bool Repeat;
	GRAY_PanelControl Opposite;
	// Local screen direction of a rocker's positive half or a handle's stroke.
	vector Axis = "0 -1 0";
	protected vector m_Stroke;
	protected vector m_HitTravel;
	protected float m_fGrabPosition;
	protected float m_fTravelTarget;
	protected float m_fPosition;
	protected vector m_RotationAxis = "0 0 1";
	protected vector m_PressAxis = "0 0 1";
	vector Center;
	vector Right;
	vector Down;
	float Radius;

	vector Pixel;
	vector U;
	vector V;
	bool Visible;
	protected float m_fDet;
	protected TNodeId m_Bone;
	protected float m_fTravel;
	protected float m_fReturn;
	protected float m_fAngle;
	protected float m_fRocker;
	protected int m_iDirection;
	protected float m_fTarget;
	protected bool m_bAnimated;
	protected bool m_bPressed;

	//------------------------------------------------------------------------------------------------
	void Bind(IEntity owner, string name, float travel)
	{
		if (name.IsEmpty() || !owner.GetAnimation())
			return;
		m_Bone = owner.GetAnimation().GetBoneIndex(name);
		m_fTravel = travel;
		vector mat[4];
		m_bAnimated = owner.GetAnimation().GetBoneMatrix(m_Bone, mat);
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureMotion(vector translation, vector rotation)
	{
		m_PressAxis = translation;
		m_RotationAxis = rotation;
	}

	//------------------------------------------------------------------------------------------------
	// A latch may slide, pivot, or do both. Offsets are local to the bone.
	void SetStroke(vector translation, float position, float angle = 0, vector hitTravel = vector.Zero)
	{
		m_Stroke = translation;
		m_HitTravel = hitTravel;
		m_fTravelTarget = Math.Clamp(position, 0, 1);
		if (!m_bAnimated)
			m_fPosition = m_fTravelTarget;
		SetAngle(angle);
	}

	//------------------------------------------------------------------------------------------------
	// The hit plane follows a sliding control. During a drag its origin stays at pickup
	// so an absolute UV delivered to the device does not feed back into its own motion.
	vector ProjectedCenter()
	{
		if (m_bPressed)
			return Center + m_HitTravel * m_fGrabPosition;
		return Center + m_HitTravel * m_fPosition;
	}

	//------------------------------------------------------------------------------------------------
	int Direction(vector uv)
	{
		if (Kind != GRAY_EPanelPart.ROCKER)
			return 0;
		if (vector.Dot(uv - "0.5 0.5 0", Axis) < 0)
			return -1;
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	void SetAngle(float degrees)
	{
		m_fTarget = degrees;
	}

	//------------------------------------------------------------------------------------------------
	void Rocker(float degrees)
	{
		m_fRocker = degrees;
	}

	//------------------------------------------------------------------------------------------------
	vector FocusPoint(int half)
	{
		if (Kind != GRAY_EPanelPart.ROCKER)
			return Pixel;
		return Pixel + (U * Axis[0] + V * Axis[1]) * (0.5 * half);
	}

	//------------------------------------------------------------------------------------------------
	void Press(bool down, int direction = 1)
	{
		if (down && !m_bPressed)
			m_fGrabPosition = m_fPosition;
		m_bPressed = down;
		if (down)
		{
			m_iDirection = direction;
			m_fReturn = 0.11;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Rest(IEntity owner)
	{
		if (!owner || owner.IsDeleted() || !m_bAnimated || !owner.GetAnimation())
			return;
		vector delta[4];
		Math3D.MatrixIdentity4(delta);
		owner.GetAnimation().SetBoneMatrix(owner, m_Bone, delta);
	}

	//------------------------------------------------------------------------------------------------
	void Animate(IEntity owner, float dt)
	{
		if (!owner || !m_bAnimated || (m_fReturn <= 0 && m_fTarget == m_fAngle && m_fPosition == m_fTravelTarget))
			return;

		if (m_bPressed)
			m_fReturn = 0.11;
		else
			m_fReturn = Math.Max(0, m_fReturn - dt);

		float distance = m_fTarget - m_fAngle;
		if (distance > 180)
			distance -= 360;
		else if (distance < -180)
			distance += 360;
		float step = dt * 420;
		if (Math.AbsFloat(distance) <= step)
			m_fAngle = m_fTarget;
		else
			m_fAngle += Math.Clamp(distance, -step, step);

		m_fPosition += Math.Clamp(m_fTravelTarget - m_fPosition, -dt * 7, dt * 7);
		vector delta[4];
		float press = Math.Min(1, m_fReturn / 0.05);
		float angle = m_fAngle + m_fRocker * m_iDirection * press;
		Math3D.AnglesToMatrix(m_RotationAxis * angle, delta);
		delta[3] = m_Stroke * m_fPosition + m_PressAxis * (m_fTravel * press);
		owner.GetAnimation().SetBoneMatrix(owner, m_Bone, delta);
	}

	//------------------------------------------------------------------------------------------------
	void Project(IEntity owner, WorkspaceWidget workspace, int view, float width, float height)
	{
		Visible = false;
		if (!owner || !Enabled || (View != -1 && View != view))
			return;

		BaseWorld world = owner.GetWorld();
		vector centerLS = ProjectedCenter();
		Pixel = workspace.ProjWorldToScreenNative(owner.CoordToParent(centerLS), world);
		if (Pixel[2] <= 0 || Pixel[2] >= 1 || Pixel[0] < 0 || Pixel[0] >= width || Pixel[1] < 0 || Pixel[1] >= height)
			return;
		U = workspace.ProjWorldToScreenNative(owner.CoordToParent(centerLS + Right), world) - Pixel;
		V = workspace.ProjWorldToScreenNative(owner.CoordToParent(centerLS + Down), world) - Pixel;
		Pixel[2] = 0;
		U[2] = 0;
		V[2] = 0;
		m_fDet = U[0] * V[1] - U[1] * V[0];
		Visible = m_fDet > 2;
	}

	//------------------------------------------------------------------------------------------------
	vector Coordinates(vector cursor)
	{
		vector d = cursor - Pixel;
		float x = (d[0] * V[1] - d[1] * V[0]) / m_fDet;
		float y = (d[1] * U[0] - d[0] * U[1]) / m_fDet;
		return Vector(0.5 + x * 0.5, 0.5 + y * 0.5, 0);
	}

	//------------------------------------------------------------------------------------------------
	bool Hit(vector cursor)
	{
		if (!Visible)
			return false;

		vector uv = Coordinates(cursor);
		float x = Math.AbsFloat(uv[0] * 2 - 1);
		float y = Math.AbsFloat(uv[1] * 2 - 1);
		float w = U.Length();
		float h = V.Length();
		float r = Math.Min(w, h) * Radius;
		float dx = Math.Max(0, (x - 1) * w + r);
		float dy = Math.Max(0, (y - 1) * h + r);
		return dx * dx + dy * dy <= (r + 1.5) * (r + 1.5);
	}

	//------------------------------------------------------------------------------------------------
	void Outline(LineDrawCommand line, vector minimum, vector maximum)
	{
		vector middle = Pixel + U * (minimum[0] + maximum[0] - 1) + V * (minimum[1] + maximum[1] - 1);
		vector horizontal = U * (maximum[0] - minimum[0]);
		vector vertical = V * (maximum[1] - minimum[1]);
		float radius = Math.Min(horizontal.Length(), vertical.Length()) * Math.Min(Radius, 0.97);
		float rx = radius / horizontal.Length();
		float ry = radius / vertical.Length();
		line.m_Vertices.Clear();
		for (int corner; corner < 4; corner++)
		{
			float sx = 1;
			float sy = 1;
			if (corner == 1 || corner == 2)
				sx = -1;
			if (corner > 1)
				sy = -1;

			for (int i; i <= 5; i++)
			{
				float a = Math.PI2 * (corner * 5 + i) / 20;
				vector p = middle + horizontal * (sx * (1 - rx) + Math.Cos(a) * rx) + vertical * (sy * (1 - ry) + Math.Sin(a) * ry);
				line.m_Vertices.Insert(p[0]);
				line.m_Vertices.Insert(p[1]);
			}
		}
		line.m_Vertices.Insert(line.m_Vertices[0]);
		line.m_Vertices.Insert(line.m_Vertices[1]);
	}
}

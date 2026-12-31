//! Work in camera space. Projecting each tiny edge separately in terrain coordinates
//! rounds neighbouring vertices to different millimetres on large maps.
class GRAY_PanelProjection
{
	protected vector m_Camera[4];
	protected vector m_Local[4];
	protected vector m_Middle;
	protected float m_fFocal;
	protected IEntity m_Owner;
	protected bool m_bHaveRay;
	protected vector m_RayPixel;
	protected vector m_RayOrigin;
	protected vector m_RayDirection;
	protected IEntity m_Handset;
	protected vector m_EyeToGrip;
	protected vector m_Bias;
	protected bool m_bCalibrated;
	protected bool m_bSampled;
	protected float m_fDelta;
	protected vector m_Shift;

	void Begin(WorkspaceWidget workspace, IEntity handset, float width, float height, float dt, vector eyeToGrip)
	{
		BaseWorld world = handset.GetWorld();
		world.GetCurrentCamera(m_Camera);
		if (handset != m_Handset)
			m_bCalibrated = false;
		m_EyeToGrip = eyeToGrip;
		m_Handset = handset;
		m_fDelta = dt;
		m_Shift = vector.Zero;
		m_bSampled = false;
		m_Owner = null;
		m_Middle = Vector(width / 2, height / 2, 0);
		m_fFocal = FocalLength(workspace, world, m_Camera);
		Use(handset);
	}

	static float FocalLength(WorkspaceWidget workspace, BaseWorld world, vector camera[4])
	{
		vector samplePoint = camera[3] + camera[2] * 16;
		vector right = workspace.ProjWorldToScreenNative(samplePoint + camera[0] * 4, world);
		vector left = workspace.ProjWorldToScreenNative(samplePoint - camera[0] * 4, world);
		return (right[0] - left[0]) * 2;
	}

	void Use(IEntity owner)
	{
		if (owner == m_Owner)
			return;
		m_Owner = owner;
		m_bHaveRay = false;
		vector model[4], camera[4];
		owner.GetWorldTransform(model);
		model[3] = model[3] - m_Camera[3];
		Math3D.MatrixCopy(m_Camera, camera);
		camera[3] = vector.Zero;
		if (owner == m_Handset && !m_bSampled)
		{
			// A stock view can add a small camera offset. Preserve that offset and
			// damp only its rounding error, never the movement of the keys.
			m_bSampled = true;
			vector bias = model[3] - m_EyeToGrip;
			if (bias.LengthSq() < 0.0001)
			{
				if (!m_bCalibrated)
					m_Bias = bias;
				float mm2 = vector.DistanceSq(bias, m_Bias) * 1000000;
				float weight = Math.Pow(0.5, m_fDelta / 0.045) / (1 + mm2 * mm2 * 0.22);
				m_Bias = vector.Lerp(bias, m_Bias, weight);
				m_Shift = m_Bias - bias;
				m_bCalibrated = true;
			}
			else
				m_bCalibrated = false;
		}
		model[3] = model[3] + m_Shift;
		Math3D.MatrixInvMultiply4(camera, model, m_Local);
		// Use model units for the face. Private views scale depth separately
		// to preserve perspective through zoom.
		float scale = m_Local[0].Length();
		if (scale > 0 && Math.AbsFloat(scale - 1) > 0.001)
		{
			for (int i; i < 4; i++)
				m_Local[i] = m_Local[i] / scale;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Use the very same camera-relative transform as the projection. The ray's
	// parameter is camera depth, even when a fitting has its own parent.
	void Ray(vector pixel, out vector origin, out vector direction)
	{
		vector delta = (pixel - m_Middle) / m_fFocal;
		vector ray = Vector(delta[0], -delta[1], 1);
		for (int i; i < 3; i++)
		{
			float lengthSq = m_Local[i].LengthSq();
			origin[i] = -vector.Dot(m_Local[3], m_Local[i]) / lengthSq;
			direction[i] = vector.Dot(ray, m_Local[i]) / lengthSq;
		}
	}

	// A single sight test visits many controls on the same housing.
	// Begin resets the owner every frame. A change of parent (including
	// the antenna) invalidates the ray before any new bone transform.
	void ControlRay(IEntity parent, vector pixel, out vector origin, out vector direction)
	{
		if (parent != m_Owner)
			Use(parent);
		if (!m_bHaveRay || pixel[0] != m_RayPixel[0] || pixel[1] != m_RayPixel[1])
		{
			Ray(pixel, m_RayOrigin, m_RayDirection);
			m_RayPixel = pixel;
			m_bHaveRay = true;
		}
		origin = m_RayOrigin;
		direction = m_RayDirection;
	}

	vector Point(vector local)
	{
		vector p = m_Local[3] + m_Local[0] * local[0] + m_Local[1] * local[1] + m_Local[2] * local[2];
		float scale = m_fFocal / Math.Max(0.025, p[2]);
		return m_Middle + Vector(p[0] * scale, -p[1] * scale, 0);
	}

	float Depth(vector local)
	{
		return m_Local[3][2] + m_Local[0][2] * local[0] + m_Local[1][2] * local[1] + m_Local[2][2] * local[2];
	}
}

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
	TURN,
	PULL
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
	GRAY_PanelControl HeldWheel;
	ref GRAY_PanelCap Cap;
	ref GRAY_PanelCap LowerCap;
	ref GRAY_PanelSolid Solid;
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
	protected GRAY_PanelProjection m_ScreenProjection;
	protected GRAY_PanelProjection m_PendingAxes;
	protected vector m_AxisCenter;
	protected TNodeId m_Bone;
	protected vector m_BindPose[4];
	protected float m_fTravel;
	protected float m_fReturn;
	protected float m_fAngle;
	protected float m_fRocker;
	protected int m_iDirection;
	protected float m_fTarget;
	bool MechanicalStops;
	// A world-mounted mechanism can own its own animation. Still read its
	// current bone matrix for all solid hits, outlines and drag positions.
	bool FollowJoint;
	bool SpringLoaded;
	// Click a two-position shaft to push/pull. A drag or wheel still turns it.
	bool PushPull;
	protected bool m_bAnimated;
	protected bool m_bPressed;
	protected GRAY_RadioPanel m_MotionPanel;

	//------------------------------------------------------------------------------------------------
	// Each ring is an offset along the spindle and a radius, in metres.
	protected ref array<vector> m_Rings;
	protected vector m_Base;
	protected vector m_Axis;
	protected vector m_Radial;
	protected vector m_Binormal;
	protected bool m_bShaft;
	protected IEntity m_Whip;
	protected vector m_ShaftFocus = "0 0.024 0";

	// A shaped attachment owns its own coordinates. A bare socket lives
	// on the radio again when the attachment is taken off.
	void Fitting(IEntity part, GRAY_PanelSolid shape, vector focus)
	{
		m_Whip = part;
		m_bShaft = part != null;
		m_ShaftFocus = focus;
		Solid = shape;
	}

	// Measured sidewall and chamfer dimensions are in millimetres.
	GRAY_PanelControl Pad(float depth, float bevel = 0, float inset = 0, int corners = 3, float taper = 0)
	{
		Solid = new GRAY_PanelSolid();
		Solid.Pad(Center, Right, Down, Radius, depth, bevel, inset, corners, taper);
		return this;
	}

	// Installed hardware can already be turned when a viewer arrives.
	// Keep the rig's rest basis, never the live angle at the time of focus.
	void RiggedShape(GRAY_PanelSolid shape, vector restAngles)
	{
		Solid = shape;
		if (m_bAnimated)
		{
			vector pivot = m_BindPose[3];
			Math3D.AnglesToMatrix(restAngles, m_BindPose);
			m_BindPose[3] = pivot;
		}
	}

	void Whip(IEntity item, bool harris = false, bool gps = false)
	{
		if (item == m_Whip && (item || !m_Rings))
			return;
		m_Whip = item;
		if (gps && item)
		{
			Profile(vector.Zero, "0 1 0", {"0 0.00922 0", "0.01292 0.00947 0", "0.03143 0.00653 0", "0.05141 0.00605 0", "0.05461 0.00225 0"}, true);
			return;
		}
		GRAY_WhipComponent whip = GRAY_WhipComponent.Find(item);
		if (!whip)
		{
			m_Rings = null;
			m_bShaft = false;
			return;
		}

		float length = whip.LengthCM * 0.01;
		array<vector> rings = {};
		if (harris)
			rings = {"0 0.0098 0", "0.032 0.0098 0", "0.06 0.005 0", Vector(length, 0.004, 0)};
		else if (length <= 0.06)
			rings = {"0 0.0073 0", "0.024 0.0073 0", "0.044 0.004 0", Vector(length, 0.004, 0)};
		else if (length < 0.2)
			rings = {"0 0.00782 0", "0.00157 0.00887 0", "0.01392 0.00886 0", "0.01677 0.0085 0", "0.02995 0.00633 0", "0.0394 0.00583 0", "0.069 0.00541 0", Vector(length - 0.00157, 0.00442, 0), Vector(length, 0.0034, 0)};
		else
			rings = {"0 0.00774 0", "0.0027 0.00899 0", "0.047 0.00817 0", "0.057 0.00788 0", "0.066 0.00671 0", "0.074 0.00556 0", "0.082 0.00451 0", Vector(length - 0.016, 0.00401, 0), Vector(length - 0.01535, 0.00591, 0), Vector(length - 0.00135, 0.00591, 0), Vector(length, 0.00444, 0)};
		Profile(vector.Zero, "0 1 0", rings, true);
	}

	void Profile(vector basePoint, vector axis, array<vector> rings, bool shaft = false)
	{
		m_Base = basePoint;
		m_Axis = axis.Normalized();
		m_Radial = Vector(m_Axis[1], -m_Axis[0], 0);
		// Face-mounted connectors point along Z. A fixed Z tangent collapses
		// their highlight to a line, even when the ray correctly hits the cap.
		if (m_Radial.LengthSq() < 0.00001)
			m_Radial = "1 0 0";
		else
			m_Radial.Normalize();
		m_Binormal = m_Radial * m_Axis;
		m_Rings = rings;
		m_bShaft = shaft;
	}

	//------------------------------------------------------------------------------------------------
	// Intersect the tapered wall between consecutive measured rings. Check
	// the ends separately so a sight looking down the spindle hits the cap.
	protected float ProfileDepth(vector origin, vector ray)
	{
		vector offset = origin - m_Base;
		float height = vector.Dot(offset, m_Axis);
		float speed = vector.Dot(ray, m_Axis);
		vector radial = offset - m_Axis * height;
		vector across = ray - m_Axis * speed;
		float best = float.MAX;
		vector previous = m_Rings[0];
		for (int i = 1; i < m_Rings.Count(); i++)
		{
			vector ring = m_Rings[i];
			float slope = (ring[1] - previous[1]) / (ring[0] - previous[0]);
			float radius = previous[1] + slope * (height - previous[0]);
			float change = slope * speed;
			float a = across.LengthSq() - change * change;
			float b = vector.Dot(across, radial) - radius * change;
			float c = radial.LengthSq() - radius * radius;
			float disc = b * b - a * c;
			if (disc >= 0)
			{
				// The entering root has negative derivative. Use the equivalent
				// reciprocal form for nearly parallel or grazing rays.
				float root = Math.Sqrt(disc);
				float t = float.MAX;
				if (b < 0)
					t = c / (root - b);
				else if (a < 0)
					t = (-b - root) / a;
				if (t > 0.025 && t < best)
				{
					float axial = height + speed * t;
					if (axial >= previous[0] && axial <= ring[0])
						best = t;
				}
			}
			previous = ring;
		}
		if (Math.AbsFloat(speed) > 0.00001)
		{
			vector cap = previous;
			if (speed > 0)
				cap = m_Rings[0];
			float depth = (cap[0] - height) / speed;
			if (depth > 0.025 && depth < best && (radial + across * depth).LengthSq() <= cap[1] * cap[1])
				best = depth;
		}
		return best;
	}

	void Bind(IEntity owner, string name, float travel, GRAY_RadioPanel panel = null)
	{
		if (name.IsEmpty() || !owner.GetAnimation())
			return;
		m_Bone = owner.GetAnimation().GetBoneIndex(name);
		m_fTravel = travel;
		m_bAnimated = owner.GetAnimation().GetBoneMatrix(m_Bone, m_BindPose);
		if (m_bAnimated)
			m_MotionPanel = panel;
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

	// Let an interlocked part follow the actual end of a stroke, even at low frame rates.
	bool StrokeComplete(float position)
	{
		return m_fPosition == position && (!m_bAnimated || m_fAngle == m_fTarget);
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
		// SetStroke also comes through here, including translation-only pulls.
		if (m_MotionPanel && (m_fTarget != m_fAngle || m_fTravelTarget != m_fPosition))
			m_MotionPanel.WakeMotion(this);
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
			if (m_MotionPanel)
				m_MotionPanel.WakeMotion(this);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Rest(IEntity owner)
	{
		if (FollowJoint || !owner || owner.IsDeleted() || !m_bAnimated || !owner.GetAnimation())
			return;
		vector delta[4];
		Math3D.MatrixIdentity4(delta);
		owner.GetAnimation().SetBoneMatrix(owner, m_Bone, delta);
	}

	//------------------------------------------------------------------------------------------------
	bool MotionPending()
	{
		return m_bAnimated && !FollowJoint && (m_fReturn > 0 || m_fTarget != m_fAngle || m_fPosition != m_fTravelTarget);
	}

	void Animate(IEntity owner, float dt)
	{
		if (!owner || !MotionPending())
			return;

		if (m_bPressed)
			m_fReturn = 0.11;
		else
			m_fReturn = Math.Max(0, m_fReturn - dt);

		float distance = m_fTarget - m_fAngle;
		if (!MechanicalStops && distance > 180)
			distance -= 360;
		else if (!MechanicalStops && distance < -180)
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
	void Project(IEntity owner, GRAY_PanelProjection projection, int view, bool physical, float width, float height, bool deferAxes = false)
	{
		Visible = false;
		m_PendingAxes = null;
		if (Kind == GRAY_EPanelPart.SCREEN)
			m_ScreenProjection = projection;
		if (!owner || !Enabled || (m_bShaft && !m_Whip) || (!physical && View != -1 && View != view))
			return;

		vector center = ProjectedCenter();
		if ((Solid || Cap) && m_bAnimated && !m_bShaft && owner.GetAnimation())
		{
			vector current[4];
			if (owner.GetAnimation().GetBoneMatrix(m_Bone, current))
				center = Center.InvMultiply4(m_BindPose).Multiply4(current);
		}
		if (m_bShaft && m_Whip)
		{
			// Follow the inventory attachment while it twists and lifts out of the socket.
			projection.Use(m_Whip);
			center = m_ShaftFocus;
		}
		else
			projection.Use(owner);
		if (projection.Depth(center) <= 0.025 && (!m_bShaft || projection.Depth(m_Base) <= 0.025))
			return;
		vector pixel = projection.Point(center);
		if (!physical && !m_bShaft && (pixel[0] < 0 || pixel[0] >= width || pixel[1] < 0 || pixel[1] >= height))
			return;

		Pixel = pixel;
		// Solid controls are picked in model space. Only the control receiving
		// input needs screen offsets. Rockers need both halves for navigation.
		bool shaped = m_Rings || Solid || Cap;
		if (deferAxes && shaped && Kind != GRAY_EPanelPart.ROCKER && Kind != GRAY_EPanelPart.SCREEN && !m_bShaft)
		{
			m_PendingAxes = projection;
			m_AxisCenter = center;
			Visible = true;
			return;
		}
		ProjectAxes(projection, center, shaped);
		Visible = shaped || m_fDet > 0.001;
	}

	protected void ProjectAxes(GRAY_PanelProjection projection, vector center, bool shaped)
	{
		U = (projection.Point(center + Right) - projection.Point(center - Right)) * 0.5;
		V = (projection.Point(center + Down) - projection.Point(center - Down)) * 0.5;
		m_fDet = U[0] * V[1] - U[1] * V[0];
		if (shaped && Math.AbsFloat(m_fDet) < 2)
			m_fDet = 2;
	}

	//------------------------------------------------------------------------------------------------
	vector Coordinates(vector cursor)
	{
		// Wide touch surfaces need the same perspective ray as HitDepth. An affine
		// fit to the centre misses edge keys as soon as the wrist turns.
		if (m_ScreenProjection && Visible)
		{
			vector eye, ray;
			m_ScreenProjection.ControlRay(HighlightParent(), cursor, eye, ray);
			vector normal = (Right * Down).Normalized();
			float speed = vector.Dot(ray, normal);
			if (speed >= -0.00001)
				return "-1 -1 0";
			vector offset = eye - ProjectedCenter();
			vector contact = offset - ray * (vector.Dot(offset, normal) / speed);
			return Vector(0.5 + 0.5 * vector.Dot(contact, Right) / Right.LengthSq(),
				0.5 + 0.5 * vector.Dot(contact, Down) / Down.LengthSq(), 0);
		}
		if (m_PendingAxes)
		{
			IEntity parent = HighlightParent();
			if (!parent || parent.IsDeleted())
				return "-1 -1 0";
			m_PendingAxes.Use(parent);
			ProjectAxes(m_PendingAxes, m_AxisCenter, true);
			m_PendingAxes = null;
		}
		vector d = cursor - Pixel;
		float x = (d[0] * V[1] - d[1] * V[0]) / m_fDet;
		float y = (d[1] * U[0] - d[0] * U[1]) / m_fDet;
		return Vector(0.5 + x * 0.5, 0.5 + y * 0.5, 0);
	}

	//------------------------------------------------------------------------------------------------
	float HitDepth(vector cursor, GRAY_PanelProjection projection)
	{
		if (!Visible)
			return float.MAX;
		IEntity parent = HighlightParent();
		if (!parent || parent.IsDeleted())
			return float.MAX;
		vector eye, ray;
		projection.ControlRay(parent, cursor, eye, ray);
		if (m_Rings)
			return ProfileDepth(eye, ray);
		if (Solid || Cap)
		{
			// The control shell is authored at rest. Follow the live bone
			// for both the rotating selector and the spring-loaded toggles.
			if (m_bAnimated && !m_bShaft && parent.GetAnimation())
			{
				vector current[4];
				if (parent.GetAnimation().GetBoneMatrix(m_Bone, current))
				{
					eye = eye.InvMultiply4(current).Multiply4(m_BindPose);
					ray = ray.InvMultiply3(current).Multiply3(m_BindPose);
				}
			}
			if (Solid)
				return Solid.Depth(eye, ray);
			float contactDepth = Cap.HitDepth(eye, ray);
			if (LowerCap)
				contactDepth = Math.Min(contactDepth, LowerCap.HitDepth(eye, ray));
			return contactDepth;
		}

		// Test the local rounded face, preserving its perspective at steep angles.
		vector normal = (Right * Down).Normalized();
		float speed = vector.Dot(ray, normal);
		if (speed >= -0.00001)
			return float.MAX;
		vector offset = eye - ProjectedCenter();
		float depth = -vector.Dot(offset, normal) / speed;
		if (depth <= 0.025)
			return float.MAX;
		vector contact = offset + ray * depth;
		float w = Right.Length();
		float h = Down.Length();
		float r = Math.Min(w, h) * Radius;
		float dx = Math.Max(0, Math.AbsFloat(vector.Dot(contact, Right)) / w - w + r);
		float dy = Math.Max(0, Math.AbsFloat(vector.Dot(contact, Down)) / h - h + r);
		float limit = r + 0.00023;
		if (dx * dx + dy * dy > limit * limit)
			return float.MAX;
		return depth;
	}

	//------------------------------------------------------------------------------------------------
	IEntity HighlightParent()
	{
		if (m_bShaft)
			return m_Whip;
		return Target.Owner;
	}

	bool HasProfile()
	{
		return m_Rings != null;
	}

	void AttachHighlight(IEntity parent, IEntity visual)
	{
		vector local[4];
		Math3D.MatrixIdentity4(local);
		if (m_bAnimated && !m_Rings)
		{
			parent.AddChild(visual, m_Bone, EAddChildFlags.AUTO_TRANSFORM);
			vector identity[4];
			Math3D.MatrixIdentity4(identity);
			Math3D.MatrixInvMultiply4(m_BindPose, identity, local);
		}
		else
			parent.AddChild(visual, -1, EAddChildFlags.AUTO_TRANSFORM);
		visual.SetLocalTransform(local);
	}

	//------------------------------------------------------------------------------------------------
	// A shallow shell follows the same axial measurements as the hit contour.
	// Keep depth testing enabled so the case hides the base of each dial.
	Resource Surface(Material fill, Material silhouette)
	{
		int count = m_Rings.Count();
		if (count < 2 || count > 12)
			return null;
		vector vertices[386], hull[386];
		float uv[772];
		int indices[2304];
		int used;
		for (int j; j < count; j++)
		{
			vector ring = m_Rings[j];
			vector center = m_Base + m_Axis * ring[0];
			if (j == count - 1)
			{
				center += m_Axis * 0.00023;
				vertices[count * 32] = center;
				hull[count * 32] = center + m_Axis * 0.00032;
			}
			for (int i; i < 32; i++)
			{
				float angle = Math.PI2 * i / 32;
				vector radial = m_Radial * Math.Cos(angle) + m_Binormal * Math.Sin(angle);
				int a = j * 32 + i;
				int b = j * 32 + Math.Mod(i + 1, 32);
				vertices[a] = center + radial * (ring[1] + 0.00019);
				hull[a] = vertices[a] + radial * 0.00032;
				if (j == count - 1)
				{
					hull[a] = hull[a] + m_Axis * 0.00032;
					indices[used++] = a;
					indices[used++] = count * 32;
					indices[used++] = b;
					continue;
				}
				indices[used++] = a;
				indices[used++] = a + 32;
				indices[used++] = b;
				indices[used++] = b;
				indices[used++] = a + 32;
				indices[used++] = b + 32;
			}
		}
		// A slightly larger, inward-facing shell is hidden by the radio depth
		// everywhere except the silhouette, including when the dial is tilted.
		int cap = count * 32 + 1;
		hull[cap] = m_Base;
		int vertexCounts[2] = {cap, cap + 1};
		int indexCounts[2] = {used, used + 96};
		string fillName, rimName;
		fill.GetName(fillName);
		silhouette.GetName(rimName);
		string materials[2] = {fillName, rimName};
		Resource resource = MeshObject.Create(2, vertexCounts, indexCounts, materials, 0);
		if (!resource || !resource.GetResource())
			return null;
		MeshObject mesh = resource.GetResource().ToMeshObject();
		if (!mesh)
			return null;
		mesh.UpdateVerts(0, vertices, uv);
		mesh.UpdateIndices(0, indices);
		for (int k; k < used; k += 3)
		{
			int swap = indices[k];
			indices[k] = indices[k + 1];
			indices[k + 1] = swap;
		}
		for (int side; side < 32; side++)
		{
			indices[used++] = side;
			indices[used++] = cap;
			indices[used++] = Math.Mod(side + 1, 32);
		}
		mesh.UpdateVerts(1, hull, uv);
		mesh.UpdateIndices(1, indices);
		return resource;
	}
}

//! A local, non-replicated render child. Vertices are in the owning model's
//! coordinates. The engine moves the mesh with the control, including between ticks.
class GRAY_PanelHighlight
{
	bool Quiet;
	protected GRAY_PanelSolid m_Geometry;
	protected static int s_iSerial;
	protected ref Material m_Fill;
	protected ref Material m_Rim;
	protected ref Material m_Silhouette;
	protected ref Resource m_Mesh;
	protected IEntity m_Visual;
	protected GRAY_PanelControl m_Part;
	protected vector m_Minimum;
	protected vector m_Maximum;
	protected vector m_Right;
	protected vector m_Center;
	protected vector m_Down;

	//------------------------------------------------------------------------------------------------
	protected Material Paint(string opacity, bool singleSided = false)
	{
		map<string, string> parameters = new map<string, string>();
		// MatCommon blends in linear scene space, before tone mapping.
		parameters.Set("Color", "0.090 0.087 0.079 1");
		parameters.Set("AlphaMul", opacity);
		parameters.Set("BlendMode", "AlphaBlend");
		parameters.Set("Sort", "translucent");
		parameters.Set("ZWrite", "0");
		parameters.Set("CastShadow", "0");
		parameters.Set("ReceiveShadow", "0");
		parameters.Set("DisableVertexColor", "1");
		parameters.Set("DisablePrexposure", "1");
		if (!singleSided)
			parameters.Set("Cull", "none");
		s_iSerial++;
		return Material.Create("GRAY_Focus_" + s_iSerial.ToString(), "MatCommon", parameters);
	}

	//------------------------------------------------------------------------------------------------
	void Hide()
	{
		if (m_Visual && !m_Visual.IsDeleted())
			delete m_Visual;
		m_Visual = null;
		m_Mesh = null;
		m_Part = null;
		m_Geometry = null;
	}

	//------------------------------------------------------------------------------------------------
	void Show(GRAY_PanelControl part, vector minimum, vector maximum)
	{
		IEntity parent = part.HighlightParent();
		if (!parent || parent.IsDeleted())
		{
			Hide();
			return;
		}
		if (m_Part == part && m_Geometry == part.Solid && m_Visual && m_Visual.GetParent() == parent && minimum == m_Minimum && maximum == m_Maximum
			&& m_Right == part.Right && m_Center == part.Center && m_Down == part.Down)
			return;

		Hide();
		if (!m_Fill)
		{
			// Station faces sit a few inches from the eye. Leave their
			// lettering and the pointer visible under the sight.
			if (Quiet)
				m_Fill = Paint("0.032");
			else
				m_Fill = Paint("0.10");
		}
		if (!m_Rim)
			m_Rim = Paint("0.63");
		if (!m_Fill || !m_Rim)
			return;

		m_Minimum = minimum;
		m_Maximum = maximum;
		m_Center = part.Center;
		m_Right = part.Right;
		m_Down = part.Down;
		m_Part = part;
		m_Geometry = part.Solid;
		if (part.HasProfile() || part.Solid)
		{
			if (!m_Silhouette)
			{
				if (Quiet)
					m_Silhouette = Paint("0.20", true);
				else
					m_Silhouette = Paint("0.63", true);
			}
			if (m_Silhouette)
			{
				if (part.HasProfile())
					m_Mesh = part.Surface(m_Fill, m_Silhouette);
				else
					m_Mesh = part.Solid.Surface(m_Fill, m_Silhouette);
			}
		}
		else if (part.Cap)
		{
			if (part.LowerCap && minimum[1] >= 0.5)
				m_Mesh = part.LowerCap.Surface(m_Fill, m_Rim);
			else if (maximum[1] > 0.5)
				m_Mesh = part.Cap.Surface(m_Fill, m_Rim, part.LowerCap);
			else
				m_Mesh = part.Cap.Surface(m_Fill, m_Rim);
		}
		else
			m_Mesh = Face();

		if (!m_Mesh || !m_Mesh.GetResource())
			return;
		m_Visual = GetGame().SpawnEntity(GenericEntity, parent.GetWorld());
		if (!m_Visual)
			return;
		m_Visual.SetObject(m_Mesh.GetResource().ToMeshObject(), "");
		part.AttachHighlight(parent, m_Visual);
		m_Visual.SetFlags(EntityFlags.VISIBLE);
		m_Visual.Update();
	}

	//------------------------------------------------------------------------------------------------
	// Share the inner edge between the translucent face and the narrow rim.
	protected Resource Face()
	{
		vector vertices[81];
		float uv[162];
		int face[120], rim[240];
		vector horizontal = m_Right * (m_Maximum[0] - m_Minimum[0]);
		vector vertical = m_Down * (m_Maximum[1] - m_Minimum[1]);
		vector normal = (horizontal * vertical).Normalized();
		vector middle = m_Center + m_Right * (m_Minimum[0] + m_Maximum[0] - 1) + m_Down * (m_Minimum[1] + m_Maximum[1] - 1);
		middle += normal * 0.00023;
		float size = Math.Min(horizontal.Length(), vertical.Length());
		float radius = size * Math.Clamp(m_Part.Radius, 0.05, 1);
		float inset = Math.Min(0.00032, radius * 0.8);
		vector x = horizontal.Normalized();
		vector y = vertical.Normalized();
		vertices[0] = middle;
		for (int i; i < 40; i++)
		{
			int corner = i / 10;
			float sx = 1;
			float sy = 1;
			if (corner == 1 || corner == 2)
				sx = -1;
			if (corner >= 2)
				sy = -1;
			float angle = Math.PI2 * (i - corner) / 36;
			vector radial = x * Math.Cos(angle) + y * Math.Sin(angle);
			vector pivot = middle + (horizontal - x * radius) * sx + (vertical - y * radius) * sy;
			int a = 1 + i;
			int b = 1 + Math.Mod(i + 1, 40);
			vertices[a] = pivot + radial * (radius - inset);
			vertices[a + 40] = pivot + radial * radius;
			face[3 * i] = 0;
			face[3 * i + 1] = a;
			face[3 * i + 2] = b;
			rim[6 * i] = a;
			rim[6 * i + 1] = a + 40;
			rim[6 * i + 2] = b;
			rim[6 * i + 3] = b;
			rim[6 * i + 4] = a + 40;
			rim[6 * i + 5] = b + 40;
		}
		string fillName, rimName;
		m_Fill.GetName(fillName);
		m_Rim.GetName(rimName);
		string materials[2] = {fillName, rimName};
		int counts[2] = {41, 81};
		int indices[2] = {120, 240};
		Resource resource = MeshObject.Create(2, counts, indices, materials, 0);
		if (!resource || !resource.GetResource())
			return null;
		MeshObject mesh = resource.GetResource().ToMeshObject();
		if (!mesh)
			return null;
		mesh.UpdateVerts(0, vertices, uv);
		mesh.UpdateIndices(0, face);
		mesh.UpdateVerts(1, vertices, uv);
		mesh.UpdateIndices(1, rim);
		return resource;
	}
}

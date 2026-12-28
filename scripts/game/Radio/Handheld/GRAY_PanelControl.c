//! Work in camera space. Projecting each tiny edge separately in terrain coordinates
//! rounds neighbouring vertices to different millimetres on large maps.
class GRAY_PanelProjection
{
	protected vector m_Camera[4];
	protected vector m_Local[4];
	protected vector m_Middle;
	protected float m_fFocal;
	protected IEntity m_Owner;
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
		vector samplePoint = m_Camera[3] + m_Camera[2] * 16;
		vector right = workspace.ProjWorldToScreenNative(samplePoint + m_Camera[0] * 4, world);
		vector left = workspace.ProjWorldToScreenNative(samplePoint - m_Camera[0] * 4, world);
		m_fFocal = (right[0] - left[0]) * 2;
		Use(handset);
	}

	void Use(IEntity owner)
	{
		if (owner == m_Owner)
			return;
		m_Owner = owner;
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
	protected vector m_BindPose[4];
	protected float m_fTravel;
	protected float m_fReturn;
	protected float m_fAngle;
	protected float m_fRocker;
	protected int m_iDirection;
	protected float m_fTarget;
	protected bool m_bAnimated;
	protected bool m_bPressed;

	//------------------------------------------------------------------------------------------------
	// Each ring is an offset along the spindle and a radius, in metres.
	protected ref array<vector> m_Rings;
	protected ref array<vector> m_Contour = {};
	protected vector m_Base;
	protected vector m_Axis;
	protected vector m_Radial;
	protected bool m_bShaft;
	protected vector m_LipStart;
	protected vector m_LipEnd;
	protected ref array<vector> m_Clipped = {};

	void CaseLip(vector start, vector end)
	{
		m_LipStart = start;
		m_LipEnd = end;
	}

	// Clip the outline and the clickable polygon against the case in front of it.
	protected void ClipLip(vector start, vector end)
	{
		vector edge = end - start;
		vector normal = Vector(-edge[1], edge[0], 0);
		vector previous = m_Contour[m_Contour.Count() - 1];
		float before = vector.Dot(previous - start, normal);
		m_Clipped.Clear();
		foreach (vector point : m_Contour)
		{
			float after = vector.Dot(point - start, normal);
			if ((before > 0) != (after > 0))
				m_Clipped.Insert(vector.Lerp(previous, point, before / (before - after)));
			if (after <= 0)
				m_Clipped.Insert(point);
			previous = point;
			before = after;
		}
		array<vector> swap = m_Contour;
		m_Contour = m_Clipped;
		m_Clipped = swap;
	}
	protected IEntity m_Whip;

	void Whip(IEntity item, bool harris = false)
	{
		if (item == m_Whip && (item || !m_Rings))
			return;
		m_Whip = item;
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
		m_Rings = rings;
		m_bShaft = shaft;
	}

	// The two tangents follow each change of diameter, including the thin whip
	// beyond the collar. The tip may be outside the viewport or behind the eye.
	protected void Shaft(GRAY_PanelProjection projection)
	{
		vector first = projection.Point(m_Base);
		vector along = projection.Point(m_Base + m_Axis * 0.02) - first;
		if (along.LengthSq() < 1)
		{
			Dial(projection);
			return;
		}
		along.Normalize();
		vector normal = Vector(-along[1], along[0], 0);
		foreach (vector ring : m_Rings)
		{
			vector center = m_Base + m_Axis * ring[0];
			vector pixel = projection.Point(center);
			vector u = projection.Point(center + m_Radial * ring[1]) - pixel;
			vector v = projection.Point(center + Vector(0, 0, ring[1])) - pixel;
			float x = vector.Dot(u, normal);
			float y = vector.Dot(v, normal);
			vector side = normal * Math.Sqrt(x * x + y * y);
			m_Contour.InsertAt(pixel - side, 0);
			m_Contour.Insert(pixel + side);
			if (projection.Depth(center) <= 0.025)
				break;
		}
	}

	// A dial is the envelope of the projected rings. Sample support points on
	// their ellipses so the same boundary covers both the wall and the cap.
	protected void Dial(GRAY_PanelProjection projection)
	{
		vector centers[8], horizontal[8], vertical[8];
		int count = Math.Min(m_Rings.Count(), 8);
		for (int j; j < count; j++)
		{
			vector ring = m_Rings[j];
			vector pos = m_Base + m_Axis * ring[0];
			centers[j] = projection.Point(pos);
			horizontal[j] = (projection.Point(pos + m_Radial * ring[1]) - projection.Point(pos - m_Radial * ring[1])) * 0.5;
			vector z = Vector(0, 0, ring[1]);
			vertical[j] = (projection.Point(pos + z) - projection.Point(pos - z)) * 0.5;
		}
		for (int i; i < 40; i++)
		{
			float a = Math.PI2 * i / 40;
			vector normal = Vector(Math.Cos(a), Math.Sin(a), 0);
			float best = -float.MAX;
			vector point;
			for (int k; k < count; k++)
			{
				float x = vector.Dot(horizontal[k], normal);
				float y = vector.Dot(vertical[k], normal);
				float extent = Math.Sqrt(x * x + y * y);
				float score = vector.Dot(centers[k], normal) + extent;
				if (score > best)
				{
					best = score;
					point = centers[k] + (horizontal[k] * x + vertical[k] * y) / Math.Max(0.001, extent);
				}
			}
			m_Contour.Insert(point);
		}
	}

	protected bool InsideContour(vector cursor)
	{
		bool inside;
		vector previous = m_Contour[m_Contour.Count() - 1];
		foreach (vector point : m_Contour)
		{
			if ((point[1] > cursor[1]) != (previous[1] > cursor[1]))
			{
				float t = (cursor[1] - point[1]) / (previous[1] - point[1]);
				if (cursor[0] < point[0] + (previous[0] - point[0]) * t)
					inside = !inside;
			}
			previous = point;
		}
		return inside;
	}

	void Bind(IEntity owner, string name, float travel)
	{
		if (name.IsEmpty() || !owner.GetAnimation())
			return;
		m_Bone = owner.GetAnimation().GetBoneIndex(name);
		m_fTravel = travel;
		m_bAnimated = owner.GetAnimation().GetBoneMatrix(m_Bone, m_BindPose);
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
	void Project(IEntity owner, GRAY_PanelProjection projection, int view, float width, float height)
	{
		Visible = false;
		m_Contour.Clear();
		if (!owner || !Enabled || (View != -1 && View != view))
			return;

		vector center = ProjectedCenter();
		if (m_bShaft && m_Whip)
		{
			// Follow the inventory attachment while it twists and lifts out of the socket.
			projection.Use(m_Whip);
			center = "0 0.024 0";
		}
		else
			projection.Use(owner);
		if (projection.Depth(center) <= 0.025 && (!m_bShaft || projection.Depth(m_Base) <= 0.025))
			return;
		vector pixel = projection.Point(center);
		if (!m_bShaft && (pixel[0] < 0 || pixel[0] >= width || pixel[1] < 0 || pixel[1] >= height))
			return;

		Pixel = pixel;
		U = (projection.Point(center + Right) - projection.Point(center - Right)) * 0.5;
		V = (projection.Point(center + Down) - projection.Point(center - Down)) * 0.5;
		m_fDet = U[0] * V[1] - U[1] * V[0];
		if (m_Rings)
		{
			if (m_bShaft)
			{
				if (!m_Whip)
					return;
				Shaft(projection);
			}
			else
				Dial(projection);
			if (view == 0 && m_LipStart != vector.Zero && !m_Contour.IsEmpty())
			{
				projection.Use(owner);
				ClipLip(projection.Point(m_LipStart), projection.Point(m_LipEnd));
			}
			Visible = m_Contour.Count() >= 3;
			if (Math.AbsFloat(m_fDet) < 2)
				m_fDet = 2;
		}
		else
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

		if (!m_Contour.IsEmpty())
			return InsideContour(cursor);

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
	Resource Surface(Material fill)
	{
		int count = m_Rings.Count();
		if (count < 2 || count > 12)
			return null;
		vector vertices[385];
		float uv[770];
		int indices[2208];
		int used;
		for (int j; j < count; j++)
		{
			vector ring = m_Rings[j];
			vector center = m_Base + m_Axis * ring[0];
			if (j == count - 1)
			{
				center += m_Axis * 0.00023;
				vertices[count * 32] = center;
			}
			for (int i; i < 32; i++)
			{
				float angle = Math.PI2 * i / 32;
				vector radial = m_Radial * Math.Cos(angle) + Vector(0, 0, Math.Sin(angle));
				int a = j * 32 + i;
				int b = j * 32 + Math.Mod(i + 1, 32);
				vertices[a] = center + radial * (ring[1] + 0.00019);
				if (j == count - 1)
				{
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
		int vertexCounts[1] = {count * 32 + 1};
		int indexCounts[1] = {used};
		string name;
		fill.GetName(name);
		string materials[1] = {name};
		Resource resource = MeshObject.Create(1, vertexCounts, indexCounts, materials, 0);
		if (!resource || !resource.GetResource())
			return null;
		MeshObject mesh = resource.GetResource().ToMeshObject();
		if (!mesh)
			return null;
		mesh.UpdateVerts(0, vertices, uv);
		mesh.UpdateIndices(0, indices);
		return resource;
	}
}

//! A local, non-replicated render child. Vertices are in the owning model's
//! coordinates. The engine moves the mesh with the control, including between ticks.
class GRAY_PanelHighlight
{
	protected static int s_iSerial;
	protected ref Material m_Fill;
	protected ref Material m_Rim;
	protected ref Resource m_Mesh;
	protected IEntity m_Visual;
	protected GRAY_PanelControl m_Part;
	protected vector m_Minimum;
	protected vector m_Maximum;
	protected vector m_Right;
	protected vector m_Center;
	protected vector m_Down;

	//------------------------------------------------------------------------------------------------
	protected Material Paint(string opacity)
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
		if (m_Part == part && m_Visual && m_Visual.GetParent() == parent && minimum == m_Minimum && maximum == m_Maximum
			&& m_Right == part.Right && m_Center == part.Center && m_Down == part.Down)
			return;

		Hide();
		if (!m_Fill)
			m_Fill = Paint("0.10");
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
		if (part.HasProfile())
			m_Mesh = part.Surface(m_Fill);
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

//! Short local camera move to the actual face. The mount remains parented to
//! the vehicle. Look freely at the panel, lowering the eye below the shelf.
class GRAY_ASIPFocus
{
	protected CameraManager m_Manager;
	protected CameraBase m_Return;
	protected IEntity m_Plate;
	protected IEntity m_Carrier;
	protected vector m_Start[4];
	protected float m_fLeanFov = 33;
	protected bool m_bCrew;
	protected vector EYE = "0 -0.005 0.224";
	protected vector FACE = "0 -0.005 0.014";
	protected float m_fLeanDistance = 0.21;
	protected vector m_Angles;
	protected float m_fMouseScale;
	protected bool m_bReturning;
	protected vector m_Motion;
	protected float m_fBlend;
	protected float m_fFov;
	protected float m_fStartDistance;
	protected float m_fExtraTime;
	protected float m_fArc;
	protected vector m_StartOffset;
	protected bool m_bTrackPlate;
	protected bool m_bObstructed;

	protected vector EyeAt(float travel)
	{
		vector eye = vector.Lerp(m_Start[3], EYE, travel);
		eye[2] = eye[2] - 4 * m_fArc * travel * (1 - travel);
		return eye;
	}

	protected bool ClearApproach(vector start)
	{
		TraceSphere path = new TraceSphere();
		path.Radius = 0.032;
		path.Exclude = SCR_PlayerController.GetLocalControlledEntity();
		path.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		path.LayerMask = TRACE_LAYER_CAMERA;
		path.Start = start;
		path.End = m_Plate.CoordToParent(EYE);
		BaseWorld world = m_Plate.GetWorld();
		if (world.TraceMove(path, null) >= 1)
			return true;

		// The back edge of the open door can intersect the straight line
		// even with the radio in plain view. Sweep a shallow curve toward
		// the dashboard once before accepting it. Use that same path back.
		if (!m_bTrackPlate || m_Start[3][2] <= EYE[2])
			return false;
		m_fArc = Math.Min(0.12, (m_Start[3][2] - EYE[2]) * 0.36);
		for (int i = 1; i <= 6; i++)
		{
			path.End = m_Plate.CoordToParent(EyeAt(i / 6.0));
			if (world.TraceMove(path, null) < 1)
				return false;
			path.Start = path.End;
		}
		return true;
	}

	bool Open(IEntity plate, bool exterior, vector centre = vector.Zero, bool crew = false)
	{
		m_bCrew = crew;
		if (crew)
			m_fLeanFov = 56;
		if (centre != vector.Zero)
		{
			FACE = centre;
			EYE = centre + Vector(0, 0, m_fLeanDistance);
		}
		GRAY_ASIPConsole radio = GRAY_ASIPConsole.Find(plate);
		GRAY_ASIPHousing rack = GRAY_ASIPHousing.Cast(radio);
		if (radio && !rack && radio.Kind() == GRAY_EPackType.ASIP)
		{
			InventoryItemComponent item = InventoryItemComponent.Cast(plate.FindComponent(InventoryItemComponent));
			if (item)
			{
				GRAY_ASIPReceiverSlot slot = GRAY_ASIPReceiverSlot.Cast(item.GetParentSlot());
				if (slot && slot.GetStorage())
					m_Carrier = slot.GetStorage().GetOwner();
			}
		}
		if (radio && (radio.Kind() != GRAY_EPackType.ASIP || (rack && !rack.Accessory())))
		{
			// Horizontal span includes the guards, the edge of the controls
			// on the adapter and perspective at the top of each shaft.
			float width, height;
			GetGame().GetWorkspace().GetScreenSize(width, height);
			float aspect = Math.Clamp(width / Math.Max(1, height), 1.1, 2.4);
			float extent = Math.Max(0.065, 0.15 / aspect);
			// Looking down the side of an RT-841 shaft hides the legend
			// behind it. Step back and keep the same angular framing.
			if (radio.Kind() == GRAY_EPackType.RT841)
			{
				m_fLeanDistance = 0.365;
				if (rack)
					m_fLeanDistance = 0.435;
			}
			if (rack)
			{
				if (radio.Kind() == GRAY_EPackType.RT841)
				{
					FACE = "0.043 -0.008 0.014";
					extent = Math.Max(0.11, 0.209 / aspect);
				}
				else if (radio.Kind() == GRAY_EPackType.ASIP)
				{
					FACE = "0 -0.049 0.014";
					extent = Math.Max(0.111, 0.134 / aspect);
				}
				else
				{
					FACE = "0 -0.031 0.014";
					extent = Math.Max(0.125, 0.175 / aspect);
				}
			}
			EYE = FACE + Vector(0, 0, m_fLeanDistance);
			m_fLeanFov = Math.Atan2(extent, m_fLeanDistance) * 2 * Math.RAD2DEG;
		}
		m_Manager = GetGame().GetCameraManager();
		if (!m_Manager || !plate)
			return false;
		m_Return = m_Manager.CurrentCamera();
		if (!m_Return)
			return false;
		m_Plate = plate;
		vector source[4], anchor[4];
		plate.GetWorld().GetCurrentCamera(source);
		plate.GetWorldTransform(anchor);
		Math3D.MatrixInvMultiply4(anchor, source, m_Start);
		m_fFov = m_Return.GetVerticalFOV();
		vector toPlate = FACE - m_Start[3];
		m_fStartDistance = toPlate.Length();
		m_bTrackPlate = m_fStartDistance > m_fLeanDistance + 0.01 && vector.Dot(toPlate.Normalized(), m_Start[2]) > 0.80;
		m_bObstructed = exterior && (m_fStartDistance > 2.35 || !ClearApproach(source[3]));
		if (m_bTrackPlate)
			m_StartOffset = (m_Start[2] - toPlate.Normalized()) / Math.Tan(Math.Max(m_fFov, 1) * Math.DEG2RAD * 0.5);
		if (exterior && !m_bObstructed)
			m_fExtraTime = Math.Clamp((m_fStartDistance - 0.8) * 0.095, 0, 0.11);
		// Match the screen displacement of a small freelook input at the
		// player's normal field of view. Never scale by a changing zoom.
		float normal = Math.Clamp(m_fFov, 54, 105);
		m_fMouseScale = 0.84 * Math.Tan(m_fLeanFov * Math.DEG2RAD * 0.5) / Math.Tan(normal * Math.DEG2RAD * 0.5);
		return true;
	}

	bool Active()
	{
		return m_Plate && m_Return && m_Manager && m_Manager.CurrentCamera() == m_Return;
	}

	bool Settled()
	{
		return !m_bReturning && m_fBlend >= 1;
	}

	void Back()
	{
		m_bReturning = true;
		m_Motion = vector.Zero;
	}

	bool Returning()
	{
		return m_bReturning;
	}

	bool Returned()
	{
		return m_bReturning && m_fBlend <= 0;
	}

	// Character freelook has priority over the loose mouse bindings in a vehicle.
	// Read the same axes as Alt look before the controller consumes them. Mouse
	// input is a delta and a stick is a rate. Never integrate both for one frame.
	vector ReadLook(ActionManager actions, float dt)
	{
		InputManager input = GetGame().GetInputManager();
		if (!Settled() || !input)
			return vector.Zero;
		vector delta;
		if (input.IsUsingMouseAndKeyboard())
		{
			delta[0] = actions.GetActionValue("FreelookRight") - actions.GetActionValue("FreelookLeft");
			delta[1] = actions.GetActionValue("FreelookDown") - actions.GetActionValue("FreelookUp");
			if (delta == vector.Zero)
				delta = Vector(actions.GetActionValue("CharacterTurnRight"), actions.GetActionValue("CharacterTurnUp"), 0);
			if (delta == vector.Zero)
				delta = Vector(input.GetActionValue("GRAY_PanelMouseX"), input.GetActionValue("GRAY_PanelMouseY"), 0);
			delta = delta * m_fMouseScale;
		}
		else
		{
			delta[0] = actions.GetActionValue("FreelookGamepadRight") - actions.GetActionValue("FreelookGamepadLeft");
			delta[1] = actions.GetActionValue("FreelookGamepadDown") - actions.GetActionValue("FreelookGamepadUp");
			if (delta == vector.Zero)
				delta = Vector(actions.GetActionValue("CharacterTurnRight"), actions.GetActionValue("CharacterTurnUp"), 0);
			if (delta.LengthSq() < 0.015)
				return vector.Zero;
			delta = delta * (dt * 74 * Math.Min(1, delta.Length()));
		}
		m_Motion += delta;
		return delta;
	}

	// The ASIP pouch folds away with the inspection movement. This is a
	// local animation on the ground model, independent of the worn mesh.
	protected void Cover(float blend)
	{
		if (!m_Carrier || m_Carrier.IsDeleted())
			return;
		float lift = blend * blend * (3 - 2 * blend);
		GRAY_ASIPFace.Joint(m_Carrier, "i_flap", Vector(0, 0, -140 * lift));
		m_Carrier.Update();
	}

	//------------------------------------------------------------------------------------------------
	void Update(float dt)
	{
		if (m_bReturning)
		{
			m_fBlend = Math.Max(0, m_fBlend - dt / (0.21 + m_fExtraTime));
			Cover(m_fBlend);
			return;
		}
		if (m_fBlend < 1)
		{
			m_fBlend = Math.Min(1, m_fBlend + dt / (0.29 + m_fExtraTime));
			Cover(m_fBlend);
		}
		if (m_Motion == vector.Zero || dt <= 0)
			return;
		// Integrate each relative delta exactly once. A short time-based
		// filter absorbs frame jitter and decays to zero without drifting.
		vector movement = m_Motion * (1 - Math.Pow(0.5, dt / 0.0083));
		m_Motion -= movement;
		if (m_Motion.LengthSq() < 0.000001)
		{
			movement += m_Motion;
			m_Motion = vector.Zero;
		}
		// Drop excess travel at each physical stop. The first motion back
		// toward the keypad must work even after a very fast flick.
		float yaw = m_Angles[0] + movement[0];
		float pitch = m_Angles[1] - movement[1];
		// Allow aiming below the MX front plate and across to the cradle.
		m_Angles[0] = Math.Clamp(yaw, -43, 43);
		if (m_bCrew)
			m_Angles[1] = Math.Clamp(pitch, -44, 40);
		else
			m_Angles[1] = Math.Clamp(pitch, -66, 19);
		if (yaw != m_Angles[0])
			m_Motion[0] = 0;
		if (pitch != m_Angles[1])
			m_Motion[1] = 0;
	}

	// The original RX and MX stay at a fixed eye. Below the MX, follow the
	// gaze down the lower panel so the grille does not hide its controls.
	// Preserve the point under the reticle on the plane of the switch tips.
	protected void ClosePose(vector angles, out vector close[4])
	{
		Math3D.AnglesToMatrix("180 0 0" + angles, close);
		close[3] = EYE;
		float down = -angles[1] - 23;
		if (m_bCrew || down <= 0)
			return;
		vector forward = close[2];
		vector target = EYE + forward * ((0.056 - EYE[2]) / forward[2]);
		vector eye = EYE;
		eye[1] = eye[1] - 0.0051 * down * down / (down + 5);
		close[2] = (target - eye).Normalized();
		close[1] = close[2] * close[0];
		close[3] = eye;
	}

	// Keep the part under the player's gaze on the same side of the sight.
	// A straight interpolation of the two rotations swings past a nearby
	// panel, especially when the driver looks across the transmission tunnel.
	protected void Track(float w, float fov, vector close[4], out vector pose[4])
	{
		float ratio = m_fLeanDistance / m_fStartDistance;
		float travel = (1 - Math.Pow(ratio, w)) / (1 - ratio);
		pose[3] = EyeAt(travel);
		vector bearing = (FACE - pose[3]).Normalized();
		vector endOffset = (close[2] - (FACE - EYE).Normalized()) / Math.Tan(m_fLeanFov * Math.DEG2RAD * 0.5);
		vector offset = vector.Lerp(m_StartOffset, endOffset, w);
		pose[2] = (bearing + offset * Math.Tan(fov * Math.DEG2RAD * 0.5)).Normalized();
		vector up = vector.Lerp(m_Start[1], close[1], w);
		pose[0] = (up * pose[2]).Normalized();
		pose[1] = pose[2] * pose[0];
		pose[3] = pose[3] + (close[3] - EYE) * w;
	}

	void Camera(IEntity player, inout ScriptedCameraItemResult result)
	{
		vector close[4], pose[4];
		ClosePose(m_Angles, close);

		float w = m_fBlend * m_fBlend * (3 - 2 * m_fBlend);
		float fov = Math.Lerp(m_fFov, m_fLeanFov, w);
		// A clear open door allows a continuous lean. Do not fly through a
		// door frame or another player if the approach itself is blocked.
		if (m_bObstructed || Settled())
			Math3D.MatrixCopy(close, pose);
		else if (m_bTrackPlate)
			Track(w, fov, close, pose);
		else
		{
			float from[4], to[4], q[4];
			Math3D.MatrixToQuat(m_Start, from);
			Math3D.MatrixToQuat(close, to);
			if (Math3D.QuatDot(from, to) < 0)
				Math3D.QuatScale(to, -1);
			Math3D.QuatLerp(q, from, to, w);
			Math3D.QuatNormalize(q);
			Math3D.QuatToMatrix(q, pose);
			pose[3] = vector.Lerp(m_Start[3], close[3], w);
		}
		// The engine parents the solved first-person transform to the
		// character. Convert the rack's pose into the same space each tick.
		vector actor[4], rack[4], world[4];
		player.GetWorldTransform(actor);
		m_Plate.GetWorldTransform(rack);
		Math3D.MatrixMultiply4(rack, pose, world);
		result.m_pOwner = player;
		result.m_pWSAttachmentReference = null;
		result.m_fUseHeading = 0;
		result.m_iDirectBone = -1;
		result.m_iDirectBoneMode = EDirectBoneMode.None;
		result.m_fPositionModelSpace = 1;
		result.m_fDistance = 0;
		result.m_bAllowCollisionSolver = false;
		result.m_bWSCameraSmoothing = false;
		result.m_bUpdateWhenBlendOut = false;
		result.m_bAllowInterpolation = true;
		result.m_fFOV = fov;
		result.m_fNearPlane = 0.0125;
		result.m_bNoParent = false;
		Math3D.MatrixInvMultiply4(actor, world, result.m_CameraTM);
	}

	void Close()
	{
		Cover(0);
		m_Carrier = null;
		m_Return = null;
		m_Manager = null;
		m_Plate = null;
	}
}

// The rack uses the character's live camera. Keep its input, control mode
// and current vehicle intact. Normal cameras use the stock solver unchanged.
modded class SCR_CharacterCameraHandlerComponent
{
	override void CollisionSolver(float pDt, inout ScriptedCameraItemResult pOutResult, inout vector resCamTM[4], bool isKeyframe)
	{
		GRAY_ASIPFocus focus = GRAY_ASIPView.LensFor(GetOwner());
		if (focus)
			focus.Camera(GetOwner(), pOutResult);
		super.CollisionSolver(pDt, pOutResult, resCamTM, isKeyframe);
	}
}

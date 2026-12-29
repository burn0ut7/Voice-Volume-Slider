//! Watch only a phone whose local owner has unlocked and started ATAK.
//! Nothing is spawned while folded. A remote item never creates a second
//! screen or reads the local camera.
class GRAY_MWChest
{
	protected static GRAY_MWChest s_Active;
	protected GRAY_MilkyWayComponent m_Phone;
	protected GRAY_MWSession m_OS;
	protected GRAY_MWCradle m_Tray;
	protected SCR_ChimeraCharacter m_Body;
	protected InventoryStorageManagerComponent m_Storage;
	protected int m_iDwell;
	protected bool m_bUnfold;

	//------------------------------------------------------------------------------------------------
	void Watch(GRAY_MilkyWayComponent device, GRAY_MWSession session)
	{
		if (s_Active)
			s_Active.Close();
		if (!device || !session || !session.m_Tak.Started || !session.m_bScreen || session.m_bLocked || session.m_Home.Layout.Mount == GRAY_EMWMount.OFF)
			return;
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(session.m_Apps.Body);
		if (!body || body != SCR_PlayerController.GetLocalControlledEntity())
			return;
		s_Active = this;
		m_Phone = device;
		m_OS = session;
		m_Body = body;
		m_Storage = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
		GetGame().GetCallqueue().CallLater(Check, 85, true);
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (s_Active == this)
			s_Active = null;
		GetGame().GetCallqueue().Remove(Check);
		Fold();
		m_Body = null;
		m_Phone = null;
		m_OS = null;
		m_Storage = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Fold()
	{
		m_bUnfold = false;
		m_iDwell = 0;
		if (!m_Tray)
			return;
		m_Tray.Release();
		SCR_EntityHelper.DeleteEntityAndChildren(m_Tray);
		m_Tray = null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Eligible()
	{
		if (s_Active != this || !m_OS || !m_Phone || !m_Body || m_Body.IsDeleted() || m_Body != SCR_PlayerController.GetLocalControlledEntity())
			return false;
		if (!m_OS.m_Tak.Started || !m_OS.m_bScreen || m_OS.m_bLocked || m_OS.m_Home.Layout.Mount == GRAY_EMWMount.OFF)
			return false;
		if (!m_Storage || !m_Phone.GetOwner() || m_Phone.GetOwner().IsDeleted() || !m_Storage.Contains(m_Phone.GetOwner()))
			return false;
		CharacterControllerComponent cc = m_Body.GetCharacterController();
		return m_Phone.GetMode() == EGadgetMode.IN_STORAGE && cc && cc.GetLifeState() == ECharacterLifeState.ALIVE && !GRAY_SpectatorVoice.Active(m_Body);
	}

	//------------------------------------------------------------------------------------------------
	protected bool ClearView(CharacterControllerComponent cc)
	{
		if (m_Body.IsInVehicle() || cc.IsUnconscious() || cc.IsWeaponADS() || cc.GetWeaponADSInput() || GetGame().GetMenuManager().IsAnyMenuOpen())
			return false;
		CameraHandlerComponent camera = cc.GetCameraHandlerComponent();
		if (!camera || camera.IsInThirdPerson())
			return false;
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(m_Body);
		return !gadgets || !gadgets.GetHeldGadget();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Requested(CharacterControllerComponent cc, float down)
	{
		CharacterInputContext input = cc.GetInputContext();
		bool free = cc.GetFreeLookInput() || (input && input.CameraIsFreeLook());
		if (m_OS.m_Home.Layout.Mount == GRAY_EMWMount.FREELOOK)
			return free;
		if (m_bUnfold)
			return down > 0.47 || (free && down > 0.12);
		return down > 0.64 || (free && down > 0.26);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check()
	{
		if (!Eligible())
		{
			Close();
			return;
		}
		CharacterControllerComponent cc = m_Body.GetCharacterController();
		if (!ClearView(cc))
		{
			Fold();
			return;
		}
		vector eye[4];
		m_Body.GetWorld().GetCurrentCamera(eye);
		if (Requested(cc, -eye[2][1]))
		{
			if (++m_iDwell >= 2)
				m_bUnfold = true;
		}
		else
		{
			m_iDwell = 0;
			m_bUnfold = false;
		}
		if (!m_bUnfold)
		{
			if (m_Tray && m_Tray.Closed())
				Fold();
			return;
		}
		if (!m_Tray)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			params.Transform[3] = eye[3] - eye[1] * 0.5;
			Resource prefab = Resource.Load("{FC9B03B91D5D7FF8}prefabs/Items/Equipment/Phones/EUD_Cradle.et");
			if (prefab && prefab.IsValid())
				m_Tray = GRAY_MWCradle.Cast(GetGame().SpawnEntityPrefabLocal(prefab, m_Body.GetWorld(), params));
			if (!m_Tray || !m_Tray.Bind(this, m_OS))
			{
				Close();
				GRAY_VoiceLog.Warn("phone.tray", "Unable to open the Milky Way carrier.");
				return;
			}
		}
		m_OS.m_Tak.Update(0.085, false);
	}

	//------------------------------------------------------------------------------------------------
	static bool InFocus(IEntity owner)
	{
		return s_Active && s_Active.m_Tray && s_Active.m_Body == owner && s_Active.Raised();
	}

	//------------------------------------------------------------------------------------------------
	bool Raised()
	{
		return m_bUnfold && m_Body && m_OS && m_Body == SCR_PlayerController.GetLocalControlledEntity();
	}
}

[EntityEditorProps(category: "Voice Slider/Phones", description: "First-person flip-down display")]
class GRAY_MWCradleClass : GenericEntityClass
{
}

class GRAY_MWCradle : GenericEntity
{
	protected GRAY_MWChest m_Holder;
	protected GRAY_MWSession m_Session;
	protected ref GRAY_MWGlance m_LCD;
	protected float m_fTravel;
	protected vector m_vLeft;

	//------------------------------------------------------------------------------------------------
	bool Bind(GRAY_MWChest holder, GRAY_MWSession session)
	{
		m_Holder = holder;
		m_Session = session;
		m_LCD = new GRAY_MWGlance();
		if (!m_LCD.Open(this))
			return false;
		SetFlags(EntityFlags.ACTIVE);
		SetEventMask(EntityEvent.POSTFRAME);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Closed()
	{
		return m_fTravel <= 0;
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		ClearEventMask(EntityEvent.POSTFRAME);
		if (m_LCD)
			m_LCD.Close(this);
		m_LCD = null;
		m_Holder = null;
		m_Session = null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (!m_Holder || !m_LCD || !m_Session)
			return;
		bool raised = m_Holder.Raised();
		if (raised)
			m_fTravel = Math.Min(1, m_fTravel + timeSlice * 4.6);
		else
			m_fTravel = Math.Max(0, m_fTravel - timeSlice * 6);
		vector eye[4];
		GetWorld().GetCurrentCamera(eye);
		float blend = m_fTravel * m_fTravel * (3 - 2 * m_fTravel);
		float angle = (78 - 70 * blend) * Math.DEG2RAD;
		float depth = 0.206;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (camera)
		{
			float fov = camera.GetVerticalFOV();
			if (fov > 3.2)
				fov *= Math.DEG2RAD;
			if (fov > 0.1 && fov < 2.7)
				depth = Math.Clamp(0.109 / Math.Tan(fov * 0.5), 0.155, 0.248);
		}
		// Rotate about the hinge rather than shrinking the case into view.
		vector mat[4];
		// The carrier turns with the torso, not with a freelook glance. Ease
		// the actual mounting plate through the character animation steps.
		IEntity wearer = m_Session.m_Apps.Body;
		if (!wearer)
			return;
		vector suit[4];
		wearer.GetWorldTransform(suit);
		vector left = -suit[0];
		left[1] = 0;
		left.Normalize();
		if (m_vLeft.LengthSq() < 0.5 || vector.Dot(m_vLeft, left) < -0.98)
			m_vLeft = left;
		else
			m_vLeft = vector.Lerp(m_vLeft, left, 1 - Math.Pow(0.5, timeSlice / 0.052)).Normalized();
		mat[0] = m_vLeft;
		vector up = (eye[1] - mat[0] * vector.Dot(mat[0], eye[1])).Normalized();
		vector forward = up * mat[0];
		mat[1] = up * Math.Cos(angle) + forward * Math.Sin(angle);
		mat[2] = mat[0] * mat[1];
		vector hinge = eye[3] + eye[2] * depth - eye[1] * (0.213 - 0.144 * blend);
		hinge -= eye[0] * (0.006 + vector.Dot(eye[1], mat[0]) * 0.036);
		mat[3] = hinge + mat[1] * 0.046;
		SetWorldTransform(mat);
		if (raised)
			m_LCD.Paint(m_Session, this, timeSlice);
	}
}

// Stock near DOF excludes held gadgets and inspection only. This local
// viewing surface is neither. Preserve the chosen effect and every stock
// result outside the instant the wearer's display is actually open.
modded class SCR_DepthOfFieldEffect
{
	override protected DepthOfFieldTypes GetDOFType(out bool isNearDOFAllowed, bool settingsChanged = false)
	{
		DepthOfFieldTypes effect = super.GetDOFType(isNearDOFAllowed, settingsChanged);
		if (isNearDOFAllowed && GRAY_MWChest.InFocus(m_pCharacterEntity))
			isNearDOFAllowed = false;
		return effect;
	}
}

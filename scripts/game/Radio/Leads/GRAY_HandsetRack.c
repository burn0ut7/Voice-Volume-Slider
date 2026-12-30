[ComponentEditorProps(category: "Voice Slider/Radio", description: "A fixed rack with one shareable handset")]
class GRAY_HandsetRackClass : GRAY_VehicleCommsClass
{
}

//! A placed station uses the ordinary exterior radio action and rack checks.
//! Keep a single local model on its hook between users, even without an operator.
class GRAY_HandsetRack : GRAY_VehicleComms
{
	protected ref GRAY_VehicleStation m_Station;
	protected GRAY_LeadView m_View;
	protected GRAY_LeadView m_Patch;
	protected ref GRAY_FixedPanel m_Panel;

	// The two front connector centres on the RT-1523 mesh are 31.34 mm apart.
	static bool UpperJack(IEntity mount, out vector face[4])
	{
		if (!GRAY_LeadOutlet.Bone(mount, "i_audio", face))
			return false;
		face[3] = face[3] + "0 0.03134 0";
		return true;
	}

	protected IEntity m_Holder;
	protected GRAY_VehicleEndpoint m_Terminal;
	protected SCR_VoNComponent m_Voice;

	//------------------------------------------------------------------------------------------------
	//! Keep grenades, gadgets and other busy-hand animations intact.
	static bool CanTake(IEntity body)
	{
		if (!body)
			return false;
		return CanCarry(CharacterControllerComponent.Cast(body.FindComponent(CharacterControllerComponent)), true);
	}

	// Pickup may start with a raised weapon. The left arm takes the phone
	// only after the weapon has lowered and no other item needs that hand.
	static bool CanCarry(CharacterControllerComponent controller, bool lowering = false)
	{
		if (!controller || controller.IsGadgetInHands() || controller.IsReloading())
			return false;
		if (!lowering && (controller.IsWeaponRaised() || controller.IsWeaponADS()))
			return false;
		IEntity held = controller.GetCurrentItemInHands();
		if (!held)
			return true;
		BaseWeaponManagerComponent weapons = controller.GetWeaponManagerComponent();
		if (!weapons)
			return false;
		BaseWeaponComponent gun = weapons.GetCurrentWeapon();
		if (!gun || gun.GetOwner() != held || gun == weapons.GetCurrentGrenade())
			return false;
		EWeaponType type = gun.GetWeaponType();
		return type != EWeaponType.WT_NONE && type != EWeaponType.WT_FRAGGRENADE && type != EWeaponType.WT_SMOKEGRENADE;
	}

	//------------------------------------------------------------------------------------------------
	static void FreeHand(IEntity body)
	{
		if (!CanTake(body))
			return;
		CharacterControllerComponent controller = CharacterControllerComponent.Cast(body.FindComponent(CharacterControllerComponent));
		if (!controller.GetCurrentItemInHands())
			return;
		controller.SetWeaponADS(false);
		controller.SetWeaponRaised(false);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_VehicleStation Station()
	{
		if (!m_Station)
		{
			m_Station = new GRAY_VehicleStation();
			m_Station.Configure(GetOwner(), this);
		}
		return m_Station;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		// Keep the original jack bones for the cable. The fitted item owns the visible face.
		if (GetGame().InPlayMode() && RackRadio == GRAY_VehicleStation.ASIP_ENDPOINT)
			owner.ClearFlags(EntityFlags.VISIBLE, false);
		if (GetGame().InPlayMode() && !System.IsConsoleApp())
			GetGame().GetCallqueue().CallLater(Check, 120);
	}

	//------------------------------------------------------------------------------------------------
	void Use(IEntity body, SCR_VoNComponent voice, GRAY_VehicleEndpoint terminal)
	{
		if ((terminal.Handset() != GRAY_EHandsetPose.HELD && terminal.Handset() != GRAY_EHandsetPose.HEADSET)
			|| (body == m_Holder && m_Terminal == terminal))
			return;
		m_Holder = body;
		m_Terminal = terminal;
		m_Voice = voice;
	}

	//------------------------------------------------------------------------------------------------
	bool InUse()
	{
		return m_Holder && m_Terminal && m_Voice && m_Voice.GRAY_ShowsHandset(m_Terminal);
	}

	//------------------------------------------------------------------------------------------------
	bool InUseByOther(IEntity body)
	{
		return InUse() && m_Holder != body;
	}

	//------------------------------------------------------------------------------------------------
	//! A neutral rack uses the first operator's network until all users leave.
	//! Keep an incompatible pickup from replacing the caller's existing link.
	bool CanShare(IEntity body)
	{
		SCR_Faction faction = Station().RackFaction(body);
		if (!faction)
			return false;
		if (Replication.IsServer())
		{
			PlayerManager players = GetGame().GetPlayerManager();
			SCR_PlayerController user = SCR_PlayerController.Cast(players.GetPlayerController(players.GetPlayerIdFromControlledEntity(body)));
			return Station().Unit().Available(faction.GetFactionRadioEncryptionKey()) && Station().Unit().RackPTT.CanPlug(user, true);
		}
		if (!InUse())
			return true;
		if (m_Terminal.Handset() == GRAY_EHandsetPose.HEADSET)
			return m_Holder == body;
		SCR_Faction holder = Station().RackFaction(m_Holder);
		return !holder || holder.GetFactionRadioEncryptionKey() == faction.GetFactionRadioEncryptionKey();
	}

	//------------------------------------------------------------------------------------------------
	protected void Check()
	{
		IEntity mount = GetOwner();
		if (!mount || mount.IsDeleted())
			return;
		vector eye[4];
		mount.GetWorld().GetCurrentCamera(eye);
		float distance = vector.DistanceSq(eye[3], mount.GetOrigin());
		if ((RackRadio == GRAY_VehicleStation.ASIP_ENDPOINT && !GRAY_ASIPHousing.Station(mount, 0)) || distance > 196 || (!m_View && distance >= 144))
		{
			RemoveView();
			GetGame().GetCallqueue().CallLater(Check, 480);
			return;
		}
		if (!InUse())
		{
			m_Holder = null;
			m_Terminal = null;
			m_Voice = null;
		}
		// Keep the parked H-250 in the lower audio/data jack. The second
		// jack accepts the operator's patch without deleting the handset.
		bool wired = m_Terminal && m_Terminal.Handset() == GRAY_EHandsetPose.HEADSET;
		IEntity hand = m_Holder;
		GRAY_VehicleEndpoint phone = m_Terminal;
		if (wired)
		{
			hand = null;
			phone = null;
		}
		if (!m_View)
		{
			m_View = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, mount.GetWorld()));
			if (m_View && !m_View.Bind(GRAY_ELead.RACK, hand, mount, null, null, phone))
				RemoveView();
		}
		if (m_View)
		{
			m_View.PassTo(hand, phone);
			vector turn;
			if (phone)
				turn = phone.Turn();
			m_View.Check(distance < 25, turn);
		}
		if (wired && distance < 4 && m_Voice && !m_Voice.GRAY_PlugReady(m_Terminal))
			wired = false;
		if (wired && !m_Patch)
		{
			m_Patch = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, mount.GetWorld()));
			if (m_Patch && !m_Patch.Bind(GRAY_ELead.RACK, m_Holder, mount, null, null, m_Terminal))
				RemovePatch();
			else if (m_Patch && distance < 4)
				m_Patch.InsertPlug();
		}
		if (m_Patch)
		{
			if (wired)
			{
				m_Patch.ResumePlug();
				m_Patch.PassTo(m_Holder, m_Terminal);
				m_Patch.Check(distance < 25, m_Terminal.Turn());
			}
			else if (distance > 6 || !m_Patch.WithdrawPlug())
				RemovePatch();
		}
		if (distance < 3.3 && !m_Panel)
		{
			vector face[4];
			if (UpperJack(mount, face))
				m_Panel = GRAY_FixedPanel.Socket(mount, mount, face, ExteriorSocket);
		}
		if (m_Panel)
		{
			m_Panel.Fitted(m_Patch);
			if (distance > 4)
				RemovePanel();
		}
		GetGame().GetCallqueue().CallLater(Check, 90);
	}

	//------------------------------------------------------------------------------------------------
	protected void RemovePatch()
	{
		if (!m_Patch)
			return;
		m_Patch.Release();
		delete m_Patch;
	}

	//------------------------------------------------------------------------------------------------
	protected void RemovePanel()
	{
		if (!m_Panel)
			return;
		m_Panel.Remove();
		m_Panel = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveView()
	{
		RemovePanel();
		RemovePatch();
		if (m_View)
		{
			m_View.Release();
			delete m_View;
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(Check);
		RemoveView();
		super.OnDelete(owner);
	}
}

//! The inherited server action validates identity, distance, feature policy and
//! the context. The words here describe the selected rack's physical handset.
class GRAY_HandsetAction : GRAY_ExternalRadioAction
{
	protected bool Returning(IEntity body)
	{
		if (!body)
			return false;
		SCR_VoNComponent voice = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		return voice && voice.GRAY_ExternalStation() == m_Station && voice.GRAY_ExternalRack();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;
		if (Returning(user))
			return true;
		GRAY_HandsetRack rack = GRAY_HandsetRack.Cast(GetOwner().FindComponent(GRAY_HandsetRack));
		if (!rack || (rack.RackRadio == GRAY_VehicleStation.ASIP_ENDPOINT && !GRAY_ASIPHousing.Station(GetOwner(), 0)) || !rack.CanShare(user))
		{
			SetCannotPerformReason("Radio network unavailable");
			return false;
		}
		if (GRAY_HandsetRack.CanTake(user))
			return true;
		SetCannotPerformReason("Free your hands first");
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Grab handset";
		GRAY_HandsetRack rack = GRAY_HandsetRack.Cast(GetOwner().FindComponent(GRAY_HandsetRack));
		IEntity user = SCR_PlayerController.GetLocalControlledEntity();
		if (Returning(user))
			outName = "Return handset";
		else if (rack && rack.InUse())
		{
			outName = "Handset in use";
			if (rack.CanShare(user))
				outName = "Share handset";
		}
		return true;
	}
}

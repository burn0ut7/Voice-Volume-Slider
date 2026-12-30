//! All offsets here are rigid installations. The flexible spans start at the actual
//! i_cable and i_radio boots, never the centre of a model or the character origin.
class GRAY_WornHeadset
{
	protected static const ResourceName FIELD = "{32AD35CFD9131EAF}Assets/Items/Equipment/Radios/CommsWear/Headset_CT3.xob";
	protected static const ResourceName CREW = "{55CFF30184A82269}Assets/Items/Equipment/Radios/CommsWear/Headset_H161.xob";
	protected static const ResourceName BUTTON = "{A32F6A646609EEA9}Assets/Items/Equipment/Radios/CommsWear/PTT_U94.xob";
	protected static const ResourceName DUAL = "{4DD20B2FD7F443E4}Assets/Items/Equipment/Radios/Intercom/PTT_Dual.xob";
	protected static const ResourceName TIP = "{9EDCD5561CD85878}Assets/Items/Equipment/Radios/CommsWear/Plug_TP120.xob";
	protected static const ResourceName R148_EAR = "{B6847F6FAD0990CB}Assets/Items/Equipment/Radios/CommsWear/Headset_R148.xob";
	protected static const ResourceName R148_SWITCH = "{5B68A0D1DAC1D6A9}Assets/Items/Equipment/Radios/CommsWear/PTT_R148.xob";
	protected IEntity m_Cups;
	protected bool m_bBorrowed;
	protected IEntity m_Button;
	protected IEntity m_Tip;
	protected TNodeId m_Key = -1;
	protected TNodeId m_SecondKey = -1;
	protected vector m_vSpare;
	protected vector m_vSpareExit;
	protected vector m_vCable;
	protected vector m_vModelPin;
	protected vector m_vModelAxis;
	protected vector m_vOut;
	protected vector m_vUpper;
	protected vector m_vEntry;
	protected vector m_vLower;
	protected vector m_vExit;
	protected bool m_bShown;
	protected IEntity m_Helmet;
	protected bool m_bCovered;
	protected bool m_bCrew;
	protected bool m_bR148;

	//------------------------------------------------------------------------------------------------
	//! Clothing supplies its own front clearance. Clamp unusually bulky modded rigs.
	static float Padding(IEntity body)
	{
		BaseLoadoutManagerComponent loadout = BaseLoadoutManagerComponent.Cast(body.FindComponent(BaseLoadoutManagerComponent));
		if (!loadout)
			return 0;
		return Math.Clamp(loadout.GetClothesOffsetFront() - 0.047, -0.036, 0.044);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Integrated(IEntity helmet)
	{
		int model = GRAY_HeadsetItem.Integrated(helmet);
		if (model == 1)
		{
			m_vCable = "0.10665 -0.03236 -0.00235";
			m_vOut = "-0.166 -0.973 -0.16";
			return true;
		}
		if (model == 2)
		{
			m_vCable = "0.093 -0.00042 0.01501";
			m_vOut = "0.31 -0.941 0.13";
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	bool FitHead(IEntity body, LoadoutSlotInfo slot, bool force = false)
	{
		IEntity helmet;
		if (slot)
			helmet = slot.GetAttachedEntity();
		bool covered = helmet != null;
		SCR_CharacterInventoryStorageComponent suit = SCR_CharacterInventoryStorageComponent.Cast(body.FindComponent(SCR_CharacterInventoryStorageComponent));
		IEntity personal;
		if (suit)
			personal = suit.GetClothFromArea(GRAY_HeadsetArea);
		if (!force && ((personal && personal == m_Cups) || (!personal && (m_bBorrowed || !m_Cups))) && helmet == m_Helmet && covered == m_bCovered)
			return false;
		m_Helmet = helmet;
		m_bCovered = covered;
		if (m_bBorrowed && m_Cups)
			delete m_Cups;
		m_Cups = null;
		m_bBorrowed = false;
		m_vModelAxis = vector.Zero;
		m_bShown = true;
		if (Integrated(helmet))
			return true;
		vector local[4], pin[4];
		TNodeId head = body.GetAnimation().GetBoneIndex("Head");
		ResourceName model = FIELD;
		if (m_bCrew)
			model = CREW;
		else if (m_bR148)
			model = R148_EAR;
		m_Cups = personal;
		if (!personal && head != -1)
		{
			// A fitted crew station uses the replicated loadout, even if
			// its item arrives a frame later than the audio connection.
			GRAY_AudioStorage ports = GRAY_AudioStorage.Find(CompartmentAccessComponent.GetVehicleIn(body));
			if (ports && !ports.Shared() && ports.Port(GRAY_AudioChoice.Seat(body), 0) >= 0)
				return true;
			m_Cups = GRAY_LeadOutlet.Part(body, model, head);
			m_bBorrowed = true;
		}
		Math3D.AnglesToMatrix("180 0 0", local);
		local[3] = "0 0.048 -0.006";
		m_vCable = "0.100 -0.006 0.012";
		m_vOut = vector.Zero;
		if (m_Cups)
		{
			if (m_bBorrowed)
			{
				m_Cups.SetLocalTransform(local);
				Band(m_Cups, covered);
			}
			if (GRAY_LeadOutlet.Bone(m_Cups, "i_cable", pin))
			{
				m_vModelAxis = pin[2];
				m_vModelPin = pin[3];
				m_vCable = local[3] + m_vModelPin.Multiply3(local);
				m_vOut = pin[2].Multiply3(local);
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the headband and its two loops are weighted to this joint.
	static void Band(IEntity cups, bool covered)
	{
		Animation anim = cups.GetAnimation();
		if (!anim)
			return;
		TNodeId band = anim.GetBoneIndex("i_band");
		if (band == -1)
			return;
		vector delta[4];
		Math3D.MatrixIdentity4(delta);
		if (covered)
		{
			for (int i = 0; i < 3; i++)
				delta[i] = delta[i] * 0.01;
		}
		anim.SetBoneMatrix(cups, band, delta);
	}

	//------------------------------------------------------------------------------------------------
	void Bind(IEntity body, IEntity mount, int fit, LoadoutSlotInfo slot, ResourceName prefab, bool twin = false)
	{
		m_bCrew = (fit & GRAY_AudioLead.STYLE) == GRAY_EHeadset.CREW;
		m_bR148 = !twin && !m_bCrew && !prefab.IsEmpty() && GRAY_RadioHardware.Match(prefab) == GRAY_RadioHardware.R148;
		FitHead(body, slot, true);
		vector local[4], pin[4];
		float padding = Padding(body);
		// The listen-only splice is tucked inside the webbing. Neither visible
		// tail ends in mid-air when the camera hides the ear section.
		m_vUpper = Vector(-0.124, 0.216, 0.064 + padding * 0.48);
		m_vEntry = vector.Zero;
		m_vLower = m_vUpper;
		m_vExit = vector.Zero;
		m_vSpare = m_vUpper;
		m_vSpareExit = vector.Zero;
		if (fit & GRAY_AudioLead.LISTEN_ONLY)
			return;
		ResourceName key = BUTTON;
		if (twin)
			key = DUAL;
		else if (m_bR148)
			key = R148_SWITCH;
		m_Button = GRAY_LeadOutlet.Part(mount, key);
		if (!m_Button)
			return;
		Math3D.AnglesToMatrix("-11 11 8", local);
		local[3] = Bracket(padding);
		m_Button.SetLocalTransform(local);
		if (m_Button.GetAnimation())
			m_Key = m_Button.GetAnimation().GetBoneIndex("i_key");
		if (GRAY_LeadOutlet.Bone(m_Button, "i_radio", pin))
		{
			m_vLower = local[3] + pin[3].Multiply3(local);
			m_vExit = pin[2].Multiply3(local);
		}
		if (twin)
		{
			m_vSpare = m_vLower;
			m_vSpareExit = m_vExit;
			if (m_Button.GetAnimation())
				m_SecondKey = m_Button.GetAnimation().GetBoneIndex("i_key_b");
			if (GRAY_LeadOutlet.Bone(m_Button, "i_radio_b", pin))
			{
				m_vSpare = local[3] + pin[3].Multiply3(local);
				m_vSpareExit = pin[2].Multiply3(local);
			}
		}
		if (!GRAY_LeadOutlet.Bone(m_Button, "i_headset", pin))
			return;
		m_vUpper = local[3] + pin[3].Multiply3(local);
		m_vEntry = pin[2].Multiply3(local);
		// Both leads on the R-148 terminate in captive glands at the same end.
		if (m_bR148)
			return;
		m_Tip = GRAY_LeadOutlet.Part(m_Button, TIP);
		if (!m_Tip)
			return;
		vector plug[4];
		Math3D.MatrixIdentity4(plug);
		plug[3] = pin[3];
		m_Tip.SetLocalTransform(plug);
		if (GRAY_LeadOutlet.Bone(m_Tip, "i_cable", pin))
		{
			m_vUpper += pin[3].Multiply3(local);
			m_vEntry = pin[2].Multiply3(local);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Integrated magazine flaps sit higher than individual belt pouches.
	protected vector Bracket(float padding)
	{
		float rise = GRAY_LeadWebbing.Rise(padding);
		return Vector(-0.007, 0.216 + rise, 0.177 + padding * 0.4);
	}

	//------------------------------------------------------------------------------------------------
	void Shift(float from, float to)
	{
		vector shift = Vector(0, 0, to - from);
		if (m_Button)
		{
			vector pose[4];
			m_Button.GetLocalTransform(pose);
			shift = Bracket(to) - Bracket(from);
			pose[3] = pose[3] + shift;
			m_Button.SetLocalTransform(pose);
		}
		m_vUpper += shift;
		m_vLower += shift;
		m_vSpare += shift;
	}

	//------------------------------------------------------------------------------------------------
	bool Upper(IEntity body, IEntity mount, out vector ear, out vector outwards, out vector join, out vector entry)
	{
		join = m_vUpper;
		entry = m_vEntry;
		vector pose[4];
		if (m_Cups && m_vModelAxis != vector.Zero)
		{
			// Use the actual rendered child, including the final helmet pose.
			vector world[4], base[4];
			m_Cups.GetWorldTransform(world);
			mount.GetWorldTransform(base);
			Math3D.MatrixInvMultiply4(base, world, pose);
			ear = pose[3] + m_vModelPin.Multiply3(pose);
			outwards = m_vModelAxis.Multiply3(pose);
			return true;
		}
		if (!GRAY_LeadOutlet.SocketOn(body, "Head", mount, pose))
			return false;
		ear = pose[3] + m_vCable.Multiply3(pose);
		outwards = m_vOut.Multiply3(pose);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Lower(out vector point, out vector exit, bool second = false)
	{
		if (second)
		{
			point = m_vSpare;
			exit = m_vSpareExit;
			return;
		}
		point = m_vLower;
		exit = m_vExit;
	}

	//------------------------------------------------------------------------------------------------
	void Show(bool visible)
	{
		if (visible == m_bShown)
			return;
		m_bShown = visible;
		if (!m_Cups || !m_bBorrowed)
			return;
		if (visible)
			m_Cups.SetFlags(EntityFlags.VISIBLE);
		else
			m_Cups.ClearFlags(EntityFlags.VISIBLE);
	}

	//------------------------------------------------------------------------------------------------
	void Press(bool down, bool second = false)
	{
		TNodeId button = m_Key;
		if (second)
			button = m_SecondKey;
		if (button == -1 || !m_Button || !m_Button.GetAnimation())
			return;
		vector delta[4];
		Math3D.MatrixIdentity4(delta);
		if (down)
			delta[3] = "0 0.002 0";
		m_Button.GetAnimation().SetBoneMatrix(m_Button, button, delta);
	}

	//------------------------------------------------------------------------------------------------
	void Release()
	{
		if (m_Tip)
			delete m_Tip;
		if (m_Button)
			delete m_Button;
		if (m_bBorrowed && m_Cups)
			delete m_Cups;
		m_Cups = null;
		m_bBorrowed = false;
	}
}

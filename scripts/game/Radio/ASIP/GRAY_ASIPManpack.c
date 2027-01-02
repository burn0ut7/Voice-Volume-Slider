[EntityEditorProps(category: "Voice Slider/Radio", description: "Interactive manpack receiver-transmitter")]
class GRAY_RT1523ComponentClass : GRAY_HandheldRadioComponentClass
{
}

class GRAY_RT1523Component : GRAY_HandheldRadioComponent
{
	protected GRAY_ASIPConsole m_Console;
	protected ref GRAY_ASIPFace m_Face;
	protected InventoryStorageSlot m_AntennaSeat;
	protected GRAY_PackLCD m_LCD;

	// A native equipment slot is the outside of the carrier. Ordinary cargo
	// remains IN_STORAGE and follows the stock visibility and occlusion rules.
	override bool IsVisibleEquipped()
	{
		return true;
	}

	// The receiver sits on its end in a carrier. The same native slot is
	// reparented to LeftHandProp when drawn. Suppress the carrier offset
	// during the hold, independent of which storage the RT came from.
	override void ModeSwitch(EGadgetMode mode, IEntity charOwner)
	{
		super.ModeSwitch(mode, charOwner);
		if (mode != EGadgetMode.IN_HAND || !m_Grip)
			return;

		vector hand[4];
		Math3D.AnglesToMatrix(m_vGripAngles, hand);
		hand[3] = m_vGripOffset;
		m_Grip.OverrideTransformLS(hand);
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
		m_Console = GRAY_ASIPConsole.Find(owner);
		if (!System.IsConsoleApp())
			GetGame().GetCallqueue().Call(WatchSocket);
	}

	protected void WatchSocket()
	{
		SCR_EquipmentStorageComponent storage = SCR_EquipmentStorageComponent.Cast(GetOwner().FindComponent(SCR_EquipmentStorageComponent));
		if (!storage || !storage.GetSlotsCount())
			return;
		m_AntennaSeat = storage.GetSlot(0);
		m_AntennaSeat.GetAttachedEntityInvoker().Insert(PartChanged);
		m_AntennaSeat.GetDetachedEntityInvoker().Insert(PartRemoved);
		SyncWhip();
	}

	protected void PartChanged(IEntity item)
	{
		GetGame().GetCallqueue().Call(SyncWhip);
	}

	protected void PartRemoved(IEntity item)
	{
		Flex(item, false);
	}

	static void Flex(IEntity item, bool bent)
	{
		if (!item || item.IsDeleted() || !item.GetAnimation())
			return;
		Animation anim = item.GetAnimation();
		vector delta[4];
		Math3D.MatrixIdentity4(delta);
		// Pitch away from the wearer's head. The whip's +Z axis is the radiator,
		// and -Y on the connector points out of the back of the carrier.
		if (bent)
			Math3D.AnglesToMatrix("0 -9 0", delta);
		for (int i = 1; i <= 10; i++)
		{
			TNodeId bone = anim.GetBoneIndex("i_flex_" + i.ToString(2));
			// TNodeId is signed. Several of the valid flex bones are negative.
			if (bone != -1)
				anim.SetBoneMatrix(item, bone, delta);
		}
	}

	void SyncWhip()
	{
		if (m_Socket && m_Console && m_AntennaSeat)
			Flex(m_Socket.Part(), m_Console.Bent());
	}

	protected ChimeraCharacter Wearer()
	{
		if (m_CharacterOwner)
			return m_CharacterOwner;
		IEntity item = GetOwner();
		while (item)
		{
			ChimeraCharacter body = ChimeraCharacter.Cast(item);
			if (body)
				return body;
			InventoryItemComponent part = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			if (!part || !part.GetParentSlot())
				return null;
			BaseInventoryStorageComponent bag = part.GetParentSlot().GetStorage();
			if (!bag || bag.GetOwner() == item)
				return null;
			item = bag.GetOwner();
		}
		return null;
	}

	override bool GRAY_IsFlat(BaseTransceiver dial = null)
	{
		if (!m_Console || m_Console.Mounted() || !m_Socket)
			return false;
		bool highBand = m_Console.Kind() == GRAY_EPackType.RT1796 && dial && dial.GetFrequency() >= 90000;
		if ((highBand && !m_Socket.Part(1)) || (!highBand && !m_Socket.Part()))
			return false;
		ChimeraCharacter body = Wearer();
		bool prone = body && body.GetCharacterController() && body.GetCharacterController().GetStance() == ECharacterStance.PRONE;
		return prone != (!highBand && m_Console.Bent());
	}

	override int GRAY_Fit(BaseTransceiver dial, out int model)
	{
		int actual = super.GRAY_Fit(dial, model);
		return GRAY_RadioKit.Lay(actual, GRAY_IsFlat(dial));
	}

	void UpdateSpeaker()
	{
		if (GRAY_ActiveSpeaker)
			GRAY_ActiveSpeaker.ReadHardware();
	}

	override bool GRAY_Cycle(BaseTransceiver dial, bool changePower)
	{
		if (!m_Console || dial != m_Console.Dial() || !m_Console.Machine() || m_Console.Mounted())
			return false;
		if (changePower)
			return m_Console.Machine().Operate(GRAY_EASIPKey.POWER, 1);
		return false;
	}

	override string PanelSnapshot()
	{
		return "ASIP";
	}

	override bool ValidPanel(string data)
	{
		return data == "ASIP";
	}

	override bool PanelKeyValid(int key)
	{
		if (m_Console && m_Console.Kind() != GRAY_EPackType.ASIP)
			return key == -1 || m_Console.Accepts(key);
		return key >= -1 && key <= GRAY_EASIPKey.SOCKET;
	}

	override int PanelSelector()
	{
		if (m_Console)
			return m_Console.Function();
		return 0;
	}

	override protected GRAY_RadioSurface CreateDisplay()
	{
		if (m_Console)
			m_Console.ReleaseGlass();
		return GRAY_PackLCD.ForRadio(m_Console);
	}

	bool HasHandDisplay()
	{
		return m_Display != null;
	}

	override protected void StartDisplay()
	{
		m_LCD = GRAY_PackLCD.Cast(m_Display);
		UpdateDisplay(0, false);
	}

	override protected void StopDisplay()
	{
		if (m_Console)
			m_Console.EndHold();
		m_LCD = null;
		m_Face = null;
	}

	override protected void UpdateDisplay(float dt, bool inspecting)
	{
		if (m_LCD)
			m_LCD.Paint(m_Console);
	}

	override protected void BuildPanel(GRAY_RadioPanel panel)
	{
		m_Face = GRAY_PackFace.Panel(m_Console);
		m_Face.Build(panel, false);
		// Tip the top plate toward the operator without pointing a straight
		// whip into their face. Keep the housing fixed in the support hand.
		panel.SetGripViews("0 52 0", -40, 40, 0, 0);
	}

	override protected void UpdateMechanism(float dt)
	{
		if (!m_Face)
			return;
		m_Face.Update(m_Console, m_Console.Whip());
		GRAY_PackFace pack = GRAY_PackFace.Cast(m_Face);
		if (pack)
			pack.HighFitting(m_Console.Whip(1));
	}

	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing || !m_Console || m_Console.Mounted())
			return;
		if (id == GRAY_EASIPKey.SOCKET)
		{
			if (phase == GRAY_EPanelEvent.TURN && delta < 0)
				OperateSocket(false);
			else if (phase == GRAY_EPanelEvent.PRESS && !m_Console.Turning())
			{
				if (m_Console.Whip())
					m_Console.Request(GRAY_EASIPKey.BEND);
				else
					OperateSocket(true);
			}
			return;
		}
		if (m_Console.Kind() != GRAY_EPackType.ASIP)
			GRAY_PackFace.Input(m_Console, id, phase, delta);
		else
			GRAY_ASIPFace.Event(m_Console, id, phase, delta);
	}

	override void OnDelete(IEntity owner)
	{
		if (GetGame())
		{
			GetGame().GetCallqueue().Remove(WatchSocket);
			GetGame().GetCallqueue().Remove(SyncWhip);
		}
		if (m_AntennaSeat)
		{
			m_AntennaSeat.GetAttachedEntityInvoker().Remove(PartChanged);
			m_AntennaSeat.GetDetachedEntityInvoker().Remove(PartRemoved);
		}
		super.OnDelete(owner);
	}
}

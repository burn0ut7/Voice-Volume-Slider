[EntityEditorProps(category: "Voice Slider/Radio", description: "Manpack antenna sockets")]
class GRAY_ASIPSocketComponentClass : GRAY_RadioSocketComponentClass
{
}

class GRAY_ASIPSocketComponent : GRAY_RadioSocketComponent
{
	// Recheck at both ends of the turn. The server never trusts a preview
	// that was opened before a pickup, death, seat change or transfer.
	protected InventoryStorageSlot m_HighSeat;
	protected GRAY_ASIPConsole m_Receiver;

	override protected bool PositioningPort(int slot)
	{
		return false;
	}

	override protected void BindSeat()
	{
		m_Receiver = GRAY_ASIPConsole.Find(GetOwner());
		if (m_Receiver && m_Receiver.Kind() == GRAY_EPackType.RT1796 && m_Storage && m_Storage.GetSlotsCount() > 1)
		{
			m_HighSeat = m_Storage.GetSlot(1);
			m_HighSeat.GetAttachedEntityInvoker().Insert(SocketChanged);
			m_HighSeat.GetDetachedEntityInvoker().Insert(SocketChanged);
		}
		super.BindSeat();
	}

	override int Aerial()
	{
		if (!m_HighSeat || !m_Receiver || !m_Receiver.Dial() || m_Receiver.Dial().GetFrequency() < 90000)
			return super.Aerial();
		GRAY_WhipComponent high = GRAY_WhipComponent.Find(Part(1));
		if (high && !high.Positioning)
		{
			// The 13-inch flex is a high-band antenna. Compare its electrical
			// length at the tuned frequency with Slider's reference whip.
			float mhz = m_Receiver.Dial().GetFrequency() * 0.001;
			float cm = high.LengthCM * mhz / GRAY_Antenna.REFERENCE_MHZ;
			int equivalent = GRAY_Antenna.Custom(GRAY_EAntenna.WHIP_CM, Math.Clamp(cm, 1, 1000));
			float loss = GRAY_Antenna.Loss(equivalent, GRAY_Antenna.REFERENCE_MHZ);
			return GRAY_Antenna.Custom(GRAY_EAntenna.INSTALLED_DBI, -loss);
		}
		return GRAY_Antenna.Custom(GRAY_EAntenna.INSTALLED_DBI, -40);
	}

	override void OnDelete(IEntity owner)
	{
		if (m_HighSeat)
		{
			m_HighSeat.GetAttachedEntityInvoker().Remove(SocketChanged);
			m_HighSeat.GetDetachedEntityInvoker().Remove(SocketChanged);
		}
		super.OnDelete(owner);
	}

	override protected InventoryStorageManagerComponent SocketOperator(GRAY_HandheldRadioComponent radio, SCR_PlayerController pc)
	{
		GRAY_ASIPConsole console = GRAY_ASIPConsole.Find(GetOwner());
		if (!console || console.Mounted() || !console.Authorized(pc))
			return null;
		return InventoryStorageManagerComponent.Cast(pc.GetControlledEntity().FindComponent(InventoryStorageManagerComponent));
	}

	// Inserting the antenna and moving the radio can finish in either order.
	// Resolve the actual item slot again once the socket is stable.
	override protected void Finish()
	{
		super.Finish();
		GRAY_ASIPConsole console = GRAY_ASIPConsole.Find(GetOwner());
		if (console)
			console.QueueStorageCheck();
	}

	// Same threaded stud as the handhelds, but on the front (+Z) face.
	override protected void TurnPose(float twist, float lift, out vector turn[4])
	{
		Math3D.AnglesToMatrix(Vector(0, 0, -900 * twist), turn);
		turn[3] = Vector(0, 0, 0.009 * twist + 0.048 * lift * lift);
	}
}

[EntityEditorProps(category: "Voice Slider/Radio", description: "RT-1523F antenna stud")]
class GRAY_ASIPSocketComponentClass : GRAY_RadioSocketComponentClass
{
}

class GRAY_ASIPSocketComponent : GRAY_RadioSocketComponent
{
	// Recheck at both ends of the turn. The server never trusts a preview
	// that was opened before a pickup, death, seat change or transfer.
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

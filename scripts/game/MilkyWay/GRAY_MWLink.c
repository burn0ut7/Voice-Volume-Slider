//! An inventory cable is a server-side choice of data path. The device
//! remains a normal Slider radio with its own VON controls and ownership.
enum GRAY_EMWWire
{
	QUERY, ATTACH, DETACH, PROGRAM
}

class GRAY_MWLink
{
	SCR_PlayerController Holder;
	IEntity Body;
	GRAY_MPU5Component Transmitter;

	void GRAY_MWLink(SCR_PlayerController owner, GRAY_MPU5Component radio)
	{
		Holder = owner;
		Body = owner.GetControlledEntity();
		Transmitter = radio;
	}

	//------------------------------------------------------------------------------------------------
	int Network(InventoryStorageManagerComponent inventory)
	{
		if (Transmitter && Transmitter.Equipped(inventory) && Transmitter.Powered())
			return Transmitter.Network();
		return -1;
	}
}

//! Only the owning controller receives a result. A late request cannot
//! operate another person's radio or overwrite a newer physical dial setting.
modded class SCR_PlayerController
{
	protected int m_iMWRadioLimit;
	protected int m_iMWRadioWrites;

	//------------------------------------------------------------------------------------------------
	bool GRAY_WireRequest(IEntity phone, RplId radio, int operation, int request, int version, array<int> values, array<string> labels)
	{
		if (this != GetGame().GetPlayerController() || !phone)
			return false;
		RplId id = GRAY_SpeakerReceiver.DeviceId(phone);
		if (id == RplId.Invalid())
			return false;
		if (Replication.IsServer())
			RpcAsk_GRAYWire(id, radio, operation, request, version, values, labels);
		else
			Rpc(RpcAsk_GRAYWire, id, radio, operation, request, version, values, labels);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected string Operate(GRAY_MilkyWayComponent phone, RplId id, int operation, int version, array<int> values, array<string> labels)
	{
		InventoryStorageManagerComponent inventory = phone.HeldBy(this);
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!inventory || !mode)
			return "Hold the phone";
		GRAY_MWLink cable = phone.Cable(this);
		if (operation == GRAY_EMWWire.QUERY)
			return "";
		GRAY_MPU5Component radio;
		if (operation != GRAY_EMWWire.DETACH)
		{
			radio = GRAY_MPU5Component.Resolve(id);
			if (!radio || !radio.Equipped(inventory))
				return "MPU5 not carried";
		}
		if (operation == GRAY_EMWWire.PROGRAM)
		{
			if (!cable || cable.Transmitter != radio)
				return "Check EUD cable";
			if (!radio.Powered())
				return "Radio off";
			if (version != radio.ProgramVersion())
				return "Radio changed. Reload";
			int oldNet = radio.Network();
			if (!radio.Program(this, phone, version, values, labels))
				return "Program rejected";
			if (oldNet != radio.Network())
				mode.GRAY_TakService().Detach(this, phone);
			return "";
		}
		if (operation == GRAY_EMWWire.ATTACH && cable && cable.Transmitter == radio)
			return "";
		mode.GRAY_TakService().Detach(this, phone);
		phone.SetCable(this, radio);
		return "";
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYWire(RplId id, RplId radio, int operation, int request, int version, array<int> values, array<string> labels)
	{
		if (!Replication.IsServer() || !values || values.Count() > 6 || !labels || labels.Count() > GRAY_MPU5Plan.CHANNELS + 1 || operation < GRAY_EMWWire.QUERY || operation > GRAY_EMWWire.PROGRAM)
			return;
		int now = GRAY_MWTak.Now();
		if (now >= m_iMWRadioLimit)
		{
			m_iMWRadioLimit = now + 1000;
			m_iMWRadioWrites = 0;
		}
		if (++m_iMWRadioWrites > 6)
			return;
		GRAY_MilkyWayComponent phone = GRAY_MWTak.Resolve(id);
		if (!phone)
			return;
		string error = Operate(phone, radio, operation, version, values, labels);
		GRAY_MWLink cable = phone.Cable(this);
		RplId active = RplId.Invalid();
		int current = -1;
		int network;
		if (cable)
		{
			network = -1;
			if (cable.Transmitter && cable.Transmitter.Equipped(phone.HeldBy(this)))
			{
				active = GRAY_SpeakerReceiver.DeviceId(cable.Transmitter.GetOwner());
				current = cable.Transmitter.ProgramVersion();
				network = cable.Transmitter.Network();
			}
		}
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYWire(id, active, request, current, network, error);
		else
			Rpc(RpcDo_GRAYWire, id, active, request, current, network, error);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYWire(RplId id, RplId radio, int request, int version, int network, string error)
	{
		if (this != GetGame().GetPlayerController())
			return;
		GRAY_MilkyWayComponent phone = GRAY_MWTak.Resolve(id);
		if (!phone)
			return;
		GRAY_MWComms client = phone.TakClient(GetControlledEntity());
		if (client)
			client.Wave.Acknowledge(radio, request, version, network, error);
	}
}

//! Server photos live once even when sent to a whole group. Only the small
//! preview is retained after eviction. No file or network URL travels by RPC.
class GRAY_PhoneAttachment
{
	SCR_PlayerController Author;
	GRAY_PhoneFrame Frame;
	float Deadline;
}

class GRAY_PhoneStorage
{
	protected ref array<ref GRAY_PhoneFrame> m_Recent = {};
	protected int m_iCapacity;

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneFrame Reserve(int level)
	{
		GRAY_PhoneFrame frame = new GRAY_PhoneFrame();
		if (!frame.Setup(level))
			return null;
		// Bound both the packet storage and metadata, including incomplete sends.
		while (m_Recent.Count() >= 160 || m_iCapacity + frame.Count > 65536)
		{
			m_iCapacity -= m_Recent[0].Count;
			m_Recent.RemoveOrdered(0);
		}
		m_Recent.Insert(frame);
		m_iCapacity += frame.Count;
		return frame;
	}
}

class GRAY_PhoneTransfer
{
	GRAY_V60Component Phone;
	RplId Device;
	int Photo;
	int Next;
	float EndTime;
	ref GRAY_PhoneFrame Frame;
	ref GRAY_PhoneCodec Encoder;
	GRAY_PhoneAttachment Asset;

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneTransfer(GRAY_V60Component device, int id)
	{
		Phone = device;
		Device = GRAY_SpeakerReceiver.DeviceId(device.GetOwner());
		Photo = id;
		EndTime = GetGame().GetWorld().GetWorldTime() + 180000;
	}
}

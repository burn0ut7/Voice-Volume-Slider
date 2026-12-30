//! The existing PTT watchdog renews authority. Only MPU5 uses an ordered
//! request so a delayed first key cannot arrive after the key-up.
modded class SCR_PlayerController
{
	protected GRAY_MeshCall m_GRAYFloor;
	protected int m_iGRAYMeshSerial;
	protected BaseTransceiver m_GRAYMeshKey;
	protected int m_iGRAYMeshChannel;

	//------------------------------------------------------------------------------------------------
	void GRAY_KeyMesh(BaseTransceiver dial, RplId device, int index)
	{
		int freq = dial.GetFrequency();
		if (m_GRAYMeshKey != dial || m_iGRAYMeshChannel != freq)
		{
			m_iGRAYMeshSerial++;
			m_GRAYMeshKey = dial;
			m_iGRAYMeshChannel = freq;
		}
		if (Replication.IsServer())
			RpcAsk_GRAYMesh(device, index, freq, m_iGRAYMeshSerial);
		else
			Rpc(RpcAsk_GRAYMesh, device, index, freq, m_iGRAYMeshSerial);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYMesh(RplId device, int index, int freq, int serial)
	{
		SCR_PlayerController owner = this;
		if (serial > 0 && GRAY_MPU5Plan.Address(freq))
			owner.GRAY_HardwareRequest(device, index, freq, serial);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_HoldMesh(GRAY_MeshCall call)
	{
		m_GRAYFloor = call;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_HoldsMesh(GRAY_MeshCall call, float now)
	{
		SCR_PlayerController owner = this;
		if (m_GRAYFloor != call || !owner.GRAY_CurrentMesh(call, now))
			return false;
		ChimeraCharacter body = ChimeraCharacter.Cast(call.Body);
		if (!body || !body.GetCharacterController())
			return false;
		return body.GetCharacterController().GetLifeState() == ECharacterLifeState.ALIVE && !body.GetCharacterController().IsUnconscious();
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_LeaveMesh()
	{
		if (!m_GRAYFloor)
			return;
		GRAY_MeshNetwork mesh = GRAY_MeshNetwork.Get();
		if (mesh)
			mesh.Drop(m_GRAYFloor);
		m_GRAYFloor = null;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_LoseMesh(GRAY_MeshCall call, bool busy)
	{
		if (m_GRAYFloor != call)
			return;
		int serial = call.Serial;
		if (busy)
			GRAY_ReplyMesh(serial, false);
		GRAY_RivalReport.End(this);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_ReplyMesh(int serial, bool open)
	{
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYMeshResult(serial, open);
		else
			Rpc(RpcDo_GRAYMeshResult, serial, open);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYMeshResult(int serial, bool open)
	{
		if (this != GetGame().GetPlayerController() || serial != m_iGRAYMeshSerial || !m_GRAYMeshKey || m_GRAYMeshKey.GetFrequency() != m_iGRAYMeshChannel)
			return;
		SCR_VONController controller = SCR_VONController.Cast(FindComponent(SCR_VONController));
		GRAY_MPU5Component radio = GRAY_MeshReceiver.Device(m_GRAYMeshKey);
		if (!radio || !controller || controller.GRAY_KeyedSet() != m_GRAYMeshKey)
			return;
		int group = GRAY_MPU5Plan.Channel(m_iGRAYMeshChannel);
		controller.GRAY_MeshFeedback(m_GRAYMeshKey, open);
		if (open)
			return;
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if (display)
			display.ShowLevel(radio.ChannelName(group), 0, 0, "BUSY");
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_AdmitMesh(GRAY_MPU5Component radio, BaseTransceiver dial, int serial, float now)
	{
		if (m_GRAYFloor && m_GRAYFloor.Dial == dial && m_GRAYFloor.Serial == serial && m_GRAYFloor.Valid(now))
			return;
		GRAY_LeaveMesh();
		GRAY_MeshWindow stats = GRAY_MeshWindow.Begin();
		GRAY_MeshNetwork network = GRAY_MeshNetwork.Get();
		bool open = network && network.Key(this, radio, dial, serial, now);
		GRAY_ReplyMesh(serial, open);
		if (!open)
			GRAY_RivalReport.End(this);
		if (stats)
		{
			stats.Keys++;
			if (!open)
				stats.Denied++;
			stats.End();
		}
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MeshCall GRAY_TransmitRoute(BaseTransceiver dial, float now)
	{
		if (m_GRAYFloor && m_GRAYFloor.Dial == dial && m_GRAYFloor.Valid(now))
			return m_GRAYFloor;
		return null;
	}
}

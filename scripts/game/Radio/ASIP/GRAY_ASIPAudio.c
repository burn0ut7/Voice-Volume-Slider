//! WHSP increases handset sensitivity while the operator talks quietly.
//! Represent that contrast using the existing direct whisper profile. The
//! radio signal stays at normal level. Never change the saved voice setting.
modded class SCR_VoNComponent
{
	[RplProp()]
	protected bool m_bASIPWhisper;
	protected float m_fWhisperUntil;

	void GRAY_ASIPWhisper(float until)
	{
		if (!Replication.IsServer())
			return;
		m_fWhisperUntil = until;
		bool quiet = until > 0;
		if (m_bASIPWhisper == quiet)
			return;
		m_bASIPWhisper = quiet;
		Replication.BumpMe();
		if (quiet)
			CheckASIPWhisper();
		else
			GetGame().GetCallqueue().Remove(CheckASIPWhisper);
	}

	protected void CheckASIPWhisper()
	{
		float left = m_fWhisperUntil - GRAY_ASIPMachine.Now();
		if (left > 0)
			GetGame().GetCallqueue().CallLater(CheckASIPWhisper, Math.Max(1, Math.Ceil(left)));
		else
			GRAY_ASIPWhisper(0);
	}

	bool GRAY_ASIPQuiet()
	{
		return m_bASIPWhisper;
	}
}

modded class SCR_PlayerController
{
	// Only the operator who actually entered a volume digit should receive
	// this change. Client input may outrun the authoritative display page.
	// 5 = the existing 100% point. WHSP is not a volume of zero.
	protected void ASIPLevel(RplId id, int digit)
	{
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYASIPLevel(id, digit);
		else
			Rpc(RpcDo_GRAYASIPLevel, id, digit);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYASIPLevel(RplId id, int digit)
	{
		if (this != GetGame().GetPlayerController() || digit < 0 || digit > 10)
			return;
		RplComponent node = RplComponent.Cast(Replication.FindItem(id));
		IEntity body = GetControlledEntity();
		if (!node || !body)
			return;
		GRAY_ASIPConsole rt = GRAY_ASIPConsole.Find(node.GetEntity());
		if (!rt || !rt.Dial() || (rt.Kind() == GRAY_EPackType.ASIP && (digit < 1 || digit > 9)))
			return;
		if (rt.Terminal())
		{
			if (!rt.Terminal().Attached(body))
				return;
		}
		else
		{
			InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(body.FindComponent(InventoryStorageManagerComponent));
			if (!inv || !inv.Contains(rt.GetOwner()) || rt.Mounted())
				return;
		}
		Gray_VoiceSlider mixer = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (!mixer)
			return;
		BaseTransceiver dial = rt.Dial();
		int desired = digit * GRAY_TransceiverMix.NORMAL_LEVEL / 5;
		int delta = desired - mixer.RadioLevel(dial);
		if (delta)
			mixer.AdjustFrequency(dial, delta, false, false);
	}
}

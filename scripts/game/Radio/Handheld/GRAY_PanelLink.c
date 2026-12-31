//! Public motion. The console snapshot carries the volume dial position.
class GRAY_PanelMotion
{
	static const int RAISED = 1 << 21;
	static const int RECALL = -1;
	static const int REVERSE = 1 << 26;
	static const int SWING = 1 << 27;
	static const int MAX_VALUE = (1 << 28) - 1;

	//------------------------------------------------------------------------------------------------
	static int Pack(bool raised, vector turn, int key, int selector)
	{
		int yaw = Math.Round(Math.Clamp(turn[0], -180, 180)) + 180;
		int pitch = Math.Round(Math.Clamp(turn[1], -36, 74)) + 36;
		int bits = yaw | (pitch << 9) | ((selector & 15) << 22);
		if (raised)
			bits |= RAISED | ((key + 1) << 16);
		return bits;
	}

	//------------------------------------------------------------------------------------------------
	static bool Valid(int bits)
	{
		return bits >= 0 && bits <= MAX_VALUE && (bits & 511) <= 360 && ((bits >> 9) & 127) <= 110;
	}

	//------------------------------------------------------------------------------------------------
	static int Key(int bits)
	{
		return ((bits >> 16) & 31) - 1;
	}

	//------------------------------------------------------------------------------------------------
	static vector Turn(int bits)
	{
		int yaw = bits & 511;
		int pitch = (bits >> 9) & 127;
		return Vector(yaw - 180, pitch - 36, 0);
	}
}

//! This is a server-side record on one physical item. It survives stow, transfer and drop.
//! The holder gets a private restore. Only nearby players receive the current visible panel.
class GRAY_PanelLink
{
	static const float RANGE = 8;
	protected GRAY_HandheldRadioComponent m_Radio;
	protected string m_sSaved;
	protected string m_sSent;
	protected int m_iSent = -1;
	protected int m_iKey = -1;
	protected int m_iPulse = -1;
	protected bool m_bReverse;
	protected float m_fNext;
	protected float m_fRefresh;
	protected float m_fWindow;
	protected int m_iMessages;
	protected bool m_bReady;
	protected bool m_bDirty;
	protected bool m_bSwing;

	void Swing()
	{
		// A swing does not edit the menu. Preserve the holder's pending recall.
		m_bSwing = true;
		m_fNext = 0;
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_PanelLink(GRAY_HandheldRadioComponent radio)
	{
		m_Radio = radio;
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		// Never erase the server's saved menu when a player puts the radio down.
		m_sSent = string.Empty;
		m_iSent = -1;
		m_iKey = -1;
		m_iPulse = -1;
		m_fNext = 0;
		m_fRefresh = 0;
		m_bReady = false;
		m_bSwing = false;
		m_bDirty = false;
	}

	//------------------------------------------------------------------------------------------------
	void Control(int key, GRAY_EPanelEvent phase, int direction = 0)
	{
		if (phase == GRAY_EPanelEvent.PRESS)
		{
			m_iKey = key;
			m_iPulse = key;
			m_bReverse = direction < 0;
		}
		else if (key == m_iKey && (phase == GRAY_EPanelEvent.RELEASE || phase == GRAY_EPanelEvent.CANCEL))
			m_iKey = -1;
		m_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	// Accept writes this only after the radio validates a nonempty display.
	// Only stateless format checks can reuse it. Ownership, rate, aim, key
	// and nearby-viewer checks still run on every full update.
	bool MatchesSaved(string data)
	{
		return !m_sSaved.IsEmpty() && data == m_sSaved;
	}

	//------------------------------------------------------------------------------------------------
	//! An observer may fetch just the image currently exposed on this panel.
	bool ShowingPhoto(int id)
	{
		return id > 0 && (m_sSaved.StartsWith("3|") || m_sSaved.StartsWith("7|")) && m_sSaved.EndsWith("|P" + id.ToString());
	}

	//------------------------------------------------------------------------------------------------
	void Resume(string data)
	{
		if (m_bReady)
			return;
		if (!m_bDirty && !data.IsEmpty())
			m_Radio.RestorePanel(data, false);
		m_bReady = true;
		m_fNext = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Update(bool raised, vector turn, vector aim)
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (!m_bDirty && now < m_fNext)
			return;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		RplId id = GRAY_SpeakerReceiver.DeviceId(m_Radio.GetOwner());
		if (!pc || id == RplId.Invalid())
			return;

		if (!m_bReady)
		{
			if (now >= m_fNext)
			{
				m_fNext = now + 400;
				pc.GRAY_PublishPanel(id, GRAY_PanelMotion.RECALL, vector.Zero, string.Empty);
			}
			return;
		}

		// Motion uses small quantized angles. Idle sets send one periodic full view so a
		// player walking up to an already open menu doesn't have to wait for a key press.
		m_fNext = now + 85;
		if (!raised)
			m_iKey = -1;
		int key = m_iKey;
		if (m_iPulse >= 0)
			key = m_iPulse;
		m_iPulse = -1;
		int bits = GRAY_PanelMotion.Pack(raised, turn, key, m_Radio.PanelSelector());
		if (raised && key != -1 && m_bReverse)
			bits |= GRAY_PanelMotion.REVERSE;
		if (m_bSwing && !raised)
			bits |= GRAY_PanelMotion.SWING;
		m_bSwing = false;
		string data = m_Radio.PanelSnapshot();
		bool refresh = now >= m_fRefresh || (bits & GRAY_PanelMotion.SWING);
		if (!refresh && bits == m_iSent && data == m_sSent && !m_bDirty)
			return;
		m_bDirty = false;
		m_iSent = bits;
		if (refresh)
			m_fRefresh = now + 750;
		if (!refresh && data == m_sSent)
			data = string.Empty;
		else
			m_sSent = data;
		pc.GRAY_PublishPanel(id, bits, aim, data);
	}

	//------------------------------------------------------------------------------------------------
	static bool Nearby(IEntity viewer, IEntity holder)
	{
		if (!viewer || !holder || viewer == holder || vector.DistanceSq(viewer.GetOrigin(), holder.GetOrigin()) > RANGE * RANGE)
			return false;
		ChimeraCharacter body = ChimeraCharacter.Cast(viewer);
		if (!body || GRAY_SpectatorVoice.Active(body))
			return false;
		CharacterControllerComponent cc = body.GetCharacterController();
		return cc && cc.GetLifeState() == ECharacterLifeState.ALIVE && !cc.IsUnconscious();
	}

	//------------------------------------------------------------------------------------------------
	void Accept(SCR_PlayerController sender, RplId id, int bits, vector aim, string data)
	{
		if (!Replication.IsServer() || !m_Radio.HeldBy(sender) || data.Length() > 240)
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now >= m_fWindow)
		{
			m_fWindow = now + 1000;
			m_iMessages = 0;
		}
		if (++m_iMessages > 44)
			return;
		if (bits == GRAY_PanelMotion.RECALL)
		{
			sender.GRAY_DeliverPanel(id, sender.GetPlayerId(), bits, vector.Zero, m_sSaved);
			return;
		}

		if (!GRAY_PanelMotion.Valid(bits) || !m_Radio.PanelKeyValid(GRAY_PanelMotion.Key(bits)))
			return;
		if (!(Math.AbsFloat(aim[0]) <= 181 && Math.AbsFloat(aim[1]) <= 91 && Math.AbsFloat(aim[2]) <= 181))
			return;
		if (!data.IsEmpty())
		{
			if (!m_Radio.ValidPanel(data))
				return;
			m_sSaved = data;
		}
		if (m_sSaved.IsEmpty())
			return;

		if (bits & GRAY_PanelMotion.SWING)
		{
			SCR_CharacterControllerComponent cc = SCR_CharacterControllerComponent.Cast(sender.GetControlledEntity().FindComponent(SCR_CharacterControllerComponent));
			if ((bits & GRAY_PanelMotion.RAISED) || !cc || !cc.GRAY_RequestImpact(m_Radio, sender))
				return;
		}

		PlayerManager players = GetGame().GetPlayerManager();
		array<int> ids = {};
		players.GetPlayers(ids);
		IEntity holder = sender.GetControlledEntity();
		foreach (int playerId : ids)
		{
			if (playerId == sender.GetPlayerId())
				continue;
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(playerId));
			if (pc && Nearby(pc.GetControlledEntity(), holder))
				pc.GRAY_DeliverPanel(id, sender.GetPlayerId(), bits, aim, data);
		}
	}
}

modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	protected GRAY_HandheldRadioComponent GRAY_PanelItem(RplId id)
	{
		IEntity item = GRAY_SpeakerReceiver.Resolve(id);
		if (!item)
			return null;
		return GRAY_HandheldRadioComponent.Cast(item.FindComponent(GRAY_HandheldRadioComponent));
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_PublishPanel(RplId id, int bits, vector aim, string data)
	{
		if (this != GetGame().GetPlayerController())
			return;
		if (Replication.IsServer())
			RpcAsk_GRAYPanel(id, bits, aim, data);
		else
			Rpc(RpcAsk_GRAYPanel, id, bits, aim, data);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYPanel(RplId id, int bits, vector aim, string data)
	{
		if (!Replication.IsServer())
			return;
		GRAY_HandheldRadioComponent radio = GRAY_PanelItem(id);
		if (radio && radio.PanelLink())
			radio.PanelLink().Accept(this, id, bits, aim, data);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_DeliverPanel(RplId id, int holder, int bits, vector aim, string data)
	{
		if (!Replication.IsServer())
			return;
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYPanel(id, holder, bits, aim, data);
		else
			Rpc(RpcDo_GRAYPanel, id, holder, bits, aim, data);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GRAYPanel(RplId id, int holder, int bits, vector aim, string data)
	{
		if (this != GetGame().GetPlayerController())
			return;
		GRAY_HandheldRadioComponent radio = GRAY_PanelItem(id);
		if (!radio || !radio.PanelLink())
			return;
		if (bits == GRAY_PanelMotion.RECALL)
		{
			if (holder == GetPlayerId() && radio.HeldBy(this))
				radio.PanelLink().Resume(data);
			return;
		}
		IEntity body = GetGame().GetPlayerManager().GetPlayerControlledEntity(holder);
		if (GRAY_PanelLink.Nearby(GetControlledEntity(), body))
			radio.ViewPanel(body, bits, aim, data);
	}
}

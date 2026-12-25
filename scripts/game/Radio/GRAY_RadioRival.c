// Transmitters on the listener's frequency that the listener's radio cannot decode, such as
// another faction. The server sends only how strong each one arrives, never who or where.
// See RADIO-PROPAGATION.md#other-transmitters.
class GRAY_RivalMessage : GRAY_RelayMessage
{
	static const float SILENT = -1000;
	// Below this a rival cannot disturb a call that opens the squelch.
	static const float FAINT = -130;
	// Host switch from VoiceSliderServer.json.
	static bool Enabled = true;
	protected static ref GRAY_FieldLink s_Link;
	BaseTransceiver Source;
	IEntity Body;
	protected int m_iCover = -1;

	//------------------------------------------------------------------------------------------------
	// One native transmission per foreign key, so the engine finds the receiving dials.
	static void Send(BaseTransceiver source, IEntity body, int sender)
	{
		FactionManager manager = GetGame().GetFactionManager();
		if (!Enabled || !manager)
			return;
		array<string> keys = {source.GetRadio().GetEncryptionKey()};
		array<Faction> factions = {};
		manager.GetFactionsList(factions);
		foreach (Faction item : factions)
		{
			SCR_Faction faction = SCR_Faction.Cast(item);
			if (!faction)
				continue;
			string key = faction.GetFactionRadioEncryptionKey();
			if (key.IsEmpty() || keys.Contains(key))
				continue;
			keys.Insert(key);
			GRAY_RivalMessage message = new GRAY_RivalMessage();
			message.Source = source;
			message.Body = body;
			message.Sender = sender;
			message.SetEncryptionKey(key);
			source.BeginTransmission(message);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		IEntity listener = pc.GetControlledEntity();
		if (!Body || !listener || !Source || !Source.GetRadio() || Source.GetFrequency() != freq)
			return;
		SCR_PlayerController sender = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(Sender));
		if (sender)
			sender.GRAY_RivalSent(pc, receiverId, index, freq, Strength(listener, freq));
	}

	//------------------------------------------------------------------------------------------------
	// Received power before the listener's own cover, in dBm.
	protected float Strength(IEntity listener, int freq)
	{
		if (!s_Link)
			s_Link = new GRAY_FieldLink();
		s_Link.KHz = freq;
		s_Link.Limit = 64;
		s_Link.TxModel = GRAY_RadioHardware.Resolve(Source);
		bool rack = GRAY_VehicleEndpoint.From(Source) != null;
		float height = GRAY_FieldLink.Height(Body);
		if (m_iCover < 0)
		{
			GRAY_RadioCover cover = new GRAY_RadioCover();
			cover.Probe(Body, Body.GetOrigin() + Vector(0, height, 0), true);
			m_iCover = cover.State;
			if (rack && m_iCover == GRAY_RadioCover.ROOF)
				m_iCover = GRAY_RadioCover.OUTSIDE;
		}
		if (rack)
			height = 2.6;
		float ear = GRAY_FieldLink.Height(listener);
		s_Link.Evaluate(listener.GetWorld(), Body.GetOrigin(), listener.GetOrigin(), height, ear, GRAY_FieldLink.Orientation(Body, listener, height, ear), GRAY_RadioCover.OUTSIDE, false, m_iCover);
		return s_Link.ReceivedDbm;
	}
}

// One undecodable transmitter as the listener's radio hears it.
class GRAY_Rival
{
	static const int LIFE = 2500;
	int Tag;
	BaseTransceiver Dial;
	int KHz;
	float Dbm;
	float Expires;
}

// One listener that was told about this player's transmission.
class GRAY_RivalListener
{
	SCR_PlayerController Player;
	RplId Radio;
	int Index;
	int KHz;
}

modded class SCR_PlayerController
{
	protected static int s_iGRAYTags;
	protected int m_iGRAYTag;
	protected ref array<ref GRAY_RivalListener> m_aGRAYRivalListeners = {};

	//------------------------------------------------------------------------------------------------
	// Server, on the sender's controller. The tag tells rivals apart without naming the player.
	void GRAY_RivalSent(SCR_PlayerController listener, RplId radio, int index, int freq, float dbm)
	{
		GRAY_RivalListener known;
		foreach (GRAY_RivalListener item : m_aGRAYRivalListeners)
		{
			if (item.Player == listener && item.Radio == radio && item.Index == index)
				known = item;
		}
		if (dbm < GRAY_RivalMessage.FAINT)
		{
			if (!known)
				return;
			dbm = GRAY_RivalMessage.SILENT;
			m_aGRAYRivalListeners.RemoveItem(known);
		}
		else if (!known)
		{
			known = new GRAY_RivalListener();
			known.Player = listener;
			known.Radio = radio;
			known.Index = index;
			m_aGRAYRivalListeners.Insert(known);
		}
		if (known)
			known.KHz = freq;
		if (!m_iGRAYTag)
		{
			s_iGRAYTags++;
			m_iGRAYTag = s_iGRAYTags;
		}
		listener.GRAY_TellRival(m_iGRAYTag, radio, index, freq, dbm);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_TellRival(int tag, RplId radio, int index, int freq, float dbm)
	{
		if (this == GetGame().GetPlayerController())
			RpcDo_GRAYRival(tag, radio, index, freq, dbm);
		else
			Rpc(RpcDo_GRAYRival, tag, radio, index, freq, dbm);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_GRAYRival(int tag, RplId radio, int index, int freq, float dbm)
	{
		BaseTransceiver dial = GRAY_OwnedDial(radio, index, freq);
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (dial && slider)
			slider.GRAY_Rival(tag, dial, freq, dbm);
	}

	//------------------------------------------------------------------------------------------------
	// The owner released the key.
	void GRAY_ReportRelease()
	{
		if (Replication.IsServer())
			RpcAsk_GRAYRelease();
		else
			Rpc(RpcAsk_GRAYRelease);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYRelease()
	{
		foreach (GRAY_RivalListener item : m_aGRAYRivalListeners)
		{
			if (item.Player)
				item.Player.GRAY_TellRival(m_iGRAYTag, item.Radio, item.Index, item.KHz, GRAY_RivalMessage.SILENT);
		}
		m_aGRAYRivalListeners.Clear();
	}
}

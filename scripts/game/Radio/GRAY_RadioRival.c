// A scalar per foreign listener during one transmission. The full terrain arrays
// are scratch space shared by all cache misses on the server.
class GRAY_RivalPath
{
	protected static ref GRAY_FieldLink s_Link;
	protected vector m_vFrom, m_vTo;
	protected float m_fTx, m_fRx, m_fTilt, m_fBend;
	protected int m_iFreq, m_iSet, m_iCover, m_iTerrain, m_iRubble;
	protected bool m_bCurved, m_bRack;
	protected float m_fUntil;
	protected float m_fPower;

	//------------------------------------------------------------------------------------------------
	float Strength(BaseWorld world, vector a, vector b, float tx, float rx, float tilt, int freq, int model, int cover, float now, bool rack = false)
	{
		if (now < m_fUntil && m_iFreq == freq && m_iSet == model && m_iCover == cover && m_bRack == rack
			&& m_fTx == tx && m_fRx == rx && m_fTilt == tilt
			&& vector.DistanceSq(a, m_vFrom) == 0 && vector.DistanceSq(b, m_vTo) == 0
			&& m_iTerrain == GRAY_FieldLink.Model && m_iRubble == GRAY_RadioRubble.Version
			&& m_bCurved == GRAY_RadioPath.Curved && m_fBend == GRAY_RadioPath.Bend)
			return m_fPower;

		if (!s_Link)
			s_Link = new GRAY_FieldLink();

		s_Link.KHz = freq;
		s_Link.Limit = 64;
		s_Link.TxModel = model;
		s_Link.TxRack = rack;
		// A different listener may have used this scratch path a metre away.
		s_Link.Evaluate(world, a, b, tx, rx, tilt, GRAY_RadioCover.OUTSIDE, false, cover, true);
		m_fUntil = 0;
		if (!s_Link.Ready || s_Link.Path.PendingCover())
			return s_Link.ReceivedDbm;

		m_vFrom = a;
		m_vTo = b;
		m_fTx = tx;
		m_fRx = rx;
		m_fTilt = tilt;
		m_iFreq = freq;
		m_iSet = model;
		m_bRack = rack;
		m_iCover = cover;
		m_iTerrain = GRAY_FieldLink.Model;
		m_iRubble = GRAY_RadioRubble.Version;
		m_bCurved = GRAY_RadioPath.Curved;
		m_fBend = GRAY_RadioPath.Bend;
		m_fUntil = now + 5000;
		m_fPower = s_Link.ReceivedDbm;
		return m_fPower;
	}
}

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
	BaseTransceiver Source;
	IEntity Body;
	protected int m_iCover = -1;
	protected int m_iSet;
	protected float m_fHeight;
	protected bool m_bRack;
	protected vector m_vAt;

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
		if (!sender)
			return;

		GRAY_RivalPath path = sender.GRAY_RivalPathFor(pc.GetPlayerId());
		sender.GRAY_RivalSent(pc, receiverId, index, freq, Strength(listener, freq, path));
	}

	//------------------------------------------------------------------------------------------------
	// Received power before the listener's own cover, in dBm.
	protected float Strength(IEntity listener, int freq, GRAY_RivalPath path)
	{
		if (m_iCover < 0)
		{
			m_vAt = Body.GetOrigin();
			m_fHeight = GRAY_FieldLink.Height(Body);
			m_iSet = GRAY_RadioHardware.Resolve(Source);
			GRAY_RadioCover cover = new GRAY_RadioCover();
			cover.Probe(Body, m_vAt + Vector(0, m_fHeight, 0), true);
			m_iCover = cover.State;
			m_bRack = GRAY_VehicleEndpoint.From(Source) != null;
			if (m_bRack)
			{
				m_fHeight = 2.6;
				if (m_iCover == GRAY_RadioCover.ROOF)
					m_iCover = GRAY_RadioCover.OUTSIDE;
			}
		}

		float ear = GRAY_FieldLink.Height(listener);
		float tilt = GRAY_FieldLink.Orientation(Body, listener, m_fHeight, ear);
		BaseWorld world = listener.GetWorld();
		return path.Strength(world, m_vAt, listener.GetOrigin(), m_fHeight, ear, tilt, freq, m_iSet, m_iCover, world.GetWorldTime(), m_bRack);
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
	protected ref map<int, ref GRAY_RivalPath> m_mGRAYRivalPaths;
	protected ref GRAY_RivalPath m_GRAYExtraPath;

	//------------------------------------------------------------------------------------------------
	// Keep faint paths too. They cost just as much to measure as audible ones.
	GRAY_RivalPath GRAY_RivalPathFor(int listenerId)
	{
		if (!m_mGRAYRivalPaths)
			m_mGRAYRivalPaths = new map<int, ref GRAY_RivalPath>();

		GRAY_RivalPath path;
		if (m_mGRAYRivalPaths.Find(listenerId, path))
			return path;

		if (m_mGRAYRivalPaths.Count() >= 128)
		{
			if (!m_GRAYExtraPath)
				m_GRAYExtraPath = new GRAY_RivalPath();
			return m_GRAYExtraPath;
		}

		path = new GRAY_RivalPath();
		m_mGRAYRivalPaths.Set(listenerId, path);
		return path;
	}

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
		m_mGRAYRivalPaths = null;
		m_GRAYExtraPath = null;
	}
}

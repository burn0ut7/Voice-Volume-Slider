// A scalar per foreign listener during one transmission. The full terrain arrays
// are scratch space shared by all cache misses on the server.
class GRAY_RivalPath
{
	protected static ref GRAY_FieldLink s_Link;
	GRAY_RivalTask Pending;
	protected vector m_vFrom, m_vTo;
	protected float m_fTx, m_fRx, m_fBend;
	protected int m_iFreq, m_iSet, m_iFit, m_iCover, m_iTerrain, m_iRubble;
	protected bool m_bCurved, m_bRack;
	protected float m_fUntil;
	protected float m_fPower;

	//------------------------------------------------------------------------------------------------
	bool Matches(vector a, vector b, float tx, float rx, int freq, int model, int cover, float now, bool rack = false, int fit = 0)
	{
		return now < m_fUntil && m_iFreq == freq && m_iSet == model && m_iFit == fit && m_iCover == cover && m_bRack == rack
			&& m_fTx == tx && m_fRx == rx
			&& vector.DistanceSq(a, m_vFrom) == 0 && vector.DistanceSq(b, m_vTo) == 0
			&& m_iTerrain == GRAY_FieldLink.Model && m_iRubble == GRAY_RadioRubble.Version
			&& m_bCurved == GRAY_RadioPath.Curved && m_fBend == GRAY_RadioPath.Bend;
	}

	//------------------------------------------------------------------------------------------------
	float Power()
	{
		return m_fPower;
	}

	//------------------------------------------------------------------------------------------------
	float Strength(BaseWorld world, vector a, vector b, float tx, float rx, int freq, int model, int cover, float now, bool rack = false, int fit = 0)
	{
		if (Matches(a, b, tx, rx, freq, model, cover, now, rack, fit))
			return m_fPower;

		if (!s_Link)
			s_Link = new GRAY_FieldLink();

		s_Link.KHz = freq;
		s_Link.Limit = 64;
		s_Link.TxModel = model;
		s_Link.TxRack = rack;
		s_Link.TxFit = fit;
		// A different listener may have used this scratch path a metre away.
		s_Link.Evaluate(world, a, b, tx, rx, GRAY_RadioCover.OUTSIDE, false, cover, true);
		m_fUntil = 0;
		if (!s_Link.Ready || s_Link.Path.PendingCover())
			return s_Link.ReceivedDbm;

		m_vFrom = a;
		m_vTo = b;
		m_fTx = tx;
		m_fRx = rx;
		m_iFreq = freq;
		m_iSet = model;
		m_iFit = fit;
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
	// Traffic cutoff in dBm at the receiving antenna, before local cover.
	static const float FAINT = -130;
	// Host switch from VoiceSliderServer.json.
	static bool Enabled = true;
	// Radios beside the listener on other channels.
	static bool Crowding;
	GRAY_RivalReport Report;
	string TargetKey;

	//------------------------------------------------------------------------------------------------
	override protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		if (Report && Report.KHz == freq)
			Report.Offer(pc, receiverId, index, TargetKey);
	}
}

// One server snapshot for all foreign keys and their listeners.
class GRAY_RivalReport
{
	SCR_PlayerController Sender;
	IEntity Body;
	BaseTransceiver Source;
	int KHz;
	string Key;
	float Stamp;
	// Beyond this a 5 W set no longer reaches the traffic cutoff through the filter.
	static const float NEARBY = 120;
	int Cover = -1;
	int Model;
	int Fit;
	float Height;
	bool Rack;
	vector Position;

	//------------------------------------------------------------------------------------------------
	void Send(SCR_PlayerController sender, BaseTransceiver source)
	{
		Sender = sender;
		Source = source;
		Body = sender.GetControlledEntity();
		KHz = source.GetFrequency();
		Key = source.GetRadio().GetEncryptionKey();
		Stamp = GetGame().GetWorld().GetWorldTime();
		FactionManager manager = GetGame().GetFactionManager();
		if (!manager || !Body)
			return;

		array<string> keys = {Key};
		array<Faction> factions = {};
		manager.GetFactionsList(factions);
		foreach (Faction item : factions)
		{
			SCR_Faction faction = SCR_Faction.Cast(item);
			if (!faction)
				continue;
			string target = faction.GetFactionRadioEncryptionKey();
			if (target.IsEmpty() || keys.Contains(target))
				continue;

			keys.Insert(target);
			GRAY_RivalMessage message = new GRAY_RivalMessage();
			message.Report = this;
			message.TargetKey = target;
			message.Sender = sender.GetPlayerId();
			message.SetEncryptionKey(target);
			source.BeginTransmission(message);
		}
		if (GRAY_RivalMessage.Crowding)
			Crowd();
	}

	//------------------------------------------------------------------------------------------------
	// Offer the signal to every radio nearby that is tuned to something else, friend or foe.
	protected void Crowd()
	{
		array<int> ids = {};
		PlayerManager pm = GetGame().GetPlayerManager();
		pm.GetPlayers(ids);
		vector here = Body.GetOrigin();
		foreach (int id : ids)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(pm.GetPlayerController(id));
			if (!pc || pc == Sender)
				continue;
			IEntity listener = pc.GetControlledEntity();
			if (!listener || vector.DistanceSq(here, listener.GetOrigin()) > NEARBY * NEARBY)
				continue;
			SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(listener);
			if (!gadgets)
				continue;
			array<SCR_GadgetComponent> radios = {};
			radios.Copy(gadgets.GetGadgetsByType(EGadgetType.RADIO));
			radios.InsertAll(gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK));
			foreach (SCR_GadgetComponent item : radios)
			{
				if (!item)
					continue;
				BaseRadioComponent radio = BaseRadioComponent.Cast(item.GetOwner().FindComponent(BaseRadioComponent));
				RplComponent node = RplComponent.Cast(item.GetOwner().FindComponent(RplComponent));
				if (!radio || !radio.IsPowered() || !node)
					continue;
				for (int i = 0; i < radio.TransceiversCount(); i++)
				{
					BaseTransceiver dial = radio.GetTransceiver(i);
					if (!dial || dial.IsMuted() || dial.GetFrequency() == KHz)
						continue;
					int model;
					bool rack;
					GRAY_RadioKit.Read(dial, model, rack);
					Offer(pc, node.Id(), i, radio.GetEncryptionKey(), dial.GetFrequency(), GRAY_RadioHardware.Rejection(model, Math.AbsInt(dial.GetFrequency() - KHz)));
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Sample()
	{
		Position = Body.GetOrigin();
		Height = GRAY_FieldLink.Height(Body);
		Fit = GRAY_RadioKit.Read(Source, Model, Rack);
		GRAY_RadioCover cover = new GRAY_RadioCover();
		cover.Probe(Body, Position + Vector(0, Height, 0), true, KHz * 0.001);
		Cover = cover.State;
		if (Rack)
		{
			int mountCm;
			Position = GRAY_VehicleStation.RackBase(Body, mountCm).GetOrigin();
			Height = mountCm * 0.01;
			if (GRAY_RadioCover.Kind(Cover) == GRAY_RadioCover.ROOF)
				Cover = GRAY_RadioCover.OUTSIDE;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Offer(SCR_PlayerController pc, RplId radio, int index, string target, int tuned = 0, float held = 0)
	{
		IEntity listener = pc.GetControlledEntity();
		if (!listener || !Sender || !Body || !Source || !Source.GetRadio() || Source.GetFrequency() != KHz)
			return;
		if (Cover < 0)
			Sample();

		if (!tuned)
			tuned = KHz;
		GRAY_RivalPath path = Sender.GRAY_RivalPathFor(pc.GetPlayerId());
		vector position;
		float ear = pc.GRAY_RivalHeight(radio, listener, position);
		if (path.Matches(Position, position, Height, ear, KHz, Model, Cover, Stamp, Rack, Fit))
		{
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.Cached++;
			Sender.GRAY_RivalSent(pc, radio, index, tuned, path.Power() - held);
			return;
		}

		GRAY_RivalTask task = new GRAY_RivalTask();
		task.Report = this;
		task.Path = path;
		task.Listener = pc;
		task.Body = listener;
		task.Radio = radio;
		task.Index = index;
		task.Key = target;
		task.Tuned = tuned;
		task.Held = held;
		task.Position = position;
		task.Height = ear;
		GRAY_RivalQueue.Get(listener.GetWorld()).Submit(task);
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
	// A crew member can have both a portable and a rack. Match the actual
	// receiving radio before using the external mount for the rival path.
	float GRAY_RivalHeight(RplId radio, IEntity listener, out vector position)
	{
		if (m_GRAYRack && m_GRAYRack.GetOwner())
		{
			RplComponent node = RplComponent.Cast(m_GRAYRack.GetOwner().FindComponent(RplComponent));
			if (node && node.Id() == radio)
			{
				int mountCm;
				position = GRAY_VehicleStation.RackBase(listener, mountCm).GetOrigin();
				return mountCm * 0.01;
			}
		}
		position = listener.GetOrigin();
		return GRAY_FieldLink.Height(listener);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_CurrentRival(GRAY_RivalReport report)
	{
		if (report != m_GRAYRivalReport || report.Body != GetControlledEntity() || !GRAY_StillOwned(report.Source, report.Body, report.KHz))
			return false;
		int model;
		bool rack;
		int fit = GRAY_RadioKit.Read(report.Source, model, rack);
		return fit == report.Fit && report.Source.GetRadio().GetEncryptionKey() == report.Key;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_RivalDial(RplId radio, int index, int freq, string key)
	{
		BaseTransceiver dial = GRAY_OwnedDial(radio, index, freq);
		return dial && !dial.IsMuted() && dial.GetRadio().GetEncryptionKey() == key;
	}

	//------------------------------------------------------------------------------------------------
	// Skip the lookup only if all supported antennas agree. Leave the
	// transmitted value on the reference scale.
	protected bool GRAY_AboveRivalFloor(RplId radio, int index, int freq, float dbm)
	{
		float mhz = freq * 0.001;
		float incident = dbm + GRAY_Antenna.Loss(0, mhz);
		if (incident - GRAY_Antenna.MAX_LOSS - GRAY_Antenna.FlatLoss(GRAY_Antenna.FLAT) >= GRAY_RivalMessage.FAINT)
			return true;
		if (incident - GRAY_Antenna.MIN_LOSS < GRAY_RivalMessage.FAINT)
			return false;

		BaseTransceiver dial = GRAY_OwnedDial(radio, index, freq);
		if (!dial || dial.IsMuted())
			return false;
		int model;
		bool rack;
		int fit = GRAY_RadioKit.Read(dial, model, rack);
		int antenna = GRAY_RadioKit.Aerial(fit, model, rack);
		return incident - GRAY_Antenna.Loss(antenna, mhz, rack) >= GRAY_RivalMessage.FAINT;
	}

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
			{
				known = item;
				break;
			}
		}
		if (!listener.GRAY_AboveRivalFloor(radio, index, freq, dbm))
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
		if (GRAY_RadioWindow.Active)
		{
			if (dbm == GRAY_RivalMessage.SILENT)
				GRAY_RadioWindow.Active.Clears++;
			else
				GRAY_RadioWindow.Active.Updates++;
		}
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
		m_GRAYRivalReport = null;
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

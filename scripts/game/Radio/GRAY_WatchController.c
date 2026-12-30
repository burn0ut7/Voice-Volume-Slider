modded class SCR_PlayerController
{
	protected ref array<GRAY_MonitorReceiver> m_GRAYFeeds;
	protected ref GRAY_FieldCover m_GRAYWatchCover;
	protected float m_fGRAYNextPost;

	//------------------------------------------------------------------------------------------------
	void GRAY_RetainFeed(GRAY_MonitorReceiver receiver)
	{
		if (!m_GRAYFeeds)
			m_GRAYFeeds = {};
		if (!m_GRAYFeeds.Contains(receiver))
			m_GRAYFeeds.Insert(receiver);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_ForgetFeed(GRAY_MonitorReceiver receiver)
	{
		if (!m_GRAYFeeds)
			return;
		m_GRAYFeeds.RemoveItem(receiver);
		if (m_GRAYFeeds.IsEmpty())
			m_GRAYFeeds = null;
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MonitorReceiver GRAY_FeedAt(RplId id)
	{
		if (m_GRAYFeeds)
		{
			foreach (GRAY_MonitorReceiver feed : m_GRAYFeeds)
			{
				if (feed && feed.NodeId() == id)
					return feed;
			}
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// The field radio can be close to the interferer while its operator
	// is kilometres away. Visit only active feeds on the existing crowd pass.
	void GRAY_CrowdFeeds(GRAY_RivalReport report, vector here)
	{
		if (!m_GRAYFeeds)
			return;
		foreach (GRAY_MonitorReceiver feed : m_GRAYFeeds)
		{
			if (!feed || vector.DistanceSq(feed.Point, here) > GRAY_RivalReport.NEARBY * GRAY_RivalReport.NEARBY)
				continue;
			BaseTransceiver dial = feed.Dial();
			if (!dial || dial.GetFrequency() == report.KHz || !feed.Authorized(GetControlledEntity(), true))
				continue;
			int model;
			bool rack;
			feed.Fit(model, rack);
			int frequency = dial.GetFrequency();
			float attenuation = GRAY_RadioHardware.Rejection(model, Math.AbsInt(frequency - report.KHz));
			report.Offer(this, feed.NodeId(), 0, dial.GetRadio().GetEncryptionKey(), frequency, attenuation);
		}
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MonitorReceiver GRAY_OpenPost(GRAY_V60Component phone, BaseTransceiver source, GRAY_MonitorSample sample)
	{
		if (!Replication.IsServer() || !phone || !phone.HeldBy(this) || !GRAY_MonitorReceiver.FieldDial(source))
			return null;
		BaseRadioComponent radio;
		GRAY_SpeakerReceiver endpoint;
		if (!GRAY_CreateListener(GetControlledEntity(), radio, endpoint, m_fGRAYNextPost, null, true))
			return null;
		m_fGRAYNextPost = 0;
		GRAY_MonitorReceiver feed = GRAY_MonitorReceiver.Cast(endpoint);
		if (feed && feed.UpdatePost(phone, source, sample))
			return feed;
		if (feed)
			feed.Stop();
		else
			GRAY_Revoke(radio);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Optional interface for modes that authorize watching a specific body.
	//! Neither this method nor GRAY_FollowWatch is an RPC.
	IEntity GRAY_CreateWatch(BaseInventoryStorageComponent slots)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !slots || slots.GetOwner() != body || !GRAY_SpectatorVoice.Active(body))
			return null;
		BaseRadioComponent radio;
		GRAY_SpeakerReceiver endpoint;
		float next;
		if (!GRAY_CreateListener(body, radio, endpoint, next, null, true, slots))
			return null;
		return radio.GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_FollowWatch(IEntity receiver, BaseTransceiver source, IEntity subject, bool enabled)
	{
		if (!Replication.IsServer() || !receiver || !subject || !GRAY_SpectatorVoice.Active(GetControlledEntity()))
			return false;
		GRAY_MonitorReceiver feed = GRAY_MonitorReceiver.Cast(receiver.FindComponent(GRAY_MonitorReceiver));
		if (!feed || feed.Listener != this || !feed.WatchStorage)
			return false;
		if (!GRAY_MonitorReceiver.FieldDial(source) || !source.GetRadio().GetOwner().FindComponent(SCR_RadioComponent))
			return false;
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(subject.FindComponent(InventoryStorageManagerComponent));
		if (!inventory || !inventory.Contains(source.GetRadio().GetOwner()) || GRAY_SpectatorVoice.Active(subject))
			return false;
		GRAY_ServiceWindow window = GRAY_ServiceWindow.Get();
		int started;
		if (window)
			started = System.GetTickCount();
		bool updated = feed.Follow(source, subject, enabled);
		if (window)
			window.Watch(started);
		return updated;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_TuneMonitor(BaseTransceiver copy, string key, int frequency)
	{
		GRAY_MonitorReceiver feed = GRAY_MonitorReceiver.FromDial(copy);
		return Replication.IsServer() && feed && feed.Listener == this && GRAY_TuneListener(copy, key, frequency);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_WatchSet(GRAY_MonitorReceiver watch)
	{
		if (!m_GRAYWatched)
			m_GRAYWatched = {};
		if (!m_GRAYWatched.Contains(watch))
			m_GRAYWatched.Insert(watch);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_UnwatchSet(GRAY_MonitorReceiver watch)
	{
		if (m_GRAYWatched)
			m_GRAYWatched.RemoveItem(watch);
		if (m_GRAYWatched && m_GRAYWatched.IsEmpty())
		{
			m_GRAYWatched = null;
			m_GRAYWatchCover = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	int GRAY_WatchedCover(IEntity subject, float now, float mhz)
	{
		if (!m_GRAYWatchCover)
			m_GRAYWatchCover = new GRAY_FieldCover();
		return m_GRAYWatchCover.Sample(subject, now, mhz);
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_SetBusy(BaseRadioComponent radio, float now)
	{
		return m_GRAYMonitorTx && m_GRAYMonitorTx.GetRadio() == radio && now < m_fGRAYMonitorUntil && !GRAY_RadioDuplex.FullDuplex();
	}
}

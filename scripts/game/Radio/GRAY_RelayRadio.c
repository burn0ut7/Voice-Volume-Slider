// One poll contributes at most four commands. Never defer sounds across PTT releases.
class GRAY_RelayBatch
{
	int A, B, C, D;

	static int Rank(int code)
	{
		if (code < 0)
			return 64;
		return (code >> 16) & 63;
	}

	void Select(array<int> events)
	{
		A = 0;
		B = 0;
		C = 0;
		D = 0;
		foreach (int value : events)
		{
			int score = Rank(value);
			if (score <= Rank(D))
				continue;
			if (score > Rank(A))
			{
				D = C;
				C = B;
				B = A;
				A = value;
			}
			else if (score > Rank(B))
			{
				D = C;
				C = B;
				B = value;
			}
			else if (score > Rank(C))
			{
				D = C;
				C = value;
			}
			else
				D = value;
		}
	}

	static int Count(int a, int b, int c, int d)
	{
		if (a == 0)
			return 0;
		if (b == 0)
			return 1;
		if (c == 0)
			return 2;
		if (d == 0)
			return 3;
		return 4;
	}

	static bool Valid(GRAY_EventCatalog cat, int a, int b, int c, int d)
	{
		if (!GRAY_EventCode.Valid(cat, a))
			return false;
		if (b == 0)
			return c == 0 && d == 0;
		int first = GRAY_EventCode.Index(a);
		int second = GRAY_EventCode.Index(b);
		if (!GRAY_EventCode.Valid(cat, b) || first == second)
			return false;
		if (c == 0)
			return d == 0;
		int third = GRAY_EventCode.Index(c);
		if (!GRAY_EventCode.Valid(cat, c) || third == first || third == second)
			return false;
		if (d == 0)
			return true;
		int fourth = GRAY_EventCode.Index(d);
		return GRAY_EventCode.Valid(cat, d) && fourth != first && fourth != second && fourth != third;
	}
}

// Apply independently on the sender and server. A rolling window avoids boundary bursts.
class GRAY_RelayBudget
{
	protected ref array<float> m_Times = {};
	protected ref array<int> m_Counts = {};
	protected int m_Total;
	protected float m_Credit = 8;
	protected float m_RefillAt;

	// Spread dense fire across the second. Allow a few simultaneous attacks
	// but never delay events into a later transmission. Keep the rolling cap.
	bool AdmitPaced(float now, int size, int batches, bool reserve = false, int burst = 3)
	{
		float elapsed = Math.Max(0, now - m_RefillAt);
		m_RefillAt = now;
		m_Credit = Math.Min(burst, m_Credit + elapsed * (batches - 2) * 0.001);
		float cost = Math.Max(1.0, size * 0.5);
		if (m_Credit < cost || !Admit(now, size, reserve, batches, batches * 2))
			return false;

		m_Credit -= cost;
		return true;
	}

	// Held on each sender's server-side ingress budget. Never store audio
	// packets for later playback or keep references to disconnected players.
	float LastDispatch = -2500;

	// Leave the final two sends for loud attacks during a busy second.
	bool AdmitCapture(float now, GRAY_RelayBatch packet)
	{
		int size = GRAY_RelayBatch.Count(packet.A, packet.B, packet.C, packet.D);
		bool loud = IsLoud(packet.A) || IsLoud(packet.B) || IsLoud(packet.C) || IsLoud(packet.D);
		return AdmitPaced(now, size, 16, !loud);
	}

	protected bool IsLoud(int code)
	{
		return code > 0 && GRAY_RelayBatch.Rank(code) >= 48;
	}

	bool Admit(float now, int size, bool reserve = false, int batches = 16, int effects = 32)
	{
		while (!m_Times.IsEmpty() && now >= m_Times[0] + 1000)
		{
			m_Total -= m_Counts[0];
			m_Times.RemoveOrdered(0);
			m_Counts.RemoveOrdered(0);
		}
		if (size < 1 || size > 4 || m_Times.Count() >= batches || m_Total + size > effects)
			return false;
		if (reserve && (m_Times.Count() >= 14 || m_Total + size > 28))
			return false;
		m_Times.Insert(now);
		m_Counts.Insert(size);
		m_Total += size;
		return true;
	}
}

// A single mission-wide limiter before native radio delivery. With a stable
// callback order a plain first-come cap can starve later players indefinitely.
// For the next 100 ms prefer senders waiting at least as long as the longest
// recent rejection. Reset the preference when contention stops.
class GRAY_RelayDispatch : GRAY_RelayBudget
{
	protected float m_WindowEnd, m_MinWait, m_LongestWait;

	bool AdmitDispatch(float now, int limit, notnull GRAY_RelayBudget sender)
	{
		if (now >= m_WindowEnd)
		{
			m_WindowEnd = now + 100;
			m_MinWait = m_LongestWait;
			m_LongestWait = 0;
		}

		float wait = now - sender.LastDispatch;
		if (wait < m_MinWait || !AdmitPaced(now, 1, limit, false, 8))
		{
			m_LongestWait = Math.Max(m_LongestWait, Math.Min(wait, 2500));
			return false;
		}
		sender.LastDispatch = now;
		return true;
	}
}

class GRAY_RelayMessage : ScriptedRadioMessage
{
	GRAY_MeshCall Mesh;
	int Sender;
	int A, B, C, D;
	float SentAt;
	int Forwarded;
	ref set<int> Delivered = new set<int>();

	//------------------------------------------------------------------------------------------------
	override void OnDelivery(BaseTransceiver receiver, int freq, float quality)
	{
		if (!Replication.IsServer() || !receiver || !receiver.GetRadio() || receiver.IsMuted() || !receiver.GetRadio().IsPowered())
			return;
		if (Mesh)
		{
			int hops;
			float margin;
			if (!Mesh.Path(receiver, hops, margin))
				return;
		}
		else if (GRAY_MeshReceiver.Routed(receiver, freq))
			return;

		IEntity root = receiver.GetRadio().GetOwner();
		while (root && !ChimeraCharacter.Cast(root))
			root = root.GetParent();
		if (!root)
		{
			// Carried receivers stay on the ordinary fast path. Only an
			// explicitly registered ground station can accept a report.
			GRAY_Retransmitter site = GRAY_Retransmitter.ForRadio(receiver.GetRadio());
			if (site)
				site.Receive(this, receiver, freq);
			return;
		}

		PlayerManager pm = GetGame().GetPlayerManager();
		int id = pm.GetPlayerIdFromControlledEntity(root);
		if (id <= 0 || id == Sender || Delivered.Contains(id))
			return;

		// The inventory return and its control panel describe the same receiver.
		// A disconnected passenger's panel must never consume a public delivery.
		GRAY_SpeakerReceiver bridge = GRAY_SpeakerReceiver.From(receiver);
		if (bridge && bridge.Kind() == GRAY_SpeakerReceiver.HEADSET)
		{
			receiver = bridge.Headset(root, freq);
			if (!receiver)
				return;
		}
		GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(receiver);
		if (terminal && !terminal.ListeningMaster(receiver))
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(pm.GetPlayerController(id));
		if (!pc)
			return;

		// Native radio delivery identifies the receiving dial even with no VoN packets.
		BaseRadioComponent radio = receiver.GetRadio();
		// A private transport is not another piece of player equipment.
		// Never send it probes, interference reports or hardware snapshots.
		if (pc.GRAY_PrivateReturn(radio) && (Type() != GRAY_RelayMessage || !pc.GRAY_ReturnsSender(Sender, receiver, freq)))
			return;
		RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
		if (!node || node.Id() == RplId.Invalid())
			return;
		int index;
		while (index < radio.TransceiversCount() && radio.GetTransceiver(index) != receiver)
			index++;
		if (index >= radio.TransceiversCount())
			return;

		Delivered.Insert(id);
		Forward(pc, node.Id(), index, freq);
	}

	protected void Forward(SCR_PlayerController pc, RplId receiverId, int index, int freq)
	{
		if (pc.AdmitRelayReturn(SentAt, GRAY_RelayBatch.Count(A, B, C, D)))
		{
			Forwarded++;
			pc.ForwardRelay(Sender, receiverId, index, freq, A, B, C, D);
		}
	}
}

class GRAY_HeardRadio
{
	BaseTransceiver Channel;
	int Frequency;
	ref GRAY_EventReturn Output = new GRAY_EventReturn();

	bool Audible()
	{
		return Channel && Channel.GetRadio() && Channel.GetRadio().IsPowered() && !Channel.IsMuted() && Channel.GetFrequency() == Frequency;
	}
}

modded class SCR_PlayerController
{
	// Read-only resource strings and flags are shared across controllers.
	protected static ref GRAY_EventCatalog s_RelayCatalog;
	protected ref GRAY_EventPickup m_LocalPickup;
	protected ref GRAY_MotorPickup m_MotorPickup;
	protected ref GRAY_CombatFallback m_CombatFallback;
	protected ref array<int> m_Codes;
	protected ref map<int, ref GRAY_HeardRadio> m_Heard;
	protected BaseTransceiver m_Sending;
	protected SCR_VONController m_RelayControl;
	protected SocialComponent m_RelaySocial;
	protected ref GRAY_RelayPool m_ListenerPool;
	protected ref GRAY_RelayBatch m_Packet;
	protected ref GRAY_RelayBudget m_Outgoing;
	protected ref GRAY_RelayBudget m_Admitted;
	protected ref GRAY_RelayBudget m_ReturnBudget;

	// The press serial rejects late effect packets from a previous transmission.
	protected int m_PressSerial, m_LocalPress, m_ServerPress;
	protected RplId m_ServerMotorRadio;
	protected int m_ServerMotorIndex, m_ServerMotorStop;

	protected void EndRelayPress()
	{
		GetGame().GetCallqueue().Remove(CheckRelayPress);
		int press = m_LocalPress;
		if (m_CombatFallback)
			m_CombatFallback.End();
		if (m_MotorPickup)
			m_MotorPickup.Stop();
		m_LocalPress = 0;
		m_Sending = null;
		if (m_Codes)
			m_Codes.Clear();
		if (press > 0 && this == GetGame().GetPlayerController())
			Rpc(RpcAsk_RelayPress, -press);
	}

	protected void CheckRelayPress()
	{
		float now = GetGame().GetWorld().GetWorldTime();
		if (!m_LocalPress || !GRAY_Features.Enabled(GRAY_Features.RADIO_BACKGROUND_SOUNDS) || this != GetGame().GetPlayerController() || !m_Sending || !m_RelayControl || !m_RelayControl.RelayRadioActive(m_Sending))
		{
			EndRelayPress();
			return;
		}

		// Sample independently of voice packet cadence so brief dips between shots survive.
		if (!GetControlledEntity() || !m_Sending.GetRadio() || !m_Sending.GetRadio().IsPowered())
		{
			EndRelayPress();
			return;
		}
		PollRelay(m_Sending, now);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RelayPress(int press)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_BACKGROUND_SOUNDS))
			return;
		if (press == 0 || (press < 0 && press != -m_ServerPress))
			return;
		// A separate unreliable stop can arrive after this reliable release
		// and be rejected as stale. Close the last admitted loop here instead.
		if (press < 0 && m_ServerMotorStop)
			DeliverRelay(m_ServerPress, m_ServerMotorRadio, m_ServerMotorIndex, m_ServerMotorStop, 0, 0, 0);
		m_ServerMotorStop = 0;
		m_ServerPress = 0;
		if (press > 0 && GetControlledEntity())
			m_ServerPress = press;
	}

	void RelayCapture(BaseTransceiver tx)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_BACKGROUND_SOUNDS))
			return;
		if (this != GetGame().GetPlayerController())
			return;
		if (!m_RelayControl)
			m_RelayControl = SCR_VONController.Cast(FindComponent(SCR_VONController));
		if (!m_RelayControl || !m_RelayControl.RelayRadioActive(tx) || !GetControlledEntity() || !tx.GetRadio() || !tx.GetRadio().IsPowered())
		{
			if (m_LocalPress)
				EndRelayPress();
			return;
		}
		float now = GetGame().GetWorld().GetWorldTime();
		if (m_LocalPress && tx != m_Sending)
			EndRelayPress();
		if (!m_LocalPress)
		{
			if (m_LocalPickup)
				m_LocalPickup.Resume(now);
			m_Sending = tx;
			m_PressSerial++;
			if (m_PressSerial <= 0)
				m_PressSerial = 1;
			m_LocalPress = m_PressSerial;
			if (!m_CombatFallback)
				m_CombatFallback = new GRAY_CombatFallback();
			m_CombatFallback.Begin(GetControlledEntity());
			GetGame().GetCallqueue().CallLater(CheckRelayPress, 16, true);
			Rpc(RpcAsk_RelayPress, m_LocalPress);
		}
	}

	protected void PollRelay(notnull BaseTransceiver tx, float now)
	{
		if (!s_RelayCatalog)
			s_RelayCatalog = new GRAY_EventCatalog();
		// Only the local transmitter needs the capture buffers.
		if (!m_Outgoing)
		{
			m_Codes = {};
			m_Packet = new GRAY_RelayBatch();
			m_Outgoing = new GRAY_RelayBudget();
		}
		if (!m_LocalPickup)
			m_LocalPickup = new GRAY_EventPickup(s_RelayCatalog);
		m_LocalPickup.Poll(now, m_Codes);
		if (m_CombatFallback)
			m_CombatFallback.Poll(s_RelayCatalog, now, m_Codes);
		if (!m_MotorPickup)
			m_MotorPickup = new GRAY_MotorPickup();
		m_MotorPickup.Poll(GetControlledEntity(), now, m_Codes);
		SendRelay(tx, now);
	}

	protected void SendRelay(notnull BaseTransceiver tx, float now)
	{
		if (m_Codes.IsEmpty())
			return;

		BaseRadioComponent radio = tx.GetRadio();
		RplComponent node = RplComponent.Cast(radio.GetOwner().FindComponent(RplComponent));
		if (!node)
			return;
		for (int i = 0; i < radio.TransceiversCount(); ++i)
		{
			if (radio.GetTransceiver(i) != tx)
				continue;
			m_Packet.Select(m_Codes);
			if (m_Outgoing.AdmitCapture(now, m_Packet))
				Rpc(RpcAsk_Relay, m_LocalPress, node.Id(), i, m_Packet.A, m_Packet.B, m_Packet.C, m_Packet.D);
			return;
		}
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	protected void RpcAsk_Relay(int press, RplId radioId, int index, int a, int b, int c, int d)
	{
		DeliverRelay(press, radioId, index, a, b, c, d);
	}

	protected void DeliverRelay(int press, RplId radioId, int index, int a, int b, int c, int d)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_BACKGROUND_SOUNDS))
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (!press || press != m_ServerPress || !GetControlledEntity() || a == 0 || GRAY_SpectatorVoice.Active(GetControlledEntity()))
			return;
		if (!s_RelayCatalog)
			s_RelayCatalog = new GRAY_EventCatalog();
		if (!GRAY_RelayBatch.Valid(s_RelayCatalog, a, b, c, d))
		{
			GRAY_VoiceLog.Warn("relay.invalid", "Rejected invalid effect batch. Check addon versions.", GetPlayerId());
			return;
		}
		RplComponent node = RplComponent.Cast(Replication.FindItem(radioId));
		if (!node || !node.GetEntity())
			return;

		BaseRadioComponent radio = BaseRadioComponent.Cast(node.GetEntity().FindComponent(BaseRadioComponent));
		if (!radio || !radio.IsPowered() || index < 0 || index >= radio.TransceiversCount())
			return;

		IEntity owner = radio.GetOwner();
		while (owner && owner != GetControlledEntity())
			owner = owner.GetParent();
		if (!owner)
			return;

		BaseTransceiver tx = radio.GetTransceiver(index);
		GRAY_VehicleEndpoint endpoint = GRAY_VehicleEndpoint.From(tx);
		if (endpoint && (!endpoint.m_bRack || !endpoint.Routes(tx, true) || !endpoint.Allowed(GetControlledEntity())))
			return;
		if (!tx || GRAY_SpeakerReceiver.From(tx))
			return;
		if (!m_Admitted)
			m_Admitted = new GRAY_RelayBudget();
		if (!m_Admitted.Admit(now, GRAY_RelayBatch.Count(a, b, c, d)))
		{
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.Rejected++;
			GRAY_VoiceLog.Warn("relay.limited", "Dropped effects at the sender limit of 16 batches or 32 effects per second.", GetPlayerId());
			return;
		}

		SCR_BaseGameMode mode = SCR_BaseGameMode.GRAY_FeatureOwner();
		if (!mode || !mode.GRAY_AdmitBackgroundBatch(now, m_Admitted))
		{
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.Rejected++;
			GRAY_VoiceLog.Warn("relay.capacity", "Server background sound budget reached. Excess effects dropped before radio delivery.");
			return;
		}

		// The upper motion bits are only valid for motors. Remember the
		// route, never an audience. Release still checks the radio and budget.
		int motor = a;
		if (b > motor) motor = b;
		if (c > motor) motor = c;
		if (d > motor) motor = d;
		if ((motor >> 22) > 0)
		{
			m_ServerMotorStop = (motor & 65535) | (1 << 16);
			m_ServerMotorRadio = radioId;
			m_ServerMotorIndex = index;
		}
		GRAY_RelayMessage msg = new GRAY_RelayMessage();
		if (GRAY_MeshReceiver.Device(tx))
		{
			msg.Mesh = GRAY_TransmitRoute(tx, now);
			if (!msg.Mesh)
				return;
		}
		msg.Sender = GetPlayerId();
		msg.SentAt = now;
		msg.A = a;
		msg.B = b;
		msg.C = c;
		msg.D = d;
		msg.SetEncryptionKey(radio.GetEncryptionKey());
		GRAY_RadioWindow window = GRAY_RadioWindow.Active;
		int started;
		if (window)
			started = System.GetTickCount();
		tx.BeginTransmission(msg);
		if (window)
		{
			window.RelayMs += window.Measure(started);
			window.Batches++;
			window.Recipients += msg.Forwarded;
		}
		GRAY_VoiceLog.RelayTraffic(now, msg.Forwarded);
	}

	// Voice callbacks continue to drive the speech mix. Effect playback has
	// its own short-lived routes created only on delivery of actual sounds.
	void RelayReceive(int id, BaseTransceiver channel, int freq, float quality = 0, GRAY_RepeatedSignal repeated = null)
	{
		if (!channel || !channel.GetRadio() || !channel.GetRadio().IsPowered() || channel.GetFrequency() != freq || channel.IsMuted() || this != GetGame().GetPlayerController())
			return;
		if (id == GetPlayerId())
		{
			// Only an actual VoN callback on our private speaker is a
			// return path. Never route the local microphone into the mix.
			GRAY_SpeakerReceiver box = GRAY_SpeakerReceiver.From(channel);
			if (!box || !box.BelongsTo(GetControlledEntity()) || m_GRAYListenerId == RplId.Invalid()
				|| GRAY_SpeakerReceiver.DeviceId(channel.GetRadio().GetOwner()) != m_GRAYListenerId)
				return;
		}
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (slider)
			slider.GRAY_RadioPacket(id, channel, freq, quality, repeated);
	}

	protected GRAY_HeardRadio EffectRoute(int id, BaseTransceiver channel, int freq)
	{
		// Only a listener that actually receives a transmission needs a pool.
		if (!m_Heard)
		{
			m_Heard = new map<int, ref GRAY_HeardRadio>();
			m_ListenerPool = new GRAY_RelayPool();
		}
		GRAY_HeardRadio route = m_Heard.Get(id);
		if (!route)
		{
			if (m_Heard.IsEmpty())
				GetGame().GetCallqueue().CallLater(CheckRelay, 30, true);
			route = new GRAY_HeardRadio();
			route.Output.Pool = m_ListenerPool;
			m_Heard.Set(id, route);
		}
		if (channel != route.Channel || route.Frequency != freq)
			route.Output.Tick(0, false);
		route.Channel = channel;
		route.Frequency = freq;
		return route;
	}

	// Shared across talkers and frequencies on this listener. Drop excess
	// background effects before the owner RPC, without queuing or touching voice.
	bool AdmitRelayReturn(float now, int size)
	{
		if (!m_ReturnBudget)
			m_ReturnBudget = new GRAY_RelayBudget();
		return m_ReturnBudget.AdmitPaced(now, size, 24);
	}

	void ForwardRelay(int id, RplId receiverId, int index, int freq, int a, int b, int c, int d)
	{
		if (!Replication.IsServer())
			return;
		if (GRAY_RadioWindow.Active && receiverId == m_GRAYListenerId)
			GRAY_RadioWindow.Active.SpeakerRelays++;
		if (this == GetGame().GetPlayerController())
			RpcDo_Relay(id, receiverId, index, freq, a, b, c, d);
		else
			Rpc(RpcDo_Relay, id, receiverId, index, freq, a, b, c, d);
	}

	bool GRAY_IsVoiceBlocked(int id)
	{
		if (!m_RelaySocial)
			m_RelaySocial = SocialComponent.Cast(FindComponent(SocialComponent));
		return m_RelaySocial && (m_RelaySocial.IsMuted(id) || m_RelaySocial.IsBlocked(id) || m_RelaySocial.IsRestricted(id, EUserInteraction.VoiceChat));
	}

	//------------------------------------------------------------------------------------------------
	protected float RelayGain(BaseTransceiver channel, int sender)
	{
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		if (!slider)
			return 1;
		if (slider.GRAY_DialInhibited(channel))
			return 0;
		return slider.GRAY_ListeningLevel(channel) * 0.1 * GRAY_ListenerSettings.Get().RadioPercent() * 0.01 * slider.PlayerPercent(sender) * 0.01;
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void RpcDo_Relay(int id, RplId receiverId, int index, int freq, int a, int b, int c, int d)
	{
		if (!GRAY_Features.Enabled(GRAY_Features.RADIO_BACKGROUND_SOUNDS))
			return;
		if (this != GetGame().GetPlayerController() || !GetControlledEntity() || id == GetPlayerId())
			return;
		RplComponent node = RplComponent.Cast(Replication.FindItem(receiverId));
		if (!node || !node.GetEntity())
			return;
		BaseRadioComponent radio = BaseRadioComponent.Cast(node.GetEntity().FindComponent(BaseRadioComponent));
		if (!radio || !radio.IsPowered() || index < 0 || index >= radio.TransceiversCount())
			return;
		IEntity owner = radio.GetOwner();
		while (owner && owner != GetControlledEntity())
			owner = owner.GetParent();
		if (!owner)
			return;
		BaseTransceiver channel = radio.GetTransceiver(index);
		if (!channel || channel.IsMuted() || channel.GetFrequency() != freq)
			return;
		if (GRAY_IsVoiceBlocked(id))
			return;
		GRAY_RepeatedSignal repeated;
		GRAY_RepeaterReceiver transport;
		if (GRAY_RepeaterReceiver.Instances)
			transport = GRAY_RepeaterReceiver.Cast(radio.GetOwner().FindComponent(GRAY_SpeakerReceiver));
		if (transport)
		{
			repeated = transport.ResolveCall(this, id, channel, freq);
			if (!repeated)
				return;
			channel = repeated.Dial;
			freq = repeated.KHz;
		}
		float now = GetGame().GetWorld().GetWorldTime();
		float receiveGain = RelayGain(channel, id);
		if (GRAY_MeshReceiver.Routed(channel, freq) && !GRAY_MeshReceiver.Find(id, channel, freq, now))
			return;
		if (receiveGain <= 0)
			return;
		GRAY_HeardRadio route = EffectRoute(id, channel, freq);
		if (!s_RelayCatalog)
			s_RelayCatalog = new GRAY_EventCatalog();
		Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
		route.Output.Speaker = GRAY_SpeakerReceiver.From(channel);
		GRAY_RadioField field;
		if (slider)
		{
			route.Output.SetEar(slider.RadioEar(channel));
			field = slider.GRAY_RelayField();
		}
		if (!route.Output.Receiver.Tune(field, id, channel, route.Output.Speaker, GetControlledEntity(), now, repeated))
		{
			route.Output.Tick(now, false);
			return;
		}
		route.Output.ApplyBatch(s_RelayCatalog, a, b, c, d, GetControlledEntity(), now, receiveGain);
		if (!route.Output.BatchPlayed || route.Output.Speaker || !slider)
			return;

		// Refresh the native row for this player only. Do not inject a VoN
		// packet, key the voice mixer or turn a public speaker into a radio HUD.
		SCR_VoNComponent voice = SCR_VoNComponent.Cast(GetControlledEntity().FindComponent(SCR_VoNComponent));
		if (!voice)
			return;
		SCR_VonDisplay display = voice.GetDisplay();
		if (display)
			display.OnReceive(id, false, channel, freq, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! The effects receiver evaluates propagation separately during mic silence.
	bool GRAY_PlayingRelay(int sender, BaseTransceiver dial, int frequency)
	{
		if (!dial || !m_Heard)
			return false;
		GRAY_HeardRadio route = m_Heard.Get(sender);
		if (!route || route.Channel != dial || route.Frequency != frequency || route.Output.Speaker || !route.Output.Playing())
			return false;
		return !GRAY_MeshReceiver.Routed(dial, frequency) || GRAY_MeshReceiver.Find(sender, dial, frequency, GetGame().GetWorld().GetWorldTime()) != null;
	}

	protected void CheckRelay()
	{
		float now = GetGame().GetWorld().GetWorldTime();
		// Let delivered one-shots finish across speech gaps. Release on mute or retune.
		bool listening = GRAY_Features.Enabled(GRAY_Features.RADIO_BACKGROUND_SOUNDS) && this == GetGame().GetPlayerController() && GetControlledEntity();
		for (int i = m_Heard.Count()-1; i >= 0; --i)
		{
			GRAY_HeardRadio route = m_Heard.GetElement(i);
			bool active = listening && route.Audible() && !GRAY_IsVoiceBlocked(m_Heard.GetKey(i));
			if (active && GRAY_MeshReceiver.Routed(route.Channel, route.Frequency))
				active = GRAY_MeshReceiver.Find(m_Heard.GetKey(i), route.Channel, route.Frequency, now) != null;
			if (active && route.Output.Speaker)
			{
				float leftGain, rightGain;
				active = route.Output.Speaker.Channels(GetControlledEntity(), leftGain, rightGain);
			}
			float level;
			if (active)
				level = RelayGain(route.Channel, m_Heard.GetKey(i));
			if (level > 0)
			{
				Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(FindComponent(Gray_VoiceSlider));
				if (slider)
					route.Output.CheckMix(s_RelayCatalog, GetControlledEntity(), now, level, slider.RadioEar(route.Channel));
			}
			route.Output.Tick(now, active && level > 0);
			if (!active || !route.Output.Playing())
				m_Heard.Remove(m_Heard.GetKey(i));
		}
		if (m_Heard.IsEmpty())
			GetGame().GetCallqueue().Remove(CheckRelay);
	}

	override void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		if (from != to && Replication.IsServer())
		{
			SCR_PlayerController controller = this;
			controller.GRAY_ResetRetransmission();
		}
		if (m_Heard)
		{
			GetGame().GetCallqueue().Remove(CheckRelay);
			foreach (int id, GRAY_HeardRadio route : m_Heard)
				route.Output.Tick(0, false);
			m_Heard.Clear();
		}
		if (m_LocalPress)
			EndRelayPress();
		m_ServerPress = 0;
		m_ServerMotorStop = 0;
		m_LocalPickup = null;
		m_MotorPickup = null;
		m_RelayControl = null;
		super.OnControlledEntityChanged(from, to);
	}
}

modded class SCR_VoNComponent
{
	//------------------------------------------------------------------------------------------------
	override protected event void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && !receiver && !isSenderEditor && playerId > 0 && playerId != pc.GetPlayerId())
		{
			Gray_VoiceSlider slider = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
			if (slider)
				slider.GRAY_DirectPacket(playerId);
		}
		GRAY_RepeatedSignal repeated;
		if (GRAY_RepeaterReceiver.Instances && pc && receiver && !isSenderEditor)
		{
			GRAY_RepeaterReceiver transport = GRAY_RepeaterReceiver.Cast(GRAY_SpeakerReceiver.From(receiver));
			if (transport)
			{
				repeated = transport.ResolveCall(pc, playerId, receiver, frequency);
				if (!repeated)
				{
					Gray_VoiceSlider listener = Gray_VoiceSlider.Cast(pc.FindComponent(Gray_VoiceSlider));
					if (listener)
						listener.GRAY_RejectReturn(playerId, receiver);
					return;
				}
				receiver = repeated.Dial;
				frequency = repeated.KHz;
			}
		}
		// Native VoN needs a storage slot to find the listener. Present the
		// corresponding vehicle dial to both the native HUD and our mixer.
		if (pc && receiver && !isSenderEditor)
		{
			GRAY_SpeakerReceiver bridge = GRAY_SpeakerReceiver.From(receiver);
			if (bridge && bridge.Kind() == GRAY_SpeakerReceiver.HEADSET)
			{
				receiver = bridge.Headset(pc.GetControlledEntity(), frequency);
				if (!receiver || playerId == pc.GetPlayerId())
					return;
				// An O/R call reaches all crew without moving their own circuit selector.
				frequency = receiver.GetFrequency();
			}
			else if (!bridge)
			{
				GRAY_VehicleEndpoint terminal = GRAY_VehicleEndpoint.From(receiver);
				if (terminal && (!terminal.ListeningMaster(receiver) || terminal.ListenLine(frequency) != frequency))
					return;
			}
		}
		// The native HUD asks the mixer whether this packet passed squelch.
		// Publish its route first so the very first callback has a field row.
		if (pc && receiver && !isSenderEditor)
			pc.RelayReceive(playerId, receiver, frequency, quality, repeated);
		super.OnReceive(playerId, isSenderEditor, receiver, frequency, quality);
	}
}

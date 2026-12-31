// The mission decides whether a keyed RF set can receive. Independent sets
// never share the lock, even when they are tuned to the same frequency.
// The native VON controller remains authoritative for local PTT.
class GRAY_RadioDuplex
{
	static const int IDLE = 0;
	static const int MISSION = 1;
	static const int HALF = 2;
	static const int FULL = 3;
	// Same callback grace as the existing ear / level mix. Not a PTT timer.
	static const int MIX_MS = 250;

	BaseTransceiver Key;
	BaseRadioComponent CrewRack;
	BaseRadioComponent AuxRack;
	bool CrewKeyed;
	bool Transmitting;
	bool Full;
	int Presses;
	int Blocks;
	int Concurrent;
	int Mixed;
	bool Unresolved;

	//------------------------------------------------------------------------------------------------
	static bool FullDuplex()
	{
		return SCR_BaseGameMode.GRAY_FeatureOwner() && GRAY_Features.Enabled(GRAY_Features.RADIO_FULL_DUPLEX);
	}

	// The bench can audition either mode. Live play uses only the host policy.
	static bool Inhibited(int test)
	{
		return test == HALF || (test == MISSION && !FullDuplex());
	}

	//------------------------------------------------------------------------------------------------
	bool Set(BaseTransceiver tx, bool full)
	{
		bool active = tx && tx.GetRadio();
		if (Key == tx && Transmitting == active && Full == full)
			return false;
		if (active && (!Transmitting || Key != tx))
			Presses++;
		Transmitting = active;
		Key = tx;
		Full = full;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Crew(BaseRadioComponent radio, BaseRadioComponent aux = null)
	{
		bool keyed = radio || aux;
		if (CrewRack == radio && AuxRack == aux && CrewKeyed == keyed)
			return false;
		CrewRack = radio;
		AuxRack = aux;
		CrewKeyed = keyed;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Inhibiting()
	{
		return !Full && (Transmitting || CrewKeyed);
	}

	//------------------------------------------------------------------------------------------------
	bool SameSet(BaseTransceiver rx)
	{
		if (!rx || (!Key && !CrewKeyed))
			return false;
		BaseRadioComponent radio = rx.GetRadio();
		return radio && (radio == CrewRack || radio == AuxRack || (Key && radio == Key.GetRadio()));
	}

	//------------------------------------------------------------------------------------------------
	bool BlocksDial(BaseTransceiver rx)
	{
		return !Full && (Transmitting || CrewKeyed) && SameSet(rx);
	}

	//------------------------------------------------------------------------------------------------
	bool Receive(BaseTransceiver rx)
	{
		if ((!Transmitting && !CrewKeyed) || !SameSet(rx))
			return true;
		if (Full)
			Concurrent++;
		else
			Blocks++;
		return Full;
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		Set(null, false);
		Crew(null);
		Unresolved = false;
		Presses = 0;
		Blocks = 0;
		Concurrent = 0;
		Mixed = 0;
	}
}

// A body has just one radio marker. Keep alternate routes only if the same
// person actually arrives on multiple dials. An independent live route wins.
// No player scan, time-based key release or change to native mute settings.
class GRAY_Incoming
{
	BaseTransceiver Dial;
	bool Mesh;
	int KHz;
	bool Rejected;
	ref GRAY_RepeatedSignal Repeated;
	float Until;
	ref GRAY_Incoming Next;
	GRAY_FieldLink Link;
	GRAY_VehicleEndpoint Terminal;
	// A call can return on another dial. Only the exact physical receiver
	// can reuse the mix. No speaker or permission state is held here.
	GRAY_TransceiverMix LastMix;

	//------------------------------------------------------------------------------------------------
	bool Packet(BaseTransceiver dial, float now, int grace = GRAY_RadioDuplex.MIX_MS, bool rejected = false, GRAY_RepeatedSignal repeated = null)
	{
		GRAY_Incoming item = this;
		while (item.Dial && item.Dial != dial && now < item.Until)
		{
			if (!item.Next)
				item.Next = new GRAY_Incoming();
			item = item.Next;
		}
		int frequency = dial.GetFrequency();
		bool changed = item.Repeated != repeated || item.Rejected != rejected || item.Dial != dial || item.KHz != frequency || now >= item.Until - grace + GRAY_RadioField.RELEASE_MS;
		item.Repeated = repeated;
		item.Rejected = rejected;
		if (changed)
		{
			item.Mesh = GRAY_MeshReceiver.Routed(dial, frequency);
			item.Terminal = GRAY_VehicleEndpoint.From(dial);
		}
		item.Dial = dial;
		item.KHz = frequency;
		item.Until = now + grace;
		return changed;
	}

	// One marker may have alternate routes. Only reuse the previous
	// dial's terminal reading while evaluating this same mix.
	protected bool Listening(GRAY_VehicleEndpoint terminal, BaseTransceiver dial)
	{
		if (!LastMix || LastMix.Dial != dial || LastMix.Endpoint != terminal)
			return terminal.ListeningMaster(dial) != 0;
		if (LastMix.ReceiveMaster < 0)
			LastMix.ReceiveMaster = terminal.ListeningMaster(dial);
		return LastMix.ReceiveMaster != 0;
	}

	// One marker covers every native route for the speaker. Use the most
	// audible non-inhibited route, regardless of arrival order.
	bool Live(int sender, GRAY_RadioDuplex policy, GRAY_RadioField field, float now, out bool blocked, out float share, out BaseTransceiver selected = null, out bool deniedMesh = false)
	{
		selected = null;
		deniedMesh = false;
		blocked = true;
		share = 0;
		bool live;
		GRAY_Incoming item = this;
		while (item)
		{
			BaseTransceiver rx = item.Dial;
			if (rx && now < item.Until && item.KHz == rx.GetFrequency())
			{
				live = true;
				bool monitor;
				if (item.Mesh && !GRAY_MeshReceiver.Find(sender, rx, item.KHz, now, monitor))
					deniedMesh = deniedMesh || !monitor;
				else if (!item.Rejected && (!item.Repeated || item.Repeated.Live) && (!item.Terminal || Listening(item.Terminal, rx)) && (!policy || !policy.BlocksDial(rx)))
				{
					blocked = false;
					if (!field || !field.Collision)
					{
						selected = rx;
						share = 1;
						return true;
					}
					float route = field.ShareFor(sender, rx, item.KHz, now, item.Link);
					if (route > share)
					{
						share = route;
						selected = rx;
					}
					if (share >= 1)
						return true;
				}
			}
			item = item.Next;
		}
		return live;
	}
}

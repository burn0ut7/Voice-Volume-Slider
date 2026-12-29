// Physical rack controls live for the lifetime of the vehicle. Crew terminals
// are native radio endpoints so each operator can still listen and key normally.
class GRAY_RackUnit
{
	protected GRAY_VehicleStation m_Station;
	protected int m_iSlot;
	protected int m_iPowerMW;
	protected int m_iSpeakerLevel = 10;
	protected bool m_bKnobOn = true;
	protected bool m_bSyncing;
	protected ref array<GRAY_VehicleEndpoint> m_Terminals = {};
	protected ref array<int> m_Tuned = {};
	protected string m_Network;
	ref GRAY_RackPTT RackPTT;

	//------------------------------------------------------------------------------------------------
	void GRAY_RackUnit(GRAY_VehicleStation station, int slot)
	{
		m_Station = station;
		m_iSlot = slot;
		RackPTT = new GRAY_RackPTT(slot);
	}

	//------------------------------------------------------------------------------------------------
	int Slot()
	{
		return m_iSlot;
	}

	//------------------------------------------------------------------------------------------------
	bool Live()
	{
		return m_bKnobOn && m_Station && m_Station.AllowsRack() && m_Station.HasSupply() && m_Station.SupplySwitch() == GRAY_EIntercomPower.NORMAL;
	}

	//------------------------------------------------------------------------------------------------
	int Frequency(int index)
	{
		if (index < 0 || index >= m_Tuned.Count())
			return 0;
		return m_Tuned[index];
	}

	//------------------------------------------------------------------------------------------------
	string Network()
	{
		return m_Network;
	}

	//------------------------------------------------------------------------------------------------
	// An unassigned hull can fall back to the first operator's faction.
	// Other occupants cannot create a duplicate set on a different key.
	bool Available(string key)
	{
		if (m_Network == key)
			return true;
		foreach (GRAY_VehicleEndpoint terminal : m_Terminals)
		{
			if (terminal && terminal.Device())
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	IEntity VehicleOwner()
	{
		if (!m_Station)
			return null;
		return m_Station.GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	// The initial net is shared. Tuning survives crew changes, including a
	// completely empty vehicle, until the faction key changes.
	void Initialize(string key, int first, BaseRadioComponent radio)
	{
		if (m_Network == key && m_Tuned.Count() == radio.TransceiversCount())
			return;
		if (m_Speaker && m_Network != key)
			SetSpeaker(null);
		m_Network = key;
		m_Tuned.Clear();
		for (int i = 0; i < radio.TransceiversCount(); i++)
		{
			BaseTransceiver dial = radio.GetTransceiver(i);
			int wanted = dial.GetFrequency();
			if (!m_iSlot && !i)
			{
				wanted = m_Station.RackFrequency;
				if (wanted <= 0)
					wanted = first;
			}
			else if (i + m_iSlot == 1)
			{
				int other;
				if (m_iSlot)
					other = m_Station.Unit().Frequency(0);
				else
					other = m_Tuned[0];
				if (m_Station.RackSecondFrequency > 0)
					wanted = m_Station.RackSecondFrequency;
				else if (wanted == other)
				{
					wanted = dial.GetMinFrequency();
					if (wanted == other)
						wanted = dial.GetMaxFrequency();
				}
			}
			if (wanted < dial.GetMinFrequency() || wanted > dial.GetMaxFrequency())
				wanted = dial.GetFrequency();
			dial.SetFrequency(wanted);
			m_Tuned.Insert(dial.GetFrequency());
		}
	}

	//------------------------------------------------------------------------------------------------
	void Join(GRAY_VehicleEndpoint terminal)
	{
		if (!terminal || m_Terminals.Contains(terminal))
			return;
		m_Terminals.Insert(terminal);
		m_bSyncing = true;
		Apply(terminal, Live());
		m_bSyncing = false;
		if (RackPTT)
			RackPTT.Connect(terminal.Crew());
	}

	//------------------------------------------------------------------------------------------------
	void Leave(GRAY_VehicleEndpoint terminal)
	{
		if (!terminal || !m_Terminals.RemoveItem(terminal))
			return;
		if (RackPTT && terminal.Crew())
			RackPTT.Disconnect(terminal.Crew());
	}

	//------------------------------------------------------------------------------------------------
	protected void Apply(GRAY_VehicleEndpoint terminal, bool on)
	{
		BaseRadioComponent radio = terminal.Device();
		if (!radio || radio.GetEncryptionKey() != m_Network)
			return;
		if (!on && terminal.Crew())
			terminal.Crew().GRAY_ReleaseRackKey(radio);
		if (radio.IsPowered() != on)
			radio.SetPower(on);
		for (int i = 0; i < m_Tuned.Count(); i++)
		{
			BaseTransceiver dial = radio.GetTransceiver(i);
			if (dial && dial.GetFrequency() != m_Tuned[i])
				dial.SetFrequency(m_Tuned[i]);
		}
		ShowPanel(terminal);
	}

	//------------------------------------------------------------------------------------------------
	protected void Publish()
	{
		bool on = Live();
		m_bSyncing = true;
		for (int i = m_Terminals.Count() - 1; i >= 0; i--)
		{
			GRAY_VehicleEndpoint terminal = m_Terminals[i];
			if (!terminal || !terminal.Device())
				m_Terminals.Remove(i);
			else
				Apply(terminal, on);
		}
		m_bSyncing = false;
	}

	//------------------------------------------------------------------------------------------------
	// Native power and tuning invokers run for all writes, including our
	// own mirrored writes. Only the original operator may change the set.
	void Switched(GRAY_VehicleEndpoint from, bool on)
	{
		if (m_bSyncing || !from || !from.Device())
			return;
		if (from.Controls(this))
			m_bKnobOn = on;
		Publish();
	}

	//------------------------------------------------------------------------------------------------
	void Tuned(GRAY_VehicleEndpoint from, BaseTransceiver dial, int after)
	{
		if (m_bSyncing || !from || !from.Device())
			return;
		int index = from.DialIndex(dial);
		if (index < 0 || index >= m_Tuned.Count() || m_Tuned[index] == after)
			return;
		if (m_bKnobOn && from.Controls(this))
			m_Tuned[index] = after;
		Publish();
	}

	//------------------------------------------------------------------------------------------------
	// The existing seat check handles a change in the vehicle supply. A
	// permanent radio switch stays in its last position across the outage.
	void Maintain(GRAY_VehicleEndpoint terminal, bool supplied, float now)
	{
		if (terminal.Device().IsPowered() != (m_bKnobOn && supplied && m_Station.SupplySwitch() == GRAY_EIntercomPower.NORMAL))
			Publish();
		RackPTT.Expire(now);
	}

	//------------------------------------------------------------------------------------------------
	// The server resolves the next detent from the physical installation.
	// A kit replaces both the standard antenna and the available outputs.
	bool StepPower(GRAY_VehicleEndpoint terminal, BaseTransceiver dial)
	{
		if (!terminal.Controls(this) || !Live() || terminal.DialIndex(dial) < 0)
			return false;
		int model;
		int fit = terminal.GRAY_RackFit(dial, model);
		int mw = GRAY_RadioKit.Power(fit, model);
		int next;
		if (terminal.m_GRAYRackKit)
			next = GRAY_RadioKit.Power(terminal.m_GRAYRackKit.Cycle(model, fit, true), model);
		else if (m_Station.TwoPowerPositions())
		{
			next = 5000;
			if (mw == 5000)
				next = 35000;
		}
		if (!next || next == mw)
			return false;
		m_iPowerMW = next;
		if (m_Speaker)
			m_Speaker.Fit = GRAY_RadioKit.Pack(next, GRAY_RadioKit.Aerial(fit, model, true));
		PublishPanel();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The loudspeaker is bolted to the hull and belongs to this set. Its
	// source is owned by the bounded speaker network, never an occupant.
	protected GRAY_RadioSpeaker m_Speaker;

	//------------------------------------------------------------------------------------------------
	GRAY_RadioSpeaker OtherSpeaker()
	{
		if (!m_Station || m_Station.SecondRackRadio.IsEmpty())
			return null;
		GRAY_RackUnit other = m_Station.Unit(1 - m_iSlot);
		if (other)
			return other.m_Speaker;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Changing the monitored channel or operator leaves the physical knob
	// where the previous crew set it, independent of headset preferences.
	int PanelLevel()
	{
		if (!GRAY_Features.Enabled(GRAY_Features.TRANSCEIVER_VOLUME))
			return 10;
		return m_iSpeakerLevel;
	}

	//------------------------------------------------------------------------------------------------
	void SetSpeaker(GRAY_RadioSpeaker source)
	{
		m_Speaker = source;
		if (source)
			m_iSpeakerLevel = source.Level;
		PublishPanel();
	}

	//------------------------------------------------------------------------------------------------
	protected void PublishPanel()
	{
		foreach (GRAY_VehicleEndpoint terminal : m_Terminals)
		{
			if (terminal)
				ShowPanel(terminal);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowPanel(GRAY_VehicleEndpoint terminal)
	{
		if (m_Speaker)
			terminal.SetPanel(m_iSlot, m_Speaker.Channel, m_Speaker.Level, m_iPowerMW);
		else
			terminal.SetPanel(m_iSlot, -1, 0, m_iPowerMW);
	}

	//------------------------------------------------------------------------------------------------
	bool Audible(string net)
	{
		if (!Live() || net != m_Network)
			return false;
		SCR_Faction faction = m_Station.RackFaction(null);
		return !faction || faction.GetFactionRadioEncryptionKey() == net;
	}
}

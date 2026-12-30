// Nearby listeners only. Seed the two public gadget lists once, then follow
// the same gadget and radio events used by the engine. No inventory polling.
class GRAY_SpeakerDials
{
	SCR_VoNComponent Voice;
	SCR_GadgetManagerComponent Gadgets;
	int LastPass;
	protected BaseRadioComponent m_Intercom, m_Rack, m_Aux;
	protected ref array<BaseRadioComponent> m_aRadios = {};
	protected int m_iChecked, m_iTuned;

	//------------------------------------------------------------------------------------------------
	void Start(IEntity body, SCR_VoNComponent voice)
	{
		Voice = voice;
		voice.GRAY_NearbyDials = this;
		SetVehicleRadios(voice.GRAY_ResolveVehicleRadio(false, body), voice.GRAY_ResolveVehicleRadio(true, body), voice.GRAY_ResolveVehicleRadio(true, body, 1));
		Gadgets = SCR_GadgetManagerComponent.GetGadgetManager(body);
		if (!Gadgets)
			return;
		Gadgets.m_OnGadgetAdded.Insert(Added);
		Gadgets.m_OnGadgetRemoved.Insert(Removed);
		Seed();
	}

	//------------------------------------------------------------------------------------------------
	void Seed()
	{
		AddList(Gadgets.GetGadgetsByType(EGadgetType.RADIO));
		AddList(Gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK));
		if (GRAY_RadioWindow.Active)
			GRAY_RadioWindow.Active.SpeakerSeeds++;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddList(array<SCR_GadgetComponent> items)
	{
		if (items)
		{
			foreach (SCR_GadgetComponent item : items)
				Added(item);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Added(SCR_GadgetComponent item)
	{
		SCR_RadioComponent radio = SCR_RadioComponent.Cast(item);
		if (radio && (radio.GetType() == EGadgetType.RADIO || radio.GetType() == EGadgetType.RADIO_BACKPACK))
			Watch(radio.GetRadioComponent());
	}

	//------------------------------------------------------------------------------------------------
	protected void Removed(SCR_GadgetComponent item)
	{
		SCR_RadioComponent radio = SCR_RadioComponent.Cast(item);
		if (radio)
			Forget(radio.GetRadioComponent());
	}

	//------------------------------------------------------------------------------------------------
	void SetVehicleRadios(BaseRadioComponent intercom, BaseRadioComponent rack, BaseRadioComponent aux = null)
	{
		if (m_Intercom != intercom)
		{
			Forget(m_Intercom);
			m_Intercom = intercom;
			Watch(intercom);
		}
		if (m_Rack != rack)
		{
			Forget(m_Rack);
			m_Rack = rack;
			Watch(rack);
		}
		if (m_Aux != aux)
		{
			Forget(m_Aux);
			m_Aux = aux;
			Watch(aux);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Watch(BaseRadioComponent radio)
	{
		if (!radio || m_aRadios.Contains(radio))
			return;
		m_aRadios.Insert(radio);
		radio.m_OnPowerChanged.Insert(Power);
		radio.m_OnEncryptionKeyChanged.Insert(Key);
		radio.m_OnTansceiverFrequencyChangedInvoker.Insert(Tune);
		m_iChecked = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Forget(BaseRadioComponent radio)
	{
		if (!m_aRadios.RemoveItem(radio))
			return;
		m_iChecked = 0;
		Unsubscribe(radio);
	}

	//------------------------------------------------------------------------------------------------
	protected void Unsubscribe(BaseRadioComponent radio)
	{
		if (!radio)
			return;
		radio.m_OnPowerChanged.Remove(Power);
		radio.m_OnEncryptionKeyChanged.Remove(Key);
		radio.m_OnTansceiverFrequencyChangedInvoker.Remove(Tune);
	}

	//------------------------------------------------------------------------------------------------
	protected void Power(bool powered)
	{
		m_iChecked = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Key(string key)
	{
		m_iChecked = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Tune(BaseTransceiver dial, int before, int after)
	{
		m_iChecked = 0;
	}

	//------------------------------------------------------------------------------------------------
	// A deleted gadget can disappear without a normal inventory transfer.
	void Visit(int pass)
	{
		LastPass = pass;
		if (!m_aRadios.Contains(null))
			return;
		for (int i = m_aRadios.Count() - 1; i >= 0; i--)
		{
			if (m_aRadios[i])
				continue;
			m_aRadios.Remove(i);
			m_iChecked = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	// One bit per physical source. Retuning a box or reusing its slot
	// leaves matches against every other box intact.
	void RecheckCrew()
	{
		m_iChecked = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Invalidate(int pathId)
	{
		m_iChecked &= ~(1 << (-pathId - 1));
	}

	bool CabinSpeaker(GRAY_RadioSpeaker source, IEntity body)
	{
		if (!source.Panel || !source.Cabin || !source.Cabin.SpeakerPTT || !source.Panel.HasManpack())
			return false;
		if (source.Matches(m_Aux) || (source.Matches(m_Rack) && (!Voice || Voice.GRAY_PluggedInto(m_Rack))))
			return false;
		return CompartmentAccessComponent.GetVehicleIn(body) == source.Anchor;
	}

	//------------------------------------------------------------------------------------------------
	bool Tuned(GRAY_RadioSpeaker source)
	{
		int bit = 1 << (-source.PathId - 1);
		if (!(m_iChecked & bit))
		{
			m_iChecked |= bit;
			if (source.AlreadyTuned(m_aRadios))
				m_iTuned |= bit;
			else
				m_iTuned &= ~bit;
			if (GRAY_RadioWindow.Active)
				GRAY_RadioWindow.Active.SpeakerChecks++;
		}
		return (m_iTuned & bit) != 0;
	}

	//------------------------------------------------------------------------------------------------
	void Stop()
	{
		if (Voice && Voice.GRAY_NearbyDials == this)
			Voice.GRAY_NearbyDials = null;
		if (Gadgets)
		{
			Gadgets.m_OnGadgetAdded.Remove(Added);
			Gadgets.m_OnGadgetRemoved.Remove(Removed);
		}
		foreach (BaseRadioComponent radio : m_aRadios)
			Unsubscribe(radio);
		m_aRadios.Clear();
	}
}

modded class SCR_VoNComponent
{
	GRAY_SpeakerDials GRAY_NearbyDials;
}

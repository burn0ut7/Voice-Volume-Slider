//! LS-671/VRC at J5 of one SARM. The switch and the two mechanical
//! settings are shared. Personal gain, ears and the circuit are independent.
class GRAY_ASIPSpeaker
{
	static const int PRESENT = 1;
	static const int SWITCH = 2;
	static const int OUT = 4;
	static const int LAMP = 8;

	static int Speaker(int state)
	{
		return (state >> 4) & 31;
	}

	static int Handset(int state)
	{
		return (state >> 9) & 31;
	}
}

//! The receiver and the LS controls share a datum. A fixed installation
//! owns this motion even while a player opens or closes the local view.
class GRAY_ASIPLSMotion
{
	protected int m_iCircuit = -1;
	protected vector m_At;
	protected vector m_End;

	bool Changed(int word)
	{
		if (m_iCircuit == word)
			return false;
		bool first = m_iCircuit < 0;
		m_iCircuit = word;
		float angle = 25;
		if (word & GRAY_ASIPSpeaker.SWITCH)
			angle = -25;
		int level = GRAY_ASIPSpeaker.Handset(word);
		float pull;
		if (word & GRAY_ASIPSpeaker.OUT)
		{
			pull = 1;
			level = GRAY_ASIPSpeaker.Speaker(word);
		}
		// The pointer never shortcuts across the stop between maximum
		// and minimum. The two gain settings persist when changing shafts.
		float turn = 270.0 * level / GRAY_ListenerSettings.MAX_DIAL_LEVEL - 135;
		m_End = Vector(angle, turn, pull);
		if (first)
			m_At = m_End;
		return true;
	}

	bool Moving()
	{
		return m_At != m_End;
	}

	void Advance(float dt)
	{
		for (int i; i < 3; ++i)
		{
			float amount = dt * 420;
			if (i == 2)
				amount = dt * 7;
			float delta = m_End[i] - m_At[i];
			if (Math.AbsFloat(delta) <= amount)
				m_At[i] = m_End[i];
			else
				m_At[i] = m_At[i] + Math.Clamp(delta, -amount, amount);
		}
	}

	void Apply(IEntity accessory, bool installed = false)
	{
		if (!accessory || accessory.IsDeleted())
			return;
		// The detachable handset installation has a different rig from the private preview.
		if (installed)
		{
			GRAY_ASIPFace.Joint(accessory, "i_ls_switch", Vector(0, 25 - m_At[0], 0));
			GRAY_ASIPFace.Joint(accessory, "i_ls_volume", Vector(0, 0, -m_At[1]), Vector(0, 0, 0.0033 * m_At[2]));
			float light;
			if (m_iCircuit & GRAY_ASIPSpeaker.LAMP)
				light = 0.00128;
			GRAY_ASIPFace.Joint(accessory, "i_ls_lamp", vector.Zero, Vector(0, 0, light));
			accessory.Update();
			return;
		}
		GRAY_ASIPFace.Joint(accessory, "i_ls_switch", Vector(0, 0, m_At[0]));
		GRAY_ASIPFace.Joint(accessory, "i_ls_volume", Vector(0, 0, m_At[1]), Vector(0, 0, -0.0042 * m_At[2]));
		vector lens;
		if (m_iCircuit & GRAY_ASIPSpeaker.LAMP)
			lens[2] = -0.00196;
		GRAY_ASIPFace.Joint(accessory, "i_ls_lamp", vector.Zero, lens);
		accessory.Update();
	}
}

modded class GRAY_RadioSpeaker
{
	// Also works through an open door when there is no seat endpoint.
	// Do not use the packed portable's aerial or create another transceiver.
	bool OpenLS(GRAY_RackUnit unit)
	{
		GRAY_ASIPMachine machine = unit.ASIPMachine();
		if (!machine || !unit.Live() || !machine.SpeakerOn() || unit.Network().IsEmpty() || unit.Network() == GRAY_SpectatorVoice.KEY)
			return false;
		Panel = unit;
		Kind = GRAY_SpeakerReceiver.RACK;
		Key = unit.Network();
		if (!PanelPosition())
			return false;
		SetOutput(unit.PanelLevel());
		Dial = unit.InstalledDial();
		if (Dial)
		{
			ReadHardware();
			Profile |= GRAY_RadioKit.SpeechMode(Dial, null) << 13;
			Dial = null;
		}
		else
		{
			int model = GRAY_RadioHardware.ASIP;
			int code = model;
			if (machine.Function() == GRAY_EASIPFunction.SQ_OFF)
				code = GRAY_RadioHardware.ASIP_NO_TONE;
			int issued = GRAY_RadioKit.Default().Issued(model, true);
			Fit = GRAY_RadioKit.Pack(machine.Milliwatts(), GRAY_RadioKit.Aerial(issued, model, true));
			Profile = Kind | 4 | GRAY_SpeakerReceiver.ModelBits(code) | (GRAY_ERadioOutput.HEADSET << 6);
		}
		Panel.SetSpeaker(this);
		GRAY_RadioSpeaker other = Panel.OtherSpeaker();
		if (other)
			other.CheckCarrier = true;
		return true;
	}
}

modded class GRAY_SpeakerNetwork
{
	// The server owns one slot per physical emitter, including unoccupied
	// vehicles. Reuse the existing audience, source limit and path ID pool.
	void SetLS(SCR_BaseGameMode mode, GRAY_RackUnit unit, bool active)
	{
		int occupied;
		for (int i = m_aSources.Count() - 1; i >= 0; --i)
		{
			GRAY_RadioSpeaker old = m_aSources[i];
			if (old.Panel != unit)
			{
				occupied |= 1 << (-old.PathId - 1);
				continue;
			}
			old.Close();
			m_aSources.Remove(i);
		}
		if (!active || m_aSources.Count() >= SOURCES)
			return;

		GRAY_RadioSpeaker source = new GRAY_RadioSpeaker();
		if (source.OpenLS(unit))
			Register(mode, source, occupied);
	}
}

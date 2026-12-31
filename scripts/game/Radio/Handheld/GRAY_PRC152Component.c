// The ten physical number keys also carry the printed menu shortcuts.
enum GRAY_E152Key
{
	ZERO, ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE,
	CLEAR, ENTER, LEFT, RIGHT, PRESET, VOLUME, SELECTOR, ANTENNA, PTT, MONITOR,
	PRE_PLUS, PRE_MINUS, VOL_PLUS, VOL_MINUS, LIGHT, CIPHER, GPS
}

[EntityEditorProps(category: "Voice Slider/Radio", description: "AN/PRC-152 handheld controls")]
class GRAY_PRC152ComponentClass : GRAY_PresetRadioComponentClass
{
}

//! A single VULOS receiver. Quick positions address memories 01-05. F recalls its own
//! preset from 01-99. Scan, an external tune and a saved memory are distinct states.
class GRAY_PRC152Component : GRAY_PresetRadioComponent
{
	static const int COUNT = 99;
	static const int NAME_LENGTH = 11;
	static const string KEYPAD_CHARACTERS = GRAY_PresetRadioComponent.CHARACTERS + "?";
	static const int POWER_LEVELS = 14;
	// Nominal milliwatts at 0..13 dB below 5 W. The marked 4 and 13 dB
	// positions use the same 2 W and 250 mW settings as MEDIUM and LOW.
	protected static const int POWER_MW[14] = {5000, 3972, 3155, 2506, 2000, 1581, 1256, 998, 792, 629, 500, 397, 315, 250};
	static const int SCAN = 6;
	static const int FRONT = 7;
	static const int ZEROIZE = 8;

	// Profile commands use the existing, held-item-validated player RPC.
	static const int FUNCTION_STEP = 15200;
	static const int CIPHER_STEP = 15201;
	static const int RX_ONLY = 15202;
	static const int SCAN_MEMBER = 15203;
	static const int TUNE = 15204;
	static const int DESCRIPTION = 15205;
	static const int SIMPLEX = 15206;
	static const int LISTEN_ONLY = 15207;

	[RplProp()]
	protected int m_iFunction = 1;
	[RplProp()]
	protected int m_iCipher;
	[RplProp()]
	protected int m_iFront;
	[RplProp()]
	protected ref array<int> m_aReceiveOnly = {};
	[RplProp()]
	protected ref array<int> m_aScanChanges = {};
	[RplProp()]
	protected ref array<string> m_aDescriptions = {};

	protected ref GRAY_PRC152Console m_Console;
	protected GRAY_PanelControl m_Selector;
	protected GRAY_PanelControl m_Cipher;
	protected GRAY_PanelControl m_Antenna;
	protected GRAY_PanelControl m_GPS;
	protected int m_iLastMotion;
	protected int m_iLastGPSMotion;
	protected int m_iShown = 1;
	protected int m_iViewCipher;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Link = new GRAY_PanelLink(this);
	}

	//------------------------------------------------------------------------------------------------
	int FunctionPosition()
	{
		if (!m_BaseRadioComp || !m_BaseRadioComp.IsPowered())
			return 0;
		if (m_iFunction == 0)
		{
			if (Selected() < 5)
				return Selected() + 1;
			return FRONT;
		}
		return m_iFunction;
	}

	//------------------------------------------------------------------------------------------------
	int CipherPosition()
	{
		if (m_bViewing)
			return m_iViewCipher;
		return m_iCipher;
	}

	//------------------------------------------------------------------------------------------------
	void ViewCipher(int position)
	{
		if (!m_bViewing)
			return;
		m_iViewCipher = position;
		if (m_Cipher)
			m_Cipher.SetAngle(CipherAngle(position));
	}

	//------------------------------------------------------------------------------------------------
	bool ReceiveOnly(int channel)
	{
		return m_aReceiveOnly.Contains(channel);
	}

	//------------------------------------------------------------------------------------------------
	bool InScan(int channel)
	{
		// The default scan plan follows the five quick presets. Save exceptions only.
		return (channel < 5) != m_aScanChanges.Contains(channel);
	}

	//------------------------------------------------------------------------------------------------
	bool HasAntenna()
	{
		return !m_Socket || m_Socket.Part();
	}

	//------------------------------------------------------------------------------------------------
	int AntennaMotion()
	{
		if (m_Socket)
			return m_Socket.Motion();
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	void Operate(int command, int index, int value = 0)
	{
		if (!m_bViewing)
			Request(command, index, value);
	}

	//------------------------------------------------------------------------------------------------
	override protected int NameWidth()
	{
		return NAME_LENGTH;
	}

	//------------------------------------------------------------------------------------------------
	override protected string NameCharacters()
	{
		return KEYPAD_CHARACTERS;
	}

	//------------------------------------------------------------------------------------------------
	string Description(int channel)
	{
		if (m_aDescriptions.IsIndexValid(channel))
			return m_aDescriptions[channel];
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	void SetDescription(int channel, string text)
	{
		Request(DESCRIPTION, channel, 0, text);
	}

	//------------------------------------------------------------------------------------------------
	static int UserPower(int attenuation)
	{
		return POWER_MW[Math.ClampInt(attenuation, 0, POWER_LEVELS - 1)];
	}

	//------------------------------------------------------------------------------------------------
	static int Attenuation(int mw)
	{
		for (int i; i < POWER_LEVELS; i++)
		{
			if (POWER_MW[i] == mw)
				return i;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool AcceptsPower(int mw)
	{
		return Attenuation(mw) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	protected override int MemoryCount()
	{
		return COUNT;
	}

	protected override void StartOnMemory(int index)
	{
		m_iFront = index;
		m_iFunction = FRONT;
		LoadPreset(index);
	}

	override bool CanRecall()
	{
		int position = FunctionPosition();
		return !CipherPosition() && (position == FRONT || (position >= 1 && position <= 5));
	}

	override string WheelPosition()
	{
		return "CH " + (Selected() + 1).ToString(2);
	}

	override bool Grouped()
	{
		return false;
	}

	override void Recall(int step, bool group)
	{
		if (group || !Replication.IsServer() || (step != -1 && step != 1) || !CanRecall())
			return;
		int position = FunctionPosition();
		if (position != FRONT)
		{
			// Never step into OFF, SCAN or ZEROIZE from the menu.
			if (position + step >= 1 && position + step <= 5)
				ChangeFunction(step);
			return;
		}
		m_iFront = (m_iFront + step + COUNT) % COUNT;
		LoadPreset(m_iFront);
		Replication.BumpMe();
	}

	protected void LoadPreset(int index)
	{
		m_iSlot = index;
		TuneMemory();
	}

	//------------------------------------------------------------------------------------------------
	protected bool ChangeFunction(int step)
	{
		if (!step || step < -4 || step > 4)
			return false;
		int position = FunctionPosition();
		int next = Math.ClampInt(position + step, 0, ZEROIZE);
		if (next == position)
			return true;
		m_iFunction = next;
		if (!next)
			m_BaseRadioComp.SetPower(false);
		else
		{
			if (!m_BaseRadioComp.IsPowered())
				m_BaseRadioComp.SetPower(true);
			if (next <= 5)
				LoadPreset(next - 1);
			else if (next == FRONT)
				LoadPreset(m_iFront);
		}
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Mark(array<int> values, int channel, bool present)
	{
		int found = values.Find(channel);
		if (found == -1 && present)
			values.Insert(channel);
		else if (found != -1 && !present)
			values.Remove(found);
	}

	//------------------------------------------------------------------------------------------------
	override bool ApplyCommand(SCR_PlayerController pc, int command, int index, int value, string label)
	{
		if (command < GRAY_EPanelCommand.PRESET)
			return super.ApplyCommand(pc, command, index, value, label);
		if (!Replication.IsServer() || !HeldBy(pc) || !Dial())
			return false;

		if (command == FUNCTION_STEP)
			return ChangeFunction(index);
		if (command == CIPHER_STEP)
		{
			if (!index || index < -4 || index > 4)
				return false;
			m_iCipher = Math.ClampInt(m_iCipher + index, 0, 2);
			Replication.BumpMe();
			return true;
		}

		if (FunctionPosition() != FRONT || m_iCipher != 0)
			return false;
		if (command == GRAY_EPanelCommand.STEP)
		{
			if (!index || index < -4 || index > 4)
				return false;
			index = (m_iFront + index + COUNT) % COUNT;
			command = GRAY_EPanelCommand.PRESET;
		}
		if (index < 0 || index >= COUNT)
			return false;
		switch (command)
		{
			case GRAY_EPanelCommand.PRESET:
				m_iFront = index;
				LoadPreset(index);
				break;
			case TUNE:
			{
				// The live dial is temporary. Recalling this same preset will restore its saved kHz.
				BaseTransceiver dial = Dial();
				if (index != Channel() || !GRAY_FrequencyEntry.OnDial(value, dial.GetMinFrequency(), dial.GetMaxFrequency(), dial.GetFrequencyResolution()))
					return false;
				dial.SetFrequency(value);
				return true;
			}
			case SCAN_MEMBER:
				if (value < 0 || value > 1)
					return false;
				if (!value && InScan(index))
				{
					bool other;
					for (int i; i < COUNT; i++)
					{
						if (i != index && InScan(i))
						{
							other = true;
							break;
						}
					}
					if (!other)
						return false;
				}
				Mark(m_aScanChanges, index, (index < 5) != (value == 1));
				break;
			case RX_ONLY:
				if (value < 0 || value > 1)
					return false;
				Mark(m_aReceiveOnly, index, value == 1);
				break;
			case SIMPLEX:
			case LISTEN_ONLY:
			{
				// The last ENT commits both fields. A rejected frequency can never
				// enable transmission or pull the user off a manual tune.
				bool listening = index == Channel() && Dial().GetFrequency() == Frequency(index);
				if (!StoreChannel(index, value, Power(index), ChannelName(index)))
					return false;
				Mark(m_aReceiveOnly, index, command == LISTEN_ONLY);
				if (listening)
					Dial().SetFrequency(value);
				break;
			}
			case DESCRIPTION:
			{
				if (!NameValid(label, NAME_LENGTH, true))
					return false;
				if (m_aDescriptions.Count() <= index)
					m_aDescriptions.Resize(index + 1);
				m_aDescriptions[index] = label.Trim();
				break;
			}
			case GRAY_EPanelCommand.FREQUENCY:
			case GRAY_EPanelCommand.NAME:
			case GRAY_EPanelCommand.POWER:
			case GRAY_EPanelCommand.SQUELCH:
				return super.ApplyCommand(pc, command, index, value, label);
			default:
				return false;
		}
		Replication.BumpMe();
		return true;
	}


	//------------------------------------------------------------------------------------------------
	override bool PrepareTransmit()
	{
		if (m_bViewing || !FunctionPosition() || FunctionPosition() == ZEROIZE || m_iCipher || ReceiveOnly(Channel()))
			return false;
		return !m_Console || m_Console.PrepareTransmit();
	}

	//------------------------------------------------------------------------------------------------
	override int TransmitTimeout()
	{
		if (m_Console && !m_bViewing)
			return m_Console.TransmitTimeout();
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	override void TellTimeout()
	{
		if (m_Console && !m_bViewing)
			m_Console.Notify(GRAY_E152Notice.TIMEOUT);
	}

	//------------------------------------------------------------------------------------------------
	override int LiveChannel(int khz)
	{
		if (m_Console && !m_bViewing)
		{
			int scanned = m_Console.ScannedChannel(khz);
			if (scanned >= 0)
				return scanned;
		}
		return super.LiveChannel(khz);
	}

	//------------------------------------------------------------------------------------------------
	override bool ReceptionBlocked()
	{
		return m_iCipher != 0 || m_iFunction == ZEROIZE || (!m_bViewing && m_Console && m_Console.Programming());
	}

	//------------------------------------------------------------------------------------------------
	override string PanelSnapshot()
	{
		if (!m_Console || m_bViewing)
			return string.Empty;
		return m_Console.Snapshot();
	}

	//------------------------------------------------------------------------------------------------
	override bool ValidPanel(string data)
	{
		if (m_Link && m_Link.MatchesSaved(data))
			return true;
		return GRAY_PRC152Console.ValidSnapshot(data);
	}

	//------------------------------------------------------------------------------------------------
	override bool PanelKeyValid(int key)
	{
		return key == -1 || (key >= GRAY_E152Key.ZERO && key <= GRAY_E152Key.PRESET)
			|| (key >= GRAY_E152Key.PTT && key <= GRAY_E152Key.PRE_MINUS) || key == GRAY_E152Key.LIGHT;
	}

	//------------------------------------------------------------------------------------------------
	override int PanelSelector()
	{
		if (m_bViewing)
			return m_iShown;
		return FunctionPosition();
	}

	//------------------------------------------------------------------------------------------------
	override void RestorePanel(string data, bool viewing)
	{
		if (m_Console && m_bViewing == viewing)
			m_Console.Restore(data, viewing);
	}

	//------------------------------------------------------------------------------------------------
	protected float SelectorAngle(int detent)
	{
		return -36 * (detent - SCAN);
	}

	//------------------------------------------------------------------------------------------------
	protected float CipherAngle(int detent)
	{
		// The white end rests on CT. From above, LD and PT run counterclockwise.
		return 45 * (2 - detent);
	}

	//------------------------------------------------------------------------------------------------
	override protected void ShowSelector(int selector)
	{
		m_iShown = Math.ClampInt(selector, 0, ZEROIZE);
		if (m_Selector)
			m_Selector.SetAngle(SelectorAngle(m_iShown));
		if (m_Cipher)
			m_Cipher.SetAngle(CipherAngle(CipherPosition()));
		if (m_bViewing && m_Console)
			m_Console.RefreshView();
	}

	//------------------------------------------------------------------------------------------------
	override protected GRAY_RadioSurface CreateDisplay()
	{
		return new GRAY_PRC152LCD();
	}

	//------------------------------------------------------------------------------------------------
	override protected void StartDisplay()
	{
		if (!m_Console)
			m_Console = new GRAY_PRC152Console(this);
		m_iViewCipher = m_iCipher;
		ShowSelector(FunctionPosition());
		m_Console.Open(GRAY_PRC152LCD.Cast(m_Display), m_bViewing);
	}

	//------------------------------------------------------------------------------------------------
	override protected void StopDisplay()
	{
		if (m_Console)
			m_Console.Close();
		if (m_bViewing)
			m_Console = null;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool PanelBlocked()
	{
		return super.PanelBlocked() || (m_Console && m_Console.WheelOpen());
	}

	//------------------------------------------------------------------------------------------------
	// The asset-specific subclass owns the actual bone names, hit planes and slot geometry.
	protected void UpdateGeometry(float dt, bool inspecting)
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void FocusFitting(GRAY_PanelControl fitting, int motion, int previous, bool installed)
	{
		if (!fitting || motion == previous)
			return;
		if (motion < 0)
			m_Panel.Present("0 74 0", fitting);
		else if (previous > 0 && installed && m_Selector)
			m_Panel.Present(vector.Zero, m_Selector);
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateDisplay(float dt, bool inspecting)
	{
		if (m_bViewing || !m_Console)
			return;
		m_Console.Tick(inspecting);
		ShowSelector(FunctionPosition());
		int motion = AntennaMotion();
		int gpsMotion = GPSMotion();
		if (inspecting)
		{
			if (motion != m_iLastMotion)
				FocusFitting(m_Antenna, motion, m_iLastMotion, HasAntenna());
			if (gpsMotion != m_iLastGPSMotion)
				FocusFitting(m_GPS, gpsMotion, m_iLastGPSMotion, GPS() != null);
		}
		m_iLastMotion = motion;
		m_iLastGPSMotion = gpsMotion;
		UpdateGeometry(dt, inspecting);
	}

	//------------------------------------------------------------------------------------------------
	override void CommandFailed(int command)
	{
		if (!m_Console || m_bViewing)
			return;
		if (command == GRAY_EPanelCommand.UNSCREW || command == GRAY_EPanelCommand.DETACH_GPS)
			m_Console.Notify(GRAY_E152Notice.POUCH);
		else if (command == GRAY_EPanelCommand.ATTACH_GPS)
			m_Console.Notify(GRAY_E152Notice.NO_GPS);
		else if (command == GRAY_EPanelCommand.ATTACH || command == GRAY_EPanelCommand.ATTACH_SHORT)
			m_Console.Notify(GRAY_E152Notice.SPARE);
		else
			m_Console.Notify(GRAY_E152Notice.REJECTED);
	}

	//------------------------------------------------------------------------------------------------
	override void PanelEvent(int id, GRAY_EPanelEvent phase, vector uv, int delta)
	{
		if (m_bViewing || !m_Console)
			return;
		if (m_Link && id != GRAY_E152Key.VOLUME && id != GRAY_E152Key.VOL_PLUS && id != GRAY_E152Key.VOL_MINUS)
		{
			if (id == GRAY_E152Key.PRESET)
				m_Link.Control(id, phase, delta);
			else if (PanelKeyValid(id))
				m_Link.Control(id, phase);
			else
				m_Link.Control(-1, phase);
		}
		if (id == GRAY_E152Key.ANTENNA || id == GRAY_E152Key.GPS)
		{
			if (phase != GRAY_EPanelEvent.PRESS && phase != GRAY_EPanelEvent.TURN)
				return;
			if (AntennaMotion() || GPSMotion())
				return;
			if (id == GRAY_E152Key.ANTENNA)
				OperateSocket(delta < 0);
			else if (m_GPS)
				RequestGPS();
			return;
		}
		m_Console.Input(id, phase, delta);
	}
}

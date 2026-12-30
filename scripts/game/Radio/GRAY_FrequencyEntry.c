// The wheel takes relative steps. Keep digits local until a complete
// frequency can be applied to the same radio in one tuning operation.
class GRAY_FrequencyEntry
{
	protected static const string DIGITS = "0123456789";

	// Keep the stock label for 100 kHz stops. Preserve exact kHz on finer grids.
	static string TunedMHz(int khz, bool precise = false)
	{
		if (precise || khz % 100 != 0)
		{
			int whole = khz / 1000;
			return whole.ToString() + "." + (khz % 1000).ToString(3);
		}
		float mhz = khz * 0.001;
		return mhz.ToString(3, 1);
	}

	//------------------------------------------------------------------------------------------------
	// Wide sets use three whole digits (150125 = 150.125, 032025 = 32.025).
	// Explicit decimals work at either width. Shared racks retain their two-digit shorthand.
	static string Display(string typed, int maximum = 0, bool rack = false)
	{
		int whole = 2;
		if (maximum >= 100000 && !rack)
			whole = 3;
		if (typed.Length() <= whole || typed.Contains("."))
			return typed;
		return typed.Substring(0, whole) + "." + typed.Substring(whole, typed.Length() - whole);
	}

	//------------------------------------------------------------------------------------------------
	static bool OnDial(int khz, int minimum, int maximum, int step)
	{
		return step > 0 && khz > 0 && khz >= minimum && khz <= maximum && (khz - minimum) % step == 0;
	}

	//------------------------------------------------------------------------------------------------
	// The wheel displays squads in frequency order, but the native action
	// takes the first matching group in registration order. Two groups on
	// the same net can trap that search. Build one stop per tunable net.
	static int NextChannel(BaseTransceiver dial, array<SCR_AIGroup> groups, int faction, int current, int modifier)
	{
		if (!dial || (modifier != -1 && modifier != 1))
			return 0;

		int minimum = dial.GetMinFrequency();
		int maximum = dial.GetMaxFrequency();
		int step = dial.GetFrequencyResolution();
		array<int> channels = {};
		if (groups)
		{
			foreach (SCR_AIGroup group : groups)
			{
				if (!group)
					continue;
				int khz = group.GetRadioFrequency();
				if (khz != faction && OnDial(khz, minimum, maximum, step) && !channels.Contains(khz))
					channels.Insert(khz);
			}
		}

		channels.Sort();
		// Q (-1) advances from faction to the first group. E reverses.
		// Keep the native first-group landing from a manually tuned dial.
		if (OnDial(faction, minimum, maximum, step))
			channels.Insert(faction);
		int count = channels.Count();
		if (!count)
			return 0;
		int index = channels.Find(current);
		if (index < 0)
			return channels[0];
		return channels[(index + count - modifier) % count];
	}

	//------------------------------------------------------------------------------------------------
	// Convert MHz using integer kHz so validation is exact on the dial grid.
	static int Kilohertz(string typed, int minimum, int maximum, int step, bool rack = false)
	{
		if (typed.IsEmpty() || typed.Length() > 7)
			return 0;
		string mhz = Display(typed, maximum, rack);
		int point = mhz.IndexOf(".");
		int decimals;
		if (point >= 0)
		{
			decimals = mhz.Length() - point - 1;
			if (point == 0 || point > 3 || decimals == 0 || decimals > 3)
				return 0;
			mhz.Replace(".", "");
			if (mhz.Length() != point + decimals)
				return 0;
		}
		for (int digit; digit < mhz.Length(); digit++)
		{
			if (DIGITS.IndexOf(mhz.Substring(digit, 1)) < 0)
				return 0;
		}
		int khz = mhz.ToInt();
		for (int i = decimals; i < 3; i++)
			khz *= 10;
		if (!OnDial(khz, minimum, maximum, step))
			return 0;
		return khz;
	}
}

modded class SCR_VONEntryRadio
{
	//------------------------------------------------------------------------------------------------
	protected ref GRAY_WheelControls m_GRAYControls;

	GRAY_WheelControls GRAY_Controls()
	{
		if (!m_RadioTransceiver || !m_RadioTransceiver.GetRadio())
			return null;
		if (!m_GRAYControls || m_GRAYControls.Dial != m_RadioTransceiver)
			m_GRAYControls = new GRAY_WheelControls(m_RadioTransceiver);
		return m_GRAYControls;
	}

	protected GRAY_ASIPConsole m_GRAYASIP;

	override void Update()
	{
		if (m_GRAYASIP && m_RadioTransceiver && m_GRAYASIP.Dial() == m_RadioTransceiver)
		{
			m_iFrequency = m_RadioTransceiver.GetFrequency();
			SetChannelText(m_GRAYASIP.WheelLabel());
			if (m_GRAYASIP.Controls() & GRAY_ASIPSet.EMPTY)
				SetFrequencyTextOverwrite("NOCALL");
			else
				SetFrequencyTextOverwrite(GRAY_FrequencyEntry.TunedMHz(m_iFrequency) + " " + LABEL_FREQUENCY_UNITS);
		}
		super.Update();
	}

	override void AdjustEntryModif(int modifier)
	{
		// The native dial has a 5 kHz resolution for offsets. Normal tuning
		// advances 25 kHz, otherwise the first wheel step would round back.
		GRAY_WheelControls controls = GRAY_Controls();
		if (!controls)
			return;
		m_GRAYASIP = controls.ASIP;
		if (m_GRAYASIP)
		{
			// Native InitEntry requests a zero-step read. It needs the frequency
			// immediately but must never reprogram a new, empty or offset memory.
			if (!modifier)
			{
				m_GRAYASIP.Watch(this);
				m_iFrequency = m_RadioTransceiver.GetFrequency();
				m_sText = GRAY_FrequencyEntry.TunedMHz(m_iFrequency) + " " + LABEL_FREQUENCY_UNITS;
				return;
			}
			SCR_PlayerController operatorPC = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (IsUsable() && operatorPC && operatorPC.GRAY_CanTune(m_RadioTransceiver))
			{
				int carrier = GRAY_ASIPSet.DialStep(m_iFrequency) + GRAY_ASIPSet.STEP_KHZ * modifier;
				if (carrier > GRAY_ASIPSet.MAX_KHZ)
					carrier = GRAY_ASIPSet.MIN_KHZ;
				else if (carrier < GRAY_ASIPSet.MIN_KHZ)
					carrier = GRAY_ASIPSet.MAX_KHZ;
				GRAY_TuneTo(carrier);
			}
			return;
		}
		// Menu creation also visits every ordinary and fixed-channel set.
		// Read the live value without firing a SetFrequency callback.
		if (!modifier)
		{
			m_iFrequency = m_RadioTransceiver.GetFrequency();
			m_sText = GRAY_FrequencyEntry.TunedMHz(m_iFrequency, m_RadioTransceiver.GetFrequencyResolution() % 100 != 0) + " " + LABEL_FREQUENCY_UNITS;
			return;
		}
		if (controls.Groups())
		{
			controls.Recall(this, modifier);
			return;
		}
		GRAY_ChannelRadioComponent channels = controls.Plan;
		if (!channels)
		{
			super.AdjustEntryModif(modifier);
			return;
		}
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (modifier && IsUsable() && pc && pc.GRAY_CanTune(m_RadioTransceiver))
		{
			int next = channels.WheelFrequency(m_iFrequency, modifier);
			if (next)
				GRAY_TuneTo(next);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The menu calls AdjustEntry on the hovered dial, independently of
	// the active PTT selection. Read its cached kHz while replication catches up.
	override void AdjustEntry(int modifier)
	{
		GRAY_WheelControls controls = GRAY_Controls();
		if (!controls)
			return;
		if (controls.ASIP || controls.Groups())
		{
			controls.Recall(this, Math.ClampInt(modifier, -1, 1));
			return;
		}
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!IsUsable() || !pc || !pc.GRAY_CanTune(m_RadioTransceiver))
			return;

		if (controls.Plan)
		{
			AdjustEntryModif(modifier);
			return;
		}

		SCR_GroupsManagerComponent manager = SCR_GroupsManagerComponent.GetInstance();
		SCR_FactionManager factions = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!manager || !factions)
			return;
		SCR_Faction faction = SCR_Faction.Cast(factions.GetLocalPlayerFaction());
		if (!faction)
			return;

		int next = GRAY_FrequencyEntry.NextChannel(m_RadioTransceiver, manager.GetPlayableGroupsByFaction(faction),
			faction.GetFactionRadioFrequency(), m_iFrequency, modifier);
		if (next && next != m_iFrequency)
			GRAY_TuneTo(next, true);
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_PreviewTuning(string mhz)
	{
		SCR_VONEntryComponent row = SCR_VONEntryComponent.Cast(m_EntryComponent);
		if (row)
			row.SetFrequencyText(mhz + "_ " + LABEL_FREQUENCY_UNITS);
	}

	//------------------------------------------------------------------------------------------------
	// Like native AdjustEntryModif, update the cached value before the
	// replicated dial catches up. Rack wheel steps can be coarser than 1 kHz.
	void GRAY_TuneTo(int khz, bool cycle = false)
	{
		m_iFrequency = khz;
		m_RadioTransceiver.SetFrequency(khz);
		m_sText = GRAY_FrequencyEntry.TunedMHz(khz, m_RadioTransceiver.GetFrequencyResolution() % 100 != 0) + " " + LABEL_FREQUENCY_UNITS;
		SetChannelText(SCR_VONMenu.GetKnownChannel(khz));
		if (cycle)
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_RADIO_FREQUENCY_CYCLE);
		else
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_RADIO_CHANGEFREQUENCY);
	}
}

[BaseContainerProps()]
modded class SCR_VONMenu
{
	// A valid whole MHz entry can also be the start of a longer frequency.
	protected static const int GRAY_WHOLE_MHZ_WAIT_MS = 750;
	protected static const int GRAY_ENTRY_WAIT_MS = 1300;
	protected static const ref array<string> GRAY_TUNING_KEYS = {
		"GRAY_Tune0", "GRAY_Tune1", "GRAY_Tune2", "GRAY_Tune3", "GRAY_Tune4",
		"GRAY_Tune5", "GRAY_Tune6", "GRAY_Tune7", "GRAY_Tune8", "GRAY_Tune9",
		"GRAY_TunePoint", "GRAY_TuneBack", "GRAY_TuneConfirm"
	};

	protected SCR_VONEntryRadio m_GRAYTyping;
	protected SCR_VONEntryRadio m_GRAYTurnedBox;
	protected string m_sGRAYFrequency;
	protected int m_iGRAYOriginalKHz;

	//------------------------------------------------------------------------------------------------
	override protected void OnOpenMenu(SCR_SelectionMenu menu)
	{
		super.OnOpenMenu(menu);
		InputManager input = GetGame().GetInputManager();
		foreach (string action : GRAY_TUNING_KEYS)
			input.AddActionListener(action, EActionTrigger.DOWN, GRAY_FrequencyKey);
		menu.GetOnSelect().Insert(GRAY_TuningSelection);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCloseMenu(SCR_SelectionMenu menu)
	{
		InputManager input = GetGame().GetInputManager();
		foreach (string action : GRAY_TUNING_KEYS)
			input.RemoveActionListener(action, EActionTrigger.DOWN, GRAY_FrequencyKey);
		menu.GetOnSelect().Remove(GRAY_TuningSelection);
		GRAY_FinishTuning();
		super.OnCloseMenu(menu);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_TuningSelection(SCR_SelectionMenu menu, SCR_SelectionMenuEntry entry, int id)
	{
		if (m_GRAYTyping && m_GRAYTyping != entry)
			GRAY_ResetTuning();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnAdjustEntry(int input, bool isModif)
	{
		// Use the native cycle binding (including rebinds and repeat) and
		// the same Ctrl state as the numbered shortcuts. Consume it once.
		GRAY_AdjustWheel(input, isModif, GetGame().GetInputManager().GetActionTriggered("GRAY_AssignPTT"));
	}

	protected void GRAY_AdjustWheel(int input, bool wheel, bool ctrl)
	{
		if (!m_RadialMenu || !m_RadialMenu.IsOpened() || m_bIsDisabled || !input)
			return;
		SCR_VONEntryRadio row = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		if (!row)
		{
			if (!ctrl)
				super.OnAdjustEntry(input, wheel);
			return;
		}
		GRAY_WheelControls controls = row.GRAY_Controls();
		if (!controls || row != m_SelectedEntry || !row.IsUsable())
			return;
		// Ctrl + wheel belongs to the existing volume actions.
		if (ctrl && (wheel || !controls.Channels()))
			return;
		if (m_GRAYTyping)
			GRAY_ResetTuning();
		if (!ctrl && controls.MHz())
		{
			super.OnAdjustEntry(input, wheel);
			return;
		}
		m_Display.SetFrequenciesVisible(false);
		m_FrequencyListTimer = 0;
		if (controls.Intercom())
			m_GRAYTurnedBox = row;
		if (ctrl)
			controls.Recall(row, input, true);
		else if (wheel)
			row.AdjustEntryModif(input);
		else
			row.AdjustEntry(input);
		row.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_ResetTuning()
	{
		GetGame().GetCallqueue().Remove(GRAY_FinishTuning);
		SCR_VONEntryRadio entry = m_GRAYTyping;
		m_GRAYTyping = null;
		m_sGRAYFrequency = string.Empty;
		if (entry && entry.GetTransceiver() && entry.GetTransceiver().GetRadio())
			entry.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_VONEntryRadio GRAY_TuningTarget()
	{
		if (!m_RadialMenu || m_bIsDisabled)
			return null;
		SCR_VONEntryRadio entry = SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry());
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!entry || !entry.GRAY_Controls() || !entry.GRAY_Controls().MHz() || entry != m_SelectedEntry || !entry.IsUsable() || !pc || !pc.GRAY_CanTune(entry.GetTransceiver()))
			return null;
		return entry;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_FrequencyKey(float value, EActionTrigger reason, string actionName)
	{
		if (!m_RadialMenu || !m_RadialMenu.IsOpened())
			return;
		if (GetGame().GetInputManager().GetActionTriggered("GRAY_AssignPTT"))
		{
			int slot = GRAY_TUNING_KEYS.Find(actionName);
			if (m_GRAYTyping)
				GRAY_ResetTuning();
			if (slot >= 1 && slot <= 5 && m_VONController && !m_bIsDisabled)
				m_VONController.GRAY_AssignPTT(SCR_VONEntryRadio.Cast(m_RadialMenu.GetSelectionEntry()), slot);
			return;
		}
		SCR_VONEntryRadio entry = GRAY_TuningTarget();
		if (!m_sGRAYFrequency.IsEmpty() && (!entry || m_GRAYTyping != entry || entry.GetTransceiver().GetFrequency() != m_iGRAYOriginalKHz))
			GRAY_ResetTuning();
		if (!entry)
			return;

		if (actionName == "GRAY_TuneConfirm")
		{
			if (m_GRAYTyping)
				GRAY_FinishTuning();
			return;
		}

		int key = GRAY_TUNING_KEYS.Find(actionName);
		if (key < 0)
			return;
		int length = m_sGRAYFrequency.Length();
		if (actionName == "GRAY_TuneBack")
		{
			if (length <= 1)
			{
				GRAY_ResetTuning();
				return;
			}
			m_sGRAYFrequency = m_sGRAYFrequency.Substring(0, length - 1);
		}
		else if (actionName == "GRAY_TunePoint")
		{
			if (!length || length > 3 || m_sGRAYFrequency.Contains("."))
				return;
			m_sGRAYFrequency += ".";
		}
		else
		{
			if (length >= 7)
				return;
			m_sGRAYFrequency += key.ToString();
		}

		m_GRAYTyping = entry;
		BaseTransceiver dial = entry.GetTransceiver();
		m_iGRAYOriginalKHz = dial.GetFrequency();
		bool rack = GRAY_VehicleEndpoint.From(dial) != null;
		string mhz = GRAY_FrequencyEntry.Display(m_sGRAYFrequency, dial.GetMaxFrequency(), rack);
		int point = mhz.IndexOf(".");
		int step = dial.GetFrequencyResolution();
		int decimals = mhz.Length() - point - 1;
		if (point >= 0 && (decimals >= 3 || (step % 100 == 0 && decimals >= 1) || (step % 10 == 0 && decimals >= 2)))
		{
			GRAY_FinishTuning();
			return;
		}
		entry.GRAY_PreviewTuning(mhz);
		GetGame().GetCallqueue().Remove(GRAY_FinishTuning);
		int delay = GRAY_ENTRY_WAIT_MS;
		if (point < 0 && mhz.Length() >= 2 && GRAY_FrequencyEntry.OnDial(mhz.ToInt() * 1000, dial.GetMinFrequency(), dial.GetMaxFrequency(), step))
			delay = GRAY_WHOLE_MHZ_WAIT_MS;
		GetGame().GetCallqueue().CallLater(GRAY_FinishTuning, delay);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_FinishTuning()
	{
		if (!m_GRAYTyping || m_GRAYTyping != GRAY_TuningTarget() || m_GRAYTyping.GetTransceiver().GetFrequency() != m_iGRAYOriginalKHz)
		{
			GRAY_ResetTuning();
			return;
		}

		BaseTransceiver dial = m_GRAYTyping.GetTransceiver();
		bool rack = GRAY_VehicleEndpoint.From(dial) != null;
		int khz = GRAY_FrequencyEntry.Kilohertz(m_sGRAYFrequency, dial.GetMinFrequency(), dial.GetMaxFrequency(), dial.GetFrequencyResolution(), rack);
		if (khz > 0 && (!GRAY_ASIPConsole.From(dial) || GRAY_ASIPSet.Valid(khz)))
		{
			m_GRAYTyping.GRAY_TuneTo(khz);
			if (m_Display && m_RadialMenu.IsOpened())
				m_Display.UpdateFrequencyList(m_GRAYTyping);
		}
		else
			SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_RADIO_CHANGEFREQUENCY_ERROR);
		GRAY_ResetTuning();
	}
}

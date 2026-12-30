// The stock change invoker supplies only the widget, while the stock handler
// also expects a sound flag. Adapt just our listener controls to the native event.
modded class SCR_SliderComponent
{
	void GRAY_BindListenerControl()
	{
		if (!m_Handler)
			return;
		SetMax(GRAY_ListenerSettings.MAX_PERCENT * 0.01);
		m_Handler.GetOnChange().Remove(OnValueChanged);
		m_Handler.GetOnChange().Insert(GRAY_ListenerChanged);
	}

	protected void GRAY_ListenerChanged(Widget widget)
	{
		OnValueChanged(widget, false);
	}
}

// Old profiles have a ModuleGameSettings entry. Read it once and edit
// a detached copy. Writing a mod class into the shared settings breaks
// deserialization of that entry when returning to an unmodded menu.
class GRAY_VoiceBoost : ModuleGameSettings
{
	[Attribute(defvalue: "1", uiwidget: UIWidgets.Slider, params: "1 2 0.01")]
	float ExtraGain;

	protected static ref Resource s_Edit;

	protected static BaseContainer Legacy()
	{
		UserSettings settings = GetGame().GetGameUserSettings();
		if (!settings)
			return null;
		return settings.GetModule("GRAY_VoiceBoost");
	}

	//------------------------------------------------------------------------------------------------
	static void ClearLegacy()
	{
		BaseContainer old = Legacy();
		float gain;
		if (old && old.Get("ExtraGain", gain) && gain > 1)
			old.ClearVariable("ExtraGain");
	}

	//------------------------------------------------------------------------------------------------
	static BaseContainer Module()
	{
		if (s_Edit)
			return s_Edit.GetResource().ToBaseContainer();
		BaseContainer old = Legacy();
		if (!old)
			return null;
		Resource copy = BaseContainerTools.CloneContainer(old);
		if (!copy || !copy.GetResource())
			return null;
		BaseContainer edit = copy.GetResource().ToBaseContainer();
		if (!edit || edit == old)
			return null;
		s_Edit = copy;
		GRAY_ListenerSettings local = GRAY_ListenerSettings.Get();
		float legacyGain;
		if (local.ExtraGain > 0)
			edit.Set("ExtraGain", local.ExtraGain);
		else if (old.Get("ExtraGain", legacyGain) && legacyGain > 1)
		{
			local.ExtraGain = Math.Clamp(legacyGain, 1, 2);
			local.Save();
		}
		return edit;
	}

	static float Factor(float value, float ceiling)
	{
		if (ceiling <= 0 || value <= ceiling)
			return 1;
		return Math.Clamp(value / ceiling, 1, 2);
	}

	static float Current()
	{
		UserSettings settings = GetGame().GetEngineUserSettings();
		if (!settings)
			return 1;
		return Read(settings.GetModule("AudioSettings"), Module());
	}

	static float Read(BaseContainer audio, BaseContainer extra)
	{
		float gain;
		if (!extra || !extra.Get("ExtraGain", gain) || gain <= 1)
			return 1;

		float value, low, high, step;
		if (!audio || !audio.Get("VolumeVoiceChat", value))
			return 1;
		int item = audio.GetVarIndex("VolumeVoiceChat");
		if (item < 0 || audio.GetLimits(item, low, high, step) != 3 || low != 0 || high <= 0 || step <= 0 || !float.AlmostEqual(value, high))
			return 1;
		return Math.Clamp(gain, 1, 2);
	}
}

// Retain stock VOIP limits and step size for the native half of the row.
// SetValue refreshes the display. Only GetOnChangedFinal commits a drag.
class GRAY_VoiceBinding : SCR_SettingBindingEngine
{
	protected BaseContainer m_Boost;

	// Keep the engine binding's constructor signature. Its base constructors
	// populate m_Setting and m_iItem before the control loads.
	void GRAY_VoiceBinding(string module, string name, string widgetName, string subModule = string.Empty)
	{
	}

	override protected SCR_SliderComponent InitSlider(SCR_WLibComponentBase comp, bool addEntryChangedEventHandler)
	{
		SCR_SliderComponent slider = super.InitSlider(comp, addEntryChangedEventHandler);
		m_Boost = null;
		if (slider && m_bHasLimits && m_fMin == 0 && m_fMax > 0 && m_fStep > 0
			&& float.AlmostEqual(m_fMax * slider.GetShownValueMultiplier(), 100)
			&& GRAY_Features.Enabled(GRAY_Features.VOLUME_CONTROLS))
			m_Boost = GRAY_VoiceBoost.Module();
		if (!m_Boost)
			return slider;

		slider.SetMax(2 * m_fMax);
		float gain = GRAY_VoiceBoost.Read(m_Setting, m_Boost);
		if (gain > 1)
			slider.SetValue(gain * m_fMax, false);
		return slider;
	}

	override protected void OnSliderChanged(SCR_WLibComponentBase comp, float value)
	{
		if (m_Boost && GRAY_Features.Enabled(GRAY_Features.VOLUME_CONTROLS))
		{
			float previous;
			float gain = GRAY_VoiceBoost.Factor(value, m_fMax);
			if (m_Boost.Get("ExtraGain", previous) && !float.AlmostEqual(previous, gain))
			{
				m_Boost.Set("ExtraGain", gain);
				if (m_Boost == GRAY_VoiceBoost.Module())
				{
					GRAY_ListenerSettings.Get().ExtraGain = gain;
					GRAY_ListenerSettings.Get().QueueSave();
				}
			}
		}
		// The base handler notifies the game and analytics after both values agree.
		if (m_bHasLimits)
			value = Math.Clamp(value, m_fMin, m_fMax);
		super.OnSliderChanged(comp, value);
	}
}

modded class SCR_AudioSettingsSubMenu
{
	// Stock OnTabCreate builds the binding list and calls LoadSettings before
	// subscribing any controls. Leave custom bindings and other audio rows alone.
	override protected void LoadSettings(bool forceLoadSettings = false, bool addEntryChangedEventHandler = true)
	{
		if (GRAY_Features.Enabled(GRAY_Features.VOLUME_CONTROLS) && GRAY_VoiceBoost.Module())
		{
			foreach (int index, SCR_SettingsBindingBase binding : m_aSettingsBindings)
			{
				if (binding.Type() == SCR_SettingBindingEngine && binding.GetWidgetName() == "VOIP")
				{
					m_aSettingsBindings[index] = new GRAY_VoiceBinding("AudioSettings", "VolumeVoiceChat", "VOIP");
					break;
				}
			}
		}
		super.LoadSettings(forceLoadSettings, addEntryChangedEventHandler);
	}

	override void OnTabCreate(Widget menuRoot, ResourceName buttonsLayout, int index)
	{
		super.OnTabCreate(menuRoot, buttonsLayout, index);
		bool showDirect = GRAY_Features.Enabled(GRAY_Features.DIRECT_MASTER_VOLUME);
		bool showRadio = GRAY_Features.Enabled(GRAY_Features.RADIO_MASTER_VOLUME);
		bool showSpectator = GRAY_Features.Enabled(GRAY_Features.SPECTATOR_MASTER_VOLUME);
		bool showTones = GRAY_Features.Enabled(GRAY_Features.RADIO_CONFIRMATION_TONES);
		if (!showDirect && !showRadio && !showSpectator && !showTones)
			return;
		Widget voice = m_wRoot.FindAnyWidget("VOIP");
		if (!voice || m_wRoot.FindAnyWidget("VoiceMix"))
			return;

		Widget parent = voice.GetParent();
		Widget panel = GetGame().GetWorkspace().CreateWidgets("{BC17FBC97B92F101}UI/layouts/VoiceMix.layout", parent);
		if (!panel)
			return;
		array<Widget> siblings = {};
		for (Widget node = parent.GetChildren(); node; node = node.GetSibling())
			siblings.Insert(node);
		int position;
		foreach (Widget child : siblings)
		{
			if (child == panel)
				continue;
			child.SetZOrder(position++);
			if (child == voice)
				position++;
		}
		panel.SetZOrder(voice.GetZOrder() + 1);
		SCR_SliderComponent direct = SCR_SliderComponent.GetSliderComponent("GRAY_Direct", panel);
		SCR_SliderComponent radio = SCR_SliderComponent.GetSliderComponent("GRAY_Radio", panel);
		SCR_SliderComponent spectator = SCR_SliderComponent.GetSliderComponent("GRAY_Spectator", panel);
		if (!direct || !radio || !spectator)
			return;

		panel.FindAnyWidget("GRAY_Direct").SetVisible(showDirect);
		panel.FindAnyWidget("GRAY_Radio").SetVisible(showRadio);
		panel.FindAnyWidget("GRAY_Spectator").SetVisible(showSpectator);
		GRAY_ListenerSettings settings = GRAY_ListenerSettings.Get();
		SCR_ComboBoxComponent tones = SCR_ComboBoxComponent.Cast(panel.FindAnyWidget("GRAY_Tones").FindHandler(SCR_ComboBoxComponent));
		panel.FindAnyWidget("GRAY_Tones").SetVisible(showTones);
		if (showTones && tones)
		{
			tones.ClearAll();
			tones.AddItem("Off", false);
			tones.AddItem("Reforger", false);
			tones.AddItem("Voice Volume Slider", false);
			tones.SetCurrentItem(settings.RadioTones, false, false, false);
			tones.m_OnChanged.Insert(GRAY_TonesChanged);
		}
		direct.GRAY_BindListenerControl();
		radio.GRAY_BindListenerControl();
		spectator.GRAY_BindListenerControl();
		direct.SetValue(settings.Direct * 0.01, false);
		radio.SetValue(settings.Radio * 0.01, false);
		spectator.SetValue(settings.Spectator * 0.01, false);
		direct.m_OnChanged.Insert(GRAY_DirectChanged);
		radio.m_OnChanged.Insert(GRAY_RadioChanged);
		spectator.m_OnChanged.Insert(GRAY_SpectatorChanged);
	}

	protected void GRAY_TonesChanged(SCR_ComboBoxComponent combo, int index)
	{
		GRAY_ListenerSettings settings = GRAY_ListenerSettings.Get();
		if (index < GRAY_RadioToneMode.OFF || index > GRAY_RadioToneMode.SLIDER || settings.RadioTones == index)
			return;
		settings.RadioTones = index;
		settings.QueueSave();
	}

	protected void GRAY_DirectChanged(SCR_SliderComponent slider, float value)
	{
		GRAY_ListenerSettings.Get().Direct = Math.ClampInt(Math.Round(value * 100), 0, GRAY_ListenerSettings.MAX_PERCENT);
		GRAY_ListenerSettings.Get().QueueSave();
	}

	protected void GRAY_RadioChanged(SCR_SliderComponent slider, float value)
	{
		GRAY_ListenerSettings.Get().Radio = Math.ClampInt(Math.Round(value * 100), 0, GRAY_ListenerSettings.MAX_PERCENT);
		GRAY_ListenerSettings.Get().QueueSave();
	}

	protected void GRAY_SpectatorChanged(SCR_SliderComponent slider, float value)
	{
		GRAY_ListenerSettings.Get().Spectator = Math.ClampInt(Math.Round(value * 100), 0, GRAY_ListenerSettings.MAX_PERCENT);
		GRAY_ListenerSettings.Get().QueueSave();
	}

	override void OnTabHide()
	{
		if (m_wRoot && m_wRoot.FindAnyWidget("VoiceMix"))
			GRAY_ListenerSettings.Get().Save();
		super.OnTabHide();
	}
}

class GRAY_PlayerVolumeRow
{
	protected int m_Id;
	protected SliderWidget m_Slider;
	protected EditBoxWidget m_Input;
	protected int m_Value;
	protected bool m_Updating;

	bool Init(int id, Widget parent, SCR_BaseGameMode mode)
	{
		Widget panel = GetGame().GetWorkspace().CreateWidgets("{BC17FBC97B92F102}UI/layouts/PlayerGain.layout", parent);
		if (!panel)
			return false;

		m_Id = id;
		m_Slider = SliderWidget.Cast(panel.FindAnyWidget("Gain"));
		m_Input = EditBoxWidget.Cast(panel.FindAnyWidget("Value"));
		if (!m_Slider || !m_Input)
			return false;
		SCR_EventHandlerComponent slider = SCR_EventHandlerComponent.Cast(m_Slider.FindHandler(SCR_EventHandlerComponent));
		SCR_EventHandlerComponent field = SCR_EventHandlerComponent.Cast(m_Input.FindHandler(SCR_EventHandlerComponent));
		if (!slider || !field)
			return false;

		m_Slider.SetMin(0);
		m_Slider.SetMax(200);
		m_Slider.SetStep(5);
		Display(mode.GRAY_PlayerLevel(id));
		slider.GetOnChange().Insert(Slide);
		field.GetOnChangeFinal().Insert(Commit);
		field.GetOnFocusLost().Insert(Commit);
		return true;
	}

	protected void Display(int value)
	{
		m_Updating = true;
		m_Value = value;
		if (m_Input.GetText() != value.ToString())
			m_Input.SetText(value.ToString());
		if (m_Slider.GetCurrent() != Math.Min(value, 200))
			m_Slider.SetCurrent(Math.Min(value, 200));
		m_Updating = false;
	}

	protected void Apply(int value)
	{
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!mode || !m_Slider || !m_Input || m_Updating)
			return;
		value = Math.ClampInt(value, 0, 500);
		if (value != m_Value)
			mode.GRAY_SetPlayerLevel(m_Id, value);
		Display(value);
	}

	protected void Slide(Widget widget)
	{
		if (!m_Updating)
			Apply(Math.Round(m_Slider.GetCurrent()));
	}

	protected void Commit(Widget widget)
	{
		if (m_Updating || !m_Input || !m_Slider)
			return;
		GetGame().GetCallqueue().Remove(FinishEdit);
		GetGame().GetCallqueue().CallLater(FinishEdit, 0);
	}

	protected void FinishEdit()
	{
		if (!m_Slider || !m_Input)
			return;
		string input = m_Input.GetText();
		input.TrimInPlace();
		if (input.IsEmpty())
		{
			Display(m_Value);
			return;
		}
		int value;
		string digits = "0123456789";
		for (int i = 0; i < input.Length(); i++)
		{
			int digit = digits.IndexOf(input.Substring(i, 1));
			if (digit < 0)
			{
				Display(m_Value);
				return;
			}
			value = Math.Min(500, value * 10 + digit);
		}
		Apply(value);
	}
}

modded class SCR_PlayerListEntry
{
	ref GRAY_PlayerVolumeRow GRAY_Volume;
}

// The list creates its rows internally and has no row-created invoker.
modded class SCR_PlayerListMenu
{
	override void CreateEntry(int id, SCR_PlayerDelegateEditorComponent editorDelegateManager)
	{
		int count = m_aEntries.Count();
		super.CreateEntry(id, editorDelegateManager);
		if (!GRAY_Features.Enabled(GRAY_Features.PLAYER_VOLUME) || m_aEntries.Count() <= count || IsLocalPlayer(id))
			return;

		SCR_PlayerListEntry entry = m_aEntries[count];
		SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!entry || entry.m_iID != id || !entry.m_wRow || !mode)
			return;
		Widget parent = entry.m_wRow.FindAnyWidget("PlayerNameHolder");
		if (!parent)
			return;

		entry.GRAY_Volume = new GRAY_PlayerVolumeRow();
		entry.GRAY_Volume.Init(id, parent, mode);
	}
}

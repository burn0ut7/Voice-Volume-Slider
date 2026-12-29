enum GRAY_EPresetSource
{
	FIXED,
	GROUP,
	FACTION
}

//! One named memory in a mission-authored loadout. Never stores runtime state.
[BaseContainerProps(), BaseContainerCustomStringTitleField("m_sName")]
class GRAY_RadioPreset
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Optional exact radio prefab. Leave empty for all supported handhelds.", "et")]
	ResourceName m_sRadio;

	[Attribute("1", UIWidgets.EditBox, "Memory number. PRC-148 supports 1-256 and PRC-152 supports 1-99.", params: "1 256")]
	int m_iChannel;

	[Attribute("", UIWidgets.EditBox, "Letters, digits, spaces or hyphens. Up to 7 on PRC-148 or 11 on PRC-152. PRC-152 also accepts question marks. Blank keeps the existing name.")]
	string m_sName;

	[Attribute("0", UIWidgets.ComboBox, "Use the fixed frequency below or the current group or faction net.", "", ParamEnumArray.FromEnum(GRAY_EPresetSource))]
	GRAY_EPresetSource m_eSource;

	[Attribute("32000", UIWidgets.EditBox, "Fixed frequency in kHz, e.g. 49000 for 49.000 MHz.")]
	int m_iFrequencyKHz;

	[Attribute("0", UIWidgets.CheckBox, "Start on this memory. Only the last valid selection per radio takes effect.")]
	bool m_bStartHere;

	int Resolve(SCR_ChimeraCharacter body, SCR_AIGroup group)
	{
		switch (m_eSource)
		{
			case GRAY_EPresetSource.FIXED:
				return m_iFrequencyKHz;
			case GRAY_EPresetSource.GROUP:
				if (group)
					return group.GetRadioFrequency();
				break;
			case GRAY_EPresetSource.FACTION:
				SCR_Faction faction = SCR_Faction.Cast(body.GetFaction());
				if (faction)
					return faction.GetFactionRadioFrequency();
				break;
		}
		return 0;
	}
}

modded class SCR_Faction
{
	[Attribute("", UIWidgets.Auto, "Default memories for this faction's issued PRC-148 and PRC-152 radios. Group and character entries apply afterwards.", category: "Radio Presets")]
	protected ref array<ref GRAY_RadioPreset> m_aGRAYRadioPresets;

	array<ref GRAY_RadioPreset> GRAY_RadioPresets()
	{
		return m_aGRAYRadioPresets;
	}
}

modded class SCR_AIGroup
{
	[Attribute("", UIWidgets.Auto, "Named memories for the group's issued PRC-148 and PRC-152 radios. Character presets apply last.", category: "Radio Presets")]
	protected ref array<ref GRAY_RadioPreset> m_aGRAYRadioPresets;

	array<ref GRAY_RadioPreset> GRAY_RadioPresets()
	{
		return m_aGRAYRadioPresets;
	}
}

modded class SCR_ChimeraCharacter
{
	[Attribute("", UIWidgets.Auto, "Named memories for this character's issued radios. Matching channel numbers override group entries.", category: "Radio Presets")]
	protected ref array<ref GRAY_RadioPreset> m_aGRAYRadioPresets;

	array<ref GRAY_RadioPreset> GRAY_RadioPresets()
	{
		return m_aGRAYRadioPresets;
	}
}

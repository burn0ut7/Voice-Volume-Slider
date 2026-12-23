modded class SCR_Faction
{
	[Attribute("", UIWidgets.Auto, "Known languages in order. The first is spoken by default.", category: "Voice Slider - Babel")]
	protected ref array<string> m_aGRAYLanguages;

	array<string> GRAY_Languages()
	{
		return m_aGRAYLanguages;
	}
}

class GRAY_Language
{
	static string Resolve(array<string> languages, string selected, bool advance)
	{
		if (!languages)
			return string.Empty;

		string first;
		bool found;
		foreach (int index, string language : languages)
		{
			if (language.IsEmpty() || languages.Find(language) != index)
				continue;

			if (first.IsEmpty())
				first = language;

			if (language == selected)
			{
				if (!advance)
					return language;

				found = true;
			}
			else if (found)
				return language;
		}

		return first;
	}

	static bool Unknown(array<string> known, string spoken)
	{
		return !spoken.IsEmpty() && known && !known.Contains(spoken) && !Resolve(known, string.Empty, false).IsEmpty();
	}
}

[ComponentEditorProps(category: "GameScripted/", description: "Babel languages")]
class GRAY_BabelComponentClass : ScriptComponentClass
{
}

class GRAY_BabelComponent : ScriptComponent
{
	[Attribute("", UIWidgets.Auto, "Optional unit language list. Empty inherits the faction.", category: "Voice Slider - Babel")]
	protected ref array<string> m_aGRAYLanguages;

	[RplProp(onRplName: "GRAY_ShowLanguage")]
	protected string m_sGRAYLanguage;

	array<string> GRAY_Languages()
	{
		if (m_aGRAYLanguages && !m_aGRAYLanguages.IsEmpty())
			return m_aGRAYLanguages;

		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(GetOwner().FindComponent(FactionAffiliationComponent));
		if (!affiliation)
			return null;

		SCR_Faction faction = SCR_Faction.Cast(affiliation.GetAffiliatedFaction());
		if (!faction)
			return null;

		return faction.GRAY_Languages();
	}

	string GRAY_Spoken()
	{
		return GRAY_Language.Resolve(GRAY_Languages(), m_sGRAYLanguage, false);
	}

	void GRAY_CycleLanguage()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || pc.GetControlledEntity() != GetOwner())
			return;

		string current = GRAY_Spoken();
		if (current.IsEmpty() || current == GRAY_Language.Resolve(GRAY_Languages(), current, true))
		{
			GRAY_ShowLanguage();
			return;
		}

		if (Replication.IsServer())
			GRAY_RequestLanguage();
		else
			Rpc(GRAY_RequestLanguage);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void GRAY_RequestLanguage()
	{
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(GetOwner());
		if (!Replication.IsServer() || playerId <= 0)
			return;

		string next = GRAY_Language.Resolve(GRAY_Languages(), GRAY_Spoken(), true);
		if (next.IsEmpty() || next == GRAY_Spoken())
			return;

		m_sGRAYLanguage = next;
		Replication.BumpMe();
		GRAY_ShowLanguage();
	}

	protected void GRAY_ShowLanguage()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || pc.GetControlledEntity() != GetOwner())
			return;
		GRAY_VoiceSliderDisplay display = GRAY_VoiceSliderDisplay.GetInstance();
		if (display)
			display.ShowLanguage(GRAY_Spoken());
	}
}

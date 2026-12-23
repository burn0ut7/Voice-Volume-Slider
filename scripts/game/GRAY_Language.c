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
	[Attribute("1", UIWidgets.CheckBox, "Enable Babel for this character", category: "Voice Slider - Babel")]
	protected bool m_bGRAYEnabled;

	[Attribute("", UIWidgets.Auto, "Optional unit language list. Empty inherits the faction.", category: "Voice Slider - Babel")]
	protected ref array<string> m_aGRAYLanguages;

	protected bool m_bLanguagePreviewPending;

	[RplProp(onRplName: "GRAY_LanguageChanged")]
	protected string m_sGRAYLanguage;

	array<string> GRAY_Languages()
	{
		if (!m_bGRAYEnabled || !GRAY_Features.Enabled(GRAY_Features.BABEL))
			return null;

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
			return;

		m_bLanguagePreviewPending = true;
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
		GRAY_LanguageChanged();
	}

	// Initial replication and other players' changes must never open the HUD.
	protected void GRAY_LanguageChanged()
	{
		if (!m_bLanguagePreviewPending)
			return;
		m_bLanguagePreviewPending = false;
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc || pc.GetControlledEntity() != GetOwner())
			return;
		SCR_VoNComponent mic = SCR_VoNComponent.Cast(GetOwner().FindComponent(SCR_VoNComponent));
		if (mic && !mic.GRAY_IsSpectator())
			mic.ShowDirectLevel();
	}
}

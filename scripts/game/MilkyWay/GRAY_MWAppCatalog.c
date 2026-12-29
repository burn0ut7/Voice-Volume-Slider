//! Compatibility addons derive from this class. Slider discovers loaded packages on
//! the local client. No changes to the handset prefab, base game or input file.
class GRAY_MWAppProvider
{
	void Register(GRAY_MWAppCatalog apps)
	{
	}
}

class GRAY_MWAppInfo
{
	string Id;
	string Title;
	string Badge;
	int Tint;
	ResourceName Icon;
	typename AppType;
}

class GRAY_MWAppCatalog
{
	static const int API = 1;
	protected static ref GRAY_MWAppCatalog s_Catalog;
	protected ref array<ref GRAY_MWAppInfo> m_aApps = {};
	protected ref map<string, int> m_Index = new map<string, int>();
	protected ref array<int> m_aOrder = {};
	protected ref map<string, ref GRAY_MWAppInfo> m_Packages = new map<string, ref GRAY_MWAppInfo>();
	protected bool m_bCollecting;

	//------------------------------------------------------------------------------------------------
	static GRAY_MWAppCatalog Get()
	{
		if (!s_Catalog)
		{
			s_Catalog = new GRAY_MWAppCatalog();
			s_Catalog.Discover();
		}
		return s_Catalog;
	}

	//------------------------------------------------------------------------------------------------
	// Stable portable keys only. Never treat profile text as a script type or resource.
	static bool ValidId(string id)
	{
		if (id.Length() < 3 || id.Length() > 96 || id.IndexOf(".") < 1 || id.EndsWith(".") || id.Contains(".."))
			return false;
		for (int i; i < id.Length(); i++)
		{
			if (!"abcdefghijklmnopqrstuvwxyz0123456789._-".Contains(id[i]))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Add(string id, string title, typename appType, string badge = "", int color = 0xFF9ED8EE, ResourceName icon = "", int api = API)
	{
		if (!m_bCollecting || !ValidId(id) || id.StartsWith("slider.") || api != API)
			return false;
		title.TrimInPlace();
		if (title.IsEmpty() || title.Length() > 64 || !appType || appType == GRAY_MWApp || !appType.IsInherited(GRAY_MWApp))
			return false;
		// Reject both claimants instead of silently launching a different mod with
		// another app's saved identity when addon load order changes.
		if (m_Packages.Contains(id))
		{
			m_Packages.Set(id, null);
			GRAY_VoiceLog.Warn("phone.duplicate." + id, "Duplicate Milky Way app ID " + id);
			return false;
		}
		GRAY_MWAppInfo info = new GRAY_MWAppInfo();
		info.Id = id;
		info.Title = title;
		info.AppType = appType;
		info.Tint = color | 0xFF000000;
		info.Icon = icon;
		if (badge.IsEmpty())
			badge = title.Substring(0, 1);
		if (badge.Length() > 2)
			badge = badge.Substring(0, 2);
		info.Badge = badge;
		m_Packages.Set(id, info);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Native(int index, string id, string title)
	{
		GRAY_MWAppInfo info = new GRAY_MWAppInfo();
		info.Id = id;
		info.Title = title;
		Install(index, info);
	}

	//------------------------------------------------------------------------------------------------
	protected void Install(int index, GRAY_MWAppInfo info)
	{
		if (index == m_aApps.Count())
			m_aApps.Insert(info);
		else
			m_aApps[index] = info;
		m_Index.Set(info.Id, index);
		int at;
		while (at < m_aOrder.Count() && m_aApps[m_aOrder[at]].Title.Compare(info.Title, false) <= 0)
			at++;
		m_aOrder.InsertAt(index, at);
	}

	//------------------------------------------------------------------------------------------------
	protected void Discover()
	{
		m_aApps.Resize(GRAY_EMWApp.ADDON);
		Native(GRAY_EMWApp.TAK, "slider.atak", "ATAK");
		Native(GRAY_EMWApp.COMPASS, "slider.compass", "Compass");
		Native(GRAY_EMWApp.NOTES, "slider.notes", "Notes");
		Native(GRAY_EMWApp.SETTINGS, "slider.settings", "Settings");

		typename base = GRAY_MWAppProvider;
		array<typename> packages = {};
		base.GetInheritedTypes(packages);
		m_bCollecting = true;
		foreach (typename package : packages)
		{
			// Reflection includes the base and hidden pre-modded class revisions.
			if (package == base || package.ToString().Contains("#"))
				continue;
			GRAY_MWAppProvider provider = GRAY_MWAppProvider.Cast(package.Spawn());
			if (provider)
				provider.Register(this);
		}
		m_bCollecting = false;

		array<string> ids = {};
		foreach (string key, GRAY_MWAppInfo entry : m_Packages)
		{
			if (entry)
				ids.Insert(key);
		}
		ids.Sort();
		foreach (string id : ids)
			Install(m_aApps.Count(), m_Packages.Get(id));
		m_Packages.Clear();
	}

	//------------------------------------------------------------------------------------------------
	GRAY_MWAppInfo Info(int index)
	{
		if (m_aApps.IsIndexValid(index))
			return m_aApps[index];
		return null;
	}

	//------------------------------------------------------------------------------------------------
	int Find(string id)
	{
		return m_Index.Get(id);
	}

	//------------------------------------------------------------------------------------------------
	int Count()
	{
		return m_aOrder.Count();
	}

	//------------------------------------------------------------------------------------------------
	int At(int row)
	{
		return m_aOrder[row];
	}
}

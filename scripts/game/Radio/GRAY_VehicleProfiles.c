// No third-party resource handles. Resolve only an occupied vehicle's actual inheritance chain.
// A known exclusion ends the search before an equipped parent can match.
class GRAY_VehicleProfiles
{
	static string Resolve(EntityPrefabData data)
	{
		if (!data)
			return string.Empty;

		string profile = Match(data.GetPrefabName().GetPath());
		if (!profile.IsEmpty())
			return profile;
		BaseContainer source = data.GetPrefab();
		while (source)
		{
			source = source.GetAncestor();
			if (!source)
				break;
			profile = Match(source.GetResourceName().GetPath());
			if (!profile.IsEmpty())
				return profile;
		}
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected static string Match(string path)
	{
		path.ToLower();
		switch (path)
		{
			case "ifv/bmp2/bmp2_brush_camo.et":
			case "ifv/bmp2/bmp2_brush_camo_atgm.et":
			case "ifv/bmp2/bmp2_camo.et":
			case "ifv/bmp2/bmp2_camo_atgm.et":
			case "ifv/bmp2/bmp2_desert.et":
			case "ifv/bmp2/bmp2_olive.et":
			case "ifv/bmp2/bmp2_olive_taloshatchtest.et":
			case "ifv/bmp2/bmp2_separatist.et":
			case "ifv/bmp2/bmp2_separatist_atgm.et":
			case "prefabs/vehicles/tracked/2s1/tank_2s1_base.et":
			case "prefabs/vehicles/tracked/bmp1/bmp1_base.et":
			case "prefabs/vehicles/tracked/bmp1/bmp1p_base.et":
			case "prefabs/vehicles/tracked/kurganets25/k25_base.et":
			case "prefabs/vehicles/tracked/t-72a/t72a_base.et":
			case "prefabs/vehicles/tracked/t14/tank_t14_base.et":
			case "prefabs/vehicles/tracked/t72a/t72a_base.et":
			case "prefabs/vehicles/tracked/t72b/t72b_base.et":
			case "prefabs/vehicles/tracked/t90m2/t90m_base.et":
			case "prefabs/vehicles/wheeled/k17/apc_k17_base.et":
				return "ARMOR_EAST";

			case "prefabs/vehicles/helicopters/ah1s/ah1s_base.et":
			case "prefabs/vehicles/helicopters/ah1s/ah1s_marines_m299.et":
			case "prefabs/vehicles/helicopters/ah1s/ah1s_marines_xm65.et":
			case "prefabs/vehicles/helicopters/ah64d/ah64d_base.et":
			case "prefabs/vehicles/helicopters/ah6m/ah6m_base.et":
			case "prefabs/vehicles/helicopters/apache_ah64d/pronto_apache_ah64d_base.et":
			case "prefabs/vehicles/helicopters/aus_mh60/aus_uh60_armed.et":
			case "prefabs/vehicles/helicopters/aus_mh60/aus_uh60_medical.et":
			case "prefabs/vehicles/helicopters/aus_mh60/aus_uh60_pylon_quad_hydra.et":
			case "prefabs/vehicles/helicopters/aus_mh60/aus_uh60_supply.et":
			case "prefabs/vehicles/helicopters/base/aus_uh60_armed_base.et":
			case "prefabs/vehicles/helicopters/base/aus_uh60_dap_base.et":
			case "prefabs/vehicles/helicopters/chinook/chinook_base.et":
			case "prefabs/vehicles/helicopters/gazelle/gazelle_342l.et":
			case "prefabs/vehicles/helicopters/gazelle/gazelle_342l_canon.et":
			case "prefabs/vehicles/helicopters/oh58d/58d_kiowa.et":
			case "prefabs/vehicles/helicopters/uh1y/uh1y_somehow_working.et":
			case "prefabs/vehicles/helicopters/westland_lynx/westland_lynx_ah9a_base.et":
				return "AIR_WEST";

			case "prefabs/vehicles/helicopters/ah6m/opfor/ah6m_opfor_base.et":
			case "prefabs/vehicles/helicopters/mi24/mi24p_base.et":
			case "prefabs/vehicles/helicopters/mi24/mi24v_base.et":
				return "AIR_EAST";

			case "prefabs/vehicles/naval/rhib/rhib_base.et":
				return "BOAT";

			// The period crew circuit is usable without substituting a modern set for the Fu 5.
			case "prefabs/vehicles/tracked/panzeriv/variants/4j/pzkpfw_iv_j.et":
				return "INTERCOM_ONLY";

			case "prefabs/vehicles/tracked/bfv/m2a2_od.et":
			case "prefabs/vehicles/tracked/m113/m113_base.et":
			case "prefabs/vehicles/tracked/m1a1/m1a1.et":
			case "prefabs/vehicles/tracked/m1a1/m1a1_base.et":
			case "prefabs/vehicles/tracked/m1a1/m1a2/m1a2_base.et":
			case "prefabs/vehicles/tracked/m2a2/m2a2_base.et":
			case "prefabs/vehicles/tracked/m2a2/m2a3/m2a3_base.et":
			case "prefabs/vehicles/wheeled/stryker/m1128/stryker_mgs_base.et":
			case "prefabs/vehicles/wheeled/stryker/stryker_base.et":
				return "ARMOR_WEST";

			case "prefabs/vehicles/wheeled/jltv/jltv_base.et":
			case "prefabs/vehicles/wheeled/jltv/ogpk/m2hb/jltv_ogpk.et":
			case "prefabs/vehicles/wheeled/jltv/ogpk/m2hb/jltv_ogpk_olive.et":
			case "prefabs/vehicles/wheeled/jltv/ogpk/m2hb/jltv_ogpk_woodland.et":
				return "JLTV";

			case "prefabs/vehicles/wheeled/k4386/k4386_base.et":
				return "TYPHOON";

			case "prefabs/vehicles/wheeled/lr_3series/3series_2seat_base.et":
			case "prefabs/vehicles/wheeled/lr_3series/3series_base.et":
			case "prefabs/vehicles/wheeled/lr_3series/3series_lwb_base.et":
			case "prefabs/vehicles/wheeled/lr_3series/3series_swb_base.et":
			case "prefabs/vehicles/wheeled/uaz452/uaz452_ambulance_nva.et":
				return "LIGHT";

			case "prefabs/vehicles/wheeled/lr_3series/civvie/3series_lwb_civvie_base.et":
			case "prefabs/vehicles/wheeled/lr_3series/civvie/3series_lwb_civvie_v8_base.et":
			case "prefabs/vehicles/wheeled/lr_3series/civvie/3series_swb_civvie_base.et":
				return "OFF";

			case "prefabs/vehicles/wheeled/m11xx/car_m1151.et":
			case "prefabs/vehicles/wheeled/m1240a1_matv/m1240a1_matv_base.et":
			case "prefabs/vehicles/wheeled/m998/m1151/m1151_armed_mk19.et":
				return "TRUCK";

			case "prefabs/vehicles/wheeled/tigr/gaz_tigr_v2_base.et":
				return "TIGR";

			case "prefabs/vehicles/wheeled/ural_4320_grad/bm 21-1_base.et":
				return "GRAD";
		}
		return string.Empty;
	}
}

// Several vehicle packs have independent prefab roots. Keep the resolved station and
// its shared tuning on the actual vehicle, without spawning a helper or scanning the world.
modded class Vehicle
{
	protected ref GRAY_VehicleStation m_GRAYStation;
	protected bool m_GRAYStationChecked;
	protected bool m_GRAYProfileChecked;

	//------------------------------------------------------------------------------------------------
	GRAY_VehicleStation GRAY_GetStation()
	{
		if (!m_GRAYStationChecked)
		{
			GRAY_VehicleComms settings = GRAY_VehicleComms.Cast(FindComponent(GRAY_VehicleComms));
			if (settings)
			{
				m_GRAYStation = new GRAY_VehicleStation();
				m_GRAYStation.Configure(this, settings);
			}
			m_GRAYStationChecked = true;
		}

		if (m_GRAYStation && !m_GRAYStation.Automatic)
			return m_GRAYStation;

		// A client may see the vehicle before the host policy arrives. Cache
		// the component check now and defer the ancestry lookup until enabled.
		if (!GRAY_Features.Enabled(GRAY_Features.MODDED_VEHICLES))
			return null;
		if (!m_GRAYProfileChecked)
		{
			m_GRAYProfileChecked = true;
			string profile = GRAY_VehicleProfiles.Resolve(GetPrefabData());
			if (!profile.IsEmpty() && profile != "OFF")
			{
				m_GRAYStation = new GRAY_VehicleStation();
				m_GRAYStation.ConfigureProfile(this, profile);
			}
		}
		return m_GRAYStation;
	}
}

[ComponentEditorProps(category: "Voice Slider", description: "Headset kit with an inline push-to-talk switch")]
class GRAY_HeadsetItemClass : ScriptComponentClass
{
}

class GRAY_HeadsetItem : ScriptComponent
{
	[Attribute("1", UIWidgets.ComboBox, "Headset", "", ParamEnumArray.FromEnum(GRAY_EHeadset))]
	int Style;

	//------------------------------------------------------------------------------------------------
	//! The stock vehicle helmets include their own earphones. Match inherited loadouts too.
	static int Integrated(IEntity helmet)
	{
		if (!helmet || !helmet.GetPrefabData())
			return 0;
		ResourceName name = helmet.GetPrefabData().GetPrefabName();
		BaseContainer source = helmet.GetPrefabData().GetPrefab();
		while (source)
		{
			if (name.Contains("{C8EAB0985B66824A}"))
				return 1;
			if (name.Contains("{EB2F05A3751B905A}") || name.Contains("{D6B1ACA46036E9CE}"))
				return 2;
			source = source.GetAncestor();
			if (source)
				name = source.GetResourceName();
		}
		return 0;
	}
}

using UnrealBuildTool;

public class GroceryShopperEditorTarget : TargetRules
{
	public GroceryShopperEditorTarget(TargetInfo target) : base(target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("GroceryShopper");
	}
}

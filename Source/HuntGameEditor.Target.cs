using UnrealBuildTool;

public class HuntGameEditorTarget : TargetRules
{
	public HuntGameEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_1;
		ExtraModuleNames.Add("HuntGame");
	}
}

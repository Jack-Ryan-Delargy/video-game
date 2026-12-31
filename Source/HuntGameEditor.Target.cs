using UnrealBuildTool;

public class HuntGameEditorTarget : TargetRules
{
	public HuntGameEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("HuntGame");
	}
}

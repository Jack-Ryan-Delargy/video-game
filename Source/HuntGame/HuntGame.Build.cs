using UnrealBuildTool;

public class HuntGame : ModuleRules
{
	public HuntGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "RHI", "CoreUObject", "CoreOnline", "Engine", "InputCore", "AIModule", "Slate", "SlateCore",
			"ProceduralMeshComponent", "MeshDescription", "StaticMeshDescription", "MoviePlayer", "Sockets", "NetCore", "OnlineSubsystem"
		});
		DynamicallyLoadedModuleNames.Add("OnlineSubsystemSteam");
		AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks");
	}
}

using UnrealBuildTool;

public class Basa : ModuleRules
{
    public Basa(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        if (Target.Platform == UnrealTargetPlatform.Linux)
            AddEngineThirdPartyPrivateStaticDependencies(Target, "SDL3");
        PrivateDependencyModuleNames.AddRange(new[] { "Json", "PhysicsCore" });
    }
}

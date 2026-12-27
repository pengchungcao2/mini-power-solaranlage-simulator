using UnrealBuildTool;

public class SolarwerkAssets : ModuleRules
{
    public SolarwerkAssets(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "AssetRegistry", "Json", "MeshDescription", "StaticMeshDescription"
        });
    }
}

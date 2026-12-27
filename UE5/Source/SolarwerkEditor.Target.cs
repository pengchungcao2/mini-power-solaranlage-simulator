using UnrealBuildTool;

public class SolarwerkEditorTarget : TargetRules
{
    public SolarwerkEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Solarwerk");
        ExtraModuleNames.Add("SolarwerkAssets");
    }
}

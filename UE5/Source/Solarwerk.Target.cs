using UnrealBuildTool;

public class SolarwerkTarget : TargetRules
{
    public SolarwerkTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Solarwerk");
    }
}

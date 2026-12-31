using UnrealBuildTool;
using System.IO;

public class Solarwerk : ModuleRules
{
    public Solarwerk(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // The two large climate tables are defined once in separate C++ files.
        bUseUnity = false;
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.Add("winhttp.lib");
        // Use the engine's static Win64 codec when installed. Keep its header
        // directory off the global include path: it also contains assert.h.
        string FlacRoot = Path.Combine(Target.UEThirdPartySourceDirectory, "libFLAC");
        string FlacVersion = Path.Combine(FlacRoot, "flac-1.4.3");
        string FlacLib = Path.Combine(FlacVersion, "lib", "Win64", "Release", "FLAC.lib");
        bool WithFlac = Target.Platform == UnrealTargetPlatform.Win64 && !Target.Architectures.bIsMultiArch &&
            Target.Architecture.bIsX64 && File.Exists(Path.Combine(FlacRoot, "libFLAC.build.cs")) &&
            File.Exists(Path.Combine(FlacVersion, "include", "stream_decoder.h")) && File.Exists(FlacLib);
        PrivateDefinitions.Add("SOLAR_WITH_FLAC=" + (WithFlac ? "1" : "0"));
        if (WithFlac)
        {
            PrivateDefinitions.Add("FLAC__NO_DLL=1");
            PrivateIncludePaths.Add(FlacRoot);
            PublicAdditionalLibraries.Add(FlacLib);
        }
        // Stage just one loose copy of each track. Source projects and
        // builds without the codec keep using the original WAVs.
        string Content = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "Content"));
        RuntimeDependencies.Add("$(ProjectDir)/Content/Brand/MiniPower.png", StagedFileType.NonUFS);
        RuntimeDependencies.Add("$(ProjectDir)/Content/Products/*.png", StagedFileType.NonUFS);
        foreach (string Style in new[] { "Wohnlicht", "Miniatur" })
            foreach (string View in new[] { "Plan", "Install", "Live" })
                RuntimeDependencies.Add("$(ProjectDir)/Content/Guide/" + Style + "-" + View + ".png", StagedFileType.NonUFS);
        if (File.Exists(Path.Combine(Content, "Weather", "Germany-2021-25.dwd")))
            RuntimeDependencies.Add("$(ProjectDir)/Content/Weather/Germany-2021-25.dwd", StagedFileType.NonUFS);
        if (Directory.Exists(Content))
        {
            if (WithFlac)
                foreach (string Track in Directory.GetFiles(Content, "*.flac"))
                    RuntimeDependencies.Add("$(ProjectDir)/Content/" + Path.GetFileName(Track), StagedFileType.NonUFS);
            foreach (string Track in Directory.GetFiles(Content, "*.wav"))
                if (!WithFlac || !File.Exists(Path.ChangeExtension(Track, ".flac")))
                    RuntimeDependencies.Add("$(ProjectDir)/Content/" + Path.GetFileName(Track), StagedFileType.NonUFS);
        }
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "ImageCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "ApplicationCore", "RenderCore", "RHI", "Json", "MeshDescription", "StaticMeshDescription" });
    }
}

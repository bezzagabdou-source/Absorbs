using UnrealBuildTool;

public class ElBahdja : ModuleRules
{
    public ElBahdja(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "ChaosVehicles",
            "Niagara",
            "UMG",
            "Slate",
            "SlateCore",
            "ProceduralMeshComponent",
            "AudioMixer",
            "Json",
            "JsonUtilities",
            "RenderCore",
            "RHI",
            "Projects",
            "ElBahdjaCore"
        });
    }
}

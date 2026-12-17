using UnrealBuildTool;

public class ElBahdjaTarget : TargetRules
{
    public ElBahdjaTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        CppStandard = CppStandardVersion.Cpp20;
        ExtraModuleNames.AddRange(new string[] { "ElBahdjaCore", "ElBahdja" });
    }
}

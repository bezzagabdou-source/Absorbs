using UnrealBuildTool;

public class ElBahdjaCore : ModuleRules
{
    public ElBahdjaCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        bEnableExceptions = false;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDefinitions.Add("ELBAHDJA_WITH_UNREAL=1");
        PublicDependencyModuleNames.AddRange(new string[] { "Core" });
    }
}

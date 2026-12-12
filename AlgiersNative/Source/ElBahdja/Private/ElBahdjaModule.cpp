#include "ElBahdjaModule.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "ShaderCore.h"

DEFINE_LOG_CATEGORY(LogElBahdja);

void FElBahdjaModule::StartupModule()
{
    // Register virtual HLSL shader mount: /Project/ElBahdja -> <ProjectDir>/Shaders
    const FString ShaderDir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Shaders"));
    if (FPaths::DirectoryExists(ShaderDir))
    {
        AddShaderSourceDirectoryMapping(TEXT("/Project/ElBahdja"), ShaderDir);
        UE_LOG(LogElBahdja, Log, TEXT("El Bahdja shaders mounted at /Project/ElBahdja -> %s"), *ShaderDir);
    }
}

void FElBahdjaModule::ShutdownModule()
{
    ResetAllShaderSourceDirectoryMappings();
}

IMPLEMENT_PRIMARY_GAME_MODULE(FElBahdjaModule, ElBahdja, "ElBahdja");

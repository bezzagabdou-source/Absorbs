cmake_minimum_required(VERSION 3.20)
project(ElBahdjaNative VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /O2 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

# === Engine-Agnostic Pure C++20 Simulation Core ===
add_library(ElBahdjaCore STATIC
    Source/ElBahdjaCore/Private/AlgiersWorldData.cpp
    Source/ElBahdjaCore/Private/VehiclePhysics.cpp
    Source/ElBahdjaCore/Private/CharacterMechanics.cpp
    Source/ElBahdjaCore/Private/TrafficSimulation.cpp
    Source/ElBahdjaCore/Private/AlgerianAudioBank.cpp
)
target_include_directories(ElBahdjaCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/ElBahdjaCore/Public
)

# === Native 3D glTF 2.0 (.glb) Procedural Asset Compiler ===
add_executable(AssetForge Tools/AssetForge/main.cpp)
target_include_directories(AssetForge PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Tools/AssetForge)
target_link_libraries(AssetForge PRIVATE ElBahdjaCore)

# === Native 16-bit 44.1kHz DSP WAV Audio Synthesizer ===
add_executable(AudioSynth Tools/AudioSynth/main.cpp)
target_link_libraries(AudioSynth PRIVATE ElBahdjaCore)

# === Native Headless PBR Software Renderer (generates inspection renders from .glb meshes) ===
add_executable(PreviewRenderer Tools/PreviewRenderer/main.cpp)
target_include_directories(PreviewRenderer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Tools/AssetForge)
target_link_libraries(PreviewRenderer PRIVATE ElBahdjaCore)

# === Automated Physics / World / Mechanics Unit & Integration Tests ===
enable_testing()
add_executable(test_core Tests/test_core.cpp)
target_link_libraries(test_core PRIVATE ElBahdjaCore)
add_test(NAME ElBahdjaCoreSuite COMMAND test_core)

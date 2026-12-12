cmake_minimum_required(VERSION 3.22.1)
project(elbahdja_native LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Point straight to our shared pure C++20 ElBahdjaCore simulation & AssetForge builders!
get_filename_component(ALGIERS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)

add_library(elbahdja_native SHARED
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/AlgiersWorldData.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/VehiclePhysics.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/CharacterMechanics.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/TrafficSimulation.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/AlgerianAudioBank.cpp
    NativeShield.cpp
    NativeEngine.cpp
    JniBridge.cpp
)

target_include_directories(elbahdja_native PRIVATE
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Public
    ${ALGIERS_ROOT}/Tools/AssetForge
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# DZAIR-SHIELD v14.0.0: Compiler & Linker Binary Hardening
#  - Hidden visibility hides ALL internal C++ symbols (only JNIEXPORT survives!)
#  - Stack canaries + _FORTIFY_SOURCE=2 guard against memory corruption
#  - Full RELRO (-z relro -z now) locks GOT read-only against PLT/GOT hook hijacking
#  - Non-executable stack (-z noexecstack) blocks stack shellcode execution
#  - Release symbol stripping (-s / --strip-all) removes function names & debug info
target_compile_options(elbahdja_native PRIVATE
    -fvisibility=hidden
    -fvisibility-inlines-hidden
    -fstack-protector-strong
    -ffunction-sections
    -fdata-sections
    -fno-asynchronous-unwind-tables
    $<$<NOT:$<CONFIG:Debug>>:-O3 -fomit-frame-pointer -funroll-loops -D_FORTIFY_SOURCE=2>
)

target_link_options(elbahdja_native PRIVATE
    -Wl,--gc-sections
    -Wl,-z,relro
    -Wl,-z,now
    -Wl,-z,noexecstack
    -Wl,-z,max-page-size=16384
    -Wl,--exclude-libs,ALL
    $<$<NOT:$<CONFIG:Debug>>:-Wl,--strip-all>
)

find_library(log-lib log)
find_library(gles3-lib GLESv3)

target_link_libraries(elbahdja_native
    ${gles3-lib}
    ${log-lib}
    m
)

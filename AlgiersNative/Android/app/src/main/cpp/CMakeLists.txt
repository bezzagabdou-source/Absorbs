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
    NativeEngine.cpp
    JniBridge.cpp
)

target_include_directories(elbahdja_native PRIVATE
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Public
    ${ALGIERS_ROOT}/Tools/AssetForge
    ${CMAKE_CURRENT_SOURCE_DIR}
)

find_library(log-lib log)
find_library(gles3-lib GLESv3)

target_link_libraries(elbahdja_native
    ${gles3-lib}
    ${log-lib}
    m
)

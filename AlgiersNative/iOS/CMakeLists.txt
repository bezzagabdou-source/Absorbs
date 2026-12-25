cmake_minimum_required(VERSION 3.22)
project(AlgerHomtiIOS LANGUAGES C CXX OBJC OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 20)
set(CMAKE_OSX_ARCHITECTURES "arm64")
set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0")

get_filename_component(ALGIERS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

add_executable(Game MACOSX_BUNDLE
    Sources/main.m
    Sources/AppDelegate.h
    Sources/AppDelegate.mm
    Sources/SceneDelegate.h
    Sources/SceneDelegate.mm
    Sources/EngineBridgeIOS.h
    Sources/EngineBridgeIOS.cpp
    Sources/GameAudioIOS.h
    Sources/GameAudioIOS.mm
    Sources/GlbLoaderIOS.h
    Sources/GlbLoaderIOS.mm
    Sources/GameViewController.h
    Sources/GameViewController.mm
    LaunchScreen.storyboard
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/AlgiersWorldData.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/VehiclePhysics.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/CharacterMechanics.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/TrafficSimulation.cpp
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Private/AlgerianAudioBank.cpp
    ${ALGIERS_ROOT}/Android/app/src/main/cpp/NativeShield.cpp
    ${ALGIERS_ROOT}/Android/app/src/main/cpp/NativeEngine.cpp
)

target_include_directories(Game PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Sources
    ${ALGIERS_ROOT}/Source/ElBahdjaCore/Public
    ${ALGIERS_ROOT}/Tools/AssetForge
    ${ALGIERS_ROOT}/Android/app/src/main/cpp
)

target_compile_definitions(Game PRIVATE GLES_SILENCE_DEPRECATION=1 ELBAHDJA_IOS=1)
target_compile_options(Game PRIVATE -O3 -fno-rtti -Wno-deprecated-declarations -fobjc-arc)

set_target_properties(Game PROPERTIES
    OUTPUT_NAME "Game"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "dz.elbahdja.algiers"
    XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
    XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
    XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
    XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "15.0"
)

target_link_libraries(Game PRIVATE
    "-framework UIKit"
    "-framework Foundation"
    "-framework GLKit"
    "-framework OpenGLES"
    "-framework QuartzCore"
    "-framework CoreGraphics"
    "-framework AVFoundation"
    "-framework AudioToolbox"
)

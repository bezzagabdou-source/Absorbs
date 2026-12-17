cmake_minimum_required(VERSION 3.20)
project(homti-foot VERSION 0.1.0 LANGUAGES C CXX)

# ---------------------------------------------------------------------------
# options
# ---------------------------------------------------------------------------
option(HOMTI_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(HOMTI_BUILD_TESTS "Build the unit test suite" ON)
option(HOMTI_BUILD_APPS "Build the homti CLI executable" ON)
option(HOMTI_ENABLE_SANITIZERS "Build with ASan+UBSan (test builds)" OFF)

# True when cross-compiling for iOS (cmake -DCMAKE_SYSTEM_NAME=iOS -G Xcode).
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
  set(HOMTI_TARGET_IOS TRUE)
else()
  set(HOMTI_TARGET_IOS FALSE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# version stamp from git when available
set(HOMTI_GIT_SHA "unknown")
find_package(Git QUIET)
if(GIT_FOUND)
  # git walks up to the repository root on its own, so this works whether
  # homti-foot/ is the repo root or a sub-directory of a larger checkout.
  execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE HOMTI_GIT_SHA
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
    RESULT_VARIABLE HOMTI_GIT_RESULT)
  if(NOT HOMTI_GIT_RESULT EQUAL 0)
    set(HOMTI_GIT_SHA "unknown")
  endif()
endif()

# ---------------------------------------------------------------------------
# warnings
# ---------------------------------------------------------------------------
set(HOMTI_WARN_FLAGS "")
if(MSVC)
  set(HOMTI_WARN_FLAGS /W4 /permissive-)
  if(HOMTI_WARNINGS_AS_ERRORS)
    list(APPEND HOMTI_WARN_FLAGS /WX)
  endif()
else()
  set(HOMTI_WARN_FLAGS -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wdouble-promotion -Wchar-subscripts)
  if(HOMTI_WARNINGS_AS_ERRORS)
    list(APPEND HOMTI_WARN_FLAGS -Werror)
  endif()
  if(HOMTI_ENABLE_SANITIZERS)
    list(APPEND HOMTI_WARN_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer)
  endif()
endif()

# ---------------------------------------------------------------------------
# engine library
# ---------------------------------------------------------------------------
set(HOMTI_SOURCES
  src/core/log.cpp
  src/core/profiler.cpp
  src/core/memory.cpp
  src/ecs/world.cpp
  src/input/input.cpp
  src/physics/materials.cpp
  src/physics/ball.cpp
  src/character/locomotion.cpp
  src/render/scene.cpp
  src/render/camera.cpp
  src/render/mesh.cpp
  src/render/quality.cpp
  src/render/raster.cpp
  src/render/textures.cpp
  src/render/gltf.cpp
  src/render/models_data.cpp
  src/assets/loader.cpp
  src/data/balance.cpp
  src/gameplay/game.cpp
  src/bindings/c_api.cpp
)

add_library(homti_engine STATIC ${HOMTI_SOURCES})
target_include_directories(homti_engine PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_compile_definitions(homti_engine PUBLIC
  HOMTI_VERSION="${PROJECT_VERSION}"
  HOMTI_GIT_SHA="${HOMTI_GIT_SHA}"
)
target_compile_options(homti_engine PRIVATE ${HOMTI_WARN_FLAGS})

if(HOMTI_ENABLE_SANITIZERS AND NOT MSVC)
  target_link_options(homti_engine PUBLIC -fsanitize=address,undefined)
endif()

if(MSVC)
  # MSVC's CRT deprecates fopen/strtol-style calls (C4996) and windows.h
  # injects min/max macros; both are noise under /WX, so silence them once
  # for the whole project rather than per call site.
  target_compile_definitions(homti_engine PUBLIC _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

if(WIN32)
  # GetProcessMemoryInfo() for the overlay's memory line
  target_link_libraries(homti_engine PUBLIC psapi)
endif()

# ---------------------------------------------------------------------------
# executable (skipped when the engine is embedded, e.g. the Android shell)
# ---------------------------------------------------------------------------
if(HOMTI_BUILD_APPS AND NOT HOMTI_TARGET_IOS)
  add_executable(homti src/app/main.cpp)
  target_link_libraries(homti PRIVATE homti_engine)
  target_compile_options(homti PRIVATE ${HOMTI_WARN_FLAGS})
endif()

# ---------------------------------------------------------------------------
# iOS application bundle (only in an iOS cross-build)
# ---------------------------------------------------------------------------
if(HOMTI_BUILD_APPS AND HOMTI_TARGET_IOS)
  add_executable(HomtiFoot MACOSX_BUNDLE
    ios/HomtiFoot/main.mm
    ios/HomtiFoot/GameViewController.mm
    ios/HomtiFoot/EngineBridge.mm
  )
  target_link_libraries(HomtiFoot PRIVATE homti_engine
    "-framework Foundation"
    "-framework UIKit"
    "-framework QuartzCore"
    "-framework CoreGraphics"
  )
  # The shell is Objective-C++; the engine keeps the full strict flag set.
  target_compile_options(HomtiFoot PRIVATE -fobjc-arc -Wall -Wextra)
  set_target_properties(HomtiFoot PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "HOMTI FOOT"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/ios/Info.plist"
    MACOSX_BUNDLE_LONG_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.homti.foot"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
    XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "14.0"
    XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
    XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
    XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC "YES"
    XCODE_ATTRIBUTE_CLANG_CXX_LANGUAGE_STANDARD "c++20"
  )
endif()

# ---------------------------------------------------------------------------
# tests
# ---------------------------------------------------------------------------
if(HOMTI_BUILD_TESTS AND HOMTI_BUILD_APPS AND NOT HOMTI_TARGET_IOS)
  enable_testing()
  add_executable(homti_tests
    tests/test_main.cpp
    tests/test_math.cpp
    tests/test_fixed_step.cpp
    tests/test_rng.cpp
    tests/test_ecs.cpp
    tests/test_input.cpp
    tests/test_ball.cpp
    tests/test_quality.cpp
    tests/test_assets.cpp
    tests/test_locomotion.cpp
    tests/test_render.cpp
    tests/test_balance.cpp
    tests/test_game_smoke.cpp
    tests/test_c_api.cpp
    tests/test_schema.cpp
  )
  target_include_directories(homti_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/catch2")
  target_link_libraries(homti_tests PRIVATE homti_engine)
  target_compile_options(homti_tests PRIVATE ${HOMTI_WARN_FLAGS})

  add_test(NAME unit COMMAND homti_tests)

  # Pure-C consumer of the ABI: proves c_api.h is valid C and that the
  # engine's symbols link unmangled from a C translation unit.
  add_executable(homti_c_smoke tests/c_api_smoke.c)
  target_include_directories(homti_c_smoke PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_link_libraries(homti_c_smoke PRIVATE homti_engine)
  set_target_properties(homti_c_smoke PROPERTIES LINKER_LANGUAGE CXX)
  add_test(NAME c_smoke COMMAND homti_c_smoke)
  set_tests_properties(unit PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    TIMEOUT 300)

  add_test(NAME smoke COMMAND homti --smoke 600)
  add_test(NAME bench COMMAND homti --bench 300)
  add_test(NAME shot COMMAND homti --shot "${CMAKE_BINARY_DIR}/homti_shot.png" --size 640x360)
  set_tests_properties(smoke bench shot PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# ---------------------------------------------------------------------------
# install / packaging
# ---------------------------------------------------------------------------
if(HOMTI_BUILD_APPS AND NOT HOMTI_TARGET_IOS)
  install(TARGETS homti RUNTIME DESTINATION bin)
endif()
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/balance.json" DESTINATION share/homti-foot/data)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/docs" DESTINATION share/homti-foot)

message(STATUS "homti-foot ${PROJECT_VERSION} (${HOMTI_GIT_SHA}) build=${CMAKE_BUILD_TYPE}")

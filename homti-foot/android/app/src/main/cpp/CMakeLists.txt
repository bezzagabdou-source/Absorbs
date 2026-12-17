# NDK build for the HOMTI FOOT Android shell.
#
# The engine is consumed as a CMake sub-project (tests and the CLI are
# switched off), which keeps one single definition of the engine's sources —
# there is no copied or generated build file to drift out of sync.
cmake_minimum_required(VERSION 3.22)
project(homti_android LANGUAGES C CXX)

get_filename_component(HOMTI_FOOT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)
if(NOT EXISTS "${HOMTI_FOOT_ROOT}/CMakeLists.txt")
  message(FATAL_ERROR "engine root not found at ${HOMTI_FOOT_ROOT}")
endif()

# Engine as a library only: no CLI, no test binaries on the device.
set(HOMTI_BUILD_APPS OFF CACHE BOOL "" FORCE)
set(HOMTI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${HOMTI_FOOT_ROOT}" engine)

add_library(homti_jni SHARED homti_jni.cpp)
target_link_libraries(homti_jni PRIVATE homti_engine log)
target_compile_options(homti_jni PRIVATE -Wall -Wextra -Wpedantic -Werror)

message(STATUS "homti-android: engine ${HOMTI_FOOT_ROOT}")

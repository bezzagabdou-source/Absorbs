# Camera Strike — native core (C++17).
# Built by AGP's externalNativeBuild; produces libcamerastrike.so which the
# Java layer loads via System.loadLibrary("camerastrike").

cmake_minimum_required(VERSION 3.22.1)
project(camerastrike LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(camerastrike SHARED
        jni_bridge.cpp
        core/engine.cpp)

# Headers are included as "core/engine.h" relative to this directory.
target_include_directories(camerastrike PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

find_library(log-lib log)
if(NOT log-lib)
    message(FATAL_ERROR "Android log library not found — is the NDK configured?")
endif()
target_link_libraries(camerastrike PRIVATE ${log-lib})

target_compile_options(camerastrike PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wno-unused-parameter)

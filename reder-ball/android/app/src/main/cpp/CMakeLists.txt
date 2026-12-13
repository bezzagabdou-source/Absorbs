cmake_minimum_required(VERSION 3.22.1)
project(rederball CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# engine lives at reder-ball/engine (5 levels up from android/app/src/main/cpp)
get_filename_component(ENGINE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../engine" REALPATH)

add_library(rederball SHARED
    ${CMAKE_CURRENT_SOURCE_DIR}/jni_bridge.cpp
    ${ENGINE_DIR}/src/ball.cpp
    ${ENGINE_DIR}/src/player.cpp
    ${ENGINE_DIR}/src/match.cpp
    ${ENGINE_DIR}/src/engine.cpp)

target_include_directories(rederball PRIVATE ${ENGINE_DIR}/include)

find_library(log-lib log)
target_link_libraries(rederball ${log-lib})

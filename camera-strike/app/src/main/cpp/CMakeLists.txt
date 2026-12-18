# Camera Strike — native core (C++17).
# Built by AGP's externalNativeBuild; produces libcamerastrike.so which the
# Java layer loads via System.loadLibrary("camerastrike").
#
# Native deps: Google Filament 1.82.0 (rendering + gltfio model loading).
# The android-native release tarball is fetched ONCE at configure time into
# camera-strike/.filament-sdk (gitignored; cached by CI) — same pattern as
# MetaversalCorp/Halogen (MIT). We link the C++ libraries statically and
# deliberately do NOT pull Filament's Java AAR: two Engine/EntityManager
# singleton copies would clash (linkpoint-quest finding).

cmake_minimum_required(VERSION 3.22.1)
project(camerastrike LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------- Filament
set(FILAMENT_VERSION 1.82.0)
set(FILAMENT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../..")
set(FILAMENT_DIR "${FILAMENT_DIR}/.filament-sdk")
set(FILAMENT_URL
    "https://github.com/google/filament/releases/download/v${FILAMENT_VERSION}/filament-v${FILAMENT_VERSION}-android-native.tgz")
set(FILAMENT_MARKER "${FILAMENT_DIR}/.ok")

if(NOT EXISTS "${FILAMENT_MARKER}")
    message(STATUS "Fetching Filament ${FILAMENT_VERSION} android-native SDK…")
    file(MAKE_DIRECTORY "${FILAMENT_DIR}")
    set(_tgz "${FILAMENT_DIR}/filament.tgz")

    # AGP may configure several ABIs in parallel — one fetcher at a time.
    file(LOCK "${FILAMENT_DIR}/fetch.lock" GUARD FILE TIMEOUT 900
         RESULT_VARIABLE _lock_result)
    if(NOT _lock_result STREQUAL "0")
        message(FATAL_ERROR "Could not lock ${FILAMENT_DIR}: ${_lock_result}")
    endif()

    # Re-check: another ABI's configure may have finished the job while we
    # waited on the lock (the CI workflow also prefetches the tarball).
    if(NOT EXISTS "${FILAMENT_MARKER}")
        if(EXISTS "${_tgz}")
            file(SIZE "${_tgz}" _tgz_size)
        else()
            set(_tgz_size 0)
        endif()
        # The release tarball is ~99 MB; anything smaller is a truncated
        # leftover from an interrupted run — start over.
        if(_tgz_size LESS 90000000)
            file(REMOVE "${_tgz}")
            set(_downloaded FALSE)
            foreach(_attempt RANGE 1 3)
                message(STATUS "Downloading Filament (attempt ${_attempt}/3)…")
                file(DOWNLOAD "${FILAMENT_URL}" "${_tgz}"
                     STATUS _dl_status
                     TIMEOUT 900
                     INACTIVITY_TIMEOUT 120)
                list(GET _dl_status 0 _dl_code)
                list(GET _dl_status 1 _dl_msg)
                if(_dl_code EQUAL 0)
                    set(_downloaded TRUE)
                    break()
                endif()
                file(REMOVE "${_tgz}")
                message(WARNING "Filament download failed (${_dl_code}): ${_dl_msg}")
            endforeach()
            if(NOT _downloaded)
                file(LOCK "${FILAMENT_DIR}/fetch.lock" RELEASE)
                message(FATAL_ERROR
                    "Filament download failed after 3 attempts.\n"
                    "URL: ${FILAMENT_URL}\n"
                    "Prefetch it manually into ${_tgz} (≈99 MB) and re-run.")
            endif()
        endif()

        set(_extract "${FILAMENT_DIR}/_extract")
        file(REMOVE_RECURSE "${_extract}")
        file(ARCHIVE_EXTRACT INPUT "${_tgz}" DESTINATION "${_extract}")
        # Flatten the single top-level directory the release tarball ships with.
        file(GLOB _children RELATIVE "${_extract}" "${_extract}/*")
        list(LENGTH _children _cn)
        if(_cn EQUAL 1)
            list(GET _children 0 _only)
            if(IS_DIRECTORY "${_extract}/${_only}")
                file(COPY "${_extract}/${_only}/" DESTINATION "${FILAMENT_DIR}")
            else()
                file(COPY "${_extract}/${_only}" DESTINATION "${FILAMENT_DIR}")
            endif()
        else()
            file(COPY "${_extract}/" DESTINATION "${FILAMENT_DIR}")
        endif()
        file(REMOVE_RECURSE "${_extract}")
        file(REMOVE "${_tgz}")
        file(TOUCH "${FILAMENT_MARKER}")
        message(STATUS "Filament SDK ready at ${FILAMENT_DIR}")
    endif()
    file(LOCK "${FILAMENT_DIR}/fetch.lock" RELEASE)
endif()

# Probe the SDK layout (release root, or a nested filament/ folder).
set(FIL_ROOT "")
if(EXISTS "${FILAMENT_DIR}/include" AND EXISTS "${FILAMENT_DIR}/lib/${ANDROID_ABI}")
    set(FIL_ROOT "${FILAMENT_DIR}")
elseif(EXISTS "${FILAMENT_DIR}/filament/include"
       AND EXISTS "${FILAMENT_DIR}/filament/lib/${ANDROID_ABI}")
    set(FIL_ROOT "${FILAMENT_DIR}/filament")
endif()
if(NOT FIL_ROOT)
    message(FATAL_ERROR
        "Filament SDK layout not recognized under ${FILAMENT_DIR} "
        "(expected include/ + lib/${ANDROID_ABI}/ at the root or in filament/).")
endif()

file(GLOB FIL_LIBS "${FIL_ROOT}/lib/${ANDROID_ABI}/*.a")
list(LENGTH FIL_LIBS _fil_count)
if(_fil_count EQUAL 0)
    message(FATAL_ERROR
        "No Filament static libraries found in ${FIL_ROOT}/lib/${ANDROID_ABI}")
endif()
message(STATUS "Filament libs (${ANDROID_ABI}): ${_fil_count} archives from ${FIL_ROOT}")

# ----------------------------------------------------------------- target
add_library(camerastrike SHARED
        jni_bridge.cpp
        core/engine.cpp
        game/training_range.cpp
        game/weapon_system.cpp
        render/renderer.cpp)

# Headers are included as "core/engine.h" relative to this directory.
target_include_directories(camerastrike PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${FIL_ROOT}/include)

find_library(log-lib log)
if(NOT log-lib)
    message(FATAL_ERROR "Android log library not found — is the NDK configured?")
endif()
find_library(android-lib android)
find_library(vulkan-lib vulkan)
find_library(egl-lib EGL)
find_library(gles-lib GLESv3)
find_library(dl-lib dl)
find_library(z-lib z)

# -fno-rtti: the prebuilt Filament archives are built without RTTI; mixing
# would produce undefined typeinfo symbols (linkpoint-quest finding).
target_compile_options(camerastrike PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wno-unused-parameter
        -fno-rtti)

# Missing transitive system libs become build errors, not runtime crashes.
target_link_options(camerastrike PRIVATE
        -Wl,--no-undefined)

# The whole Filament archive set goes into one link group so cross-references
# between filament/backend/utils/filamat/gltfio resolve regardless of order.
target_link_libraries(camerastrike PRIVATE
        -Wl,--start-group ${FIL_LIBS} -Wl,--end-group
        ${log-lib}
        ${android-lib}
        ${vulkan-lib}
        ${egl-lib}
        ${gles-lib}
        ${dl-lib}
        ${z-lib})

# SPDX-License-Identifier: AGPL-3.0-or-later
cmake_minimum_required(VERSION 3.25)

include(cmake/ProjectInfo.cmake)

project(Loudna
    VERSION 0.1.0
    DESCRIPTION "Open-source loudness meter (ITU-R BS.1770 / EBU R 128) - standalone and plug-in"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(LM_BUILD_TESTS "Build the unit and conformance tests" ON)
option(LM_BUILD_APP   "Build the standalone application and plug-ins (requires JUCE)" ON)
option(LM_ENABLE_ASIO "Enable the ASIO driver type on Windows (SDK downloaded unless LM_ASIO_SDK_DIR is set)" ${WIN32})
option(LM_ENABLE_ADM "Render ADM (object-based) files with the open EBU BS.2127 libraries" ON)
option(LM_BUILD_OBS_PLUGIN "Build the OBS Studio filter that sends audio to the application" ${WIN32})
set(LM_ASIO_SDK_DIR "" CACHE PATH "Path to an ASIO SDK (GPLv3 option); empty = download the pinned version")

if(LM_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(libs/loudness)
add_subdirectory(libs/bridge)

if(LM_BUILD_APP)
    include(cmake/FFmpeg.cmake)
    if(LM_ENABLE_ADM)
        include(cmake/AdmRenderer.cmake)
    endif()
    add_subdirectory(src/app)
    add_subdirectory(src/cli)
endif()

if(LM_BUILD_OBS_PLUGIN)
    add_subdirectory(src/obs)
endif()

if(WIN32 AND LM_BUILD_APP)
    include(cmake/Installer.cmake)
endif()

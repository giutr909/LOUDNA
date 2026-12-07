# SPDX-License-Identifier: AGPL-3.0-or-later
# Open ADM rendering (ITU-R BS.2076 metadata, ITU-R BS.2127 renderer).
#
# Dependencies, fetched at configure time and pinned (never committed):
#   - libbw64, libadm, libear: EBU open-source libraries, Apache-2.0
#   - Boost headers (used by libadm / libear): Boost Software License 1.0
#   - Eigen (MPL-2.0) and xsimd (BSD-3-Clause), submodules of libear
#
# Defines the target lm_adm (renderer front-end, see src/app/media/AdmRenderer.cpp
# for the code that uses it) when LM_ENABLE_ADM is ON.

include(FetchContent)

# Boost: header-only use. The "b2-nodocs" archive keeps the classic boost/ layout.
FetchContent_Declare(lm_boost
    URL https://github.com/boostorg/boost/releases/download/boost-1.87.0/boost-1.87.0-b2-nodocs.tar.xz
    URL_HASH SHA256=3abd7a51118a5dd74673b25e0a3f0a4ab1752d8d618f4b8cea84a603aeecc680
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR do-not-add) # headers only: Boost itself is not configured
FetchContent_MakeAvailable(lm_boost)

# The EBU projects use find_package(Boost) (classic FindBoost module).
set(BOOST_ROOT "${lm_boost_SOURCE_DIR}" CACHE PATH "" FORCE)
set(Boost_INCLUDE_DIR "${lm_boost_SOURCE_DIR}" CACHE PATH "" FORCE)
set(Boost_NO_SYSTEM_PATHS ON CACHE BOOL "" FORCE)
set(Boost_NO_BOOST_CMAKE ON CACHE BOOL "" FORCE)

# Make the sub-projects honour our options and static MSVC runtime.
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0144 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0167 OLD)

set(BUILD_SHARED_LIBS OFF)
set(BW64_UNIT_TESTS OFF)
set(BW64_EXAMPLES OFF)
set(BW64_PACKAGE_AND_INSTALL OFF)
set(ADM_UNIT_TESTS OFF)
set(ADM_EXAMPLES OFF)
set(ADM_PACKAGE_AND_INSTALL OFF)
set(ADM_HIDE_INTERNAL_SYMBOLS OFF)
set(EAR_UNIT_TESTS OFF)
set(EAR_EXAMPLES OFF)
set(EAR_PACKAGE_AND_INSTALL OFF)
set(EAR_HIDE_INTERNAL_SYMBOLS OFF)
set(EAR_SIMD OFF) # scalar extent panner: simpler build, same results

FetchContent_Declare(lm_libbw64
    GIT_REPOSITORY https://github.com/ebu/libbw64.git
    GIT_TAG d3dae5c74deada286994c8a4c2a03edd82d65589)
FetchContent_Declare(lm_libadm
    GIT_REPOSITORY https://github.com/ebu/libadm.git
    GIT_TAG aed1ac5aea2844da374712a2b51339a09485df6f)
FetchContent_Declare(lm_libear
    GIT_REPOSITORY https://github.com/ebu/libear.git
    GIT_TAG 2db69f8fcea0bc5db8a78e14a9c2ae6ed4283c15
    GIT_SUBMODULES submodules/eigen submodules/xsimd
    GIT_SUBMODULES_RECURSE FALSE)
FetchContent_MakeAvailable(lm_libbw64 lm_libadm lm_libear)

# Third-party code: no warnings from it in our build output.
set_target_properties(bw64 adm ear PROPERTIES SYSTEM TRUE)
foreach(_lm_t adm ear)
    if(TARGET ${_lm_t} AND MSVC)
        target_compile_options(${_lm_t} PRIVATE /W0 /bigobj)
    endif()
endforeach()

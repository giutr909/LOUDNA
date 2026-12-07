# SPDX-License-Identifier: AGPL-3.0-or-later
include(FetchContent)
include(${PROJECT_SOURCE_DIR}/cmake/VerifyPin.cmake)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)
lm_verify_git_commit(Catch2 "${catch2_SOURCE_DIR}" 08092139210881f01a34e60c5f2fd6afa0ea4024) # tag v3.16.1

add_executable(bridge_tests test_bridge.cpp)
target_link_libraries(bridge_tests PRIVATE lmbridge::bridge Catch2::Catch2WithMain)

include(CTest)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(bridge_tests)

# Test tool that stands in for the OBS filter (not installed).
add_executable(bridge_sender bridge_sender.cpp)
target_link_libraries(bridge_sender PRIVATE lmbridge::bridge)

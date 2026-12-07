# SPDX-License-Identifier: AGPL-3.0-or-later
# Local audio bridge (shared memory) between host integrations and the app.

add_library(lm_bridge STATIC src/AudioBridge.cpp)
add_library(lmbridge::bridge ALIAS lm_bridge)

target_include_directories(lm_bridge PUBLIC include)
target_compile_features(lm_bridge PUBLIC cxx_std_17)
set_target_properties(lm_bridge PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(UNIX AND NOT APPLE)
    target_link_libraries(lm_bridge PRIVATE rt)
endif()

if(MSVC)
    target_compile_options(lm_bridge PRIVATE /W4 /permissive- /wd4324) # 4324: intended cache-line padding
else()
    target_compile_options(lm_bridge PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(LM_BUILD_TESTS)
    add_subdirectory(tests)
endif()

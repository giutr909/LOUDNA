# SPDX-License-Identifier: AGPL-3.0-or-later
# OBS Studio filter: sends a source's audio to the application (local bridge).
# libobs is GPL-2.0-or-later, compatible with this project's AGPL-3.0-or-later.

include(${PROJECT_SOURCE_DIR}/cmake/LibObs.cmake)

add_library(lm_obs_filter MODULE plugin.cpp)
target_link_libraries(lm_obs_filter PRIVATE lmbridge::bridge lm_libobs)
target_compile_features(lm_obs_filter PRIVATE cxx_std_17)
set_target_properties(lm_obs_filter PROPERTIES
    OUTPUT_NAME "loudna-obs"
    PREFIX "")
if(MSVC)
    target_compile_options(lm_obs_filter PRIVATE /W4 /permissive- /external:W0 /utf-8)
endif()

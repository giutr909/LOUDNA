# SPDX-License-Identifier: AGPL-3.0-or-later
# Framework-independent loudness measurement core (ITU-R BS.1770-5, EBU R 128).

add_library(loudness_core STATIC
    src/ChannelLayout.cpp
    src/GatedHistogram.cpp
    src/LoudnessMeter.cpp
    src/Standards.cpp
    src/TruePeak.cpp
)
add_library(loudness::core ALIAS loudness_core)

target_include_directories(loudness_core PUBLIC include)
target_compile_features(loudness_core PUBLIC cxx_std_20)
set_target_properties(loudness_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(loudness_core PRIVATE /W4 /permissive- /fp:precise)
else()
    target_compile_options(loudness_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wno-sign-conversion)
endif()

if(LM_BUILD_TESTS)
    add_subdirectory(tests)
endif()

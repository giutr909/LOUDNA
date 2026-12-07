# SPDX-License-Identifier: AGPL-3.0-or-later
# Command-line analyser (batch measurement of audio files).

juce_add_console_app(lm_analyze PRODUCT_NAME "loudna-analyze")

target_sources(lm_analyze PRIVATE
    main.cpp
    ../app/ChannelMapping.cpp
    ../app/Log.cpp
    ../app/media/AdmRenderer.cpp
    ../app/media/Ffmpeg.cpp
    ../app/media/MediaAnalysis.cpp)

target_compile_definitions(lm_analyze PRIVATE
    LM_PRODUCT_NAME="${LM_PRODUCT_NAME}"
    LM_VERSION_STRING="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1
    JUCE_USE_WINDOWS_MEDIA_FORMAT=1)

target_link_libraries(lm_analyze
    PRIVATE
        loudness::core
        juce::juce_audio_formats
        juce::juce_events
        juce::juce_graphics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
set_target_properties(lm_analyze PROPERTIES OUTPUT_NAME "loudna-analyze")
lm_copy_ffmpeg(lm_analyze)

if(LM_ENABLE_ADM)
    target_link_libraries(lm_analyze PRIVATE adm ear bw64)
    target_compile_definitions(lm_analyze PRIVATE LM_HAVE_ADM=1)
endif()

# ADM rendering regression test: known-loudness ADM BWF files through the CLI.
if(LM_ENABLE_ADM AND LM_BUILD_TESTS)
    add_executable(lm_make_adm_files tests/make_adm_files.cpp)
    target_compile_features(lm_make_adm_files PRIVATE cxx_std_17)
    add_test(NAME adm_rendering
        COMMAND ${CMAKE_COMMAND}
            -DGENERATOR=$<TARGET_FILE:lm_make_adm_files>
            -DCLI=$<TARGET_FILE:lm_analyze>
            -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/adm-test
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/CheckAdm.cmake)
endif()

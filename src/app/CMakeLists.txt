# SPDX-License-Identifier: AGPL-3.0-or-later
# Standalone application and plug-ins, built with JUCE 8 (AGPLv3 edition).

include(FetchContent)
include(${PROJECT_SOURCE_DIR}/cmake/VerifyPin.cmake)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
lm_verify_git_commit(JUCE "${juce_SOURCE_DIR}" 91ad83ae34a81e0833b1a2b0866f54846370ae53) # tag 8.0.15

set(LM_FORMATS Standalone VST3)
if(APPLE)
    list(APPEND LM_FORMATS AU)
endif()

juce_add_plugin(${LM_PRODUCT_TARGET}
    PRODUCT_NAME "${LM_PRODUCT_NAME}"
    COMPANY_NAME "${LM_VENDOR_NAME}"
    COMPANY_WEBSITE "${LM_PROJECT_URL}"
    BUNDLE_ID "${LM_BUNDLE_ID}"
    ICON_BIG "${PROJECT_SOURCE_DIR}/resources/icons/loudna-icon-1024.png"
    ICON_SMALL "${PROJECT_SOURCE_DIR}/resources/icons/loudna-icon-256.png"
    VERSION ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE ${LM_VENDOR_CODE}
    PLUGIN_CODE ${LM_PLUGIN_CODE}
    FORMATS ${LM_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Analyzer
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Audio input is used only to measure loudness. Nothing is recorded or sent anywhere."
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(${LM_PRODUCT_TARGET} PRIVATE
    AppSettings.cpp
    BridgeInput.cpp
    LoopbackInput.cpp
    ChannelMapping.cpp
    Localisation.cpp
    Log.cpp
    PluginEditor.cpp
    PluginProcessor.cpp
    StandaloneApp.cpp
    UiSnapshot.cpp
    media/AdmRenderer.cpp
    media/Ffmpeg.cpp
    media/MediaAnalysis.cpp
    media/MediaPool.cpp
    media/Player.cpp
    Reports.cpp
    ui/FileViews.cpp
    ui/MeterOptions.cpp
    ui/Radar.cpp
    ui/SettingsView.cpp
    ui/Theme.cpp
    ui/Views.cpp
    ui/Widgets.cpp)

juce_add_binary_data(lm_resources
    NAMESPACE LmResources
    SOURCES
        ${PROJECT_SOURCE_DIR}/resources/translations/pt-BR.txt
        ${PROJECT_SOURCE_DIR}/resources/translations/es-ES.txt
        ${PROJECT_SOURCE_DIR}/resources/fonts/Inter-Regular.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/Inter-SemiBold.ttf
        ${PROJECT_SOURCE_DIR}/resources/fonts/FiraCode-Medium.ttf)

target_compile_definitions(${LM_PRODUCT_TARGET} PUBLIC
    LM_PRODUCT_NAME="${LM_PRODUCT_NAME}"
    LM_VERSION_STRING="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1
    JUCE_USE_WINDOWS_MEDIA_FORMAT=1
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

# Audio driver back-ends per platform. ASIO is added below when enabled.
if(WIN32)
    target_compile_definitions(${LM_PRODUCT_TARGET} PUBLIC JUCE_WASAPI=1 JUCE_DIRECTSOUND=1)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(${LM_PRODUCT_TARGET} PUBLIC JUCE_ALSA=1 JUCE_JACK=1)
endif()

if(WIN32 AND LM_ENABLE_ASIO)
    if(LM_ASIO_SDK_DIR STREQUAL "")
        # ASIO SDK, dual licensed (proprietary or GPLv3; used here under GPLv3).
        # Downloaded at configure time and pinned; never committed.
        include(FetchContent)
        FetchContent_Declare(lm_asiosdk
            URL https://download.steinberg.net/sdk_downloads/ASIO-SDK_2.3.4_2025-10-15.zip
            URL_HASH SHA256=d5ebf0c20dd2c5f43771fd0c1418f4b361bf52434ee670097cfa6b3a335e2eca
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            SOURCE_SUBDIR do-not-add)
        FetchContent_MakeAvailable(lm_asiosdk)
        set(LM_ASIO_SDK_DIR "${lm_asiosdk_SOURCE_DIR}")
    endif()
    if(NOT EXISTS "${LM_ASIO_SDK_DIR}/common/iasiodrv.h")
        message(FATAL_ERROR "LM_ENABLE_ASIO is ON but LM_ASIO_SDK_DIR does not point to the ASIO SDK")
    endif()
    target_include_directories(${LM_PRODUCT_TARGET} PRIVATE "${LM_ASIO_SDK_DIR}/common")
    target_compile_definitions(${LM_PRODUCT_TARGET} PUBLIC JUCE_ASIO=1)
    message(STATUS "LOUDNA: ASIO driver type enabled (SDK: ${LM_ASIO_SDK_DIR})")
elseif(WIN32)
    message(STATUS "LOUDNA: ASIO driver type DISABLED (LM_ENABLE_ASIO=OFF)")
endif()

target_link_libraries(${LM_PRODUCT_TARGET}
    PRIVATE
        loudness::core
        lmbridge::bridge
        lm_resources
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# FFmpeg next to the standalone application (the plug-ins measure the host
# track and do not decode files).
if(TARGET ${LM_PRODUCT_TARGET}_Standalone)
    lm_copy_ffmpeg(${LM_PRODUCT_TARGET}_Standalone)
endif()

if(LM_ENABLE_ADM)
    target_link_libraries(${LM_PRODUCT_TARGET} PRIVATE adm ear bw64)
    target_compile_definitions(${LM_PRODUCT_TARGET} PRIVATE LM_HAVE_ADM=1)
endif()

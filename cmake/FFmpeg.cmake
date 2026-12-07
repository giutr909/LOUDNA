# SPDX-License-Identifier: AGPL-3.0-or-later
# Bundled FFmpeg (LGPL, shared build) used as an external program to decode
# video containers and codecs that the built-in decoders do not support.
#
# FFmpeg is not linked into this project: ffmpeg/ffprobe run as separate
# processes. The archive is pinned by URL and SHA-256 and is downloaded at
# configure time; set LM_BUNDLE_FFMPEG=OFF to build without it (the
# application then searches the PATH or a folder chosen in its settings).

option(LM_BUNDLE_FFMPEG "Download FFmpeg (LGPL build) and copy it next to the executables" ${WIN32})

set(LM_FFMPEG_DIR "" CACHE INTERNAL "Folder with the bundled FFmpeg files")

if(LM_BUNDLE_FFMPEG)
    if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(_lm_ff_version "n8.1.4")
        set(_lm_ff_url "https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/autobuild-2026-12-03-12-48/ffmpeg-n8.1.4-win64-lgpl-shared-8.1.zip")
        set(_lm_ff_sha256 "9b5b520180e6b356a4b8d56ec350fb48d6bb648caaedc5a156dfdbba8a0b5f1f")
        set(_lm_ff_root "${CMAKE_BINARY_DIR}/_deps/ffmpeg")
        set(_lm_ff_zip "${CMAKE_BINARY_DIR}/_deps/ffmpeg-dl/ffmpeg-${_lm_ff_version}.zip")

        file(DOWNLOAD "${_lm_ff_url}" "${_lm_ff_zip}" EXPECTED_HASH SHA256=${_lm_ff_sha256} SHOW_PROGRESS)

        if(NOT EXISTS "${_lm_ff_root}/.extracted-${_lm_ff_sha256}")
            file(REMOVE_RECURSE "${_lm_ff_root}")
            file(ARCHIVE_EXTRACT INPUT "${_lm_ff_zip}" DESTINATION "${_lm_ff_root}/raw")
            file(GLOB _lm_ff_top LIST_DIRECTORIES true "${_lm_ff_root}/raw/*")
            list(GET _lm_ff_top 0 _lm_ff_top)
            # Only what the application needs: no ffplay, headers or import libraries.
            file(GLOB _lm_ff_files "${_lm_ff_top}/bin/ffmpeg.exe" "${_lm_ff_top}/bin/ffprobe.exe" "${_lm_ff_top}/bin/*.dll")
            file(COPY ${_lm_ff_files} DESTINATION "${_lm_ff_root}/dist")
            file(COPY "${_lm_ff_top}/LICENSE.txt" DESTINATION "${_lm_ff_root}/dist")
            file(WRITE "${_lm_ff_root}/dist/SOURCE.txt"
                "FFmpeg ${_lm_ff_version}, LGPL v2.1 or later, shared build.\n"
                "Binary archive: ${_lm_ff_url}\n"
                "SHA-256: ${_lm_ff_sha256}\n"
                "Corresponding source: https://git.ffmpeg.org/ffmpeg.git (tag ${_lm_ff_version})\n"
                "Build scripts: https://github.com/FFmpeg-Builds/FFmpeg-Builds\n")
            file(REMOVE_RECURSE "${_lm_ff_root}/raw")
            file(TOUCH "${_lm_ff_root}/.extracted-${_lm_ff_sha256}")
        endif()
        set(LM_FFMPEG_DIR "${_lm_ff_root}/dist" CACHE INTERNAL "Folder with the bundled FFmpeg files")
        message(STATUS "Bundled FFmpeg ${_lm_ff_version}: ${LM_FFMPEG_DIR}")
    else()
        message(STATUS "LM_BUNDLE_FFMPEG: no pinned build for this platform; use the system FFmpeg")
    endif()
endif()

# Copies the bundled FFmpeg into <target dir>/ffmpeg after each build.
function(lm_copy_ffmpeg target)
    if(LM_FFMPEG_DIR)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory "${LM_FFMPEG_DIR}" "$<TARGET_FILE_DIR:${target}>/ffmpeg"
            VERBATIM)
    endif()
endfunction()

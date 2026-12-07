# SPDX-License-Identifier: AGPL-3.0-or-later
# ADM rendering test: generates ADM BWF files with known loudness, measures
# them with the CLI (rendered to 7.1.4) and checks the integrated loudness.
#   cmake -DGENERATOR=<make_adm_files> -DCLI=<loudna-analyze> -DWORK_DIR=<dir> -P CheckAdm.cmake

file(MAKE_DIRECTORY "${WORK_DIR}")
execute_process(COMMAND "${GENERATOR}" "${WORK_DIR}" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "generator failed")
endif()

# math(EXPR) is integer-only: convert "-21.5" / "-22.25" to hundredths.
function(to_hundredths value out)
    if(NOT value MATCHES "^(-?)([0-9]+)(\\.([0-9]*))?$")
        message(FATAL_ERROR "not a number: ${value}")
    endif()
    set(sign "${CMAKE_MATCH_1}")
    set(int "${CMAKE_MATCH_2}")
    string(SUBSTRING "${CMAKE_MATCH_4}00" 0 2 frac)
    math(EXPR v "${int} * 100 + 1${frac} - 100")
    if(sign STREQUAL "-")
        math(EXPR v "0 - ${v}")
    endif()
    set(${out} ${v} PARENT_SCOPE)
endfunction()

set(cases
    "adm_bed_stereo.wav=-23.0"
    "adm_object_front.wav=-23.0"
    "adm_object_side.wav=-21.5"
    "adm_object_jump.wav=-22.2")

foreach(case IN LISTS cases)
    string(REPLACE "=" ";" parts "${case}")
    list(GET parts 0 name)
    list(GET parts 1 expected)
    execute_process(
        COMMAND "${CLI}" --json --no-ffmpeg --adm-layout 4+7+0 "${WORK_DIR}/${name}"
        OUTPUT_VARIABLE json RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "${name}: CLI exit code ${rc}")
    endif()
    string(JSON decoder GET "${json}" 0 decoder)
    string(JSON measured GET "${json}" 0 integratedLufs)
    if(NOT decoder MATCHES "BS.2127")
        message(FATAL_ERROR "${name}: not rendered as ADM (decoder: ${decoder})")
    endif()
    to_hundredths("${measured}" m)
    to_hundredths("${expected}" e)
    math(EXPR diff_x100 "${m} - ${e}")
    if(diff_x100 GREATER 10 OR diff_x100 LESS -10)
        message(FATAL_ERROR "${name}: ${measured} LUFS, expected ${expected} +/- 0.1")
    endif()
    message(STATUS "${name}: ${measured} LUFS (expected ${expected})")
endforeach()

# SPDX-License-Identifier: AGPL-3.0-or-later
# Windows installer: when Inno Setup 6 is found, the Release build also compiles
# packaging/windows/installer.iss into build/installer/ (target lm_installer).

find_program(LM_ISCC ISCC
    HINTS "$ENV{LOCALAPPDATA}/Programs/Inno Setup 6"
          "$ENV{ProgramFiles\(x86\)}/Inno Setup 6"
          "$ENV{ProgramFiles}/Inno Setup 6"
    DOC "Inno Setup 6 command-line compiler")

if(NOT LM_ISCC)
    message(STATUS "Inno Setup 6 not found: the installer will not be built")
    return()
endif()
message(STATUS "Installer: ${LM_ISCC}")

set(_lm_installer_deps Loudna_Standalone Loudna_VST3 lm_analyze)
if(TARGET lm_obs_filter)
    list(APPEND _lm_installer_deps lm_obs_filter)
endif()

# Built with "ALL" but only in the Release configuration (other configurations print a note).
add_custom_target(lm_installer ALL
    COMMAND "$<IF:$<CONFIG:Release>,${LM_ISCC},${CMAKE_COMMAND}>"
            "$<IF:$<CONFIG:Release>,/Q,-E>"
            "$<IF:$<CONFIG:Release>,/DBuildDir=${CMAKE_BINARY_DIR},echo>"
            "$<IF:$<CONFIG:Release>,/DAppVersion=${PROJECT_VERSION},installer: Release only>"
            "$<$<CONFIG:Release>:${CMAKE_SOURCE_DIR}/packaging/windows/installer.iss>"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/packaging/windows"
    COMMENT "Windows installer"
    VERBATIM)
add_dependencies(lm_installer ${_lm_installer_deps})

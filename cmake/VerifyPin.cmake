# SPDX-License-Identifier: AGPL-3.0-or-later
# Supply-chain check for dependencies fetched from Git by tag.
#
# A Git tag can be moved to another commit after the fact. The fetches stay
# shallow (by tag, fast), and this check makes the configure step fail if the
# checked-out commit is not the one recorded here. Update the hash together
# with the tag, after reviewing the new release.

find_package(Git REQUIRED)

# lm_verify_git_commit(<name> <source dir> <expected commit SHA-1>)
function(lm_verify_git_commit name dir expected)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${dir}" rev-parse HEAD
        OUTPUT_VARIABLE _lm_head
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE _lm_rc)
    if(NOT _lm_rc EQUAL 0)
        message(FATAL_ERROR "${name}: could not read the fetched commit in ${dir}")
    endif()
    if(NOT _lm_head STREQUAL expected)
        message(FATAL_ERROR
            "${name}: fetched commit ${_lm_head} does not match the pinned commit ${expected}.\n"
            "The upstream tag may have been moved. Delete ${dir} and configure again; if the "
            "mismatch persists, review the release before updating the pin.")
    endif()
endfunction()

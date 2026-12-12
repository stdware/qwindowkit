# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Parses the application information that the functions describing a binary accept, and applies
# the defaults.
#
# qwk_parse_application_info(<function> <target> <keywords> <arguments>...)
#
# <keywords> is the list of the accepted keywords out of NAME, VERSION, DESCRIPTION, COPYRIGHT and
# ICON, each with one value. The function fails with a message that names <function> if <target> is
# not a target or if <arguments> contains an unknown argument. It sets FUNC_NAME, FUNC_VERSION,
# FUNC_DESCRIPTION, FUNC_COPYRIGHT and FUNC_ICON in the scope of the caller. NAME defaults to the
# target name, VERSION to PROJECT_VERSION or to 0.0.0.0 if PROJECT_VERSION is empty, DESCRIPTION to
# PROJECT_DESCRIPTION or to NAME if PROJECT_DESCRIPTION is empty, and COPYRIGHT to NAME. ICON has no
# default.
#]]
function(qwk_parse_application_info _function _target _keywords)
    if(NOT TARGET ${_target})
        message(FATAL_ERROR "${_function}: '${_target}' is not a target")
    endif()

    set(options)
    set(oneValueArgs ${_keywords})
    set(multiValueArgs)
    cmake_parse_arguments(FUNC "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(FUNC_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "${_function}: unknown arguments: ${FUNC_UNPARSED_ARGUMENTS}")
    endif()

    if(NOT FUNC_NAME)
        set(FUNC_NAME "${_target}")
    endif()

    if(NOT FUNC_VERSION)
        set(FUNC_VERSION "${PROJECT_VERSION}")
    endif()

    if(NOT FUNC_VERSION)
        set(FUNC_VERSION "0.0.0.0")
    endif()

    if(NOT FUNC_DESCRIPTION)
        set(FUNC_DESCRIPTION "${PROJECT_DESCRIPTION}")
    endif()

    if(NOT FUNC_DESCRIPTION)
        set(FUNC_DESCRIPTION "${FUNC_NAME}")
    endif()

    if(NOT FUNC_COPYRIGHT)
        set(FUNC_COPYRIGHT "${FUNC_NAME}")
    endif()

    foreach(_keyword NAME VERSION DESCRIPTION COPYRIGHT ICON)
        set(FUNC_${_keyword} "${FUNC_${_keyword}}" PARENT_SCOPE)
    endforeach()
endfunction()

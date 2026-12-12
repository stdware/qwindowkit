# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Returns the components of a version padded to four, which Windows version resources and assembly
# manifests require.
#
# qwk_get_four_part_version(<function> <version> <out>)
#
# Missing components are 0, and <out> receives the four components as a list. The function fails
# with a message that names <function> if <version> has more than four components.
#]]
function(qwk_get_four_part_version _function _version _out)
    string(REPLACE "." ";" _parts "${_version}")
    list(LENGTH _parts _count)

    if(_count GREATER 4)
        message(FATAL_ERROR "${_function}: VERSION has more than four components")
    endif()

    while(_count LESS 4)
        list(APPEND _parts 0)
        math(EXPR _count "${_count} + 1")
    endwhile()

    set(${_out} "${_parts}" PARENT_SCOPE)
endfunction()

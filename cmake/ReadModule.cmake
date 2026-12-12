# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Reads a list of inputs shared by CMake and the native qmake projects.
#
# qwk_read_array(<out> <path>...)
# qwk_read_module(<out> <module> <field>...)
#
# The module names and array fields are keys of src/modules.json. The arrays are concatenated
# in argument order. qwk_module_sources selects the common and platform sources of a library.
#]]
set(_qwk_manifest "${CMAKE_CURRENT_LIST_DIR}/../src/modules.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_qwk_manifest}")
file(READ "${_qwk_manifest}" QWK_MANIFEST)

function(qwk_read_array _out)
    set(_values)
    string(JSON _count LENGTH "${QWK_MANIFEST}" ${ARGN})
    if(_count)
        math(EXPR _last "${_count} - 1")
        foreach(_index RANGE 0 ${_last})
            string(JSON _item GET "${QWK_MANIFEST}" ${ARGN} ${_index})
            # A feature description can contain CMake list separators.
            string(REPLACE ";" "\\;" _item "${_item}")
            list(APPEND _values "${_item}")
        endforeach()
    endif()
    set(${_out} "${_values}" PARENT_SCOPE)
endfunction()

function(qwk_read_module _out _module)
    set(_values)
    foreach(_field IN LISTS ARGN)
        qwk_read_array(_items "${_module}" "${_field}")
        list(APPEND _values ${_items})
    endforeach()
    set(${_out} "${_values}" PARENT_SCOPE)
endfunction()

# Returns the source list for the current target platform.
function(qwk_module_sources _out _module)
    if(WIN32)
        set(_platform windows)
    elseif(APPLE)
        set(_platform macos)
    else()
        set(_platform linux)
    endif()
    qwk_read_module(_sources "${_module}" sources "${_platform}")
    set(${_out} "${_sources}" PARENT_SCOPE)
endfunction()

# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# qwk_install_libraries(<targets...>)
#
# Exports libraries and QML resource objects with the module install layout.
# Requires src/conf.cmake and qwk_install_program_database. Call only for installation builds.
#]]
function(qwk_install_libraries)
    install(TARGETS ${ARGN} EXPORT "${QWINDOWKIT_EXPORT}"
        RUNTIME DESTINATION "${QWINDOWKIT_INSTALL_RUNTIME_DIR}"
        LIBRARY DESTINATION "${QWINDOWKIT_INSTALL_LIBRARY_DIR}"
        ARCHIVE DESTINATION "${QWINDOWKIT_INSTALL_LIBRARY_DIR}"
        OBJECTS DESTINATION "${QWINDOWKIT_INSTALL_LIBRARY_DIR}"
    )
    foreach(_target IN LISTS ARGN)
        get_target_property(_type ${_target} TYPE)
        if(_type STREQUAL "SHARED_LIBRARY")
            qwk_install_program_database(${_target} "${QWINDOWKIT_INSTALL_RUNTIME_DIR}")
        else()
            qwk_install_program_database(${_target} "${QWINDOWKIT_INSTALL_LIBRARY_DIR}")
        endif()
    endforeach()
endfunction()

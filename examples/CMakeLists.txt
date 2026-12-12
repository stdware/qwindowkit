# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

qt6_standard_project_setup(REQUIRES ${QWINDOWKIT_QT_MINIMUM_VERSION})
set(CMAKE_AUTORCC ON)

# Adds the example for a UI module, including its shared resources and platform metadata.
# The public module interface supplies the C++ standard, Qt dependencies and registration.
function(qwk_add_example _target _module _example)
    qwk_read_module(_sources "${_example}" sources)
    set(_resources "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/shared/resources")
    qt6_add_executable(${_target} ${_sources} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/shared/windowoptions.h"
        "${_resources}/shared.qrc" ${ARGN})
    target_link_libraries(${_target} PRIVATE QWK${_module})
    qwk_add_win_rc(${_target} ICON "${_resources}/app/example.ico")
    qwk_add_win_manifest(${_target})
    qwk_add_mac_bundle(${_target} ICON "${_resources}/app/example.icns")
endfunction()

foreach(_module IN LISTS QWK_UI_MODULES)
    if(_module IN_LIST QWK_ENABLED_MODULES)
        string(JSON _example GET "${QWK_MANIFEST}" "${_module}" example)
        add_subdirectory("${_example}")
    endif()
endforeach()

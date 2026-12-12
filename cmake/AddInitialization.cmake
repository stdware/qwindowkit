# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# qwk_add_initialization(<target> <module>)
#
# Links each UI registration source into the consuming binary. Static QML resource
# initialization sources are installed for build systems without CMake object libraries.
# Call after the module subdirectory has configured its QWK_INIT_SOURCES property.
#]]
function(qwk_add_initialization _target _module)
    if(_module STREQUAL "Core")
        return()
    endif()
    string(JSON _name GET "${QWK_MANIFEST}" "${_module}" initializer)
    set(_source "${CMAKE_CURRENT_SOURCE_DIR}/../share/${_name}")
    target_sources(${_target} INTERFACE
        "$<BUILD_INTERFACE:${_source}>"
        "$<INSTALL_INTERFACE:${QWINDOWKIT_INSTALL_INIT_DIR}/${_name}>"
    )
    if(QWINDOWKIT_INSTALL)
        set_property(TARGET ${_target} APPEND PROPERTY QWK_INIT_SOURCES "${_source}")
        get_target_property(_sources ${_target} QWK_INIT_SOURCES)
        install(FILES ${_sources} DESTINATION "${QWINDOWKIT_INSTALL_INIT_DIR}")
        foreach(_init_source IN LISTS _sources)
            get_filename_component(_file "${_init_source}" NAME)
            set_property(TARGET ${_target} APPEND PROPERTY QWK_INIT_FILES "${_file}")
        endforeach()
    endif()
endfunction()

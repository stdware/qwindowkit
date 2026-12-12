# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# qwk_add_install_package_rule()
#
# Installs the project export, package configuration and version file under the CMake
# package directory from src/conf.cmake. Requires ConfigureQt.cmake and CMakePackageConfigHelpers.
# A missing configuration template is an error because it defines component resolution.
#]]
function(qwk_add_install_package_rule)
    set(_name "${QWINDOWKIT_INSTALL_NAME}")
    set(_dir "${QWINDOWKIT_INSTALL_CMAKE_DIR}")
    set(_config "${CMAKE_CURRENT_BINARY_DIR}/${_name}Config")
    install(EXPORT "${QWINDOWKIT_EXPORT}" NAMESPACE "${QWINDOWKIT_INSTALL_NAMESPACE}::"
        DESTINATION "${_dir}")

    # The Core dependency is unconditional. An optional module must not trigger a second
    # lookup of the same Qt components or require an unrelated UI module.
    set(QWK_COMPONENT_DEPENDENCIES "")
    foreach(_module IN LISTS QWK_ENABLED_MODULES)
        set(_qt "${QWK_${_module}_DIRECT_QT}")
        set(_private "${QWK_${_module}_DIRECT_PRIVATE}")
        # A headers-only fallback has no imported target in the static link interface.
        foreach(_item IN LISTS _private)
            if(NOT TARGET Qt6::${_item}Private)
                list(REMOVE_ITEM _private "${_item}")
            endif()
        endforeach()
        string(APPEND QWK_COMPONENT_DEPENDENCIES
            "set(_qwk_${_module}_qt \"${_qt}\")\n"
            "set(_qwk_${_module}_private \"${_private}\")\n")
    endforeach()

    write_basic_package_version_file("${_config}Version.cmake"
        VERSION "${QWINDOWKIT_VERSION}" COMPATIBILITY AnyNewerVersion)
    configure_package_config_file("${CMAKE_CURRENT_SOURCE_DIR}/${_name}Config.cmake.in"
        "${_config}.cmake" INSTALL_DESTINATION "${_dir}")
    install(FILES "${_config}.cmake" "${_config}Version.cmake" DESTINATION "${_dir}")
endfunction()

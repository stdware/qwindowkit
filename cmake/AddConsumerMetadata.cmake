# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Generates the per-configuration link and initialization data for qmake, xmake and Meson.
#
# qwk_add_consumer_metadata(<targets...>)
#
# Call after collecting QWK_INIT_FILES. Library names include the platform prefix, suffix
# and configuration postfix. Relative paths permit relocation of the installed package.
# Requires cmake/GetIntegrationPaths.cmake and the install directories of src/conf.cmake.
#]]
function(qwk_add_consumer_metadata)
    set(_dir "${QWINDOWKIT_INSTALL_DATA_DIR}/integration")
    qwk_get_integration_paths(_prefix _init "${_dir}")
    set(_include "${QWINDOWKIT_INSTALL_INCLUDE_DIR}")
    set(_lib "${QWINDOWKIT_INSTALL_LIBRARY_DIR}")
    set(_qt "${QWINDOWKIT_QT_MINOR}")
    get_property(_system TARGET QWKCore PROPERTY QWK_STATIC_SYSTEM_LIBS)
    get_property(_frameworks TARGET QWKCore PROPERTY QWK_STATIC_FRAMEWORKS)

    # Native qmake expands the same global and per-target entries.
    set(_template "${CMAKE_CURRENT_SOURCE_DIR}/../share/integration.ini.in")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_template}")
    file(STRINGS "${_template}" _global REGEX "^[a-z]")
    file(STRINGS "${_template}" _entry REGEX "^@_target@")
    list(JOIN _global "\n" _global)
    list(JOIN _entry "\n" _entry)
    string(CONFIGURE "${_global}\n" _content @ONLY)

    set(_specs "${QWINDOWKIT_BUILD_DATA_DIR}/integration/mkspecs")
    set(_module_files)
    foreach(_target IN LISTS ARGN)
        # Install only enabled modules. A reconfigured tree can contain stale descriptors.
        string(TOLOWER "${_target}" _key)
        set(_module "qt_lib_${_key}.pri")
        get_property(_name TARGET ${_target} PROPERTY EXPORT_NAME)
        set(_depends ${QWK_${_name}_DIRECT_QT})
        if(QWK_${_name}_BASE)
            list(PREPEND _depends "QWK${QWK_${_name}_BASE}")
        endif()
        list(JOIN _depends " " _depends)
        string(TOLOWER "${_depends}" _depends)
        configure_file("../share/qmake/qt_lib.pri.in" "${_specs}/modules/${_module}" @ONLY NEWLINE_STYLE UNIX)
        list(APPEND _module_files "${_specs}/modules/${_module}")

        set(_modules "${QWK_${_name}_QT}")
        set(_library "$<TARGET_LINKER_FILE_NAME:${_target}>")
        get_property(_definition TARGET ${_target} PROPERTY QWK_STATIC_DEFINITION)
        get_property(_sources TARGET ${_target} PROPERTY QWK_INIT_FILES)
        string(CONFIGURE "${_entry}\n" _configured @ONLY)
        string(APPEND _content "${_configured}")
    endforeach()

    install(FILES ${_module_files} DESTINATION "${_dir}/mkspecs/modules")
    install(FILES ../share/qmake/qwindowkit.prf DESTINATION "${_dir}/mkspecs/features")

    set(_file "${QWINDOWKIT_BUILD_DATA_DIR}/integration/qwk-$<LOWER_CASE:$<CONFIG>>.ini")
    file(GENERATE OUTPUT "${_file}" CONTENT "${_content}")
    install(FILES "${_file}" ../share/configurations.ini ../share/xmake.lua ../share/qwkini.lua
        DESTINATION "${_dir}")
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/../share/meson/meson.build"
        "${CMAKE_CURRENT_SOURCE_DIR}/../share/meson/meson.options"
        DESTINATION "${_dir}/meson"
    )
endfunction()

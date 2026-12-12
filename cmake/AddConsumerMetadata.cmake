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
    get_property(_libs TARGET QWKCore PROPERTY QWK_STATIC_SYSTEM_LIBS)
    get_property(_frameworks TARGET QWKCore PROPERTY QWK_STATIC_FRAMEWORKS)
    string(CONCAT _content
        "prefix=${_prefix}\n"
        "include=${QWINDOWKIT_INSTALL_INCLUDE_DIR}\n"
        "lib=${QWINDOWKIT_INSTALL_LIBRARY_DIR}\n"
        "init=${_init}\n"
        "qt=${QWINDOWKIT_QT_MINOR}\n"
        "system=${_libs}\n"
        "frameworks=${_frameworks}\n"
    )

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
        get_property(_definition TARGET ${_target} PROPERTY QWK_STATIC_DEFINITION)
        get_property(_sources TARGET ${_target} PROPERTY QWK_INIT_FILES)
        string(APPEND _content
            "${_target}=$<TARGET_LINKER_FILE_NAME:${_target}>\n"
            "${_target}.qt=${_modules}\n"
            "${_target}.define=${_definition}\n"
            "${_target}.sources=${_sources}\n"
        )
    endforeach()

    install(FILES ${_module_files} DESTINATION "${_dir}/mkspecs/modules")
    install(FILES ../share/qmake/qwindowkit.prf DESTINATION "${_dir}/mkspecs/features")

    set(_file "${QWINDOWKIT_BUILD_DATA_DIR}/integration/qwk-$<LOWER_CASE:$<CONFIG>>.ini")
    file(GENERATE OUTPUT "${_file}" CONTENT "${_content}")
    install(FILES "${_file}" "${CMAKE_CURRENT_SOURCE_DIR}/../share/xmake.lua" DESTINATION "${_dir}")
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/../share/meson/meson.build"
        "${CMAKE_CURRENT_SOURCE_DIR}/../share/meson/meson.options"
        DESTINATION "${_dir}/meson"
    )
endfunction()

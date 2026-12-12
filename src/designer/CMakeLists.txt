# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# The Qt Designer plugin, which loads QWKWidgets. Qt Designer finds the plugin in a designer
# directory below QT_PLUGIN_PATH, therefore the plugin is installed under plugins/designer of the
# installation prefix.
qwk_read_module(_src Designer sources)
qt6_add_plugin(QWKDesignerPlugin SHARED ${_src})
set_target_properties(QWKDesignerPlugin PROPERTIES
    AUTOMOC ON
    LIBRARY_OUTPUT_DIRECTORY "${QWINDOWKIT_BUILD_DIR}/plugins/designer"
    RUNTIME_OUTPUT_DIRECTORY "${QWINDOWKIT_BUILD_DIR}/plugins/designer"
)
target_compile_features(QWKDesignerPlugin PRIVATE cxx_std_20)
list(TRANSFORM QWK_Designer_DIRECT_QT PREPEND "Qt6::" OUTPUT_VARIABLE _qt)
target_link_libraries(QWKDesignerPlugin PRIVATE QWK${QWK_Designer_BASE} ${_qt})

if(QWINDOWKIT_INSTALL)
    install(TARGETS QWKDesignerPlugin
        LIBRARY DESTINATION plugins/designer
        RUNTIME DESTINATION plugins/designer
    )
    qwk_install_program_database(QWKDesignerPlugin plugins/designer)
endif()

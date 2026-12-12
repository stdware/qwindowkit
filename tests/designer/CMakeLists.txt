# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

qwk_add_test_executable(tst_designerplugin)
target_link_libraries(tst_designerplugin PRIVATE QWKWidgets Qt6::UiPlugin)
target_compile_definitions(tst_designerplugin PRIVATE
    "QWK_TEST_DESIGNER_PLUGIN=\"$<TARGET_FILE:QWKDesignerPlugin>\"")
add_dependencies(tst_designerplugin QWKDesignerPlugin)

qwk_add_qt_test(designer.plugin tst_designerplugin TIMEOUT 45 PASSES 3
    ENVIRONMENT QT_QPA_PLATFORM=offscreen
    LABELS widgets component)

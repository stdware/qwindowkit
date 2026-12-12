# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

add_test(NAME qmltypes.installed
    COMMAND ${CMAKE_COMMAND}
        "-DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/consumer"
        "-DBUILD_DIR=${PROJECT_BINARY_DIR}"
        "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/installed-$<CONFIG>"
        ${QWK_TEST_TOOLCHAIN}
        "-DQT_DIR=${Qt6_DIR}"
        "-DQT_BIN_DIR=$<TARGET_FILE_DIR:Qt6::Core>"
        "-DINSTALL_BINDIR=${CMAKE_INSTALL_BINDIR}"
        "-DQT_QMLLINT=$<TARGET_FILE:Qt6::qmllint>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/RunInstalled.cmake"
)
set_tests_properties(qmltypes.installed PROPERTIES TIMEOUT 180 LABELS "qml;install")

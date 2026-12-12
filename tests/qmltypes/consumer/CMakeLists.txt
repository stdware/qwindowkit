# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.21)
project(qwk_qml_consumer LANGUAGES CXX)

find_package(QWindowKit REQUIRED COMPONENTS Quick)
if(NOT EXISTS "${QWindowKit_QML_IMPORT_PATH}/QWindowKit/QWKQuick.qmltypes")
    message(FATAL_ERROR "The package did not expose a usable QML import path")
endif()

# C++ references to QWindowKit would mask a discarded registration object.
add_executable(qwk_qml_import import.cpp)
target_link_libraries(qwk_qml_import PRIVATE QWindowKit::Quick)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/import-$<CONFIG>.txt"
    CONTENT "$<TARGET_FILE:qwk_qml_import>")

add_executable(qwk_qml_consumer main.cpp)
target_compile_features(qwk_qml_consumer PRIVATE cxx_std_20)
target_link_libraries(qwk_qml_consumer PRIVATE QWindowKit::Quick)
set_target_properties(qwk_qml_consumer PROPERTIES AUTOMOC ON)
qt6_add_qml_module(qwk_qml_consumer
    URI QwkConsumer
    VERSION 1.0
    RESOURCE_PREFIX /test
    IMPORT_PATH "${QWindowKit_QML_IMPORT_PATH}"
    QML_FILES Window.qml Controls.qml
)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/consumer-$<CONFIG>.txt"
    CONTENT "$<TARGET_FILE:qwk_qml_consumer>")

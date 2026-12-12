# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

include("${CMAKE_CURRENT_LIST_DIR}/../buildsystems/testing/ConsumerBuildCommon.cmake")

# Window.qml uses the attached properties of WindowChrome, Controls.qml the controls of the module.
set(qml_files "${SOURCE_DIR}/Window.qml" "${SOURCE_DIR}/Controls.qml")

function(run_lint import_path expect_success)
    execute_process(COMMAND "${QT_QMLLINT}" --ignore-settings --json -
        -I "${import_path}" ${qml_files}
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error TIMEOUT 30)
    # Newer qmllint versions can return zero even with warnings. Check the report as well.
    set(all_success TRUE)
    set(any_success FALSE)
    list(LENGTH qml_files file_count)
    math(EXPR last_file "${file_count} - 1")
    foreach(index RANGE ${last_file})
        string(JSON success GET "${output}" files ${index} success)
        if(success)
            set(any_success TRUE)
        else()
            set(all_success FALSE)
        endif()
    endforeach()
    if(expect_success)
        if(NOT result EQUAL 0 OR NOT all_success)
            message(FATAL_ERROR "Installed QML lint failed (${result})\n${output}\n${error}")
        endif()
    elseif(any_success OR NOT output MATCHES "WindowChrome")
        message(FATAL_ERROR "Negative control did not diagnose missing WindowChrome metadata\n${output}")
    endif()
endfunction()

qwk_reset_consumer_directory()
set(prefix "${WORK_DIR}/prefix")
qwk_run_step(install 90 "${CMAKE_COMMAND}" --install "${BUILD_DIR}"
    --prefix "${prefix}" --config "${BUILD_CONFIG}")
foreach(file qmldir QWKQuick.qmltypes TitleBar.qml WindowButton.qml)
    if(NOT EXISTS "${prefix}/qml/QWindowKit/${file}")
        message(FATAL_ERROR "Installed QML metadata is missing: ${file}")
    endif()
endforeach()

# Only the staged installation is on the custom import path, never the build tree.
run_lint("${prefix}/qml" TRUE)

qwk_consumer_configure_command(_configure "${prefix}"
    "-DCMAKE_PREFIX_PATH=${prefix}" "-DQt6_DIR=${QT_DIR}")
qwk_run_step(configure 90 ${_configure})
qwk_build_consumer(90)
file(READ "${WORK_DIR}/build/consumer-${BUILD_CONFIG}.txt" consumer)
qwk_prepare_qml_runtime("${prefix}/${INSTALL_BINDIR}" "${QT_BIN_DIR}" "")
file(READ "${WORK_DIR}/build/import-${BUILD_CONFIG}.txt" import_consumer)
qwk_run_step(import 90 "${import_consumer}")

foreach(qml_file IN LISTS qml_files)
    qwk_run_step(runtime 90 "${consumer}" "${qml_file}" "${prefix}/qml")
endforeach()

# Prove that the lint check needs our type information, rather than passing on imports alone.
file(MAKE_DIRECTORY "${WORK_DIR}/without-types/QWindowKit")
file(WRITE "${WORK_DIR}/without-types/QWindowKit/qmldir" "module QWindowKit\n")
run_lint("${WORK_DIR}/without-types" FALSE)
message(STATUS "Installed QML metadata, lint, runtime registration and negative control passed")

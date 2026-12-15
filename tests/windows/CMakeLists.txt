# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

#[[
# Adds the executable <target> of the source <target>.cpp, which links QWKWidgets, the private Qt
# modules of the Windows helpers and the Windows libraries.
#
# _qwk_add_windows_test(<target> [QUICK])
#
# QUICK links QWKQuick and defines TEST_QUICK if Qt Quick is built.
#]]
function(_qwk_add_windows_test _target)
    set(options QUICK)
    set(oneValueArgs)
    set(multiValueArgs)
    cmake_parse_arguments(FUNC "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(FUNC_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "_qwk_add_windows_test: unknown arguments: ${FUNC_UNPARSED_ARGUMENTS}")
    endif()

    qwk_add_test_executable(${_target})
    target_link_libraries(${_target} PRIVATE QWKWidgets user32 gdi32 shell32 uxtheme)
    foreach(_module IN LISTS QWK_Core_PRIVATE)
        qwk_link_qt_private(${_target} "${_module}")
    endforeach()
    if(FUNC_QUICK)
        qwk_test_ui_modules(${_target} Quick)
    endif()
endfunction()

set(_native ENVIRONMENT QT_QPA_PLATFORM=windows QT_SCALE_FACTOR=1)
set(_software ENVIRONMENT QT_QPA_PLATFORM=windows QT_QUICK_BACKEND=software)
set(_desktop TIMEOUT 20 RESOURCE_LOCK desktop)

# The hook of the window procedure among other subclasses of the same HWND.
_qwk_add_windows_test(tst_win32windowproc)
qwk_add_qt_test(windows.windowproc tst_win32windowproc PASSES 17 ${_native} ${_desktop}
    LABELS windows integration)

# The test supplies a backend with page-protected freed storage. All HWNDs and menu loops are
# native.
_qwk_add_windows_test(tst_win32lifetime)
qwk_add_qt_test(windows.lifetime tst_win32lifetime PASSES 25 ${_native} ${_desktop}
    LABELS windows integration)

# The effects, border color and corner preference with recorded DWM calls.
_qwk_add_windows_test(tst_win32effects)
qwk_add_qt_test(windows.effects tst_win32effects PASSES 21 ${_software} ${_desktop}
    LABELS windows integration component)

# Client geometry and native styles across changes of the window frame.
_qwk_add_windows_test(tst_win32frame QUICK)
set(_frame_passes 8) # Initialization, cleanup, four geometry rows, corners and the Widgets style.
if(QWINDOWKIT_BUILD_QUICK)
    math(EXPR _frame_passes "${_frame_passes} + 1")
    if(QWINDOWKIT_BUILD_EXAMPLES)
        target_compile_definitions(tst_win32frame PRIVATE
            QWK_TEST_QML_IMPORT_PATH="${QWindowKit_QML_IMPORT_PATH}"
            QWK_TEST_APP_WINDOW="${CMAKE_CURRENT_SOURCE_DIR}/../../examples/qml/AppWindow.qml")
        target_link_libraries(tst_win32frame PRIVATE Qt6::Qml)
        math(EXPR _frame_passes "${_frame_passes} + 1")
    endif()
endif()
qwk_add_qt_test(windows.frame tst_win32frame PASSES ${_frame_passes} ${_software} ${_desktop}
    LABELS windows integration)
unset(_frame_passes)

# Non-client message translation and client delivery through the Windows platform plugin.
_qwk_add_windows_test(tst_win32input QUICK)
set(_input_passes 25)
if(QWINDOWKIT_BUILD_QUICK)
    math(EXPR _input_passes "${_input_passes} + 1")
endif()
foreach(_scale IN ITEMS 1 1.5)
    qwk_add_qt_test(windows.input.${_scale} tst_win32input PASSES ${_input_passes} ${_desktop}
        ENVIRONMENT QT_QPA_PLATFORM=windows QT_QUICK_BACKEND=software QT_SCALE_FACTOR=${_scale}
        LABELS windows integration)
endforeach()
unset(_input_passes)

# Real WM_NCHITTEST results of windows in a child process.
_qwk_add_windows_test(tst_win32hittest QUICK)
target_compile_definitions(tst_win32hittest PRIVATE TEST_WIDGETS)
set(_hittest_passes 8) # Qt Test initialization and cleanup, and the 6 rows of the widgets.
if(QWINDOWKIT_BUILD_QUICK)
    target_link_libraries(tst_win32hittest PRIVATE Qt6::Qml)
    qt6_add_qml_module(tst_win32hittest
        URI QWKHitTest
        VERSION 1.0
        RESOURCE_PREFIX /qt/qml
        QML_FILES TransformFixture.qml
    )
    math(EXPR _hittest_passes "${_hittest_passes} + 36") # 6 rows and 30 QML transform rows.
endif()
qwk_add_qt_test(windows.hittest tst_win32hittest TIMEOUT 120 PASSES ${_hittest_passes}
    ENVIRONMENT QT_QPA_PLATFORM=windows QT_QUICK_BACKEND=software QT_SCALE_FACTOR=1
    LABELS windows integration RESOURCE_LOCK desktop)

unset(_native)
unset(_software)
unset(_desktop)
unset(_hittest_passes)

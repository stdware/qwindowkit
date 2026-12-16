# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

add_custom_target(qwk_fast_unit_tests)

# Only Qt and the production libraries: no downloads, external test runner or desktop.
function(qwk_register_fast_test target name expected_passes)
    add_dependencies(qwk_fast_unit_tests ${target})
    qwk_add_qt_test(${name} ${target} TIMEOUT 45 PASSES ${expected_passes}
        ENVIRONMENT QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_SCALE_FACTOR=1
        LABELS unit fast)
endfunction()

# The fake backend of tests/shared, which the unit tests link.
add_library(qwk_test_fakebackend STATIC ../shared/fakebackend.h ../shared/fakebackend.cpp)
set_target_properties(qwk_test_fakebackend PROPERTIES AUTOMOC ON)
target_compile_features(qwk_test_fakebackend PUBLIC cxx_std_20)
target_link_libraries(qwk_test_fakebackend PUBLIC QWKCore Qt6::Gui)

# Adds a test executable that links the libraries in LINKS, the fake backend and Qt Test.
function(qwk_add_unit_test target name expected_passes)
    set(options)
    set(oneValueArgs)
    set(multiValueArgs LINKS SOURCES)
    cmake_parse_arguments(FUNC "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(FUNC_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "qwk_add_unit_test: unknown arguments: ${FUNC_UNPARSED_ARGUMENTS}")
    endif()

    qwk_add_test_executable(${target} ${FUNC_SOURCES})
    target_link_libraries(${target} PRIVATE QWKCore qwk_test_fakebackend ${FUNC_LINKS})
    qwk_register_fast_test(${target} ${name} ${expected_passes})
endfunction()

# Expected passes count each test function and data row, plus initTestCase and cleanupTestCase.
qwk_add_unit_test(tst_eventdispatch core.eventdispatch.unit 32 SOURCES ../shared/dispatchfilter.cpp)
qwk_add_unit_test(tst_dispatchlifetime core.dispatchlifetime.unit 10 SOURCES ../shared/dispatchfilter.cpp)
qwk_add_unit_test(tst_objecteventfilters core.objecteventfilters.unit 8)
qwk_add_unit_test(tst_windowmovegeometry core.windowmovegeometry.unit 24)
qwk_add_unit_test(tst_windowmove core.windowmove.component 10)
set_tests_properties(core.windowmove.component PROPERTIES LABELS "component;fast")
qwk_add_unit_test(tst_systemwindow core.systemwindow.unit 22)
qwk_add_unit_test(tst_chromesettings core.chromesettings.unit 9)
qwk_add_unit_test(tst_windowchrome core.windowchrome.unit 44)
qwk_add_unit_test(tst_captioninput core.captioninput.unit 18)
qwk_add_test_executable(tst_desktop)
target_link_libraries(tst_desktop PRIVATE QWKCore)
qwk_add_qt_test(desktop.offscreen tst_desktop TIMEOUT 45 PASSES 4
    ENVIRONMENT QT_QPA_PLATFORM=offscreen QWK_EXPECT_BACKEND=qt LABELS component)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT QWINDOWKIT_FORCE_QT_BACKEND)
    option(QWINDOWKIT_TEST_LINUX_DESKTOP "Run desktop tests on X11 and Wayland" OFF)
    if(QWINDOWKIT_TEST_LINUX_DESKTOP)
        add_test(NAME desktop.linux
            COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/../linux/run.sh" "$<TARGET_FILE:tst_desktop>")
        set_tests_properties(desktop.linux PROPERTIES TIMEOUT 120 LABELS "linux;integration")
    endif()
endif()

qwk_add_unit_test(tst_backendregistry core.backendregistry.unit 6)

if(WIN32)
    qwk_add_unit_test(tst_windowsregistry core.windowsregistry.unit 19 LINKS advapi32)
endif()

if(QWINDOWKIT_BUILD_WIDGETS)
    qwk_add_unit_test(tst_hostresolver widgets.hostresolver.unit 3 LINKS QWKWidgets)
    qwk_add_unit_test(tst_widgetchrome widgets.chrome.unit 20 LINKS QWKWidgets
        SOURCES ../shared/destroyablewidget.cpp)
    qwk_add_unit_test(tst_titlebar widgets.titlebar.unit 19 LINKS QWKWidgets)
    qwk_add_unit_test(tst_systembuttons widgets.systembuttons.unit 25 LINKS QWKWidgets)
endif()

if(QWINDOWKIT_BUILD_QUICK)
    find_package(Qt6 ${QWINDOWKIT_QT_MINIMUM_VERSION} QUIET COMPONENTS QuickControls2)
    function(qwk_add_quick_test target name expected_passes)
        qwk_add_unit_test(${target} ${name} ${expected_passes}
            SOURCES quickfixture.h quickfixture.cpp LINKS QWKQuick Qt6::Qml ${ARGN})
        target_compile_definitions(${target} PRIVATE
            QWK_TEST_QML_IMPORT_PATH="${QWindowKit_QML_IMPORT_PATH}")
    endfunction()

    qwk_add_quick_test(tst_quickchrome quick.chrome.unit 22)
    qwk_add_quick_test(tst_quickcontrols quick.controls.unit 14)
    set(_hit_passes 18)
    if(TARGET Qt6::QuickControls2)
        math(EXPR _hit_passes "${_hit_passes} + 1")
    endif()
    qwk_add_quick_test(tst_quickhittest quick.hittest.unit ${_hit_passes})
    qwk_link_qt_private(tst_quickhittest Quick)
    unset(_hit_passes)
    if(TARGET Qt6::QuickControls2)
        target_compile_definitions(tst_quickhittest PRIVATE QWK_TEST_QUICK_CONTROLS)
    endif()

    # The tracker of the native button area is platform independent. Shared builds compile it
    # into the test, because QWKQuick does not export it.
    set(_tracker_sources)
    if(NOT QWINDOWKIT_BUILD_STATIC)
        set(_tracker_sources
            ../../src/quick/quickareatracker.cpp ../../src/quick/quickareatracker_p.h)
    endif()
    qwk_add_unit_test(tst_quickareatracker quick.areatracker.component 32
        LINKS QWKQuick Qt6::Qml SOURCES ${_tracker_sources})
    set_tests_properties(quick.areatracker.component PROPERTIES LABELS "component;fast")
endif()

# The PImpl form of the public classes, including the lifetime of derived private objects.
qwk_add_unit_test(tst_pimpl core.pimpl.unit 3)
qwk_test_ui_modules(tst_pimpl Widgets Quick)

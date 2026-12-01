if(NOT QT_VERSION_MAJOR)
    find_package(QT NAMES Qt6 Qt5 COMPONENTS Core REQUIRED)
endif()

find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Gui Test REQUIRED)

add_custom_target(qwk_fast_unit_tests)

# Only Qt and the production libraries: no downloads, external test runner or desktop.
function(qwk_register_fast_test target name expected_passes)
    add_dependencies(qwk_fast_unit_tests ${target})
    add_test(NAME ${name}
        COMMAND ${CMAKE_COMMAND}
        "-DTEST_EXE=$<TARGET_FILE:${target}>"
        "-DQWK_BIN_DIR=$<TARGET_FILE_DIR:QWKCore>"
        "-DQT_BIN_DIR=$<TARGET_FILE_DIR:Qt${QT_VERSION_MAJOR}::Core>"
        "-DRESULT_FILE=${CMAKE_CURRENT_BINARY_DIR}/${name}-$<CONFIG>"
        "-DEXPECTED_PASSES=${expected_passes}"
        -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/RunTest.cmake")
    set_tests_properties(${name} PROPERTIES TIMEOUT 45 LABELS "unit;fast")
endfunction()

function(qwk_add_unit_test target name expected_passes)
    add_executable(${target} ${target}.cpp)
    set_target_properties(${target} PROPERTIES AUTOMOC ON)
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_link_libraries(${target} PRIVATE QWKCore Qt${QT_VERSION_MAJOR}::Test)
    qwk_register_fast_test(${target} ${name} ${expected_passes})
endfunction()

# Expected passes count each test function and data row, plus initTestCase and cleanupTestCase.
# Functions compiled only on macOS add to the counts below.
if(APPLE)
    set(_mac_context_passes 1)
    set(_mac_widget_agent_passes 5)
    set(_mac_quick_agent_passes 2)
else()
    set(_mac_context_passes 0)
    set(_mac_widget_agent_passes 0)
    set(_mac_quick_agent_passes 0)
endif()

qwk_add_unit_test(tst_eventdispatch core.eventdispatch.unit 30)
qwk_add_unit_test(tst_screenrectcallback core.screenrectcallback.unit 10)
qwk_add_unit_test(tst_dispatchlifetime core.dispatchlifetime.unit 10)
qwk_add_unit_test(tst_objecteventfilters core.objecteventfilters.unit 8)
math(EXPR _context_passes "66 + ${_mac_context_passes}")
qwk_add_unit_test(tst_windowcontext core.windowcontext.unit ${_context_passes})
qwk_add_unit_test(tst_windowmovegeometry core.windowmovegeometry.unit 24)
qwk_add_unit_test(tst_windowmove core.windowmove.component 10)
set_tests_properties(core.windowmove.component PROPERTIES LABELS "component;fast")
qwk_add_unit_test(tst_qtwindowcontext core.qtwindowcontext.unit 191)
if(NOT QWINDOWKIT_BUILD_STATIC)
    # The fallback class is private and not exported by shared QWKCore. Compile its
    # unchanged implementation here, using the exported production base/delegate.
    # Static builds already contain these symbols (including moc), so link them directly.
    target_sources(tst_qtwindowcontext PRIVATE
        ../../src/core/contexts/qtwindowcontext.cpp ../../src/core/contexts/qtwindowcontext_p.h)
    target_include_directories(tst_qtwindowcontext PRIVATE ../../src/core ../../src/core/shared)
endif()

qwk_add_unit_test(tst_systemwindow core.systemwindow.unit 14)
qwk_add_unit_test(tst_winidfilter core.winidfilter.unit 9)
if(WIN32)
    qwk_add_unit_test(tst_windowsregistry core.windowsregistry.unit 19)
    target_link_libraries(tst_windowsregistry PRIVATE advapi32)
endif()

if(QWINDOWKIT_ENABLE_STYLE_AGENT)
    # StyleAgentPrivate is not exported. The test compiles styleagent.cpp and substitutes the
    # platform hooks, therefore it does not link QWKCore.
    add_executable(tst_styleagent tst_styleagent.cpp
        ../../src/core/style/styleagent.cpp ../../src/core/style/styleagent.h)
    set_target_properties(tst_styleagent PROPERTIES AUTOMOC ON)
    target_compile_features(tst_styleagent PRIVATE cxx_std_17)
    target_compile_definitions(tst_styleagent PRIVATE QWK_CORE_STATIC)
    target_include_directories(tst_styleagent PRIVATE
        "$<TARGET_PROPERTY:QWKCore,INTERFACE_INCLUDE_DIRECTORIES>")
    target_link_libraries(tst_styleagent PRIVATE
        Qt${QT_VERSION_MAJOR}::Gui Qt${QT_VERSION_MAJOR}::Test)
    add_dependencies(tst_styleagent QWKCore)
    qwk_register_fast_test(tst_styleagent core.styleagent.unit 14)
endif()

if(QWINDOWKIT_BUILD_WIDGETS OR QWINDOWKIT_BUILD_QUICK)
    set(_agent_passes 2) # Qt Test initialization and cleanup.
    set(_delegate_passes 2)
    if(QWINDOWKIT_BUILD_WIDGETS)
        math(EXPR _agent_passes "${_agent_passes} + 23 + ${_mac_widget_agent_passes}")
        math(EXPR _delegate_passes "${_delegate_passes} + 9")
    endif()
    if(QWINDOWKIT_BUILD_QUICK)
        math(EXPR _agent_passes "${_agent_passes} + 22 + ${_mac_quick_agent_passes}")
        math(EXPR _delegate_passes "${_delegate_passes} + 6")
    endif()
    qwk_add_unit_test(tst_windowagents agents.unit ${_agent_passes})
    qwk_add_unit_test(tst_itemdelegates delegates.unit ${_delegate_passes})
    foreach(_target tst_windowagents tst_itemdelegates)
        if(QWINDOWKIT_BUILD_WIDGETS)
            target_link_libraries(${_target} PRIVATE QWKWidgets)
            target_compile_definitions(${_target} PRIVATE TEST_WIDGETS)
        endif()
        if(QWINDOWKIT_BUILD_QUICK)
            target_link_libraries(${_target} PRIVATE QWKQuick)
            target_compile_definitions(${_target} PRIVATE TEST_QUICK)
        endif()
    endforeach()
    if(QWINDOWKIT_BUILD_QUICK)
        # Transformed items are created from QML.
        find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Qml REQUIRED)
        target_link_libraries(tst_itemdelegates PRIVATE Qt${QT_VERSION_MAJOR}::Qml)

        # The QML type registration and the QML API of WindowAgent.
        qwk_add_unit_test(tst_quickqml quick.qml.unit 5)
        target_link_libraries(tst_quickqml PRIVATE QWKQuick Qt${QT_VERSION_MAJOR}::Qml)

        # Bounding rectangles and hit tests of transformed items in item-local coordinates.
        qwk_add_unit_test(tst_quickgeometry quick.geometry.unit 14)
        target_link_libraries(tst_quickgeometry PRIVATE QWKQuick)

        # The private observer of the macOS system button area is platform independent. Shared
        # builds compile it into the test because QWKQuick does not export it.
        qwk_add_unit_test(tst_quicksystembuttonarea quick.systembuttonarea.component 29)
        set_tests_properties(quick.systembuttonarea.component PROPERTIES LABELS "component;fast")
        target_link_libraries(tst_quicksystembuttonarea PRIVATE QWKQuick Qt${QT_VERSION_MAJOR}::Qml)
        if(NOT QWINDOWKIT_BUILD_STATIC)
            target_sources(tst_quicksystembuttonarea PRIVATE
                ../../src/quick/quicksystembuttonarea.cpp ../../src/quick/quicksystembuttonarea_p.h)
        endif()

        # Numeric system button roles through the real QML module and agent.
        qwk_add_unit_test(tst_systembuttons quick.systembuttons.unit 13)
        target_compile_definitions(tst_systembuttons PRIVATE
            QWK_TEST_QML_IMPORT_PATH="${QWindowKit_QML_IMPORT_PATH}")
        target_link_libraries(tst_systembuttons PRIVATE QWKQuick Qt${QT_VERSION_MAJOR}::Qml)
    endif()
endif()

# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Registers the qmake consumer build and the reconfiguration chain. Included by
# tests/buildsystems/CMakeLists.txt, which sets _prefix, _modules, _qt_prefix and _qmake_executable.

if(MSVC)
    find_program(QWINDOWKIT_TEST_MAKE_PROGRAM NAMES jom nmake)
elseif(MINGW)
    find_program(QWINDOWKIT_TEST_MAKE_PROGRAM NAMES mingw32-make make)
else()
    find_program(QWINDOWKIT_TEST_MAKE_PROGRAM NAMES make gmake)
endif()

mark_as_advanced(QWINDOWKIT_TEST_MAKE_PROGRAM)

if(_qmake_executable AND QWINDOWKIT_TEST_MAKE_PROGRAM)
    # The default MSVC mkspec compiled the consumer with cl even for clang-cl archives.
    # Mixing their .qtversion sections produced LNK4078.
    set(_spec_arg)
    if(MSVC AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        set(_spec_arg "-DQMAKE_SPEC=win32-clang-msvc")
    endif()
    add_test(NAME buildsystems.qmake
        COMMAND ${CMAKE_COMMAND}
        ${_spec_arg}
        -D "QMAKE_EXECUTABLE=${_qmake_executable}"
        -D "MAKE_PROGRAM=${QWINDOWKIT_TEST_MAKE_PROGRAM}"
        -D "INSTALL_PREFIX=${_prefix}"
        -D "PROJECT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/qmake/consumer.pro"
        -D "WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/qmake-$<CONFIG>"
        -D "BUILD_CONFIG=$<CONFIG>"
        -D "QWK_INTEGRATION_DIR=${_prefix}/${QWINDOWKIT_INSTALL_DATA_DIR}/integration"
        -D "QWK_MODULES=${_modules}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/qmake/RunBuild.cmake"
    )
    set_tests_properties(buildsystems.qmake PROPERTIES FIXTURES_REQUIRED qwk_install_tree TIMEOUT 360)

    # Separate bounded stages retain one real build tree while switching modules.
    # Fixtures order them even under ctest -j, and failed prerequisites stop the chain.
    if(QWINDOWKIT_BUILD_WIDGETS AND QWINDOWKIT_BUILD_QUICK)
        set(_previous_stage)
        foreach(_stage IN LISTS QWK_RECONFIGURE_STAGES)
            set(_test "buildsystems.qmake.reconfigure.${_stage}")
            add_test(NAME ${_test}
                COMMAND ${CMAKE_COMMAND}
                ${_spec_arg}
                "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
                "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}"
                ${QWK_TEST_TOOLCHAIN} "-DSTAGE=${_stage}"
                "-DQT_PREFIX=${_qt_prefix}"
                "-DBUILD_STATIC=${QWINDOWKIT_BUILD_STATIC}"
                "-DDEBUG_POSTFIX=${CMAKE_DEBUG_POSTFIX}"
                "-DQMAKE_EXECUTABLE=${_qmake_executable}"
                "-DMAKE_PROGRAM=${QWINDOWKIT_TEST_MAKE_PROGRAM}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/qmake/Reconfigure.cmake")
            # A cold library build stage runs one bounded build. The other stages configure,
            # build incrementally, install, and build the qmake consumer.
            if(_stage MATCHES "^build_")
                set(_timeout 330)
            else()
                set(_timeout 540)
            endif()
            set_tests_properties(${_test} PROPERTIES TIMEOUT ${_timeout}
                LABELS "qmake;install;reconfigure"
                FIXTURES_SETUP "qmake_reconfigure_${_stage}"
                RESOURCE_LOCK qmake_reconfigure)
            if(_previous_stage)
                set_tests_properties(${_test} PROPERTIES
                    FIXTURES_REQUIRED "qmake_reconfigure_${_previous_stage}")
            endif()
            set(_previous_stage ${_stage})
        endforeach()
        unset(_previous_stage)
        unset(_stage)
        unset(_test)
        unset(_timeout)
    endif()
    unset(_spec_arg)
else()
    message(STATUS "qmake or a make tool is unavailable, skipping the qmake build system test")
endif()

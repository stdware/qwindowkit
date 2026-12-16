# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.21)

# CI enables every library and suite. Platform jobs specify their native integrations.
include("${CMAKE_CURRENT_LIST_DIR}/../../tests/ReadTests.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../tests/buildsystems/Cases.cmake")
separate_arguments(required UNIX_COMMAND "$ENV{EXPECTED_TESTS}")
list(APPEND required
    testpolicy.timeouts testpolicy.diagnostics desktop.offscreen core.eventdispatch.unit core.dispatchlifetime.unit
    core.objecteventfilters.unit core.windowmovegeometry.unit core.windowmove.component
    core.systemwindow.unit core.chromesettings.unit core.windowchrome.unit core.captioninput.unit
    core.backendregistry.unit core.pimpl.unit widgets.chrome.unit widgets.hostresolver.unit
    widgets.titlebar.unit widgets.systembuttons.unit quick.chrome.unit quick.controls.unit
    quick.hittest.unit quick.areatracker.component fallbackcursor.offscreen designer.plugin
    buildsystems.install buildsystems.publicheaders buildsystems.cmake buildsystems.qmake
    qmltypes.installed)
foreach(case IN LISTS QWK_COMPONENT_CASES)
    list(APPEND required "buildsystems.components.${case}")
endforeach()
foreach(stage IN LISTS QWK_RECONFIGURE_STAGES)
    list(APPEND required "buildsystems.qmake.reconfigure.${stage}")
endforeach()
list(REMOVE_ITEM required ${test_names})
if(required)
    message(FATAL_ERROR "Missing CTest registrations: ${required}")
endif()

# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

foreach(_test tst_cocoachrome tst_cocoabuttons tst_cocoaeffects tst_cocoahooks
              tst_cocoadoubleclick)
    qwk_add_test_executable(${_test})
    target_link_libraries(${_test} PRIVATE QWKWidgets "-framework AppKit")
endforeach()
unset(_test)

target_sources(tst_cocoachrome PRIVATE ../shared/destroyablewidget.cpp)
target_sources(tst_cocoaeffects PRIVATE ../shared/destroyablewidget.cpp)

# Expected passes count each test function and data row, plus initTestCase and cleanupTestCase.
set(_chrome_passes 10)
set(_buttons_passes 9)
set(_doubleclick_passes 12)

if(QWINDOWKIT_BUILD_QUICK)
    foreach(_test tst_cocoachrome tst_cocoabuttons tst_cocoadoubleclick)
        qwk_test_ui_modules(${_test} Quick)
    endforeach()
    target_link_libraries(tst_cocoachrome PRIVATE Qt6::Qml)
    set(_chrome_passes 11)
    set(_buttons_passes 10)
    set(_doubleclick_passes 21)
endif()

# The tests create real NSWindows, therefore they share the desktop with other window tests.
set(_cocoa ENVIRONMENT QT_QPA_PLATFORM=cocoa TIMEOUT 120 RESOURCE_LOCK desktop LABELS macos integration)

qwk_add_qt_test(cocoa.chrome tst_cocoachrome PASSES ${_chrome_passes} ${_cocoa})
qwk_add_qt_test(cocoa.buttons tst_cocoabuttons PASSES ${_buttons_passes} ${_cocoa})
qwk_add_qt_test(cocoa.effects tst_cocoaeffects PASSES 10 ${_cocoa})
qwk_add_qt_test(cocoa.hooks tst_cocoahooks PASSES 8 ${_cocoa})
qwk_add_qt_test(cocoa.doubleclick tst_cocoadoubleclick PASSES ${_doubleclick_passes} ${_cocoa})

unset(_cocoa)
unset(_chrome_passes)
unset(_buttons_passes)
unset(_doubleclick_passes)

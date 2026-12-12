# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

qwk_add_test_executable(tst_fallbackcursor)
target_link_libraries(tst_fallbackcursor PRIVATE QWKCore)
qwk_test_ui_modules(tst_fallbackcursor Widgets Quick)
set(_passes 2)
if(QWINDOWKIT_BUILD_WIDGETS)
    math(EXPR _passes "${_passes} + 34")
endif()
if(QWINDOWKIT_BUILD_QUICK)
    math(EXPR _passes "${_passes} + 32")
endif()
# The offscreen variant runs on every platform, and the variant with the Windows QPA only on
# Windows.
qwk_add_qt_test(fallbackcursor.offscreen tst_fallbackcursor TIMEOUT 45 PASSES ${_passes}
    ENVIRONMENT QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
    LABELS component)
if(WIN32)
    qwk_add_qt_test(fallbackcursor.windows tst_fallbackcursor TIMEOUT 45 PASSES ${_passes}
        ENVIRONMENT QT_QPA_PLATFORM=windows QT_QUICK_BACKEND=software
        LABELS windows integration RESOURCE_LOCK desktop)
endif()

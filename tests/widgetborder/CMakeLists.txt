# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

qwk_add_test_executable(tst_widgetborder ../shared/borderbackend.h ../shared/borderbackend.cpp)
target_link_libraries(tst_widgetborder PRIVATE QWKWidgets)

# Each destructive data row starts a child process. A test backend selects the production border
# handler on every Windows version and records the draw calls instead of drawing with GDI.
qwk_add_qt_test(widgetborder.lifetime tst_widgetborder TIMEOUT 45 PASSES 13
    ENVIRONMENT QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
    LABELS widgets windows component)

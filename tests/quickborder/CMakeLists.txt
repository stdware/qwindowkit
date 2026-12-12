# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

qwk_add_test_executable(tst_quickborder ../shared/borderbackend.h ../shared/borderbackend.cpp)
target_link_libraries(tst_quickborder PRIVATE QWKQuick)

# Each scale runs in a fresh process. No network, external images or input driver is needed.
foreach(_scale IN ITEMS 1 1.25 1.5 2)
    qwk_add_qt_test(quickborder.software.${_scale} tst_quickborder TIMEOUT 60
        FUNCTIONS chromeBeforeWindow windowBeforeChrome geometryColorAndSceneAttachment
        ENVIRONMENT QT_QPA_PLATFORM=windows QT_QUICK_BACKEND=software
            QT_ENABLE_HIGHDPI_SCALING=0 QT_SCALE_FACTOR=${_scale}
        LABELS quick windows ui RESOURCE_LOCK desktop)
endforeach()

qwk_add_qt_test(quickborder.native.d3d11 tst_quickborder TIMEOUT 60
    FUNCTIONS nativeSurfaceLifecycle
    ENVIRONMENT QT_QPA_PLATFORM=windows QT_QUICK_BACKEND= QSG_RHI_BACKEND=d3d11
        QSG_RHI_PREFER_SOFTWARE_RENDERER=1 QSG_RENDER_LOOP=threaded
    LABELS quick windows ui RESOURCE_LOCK desktop)

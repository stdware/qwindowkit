/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

// The Qt 6.9 headers require the declaration of __yield() in a qmake build on ARM64.
#if defined(__APPLE__) && defined(__aarch64__) && defined(__clang__)
#  include <arm_acle.h>
#endif

#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>

#ifdef QWK_WIDGET_HOST
#  include <QtWidgets/QApplication>
#  include <QtWidgets/QWidget>

#  include <QWKCore/windowchrome.h>
#endif

int main(int argc, char **argv) {
#ifdef QWK_WIDGET_HOST
    QApplication application(argc, argv);
    QWidget host;
    host.winId();
    auto *chrome = QWK::WindowChrome::of(host.windowHandle());
    if (!chrome || !chrome->inherits("QWK::WidgetChrome"))
        return 2;
#else
    QGuiApplication application(argc, argv);
#endif
    QQmlApplicationEngine engine;
    engine.loadData("import QtQuick\nimport QWindowKit\n"
                    "Window { TitleBar { width: 300 } WindowButton {} }");
    return engine.rootObjects().size() == 1 ? 0 : 1;
}

/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>

#include <QWKQuick/qwkquickglobal.h>

#include <cstdlib>

#include "windowproperties.h"

#ifdef Q_OS_WINDOWS
// Indicates to hybrid graphics systems to prefer the discrete part by default.
extern "C" {
Q_DECL_EXPORT unsigned long NvOptimusEnablement = 0x00000001;
Q_DECL_EXPORT int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

int main(int argc, char *argv[]) {
    qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");
#ifdef Q_OS_WINDOWS
    qputenv("QT_QPA_DISABLE_REDIRECTION_SURFACE", "1");
#endif

    QGuiApplication application(argc, argv);

    // The effects require a translucent surface.
    QQuickWindow::setDefaultAlphaBuffer(true);

    // The package also retains the registration for applications with only QML imports.
    QWK::registerQmlTypes();
    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.setInitialProperties(windowProperties());
    engine.loadFromModule("QWKExample", "Main");

    return application.exec();
}

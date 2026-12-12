/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtWidgets/QApplication>

#include "mainwindow.h"

using namespace Qt::StringLiterals;

int main(int argc, char *argv[]) {
    QCoreApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);
    QApplication a(argc, argv);

#ifdef Q_OS_LINUX
    /*
     * KDE Breeze calls QMainWindow::menuBar() while it polishes the window. If a custom title bar
     * is installed through QMainWindow::setMenuWidget(), that call replaces the title bar with an
     * empty QMenuBar and schedules the custom widget for deletion. The example therefore uses
     * Fusion on Linux, so that the title bar remains installed and visible, and keeps the native
     * styles on other platforms.
     */
    QApplication::setStyle(u"Fusion"_s);
#endif

    MainWindow w;
    w.show();

    return a.exec();
}

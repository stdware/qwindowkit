/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtWidgets/QMainWindow>

#include "../shared/windowoptions.h"

QT_BEGIN_NAMESPACE
class QMenuBar;
QT_END_NAMESPACE

namespace QWK {
    class WidgetChrome;
}

/*
 * Main window of the example with the ready-made title bar of QWindowKit, a menu bar inside the
 * title bar, a light and a dark theme, and a menu of the native effects of the platform.
 */
class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    enum Theme : int {
        Dark,
        Light,
    };
    Q_ENUM(Theme)

private:
    QMenuBar *createMenuBar(const QList<WindowOption<QWK::WindowChrome::Effect>> &effects);
    void loadStyleSheet(Theme theme);

    QWK::WidgetChrome *chrome = nullptr;
    Theme currentTheme = Dark;

    Q_DISABLE_COPY_MOVE(MainWindow)
};

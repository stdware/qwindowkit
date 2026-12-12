/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "clockwidget.h"

#include <QtCore/QLocale>
#include <QtCore/QTime>
#include <QtCore/QTimer>

ClockWidget::ClockWidget(QWidget *parent) : QLabel(parent) {
    const auto updateTime = [this] {
        const auto time = QTime::currentTime();
        setText(locale().toString(time, QLocale::LongFormat));
    };
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, updateTime);
    timer->start(1000);
    updateTime();
    setAlignment(Qt::AlignCenter);
}

ClockWidget::~ClockWidget() = default;

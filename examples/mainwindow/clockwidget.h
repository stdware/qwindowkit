/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtWidgets/QLabel>

class ClockWidget final : public QLabel {
    Q_OBJECT
public:
    explicit ClockWidget(QWidget *parent = nullptr);
    ~ClockWidget() override;

private:
    Q_DISABLE_COPY_MOVE(ClockWidget)
};

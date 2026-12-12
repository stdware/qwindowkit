/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtWidgets/QWidget>

namespace QwkTest {

    /** @brief Exposes QWidget::destroy() for native window recreation tests. */
    class DestroyableWidget final : public QWidget {
        Q_OBJECT
    public:
        using QWidget::destroy;
        using QWidget::QWidget;
        ~DestroyableWidget() override;

    private:
        Q_DISABLE_COPY_MOVE(DestroyableWidget)
    };

}

/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QList>
#include <QtCore/QPointer>

#include <QWKCore/private/windowchrome_p.h>
#include <QWKQuick/quickchrome.h>

namespace QWK {
    class QuickChromeAttached;
    /** @brief Returns the topmost effective role at the scene point, or NoRole. */
    [[nodiscard]] WindowChrome::Role quickHitTest(QQuickWindow *window,
                                                  const QList<QPointer<QuickChromeAttached>> &items,
                                                  const QPoint &scenePos);
}

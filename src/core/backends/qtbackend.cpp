/*
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "qtbackend_p.h"

namespace QWK {

    QtBackend::QtBackend(BackendContext context)
        : PlatformBackend(context), m_inputFilter(std::make_unique<CaptionInputFilter>(this)) {
    }

    QtBackend::~QtBackend() {
        detach();
    }

    Qt::WindowFlags QtBackend::requiredFlags() const {
        return Qt::FramelessWindowHint;
    }

    const BackendDescriptor qtBackendDescriptor =
        makeQtBackendDescriptor<QtBackend>("qt", [](const QString &) { return true; });

}

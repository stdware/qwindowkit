/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "backendregistry_p.h"

#include <QtGui/QGuiApplication>

#include <QWKCore/qwkconfig.h>

#include <utility>

namespace QWK {

    /**
     * @brief Native backends in the order in which they are matched against the platform name.
     *
     * A native backend serves only its own platform plugin. The Cocoa backend once served the
     * @c offscreen plugin on macOS, which treated the dummy handle of an offscreen window as an
     * @c NSView and crashed.
     */
    static const BackendDescriptor *const nativeBackends[] = {
#if !QWINDOWKIT_CONFIG(FORCE_QT_BACKEND)
#  if defined(Q_OS_WINDOWS)
        &win32BackendDescriptor,
#  elif defined(Q_OS_MACOS)
        &cocoaBackendDescriptor,
#  else
        &x11BackendDescriptor,
        &waylandBackendDescriptor,
#  endif
#endif
        nullptr,
    };

    /** @brief Descriptor of the innermost override, or @c nullptr. */
    static const BackendDescriptor *overrideDescriptor = nullptr;

    const BackendDescriptor &BackendRegistry::select() {
        if (overrideDescriptor)
            return *overrideDescriptor;
        const QString platformName = QGuiApplication::platformName();
        for (const auto descriptor : nativeBackends) {
            if (descriptor && descriptor->matches(platformName))
                return *descriptor;
        }
        return qtBackendDescriptor;
    }

    BackendOverride::BackendOverride(const BackendDescriptor &descriptor)
        : m_previous(std::exchange(overrideDescriptor, &descriptor)) {
    }

    BackendOverride::~BackendOverride() {
        overrideDescriptor = m_previous;
    }

}

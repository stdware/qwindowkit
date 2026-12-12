/*
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/captioninputfilter_p.h>
#include <QWKCore/private/platformbackend_p.h>

#include <memory>

namespace QWK {

    /**
     * @brief Backend that emulates the title bar and the frame with Qt alone.
     *
     * The window is frameless, and CaptionInputFilter provides the caption, the resize border and
     * the resize cursors through QWindow::startSystemMove() and QWindow::startSystemResize(). The
     * backend serves every platform plugin without a native backend, such as @c offscreen, and
     * every platform if @c QWINDOWKIT_FORCE_QT_BACKEND is enabled. It provides no effects and no
     * system menu.
     */
    class QtBackend : public PlatformBackend {
        Q_OBJECT
    public:
        explicit QtBackend(BackendContext context);
        ~QtBackend() override;

        [[nodiscard]] Qt::WindowFlags requiredFlags() const override;

    private:
        std::unique_ptr<CaptionInputFilter> m_inputFilter;

        Q_DISABLE_COPY_MOVE(QtBackend)
    };

    /** @brief Returns the descriptor of a frameless backend with optional window menu support. */
    template <class Backend, bool systemMenu = false>
    [[nodiscard]] constexpr BackendDescriptor
        makeQtBackendDescriptor(const char *name, bool (*matches)(const QString &)) {
        return {
            name,
            matches,
            BackendDescriptor::construct<Backend>,
            [](WindowChrome::Effect) { return false; },
            [](WindowChrome::Feature feature) {
                return feature == WindowChrome::BorderColor ||
                       (systemMenu && feature == WindowChrome::SystemMenu);
            },
        };
    }

    /** @brief Returns a menu backend descriptor restricted to plugins with a usable native API. */
    template <class Backend, auto api>
    [[nodiscard]] constexpr BackendDescriptor makeMenuBackendDescriptor(const char *name) {
        return makeQtBackendDescriptor<Backend, true>(name, [](const QString &platform) {
            return platform.startsWith(Backend::pluginPrefix, Qt::CaseInsensitive) &&
                   api().isValid();
        });
    }

    /** @brief Returns a descriptor that never matches if Qt lacks the platform interface. */
    [[nodiscard]] constexpr BackendDescriptor unavailableQtBackend(const char *name) {
        return makeQtBackendDescriptor<QtBackend>(name, [](const QString &) { return false; });
    }

}

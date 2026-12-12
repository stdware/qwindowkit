/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QString>

#include <QWKCore/windowchrome.h>

namespace QWK {

    class PlatformBackend;
    class WindowChromePrivate;
    struct BackendDescriptor;

    /** @brief Host and selected descriptor, borrowed during backend construction. */
    struct BackendContext final {
        WindowChromePrivate *host;
        const BackendDescriptor &descriptor;
    };

    /**
     * @brief Description of one platform backend.
     *
     * The functions are plain function pointers, so that a descriptor is a constant without
     * construction order. A test substitutes its own descriptor with
     * BackendOverride.
     */
    struct BackendDescriptor final {
        /** @brief Name of the backend, as PlatformBackend::name() returns it. */
        const char *name;

        /** @brief Returns whether the backend serves a platform plugin, given by its name. */
        bool (*matches)(const QString &platformName);

        /** @brief Constructs the backend with the selected descriptor and host. */
        PlatformBackend *(*create)(BackendContext context);

        /** @brief Returns whether the backend supports an effect on the running system. */
        bool (*isEffectSupported)(WindowChrome::Effect effect);

        using FeatureQuery = bool (*)(WindowChrome::Feature);

        /** @brief Returns whether the backend provides an optional feature. */
        FeatureQuery isFeatureSupported;

        [[nodiscard]] QString displayName() const {
            return QString::fromUtf8(name);
        }

        /** @brief Creates a backend with its default platform dependencies. */
        template <class Backend>
        static PlatformBackend *construct(BackendContext context) {
            return new Backend(context);
        }
    };

    /*
     * Descriptors of the backends. The declarations give the definitions in the backend sources
     * external linkage, and only the descriptors of the current platform are defined.
     */
    extern QWK_CORE_EXPORT const BackendDescriptor qtBackendDescriptor;
    extern QWK_CORE_EXPORT const BackendDescriptor win32BackendDescriptor;
    extern QWK_CORE_EXPORT const BackendDescriptor cocoaBackendDescriptor;
    extern QWK_CORE_EXPORT const BackendDescriptor x11BackendDescriptor;
    extern QWK_CORE_EXPORT const BackendDescriptor waylandBackendDescriptor;

    /**
     * @brief Selection of the platform backend for the platform plugin of the application.
     *
     * The native backends of the platform are tried in order, and the Qt backend serves every
     * other platform plugin, such as @c offscreen and @c minimal. The native backends are compiled
     * only for their platforms, and @c QWINDOWKIT_FORCE_QT_BACKEND removes them.
     */
    class BackendRegistry final {
    public:
        /**
         * @brief Returns the descriptor for the platform plugin of the running application.
         *
         * @return The override if one is set, otherwise the first native backend that matches
         *         @c QGuiApplication::platformName(), otherwise the Qt backend.
         */
        [[nodiscard]] QWK_CORE_EXPORT static const BackendDescriptor &select();

    private:
        BackendRegistry() = delete;
        Q_DISABLE_COPY_MOVE(BackendRegistry)
    };

    /**
     * @brief Selects a descriptor for the lifetime of the guard and restores the previous
     *        selection on destruction. The descriptor must outlive the guard.
     */
    class QWK_CORE_EXPORT BackendOverride final {
    public:
        explicit BackendOverride(const BackendDescriptor &descriptor);
        BackendOverride(const BackendDescriptor &&) = delete;
        ~BackendOverride();

    private:
        const BackendDescriptor *const m_previous;
        Q_DISABLE_COPY_MOVE(BackendOverride)
    };

}

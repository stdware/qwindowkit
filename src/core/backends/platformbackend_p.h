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

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtGui/QWindow>

#include <QWKCore/windowchrome.h>
#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/chromesettings_p.h>
#include <QWKCore/private/nativeeventfilter_p.h>
#include <QWKCore/private/sharedeventfilter_p.h>

namespace QWK {

    class WindowChromePrivate;

    /**
     * @brief Native side of one window chrome on one platform.
     *
     * The window chrome creates a backend when it is enabled and destroys it when it is disabled
     * or destroyed. While the native window exists, the backend is attached to it: attach() is
     * called after the native window is created, and detach() before it is destroyed. A derived
     * class restores the native state of the window in detached(), therefore destroying an
     * attached backend restores the system title bar.
     *
     * The window chrome forwards the events of its @c QWindow to the shared event filters of the
     * backend, and a backend that receives native messages forwards them to its native event
     * filters. The filters implement the input handling and the module-specific workarounds.
     */
    class QWK_CORE_EXPORT PlatformBackend : public QObject,
                                            public NativeEventDispatcher,
                                            public SharedEventDispatcher {
        Q_OBJECT
    public:
        explicit PlatformBackend(BackendContext context);
        ~PlatformBackend() override;

        /** @brief Returns the window chrome that owns the backend. */
        [[nodiscard]] WindowChromePrivate *host() const {
            return m_host;
        }

        /** @brief Returns the current window of the host, or @c nullptr if it has none. */
        [[nodiscard]] QWindow *window() const;

        /** @brief Returns the native handle that the backend is attached to, or 0 if detached. */
        [[nodiscard]] WId windowId() const {
            return m_windowId;
        }

        /**
         * @brief Returns the generation of the native window. Attachment and detachment each
         * advance it.
         *
         * A native callback can detach the backend and attach it to a new native window. A caller
         * that compares the generation before and after a native call detects the change.
         */
        [[nodiscard]] quint64 generation() const {
            return m_generation;
        }

        /**
         * @brief Returns a predicate for the lifetime of the current attachment.
         *
         * A recycled native handle does not identify an attachment uniquely. The predicate
         * checks the backend lifetime before accessing its generation and native handle.
         */
        [[nodiscard]] auto attachmentGuard() const {
            return [backend = QPointer<const PlatformBackend>(this), generation = m_generation] {
                return backend && backend->generation() == generation && backend->windowId();
            };
        }

        /** @brief Returns the name of the backend, which tests and diagnostics use. */
        [[nodiscard]] QString name() const {
            return m_name;
        }

        [[nodiscard]] bool supports(WindowChrome::Feature feature) const {
            return m_supportsFeature(feature);
        }

        /**
         * @brief Returns the window flags that the host carries while the backend exists.
         *
         * The host adds the flags that it lacks when the backend is created, adds them again before
         * the window is shown, and removes the flags that it added when the backend is destroyed.
         */
        [[nodiscard]] virtual Qt::WindowFlags requiredFlags() const;

        /**
         * @brief Attaches the backend to a native window and applies all settings.
         *
         * @param winId The native handle, which is not 0.
         */
        void attach(WId winId);

        /** @brief Restores the native state of the attached window and detaches the backend. */
        void detach();

        /**
         * @brief Applies the changed fields of the current settings to the attached window.
         *
         * The host calls the function only while the backend is attached. attach() calls it with
         * all fields.
         *
         * @param settings The current settings.
         * @param fields The fields that changed.
         */
        virtual void applySettings(const ChromeSettings &settings, ChromeSettings::Fields fields);

        /**
         * @brief Shows the system menu of the attached window.
         *
         * The default implementation does nothing.
         *
         * @param globalPos The position in global device-independent coordinates.
         */
        virtual void showSystemMenu(const QPoint &globalPos);

        /**
         * @brief Returns whether the windows of the backend keep a border of the system.
         *
         * The modules draw the border of borderColor only around a window without a system
         * border. The default implementation returns @c false, because the window of the Qt
         * backend is frameless.
         */
        [[nodiscard]] virtual bool hasSystemBorder() const;

        /** @brief Returns the outer border radius in Qt coordinates, or 0 for square corners. */
        [[nodiscard]] virtual qreal drawnBorderRadius() const;

        /** @brief Updates the native outline. The default implementation does nothing. */
        virtual void setDrawnBorderVisible(bool visible);

    Q_SIGNALS:
        /** @brief Emitted after a change of a native button area or its geometry. */
        void nativeButtonAreaChanged();

        /**
         * @brief Emitted after the backend has attached to a native window or detached from it.
         *
         * The module-specific components of the backend connect to the signal, because they are
         * created before the native window exists.
         *
         * @param winId The native handle, or 0 after the detachment.
         */
        void windowIdChanged(WId winId);

    protected:
        /** @brief Applies the native state of the backend to the newly attached window. */
        virtual void attached();

        /** @brief Cancels an attachment before any native state has changed. */
        void cancelAttachment() {
            m_windowId = 0;
            ++m_generation;
        }

        /**
         * @brief Restores the native state of the attached window before the backend detaches.
         *
         * windowId() still returns the handle during the call.
         */
        virtual void detached();

        /** @brief Reports the effect that is in effect to the host. */
        void setActiveEffect(WindowChrome::Effect effect);

        WindowChromePrivate *const m_host;

    private:
        // Registry overrides can expire while an instance still exists.
        const QString m_name;
        const BackendDescriptor::FeatureQuery m_supportsFeature;
        WId m_windowId = 0;
        quint64 m_generation = 0;
        bool m_detaching = false;

        Q_DISABLE_COPY_MOVE(PlatformBackend)
    };

}

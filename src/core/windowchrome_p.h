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

#include <QtCore/QPointer>
#include <QtGui/QCursor>
#include <QtGui/QWindow>

#include <memory>
#include <optional>

#include <QWKCore/windowchrome.h>
#include <QWKCore/private/chromeattachment_p.h>
#include <QWKCore/private/chromebuttonactions_p.h>
#include <QWKCore/private/chromesettings_p.h>

namespace QWK {

    class PlatformBackend;
    class DrawnBorder;

    /**
     * @brief Private implementation of WindowChrome and the host interface of the backends.
     *
     * ChromeAttachment synchronizes the backend with the host window, native handle and flags.
     * ChromeButtonActions owns the handlers and default actions. Derived classes supply host
     * operations for the UI modules.
     *
     * The backends call the public functions of the class. A backend never changes the host
     * itself, therefore the module-specific behavior remains in the derived classes.
     */
    class QWK_CORE_EXPORT WindowChromePrivate {
        Q_DECLARE_PUBLIC(WindowChrome)
    public:
        [[nodiscard]] static const WindowChromePrivate *get(const WindowChrome *chrome) {
            return chrome->d_func();
        }
        WindowChromePrivate();
        virtual ~WindowChromePrivate();

        /** @brief Returns the direct chrome child of a host, or null if absent. */
        template <class Chrome>
        [[nodiscard]] static Chrome *findChildChrome(const QObject *host) {
            return host ? host->findChild<Chrome *>(QString(), Qt::FindDirectChildrenOnly)
                        : nullptr;
        }

        /**
         * @brief Initializes a fully constructed chrome and returns it, or null after deletion.
         *
         * A synchronous callback during backend attachment previously left a dangling factory
         * result. The guard must precede the first virtual call and any module notification.
         */
        template <class Chrome>
        [[nodiscard]] static Chrome *initialize(Chrome *chrome, void (*ready)(Chrome *) = nullptr) {
            const QPointer<Chrome> guard(chrome);
            static_cast<WindowChrome *>(chrome)->d_func()->init();
            if (guard && ready)
                ready(chrome);
            return guard;
        }

        /** @brief Returns the public object that owns this implementation. */
        [[nodiscard]] WindowChrome *publicObject() {
            return q_func();
        }

        /** @brief Observes changes to the size constraints and state of a window. */
        template <class Callback>
        static void watchSizeConstraints(QWindow *window, QObject *context, Callback callback) {
            QObject::connect(window, &QWindow::minimumWidthChanged, context, callback);
            QObject::connect(window, &QWindow::minimumHeightChanged, context, callback);
            QObject::connect(window, &QWindow::maximumWidthChanged, context, callback);
            QObject::connect(window, &QWindow::maximumHeightChanged, context, callback);
            QObject::connect(window, &QWindow::windowStateChanged, context, callback);
        }

        /**
         * @brief Destroys the backend and removes the event filters.
         *
         * The destructor of the public object calls the function. The system title bar is
         * restored unless the host is being destroyed.
         */
        void shutdown();

        // Host description, provided by the modules

        /** @brief Returns the host, which is the parent of the window chrome. */
        [[nodiscard]] QObject *host() const;

        /**
         * @brief Returns the current @c QWindow of the host.
         *
         * The default implementation returns the host itself, which is a @c QWindow.
         */
        [[nodiscard]] virtual QWindow *hostWindow() const;

        /** @brief Returns the size of the host. */
        [[nodiscard]] virtual QSize hostSize() const;
        /** @brief Returns the window flags of the host. */
        [[nodiscard]] virtual Qt::WindowFlags hostFlags() const;

        /**
         * @brief Sets the window flags of the host.
         *
         * An implementation does not hide a visible window and does not recreate its native
         * window.
         */
        virtual void setHostFlags(Qt::WindowFlags flags);

        /**
         * @brief Sets the window states of the host, as a double click on the caption requests.
         *
         * The default implementation sets the states of the current window.
         */
        virtual void setHostWindowStates(Qt::WindowStates states);

        /**
         * @brief Returns whether the destructor of the host is running.
         *
         * A backend that detaches during the destruction of the host releases its native hooks
         * but skips the restoration of the native frame, and the host flags remain unchanged. The
         * default implementation tests the destruction state of @c QObject.
         */
        [[nodiscard]] virtual bool isHostBeingDestroyed() const;

        /**
         * @brief Installs the event filters of the module on the host.
         *
         * The default implementation does nothing, because the watcher receives the events of a
         * @c QWindow host as the events of the current window.
         *
         * @param watcher The object that receives the events and calls sync().
         */
        virtual void watchHost(QObject *watcher);

        /**
         * @brief Returns the role of the topmost item with a role at a point.
         *
         * The default implementation returns NoRole, because a @c QWindow host has no items.
         *
         * @param scenePos The point in window coordinates.
         */
        [[nodiscard]] virtual WindowChrome::Role itemRoleAt(const QPoint &scenePos) const;

        /**
         * @brief Returns the geometry of the first visible item with a role.
         *
         * @param role The role.
         * @return The rectangle in window coordinates, or an empty rectangle if no visible item has
         *         @a role. The default implementation returns an empty rectangle.
         */
        [[nodiscard]] virtual QRect roleRect(WindowChrome::Role role) const;

        /**
         * @brief Sets a temporary cursor on the host, which restoreHostCursor() removes.
         *
         * The cursor that the host had before the first call is saved and restored.
         */
        void setHostCursor(Qt::CursorShape shape);

        /** @brief Restores the cursor that the host had before setHostCursor(). */
        void restoreHostCursor();

        /**
         * @brief Releases the implicit mouse grab of the host.
         *
         * The Windows backend calls the function if a press reaches Qt but the matching release
         * arrives as a non-client message, which Qt ignores. The default implementation does
         * nothing.
         */
        virtual void releaseMouseGrab();

        /**
         * @brief Creates the module-specific components of a new backend.
         *
         * The function is called after the backend is created and before it is attached. The
         * default implementation does nothing.
         */
        virtual void backendCreated();

        /** @brief Creates the border of the host, or returns null for a plain window. */
        [[nodiscard]] virtual std::unique_ptr<DrawnBorder> createDrawnBorder();

        /**
         * @brief Destroys the module-specific components of the backend.
         *
         * The function is called before the backend is destroyed. The default implementation does
         * nothing.
         */
        virtual void backendAboutToBeDestroyed();

        // Services for the backends and the modules

        ChromeAttachment attachment{this};
        ChromeButtonActions buttons{this};
        [[nodiscard]] bool supports(WindowChrome::Feature feature) const;
        /** @brief Returns the current window, or @c nullptr. */
        [[nodiscard]] QWindow *window() const {
            return attachment.window();
        }

        /** @brief Returns the backend, or @c nullptr if the window chrome is disabled. */
        [[nodiscard]] PlatformBackend *backend() const {
            return attachment.backend();
        }

        /** @brief Returns the current settings. */
        [[nodiscard]] const ChromeSettings &settings() const {
            return m_settings;
        }

        /** @brief Returns whether the role participates in hit testing. */
        [[nodiscard]] static constexpr bool isHitTestRole(WindowChrome::Role role) {
            return role != WindowChrome::NoRole && role != WindowChrome::NativeButtonArea;
        }

        /** @brief Returns the effective role of a point, as WindowChrome::roleAt() describes. */
        [[nodiscard]] WindowChrome::Role roleAt(const QPoint &scenePos) const;

        /**
         * @brief Returns whether a detaching backend restores the visible native state.
         *
         * The result is @c false while the native window is about to be destroyed and while the
         * host is being destroyed, because the window disappears and a restoration would only
         * cause flicker. A backend releases its native hooks in either case.
         */
        [[nodiscard]] bool shouldRestoreNativeState() const {
            return !attachment.surfaceClosing() && !isHostBeingDestroyed();
        }

        /** @brief Returns whether the width of the window cannot change. */
        [[nodiscard]] bool isHostWidthFixed() const;

        /** @brief Returns whether the height of the window cannot change. */
        [[nodiscard]] bool isHostHeightFixed() const;

        /** @brief Returns whether neither the width nor the height of the window can change. */
        [[nodiscard]] bool isHostSizeFixed() const;

        /** @brief Records the effect that is in effect and emits the change signal. */
        void setActiveEffect(WindowChrome::Effect effect);

        /**
         * @brief Replaces the settings, applies the change and emits the change signals.
         *
         * A change of the enabled state creates or destroys the backend through sync(). The
         * signals follow the application, so that a slot observes the applied state.
         */
        void updateSettings(const ChromeSettings &settings);

        /**
         * @brief Reports a possible change of the geometry of the items with the role
         *        NativeButtonArea to the backend.
         */
        void notifyRoleGeometryChanged();

        /**
         * @brief Function that returns the window chrome of a window if the window is a host of a
         *        module.
         *
         * @param window The top-level window.
         * @param create Whether the function creates the window chrome if the host has none.
         * @return An empty optional for an unrecognized host. A recognized host has a result
         *         even if no chrome exists or a callback destroyed it during creation.
         */
        using HostResolution = std::optional<WindowChrome *>;
        using HostResolver = HostResolution (*)(QWindow *window, bool create);

        /**
         * @brief Registers the resolver of a module, which WindowChrome::of() and
         *        WindowChrome::find() consult before they treat a window as a plain @c QWindow
         *        host.
         */
        static void registerHostResolver(HostResolver resolver);

    protected:
        struct CursorState {
            QCursor cursor;
            bool explicitCursor = true;
        };
        [[nodiscard]] virtual CursorState hostCursor() const;
        virtual void applyHostCursor(const CursorState &state);

        WindowChrome *q_ptr = nullptr;

    private:
        [[nodiscard]] static WindowChrome *resolveChrome(QWindow *window, bool create);
        void init();
        ChromeSettings m_settings;
        WindowChrome::HitTestFunction m_hitTestFunction;
        WindowChrome::Effect m_activeEffect = WindowChrome::NoEffect;

        /** @brief Cursor of the host before setHostCursor(), if a cursor is set. */
        std::optional<CursorState> m_savedCursor;

        Q_DISABLE_COPY_MOVE(WindowChromePrivate)
    };

}

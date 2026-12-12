/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "widgetchrome_p.h"

#include <QtGui/QRegion>

#include <QtCore/private/qcoreapplication_p.h>

#include <QWKCore/private/qwkglobal_p.h>
#include <QWKCore/private/windows10borderhandler_p.h>

namespace QWK {

    /**
     * @brief Painter of the Windows 10 top border of a widget window.
     *
     * A repaint of a widget window ends with QWindowsBackingStore::flush(), which copies the
     * buffer to the screen:
     * https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/plugins/platforms/windows/qwindowsbackingstore.cpp#L42
     * The top border is drawn with GDI after this call, otherwise the flush overwrites it.
     *
     * Two mutually exclusive paths lead to a repaint:
     *
     * 1. Windows sends WM_PAINT, and Qt immediately sends a QExposeEvent or a QResizeEvent to the
     *    QWidgetWindow, whose handler ends with the flush.
     * 2. A timer or user input makes Qt repaint spontaneously. The QWidget receives
     *    QEvent::UpdateRequest, whose handler also ends with the flush.
     *
     * The handler intercepts both events and draws the border after the flush.
     *
     * Qt calls BeginPaint() and EndPaint() itself during WM_PAINT:
     * https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/plugins/platforms/windows/qwindowswindow.cpp#L2440
     * The border must be drawn between these two calls, therefore neither the arrival of WM_PAINT
     * nor the return of the window procedure is a valid point for drawing it.
     */
    class WidgetBorderHandler final : public QObject, public Windows10BorderHandler {
        Q_OBJECT
    public:
        WidgetBorderHandler(WidgetChromePrivate *owner, PlatformBackend *backend,
                            Windows10Border *border)
            : Windows10BorderHandler(backend, border, this), m_owner(owner),
              widget(owner->widget()) {
            widget->installEventFilter(this);
        }

        ~WidgetBorderHandler() override;

        void updateGeometry() override {
            /*
             * No content margins are set for the painted top border. Margins round incorrectly
             * for the thin border at a fractional device pixel ratio, and without margins the
             * border covers at most about one pixel of the window content.
             */
        }

        [[nodiscard]] bool isWindowActive() const override {
            return widget->isActiveWindow();
        }

        /**
         * @brief Lets the remaining filters and the receiver process an event, and draws the
         *        border afterwards.
         */
        void forwardEventAndDraw(QObject *receiver, QObject *currentFilter, QEvent *event) {
            // https://github.com/qt/qtbase/blob/e26a87f1ecc40bc8c6aa5b889fce67410a57a702/src/widgets/kernel/qapplication.cpp#L3286
            const QPointer<QObject> handlerGuard(this);
            const QPointer<QObject> receiverGuard(receiver);
            const QPointer<PlatformBackend> backendGuard(backend);
            /*
             * Filters may destroy the window, or only the window chrome together with this
             * handler. A surviving receiver still receives its event if the handler is gone.
             */
            if (!forwardObjectEventFilters(currentFilter, receiver, event) && receiverGuard) {
                // Qt paints and flushes first.
                std::ignore = receiver->event(event);
                QCoreApplicationPrivate::setEventSpontaneous(event, false);
            }

            /*
             * Both native Expose and spontaneous UpdateRequest must finish painting before the
             * top border is drawn. The backend is called directly because this handler may be
             * destroyed.
             */
            if (handlerGuard && receiverGuard && backendGuard) {
                qobject_cast<Windows10Border *>(backendGuard.data())->drawWindows10BorderNative();
            }
        }

    protected:
        bool sharedEventFilter(QObject *obj, QEvent *event) override {
            if (event->type() == QEvent::Expose) {
                /*
                 * Qt sends a QExposeEvent or a QResizeEvent to the QWindow for every WM_PAINT.
                 * When the expose handler runs, Qt has called BeginPaint(), which makes it the
                 * point at which the top border is drawn. A QExposeEvent follows every
                 * QResizeEvent immediately, therefore the resize event is not intercepted.
                 */
                /*
                 * QExposeEvent::region() is deprecated since Qt 6.0, and the project removes the
                 * deprecated API. A pointer to the protected member reads the region without a
                 * cast of the event to a class of which it is no instance.
                 */
                struct RegionAccess final : public QExposeEvent {
                    RegionAccess() = delete;
                    Q_DISABLE_COPY_MOVE(RegionAccess)

                    [[nodiscard]] static const QRegion &region(const QExposeEvent *event) {
                        return event->*(&RegionAccess::m_region);
                    }
                };
                const bool exposeRegionValid =
                    !RegionAccess::region(static_cast<const QExposeEvent *>(event)).isNull();
                auto window = widget->windowHandle();
                if (window && window->isExposed() && isNormalWindow() && exposeRegionValid) {
                    forwardEventAndDraw(window, m_owner->attachment.windowEventFilter(), event);
                    return true;
                }
            }
            return Windows10BorderHandler::sharedEventFilter(obj, event);
        }

        bool eventFilter([[maybe_unused]] QObject *obj, QEvent *event) override {
            switch (event->type()) {
                case QEvent::UpdateRequest: {
                    if (!isNormalWindow())
                        break;
                    forwardEventAndDraw(widget, this, event);
                    return true;
                }

                case QEvent::WindowActivate:
                case QEvent::WindowDeactivate: {
                    widget->update();
                    break;
                }

                default:
                    break;
            }
            return false;
        }

    private:
        WidgetChromePrivate *const m_owner;
        QWidget *const widget;

        Q_DISABLE_COPY_MOVE(WidgetBorderHandler)
    };

    WidgetBorderHandler::~WidgetBorderHandler() {
        if (!m_owner->isHostBeingDestroyed())
            widget->removeEventFilter(this);
    }

    std::unique_ptr<QObject> createWidgetPlatformComponent(WidgetChromePrivate *d) {
        const auto backend = d->backend();
        if (auto border = Windows10BorderHandler::requiredBorder(backend))
            return std::make_unique<WidgetBorderHandler>(d, backend, border);
        return {};
    }

}

#include "widgetchrome_win.moc"

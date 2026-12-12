/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "captioninputfilter_p.h"

#include <QtGui/QGuiApplication>

#include <utility>

#include "platformbackend_p.h"
#include "qwkglobal_p.h"
#include "systemwindow_p.h"
#include "windowchrome_p.h"

namespace QWK {

    /** @brief Returns the resize cursor for a combination of edges. */
    [[nodiscard]] static Qt::CursorShape cursorShape(Qt::Edges edges) {
        const bool horizontal = edges & (Qt::LeftEdge | Qt::RightEdge);
        const bool vertical = edges & (Qt::TopEdge | Qt::BottomEdge);
        if (horizontal && vertical) {
            return edges == (Qt::LeftEdge | Qt::TopEdge) ||
                           edges == (Qt::RightEdge | Qt::BottomEdge)
                       ? Qt::SizeFDiagCursor
                       : Qt::SizeBDiagCursor;
        }
        if (horizontal)
            return Qt::SizeHorCursor;
        if (vertical)
            return Qt::SizeVerCursor;
        return Qt::ArrowCursor;
    }

    [[nodiscard]] static Qt::Edges resizeEdgesAt(PlatformBackend *m_backend,
                                                 const QPoint &scenePos) {
        const auto window = m_backend->window();
        if (!window || window->visibility() != QWindow::Windowed)
            return {};
        if (!QRect(QPoint(), window->size()).contains(scenePos))
            return {};
        const auto host = m_backend->host();
        constexpr int thickness = CaptionInputFilter::resizeBorderThickness;
        Qt::Edges edges;
        if (!host->isHostWidthFixed())
            edges |=
                resizeEdge(scenePos.x(), window->width(), thickness, Qt::LeftEdge, Qt::RightEdge);
        if (!host->isHostHeightFixed())
            edges |=
                resizeEdge(scenePos.y(), window->height(), thickness, Qt::TopEdge, Qt::BottomEdge);
        return edges;
    }

    CaptionInputFilter::CaptionInputFilter(PlatformBackend *backend)
        : m_backend(backend),
          // AppKit supplies resize cursors even with the forced Qt backend.
          m_resizeBorder(QGuiApplication::platformName() != u"cocoa") {
        m_backend->installSharedEventFilter(this);
    }

    CaptionInputFilter::~CaptionInputFilter() = default;

    void CaptionInputFilter::observe(QWindow *window) {
        if (m_observedWindow == window)
            return;
        if (m_observedWindow)
            disconnect(m_observedWindow, nullptr, this, nullptr);
        m_observedWindow = window;
        if (!window)
            return;
        /*
         * The constraints of a QWindow can change without a mouse event or a resize event. QWidget
         * changes them without signals, therefore a change made through QWidget is detected at the
         * next mouse event.
         */
        const auto reset = [this] {
            m_gesture = Idle;
            m_backend->host()->restoreHostCursor();
        };
        WindowChromePrivate::watchSizeConstraints(window, this, reset);
    }

    bool CaptionInputFilter::sharedEventFilter(QObject *obj, QEvent *event) {
        const auto type = event->type();
        const QPointer<CaptionInputFilter> self(this);
        const QPointer<QObject> receiver(obj);

        if (type == QEvent::Leave || type == QEvent::Hide || type == QEvent::WindowStateChange) {
            if (type != QEvent::Leave) {
                m_gesture = Idle;
                m_menuPress = false;
            }
            m_backend->host()->restoreHostCursor();
            return !self || !receiver;
        }
        if (!isWindowMouseEvent(type))
            return false;

        const auto window = m_backend->window();
        if (!window)
            return false;
        const auto host = m_backend->host();
        const auto mouseEvent = static_cast<const QMouseEvent *>(event);
        const QPoint scenePos = mouseEventScenePos(*mouseEvent);
        const bool onCaption = host->attachment.mouseRole(mouseEvent) == WindowChrome::Caption;
        if (!self || !receiver) [[unlikely]]
            return true;
        const Qt::Edges edges = m_resizeBorder ? resizeEdgesAt(m_backend, scenePos) : Qt::Edges{};
        observe(window);
        const auto updateCursor = [host, edges] {
            if (edges)
                host->setHostCursor(cursorShape(edges));
            else
                host->restoreHostCursor();
        };

        bool handled = false;
        switch (type) {
            case QEvent::MouseButtonPress: {
                if (mouseEvent->button() == Qt::RightButton)
                    m_menuPress = false;
                if (mouseEvent->button() == Qt::LeftButton) {
                    m_gesture = WaitingRelease;
                    updateCursor();
                    if (!self || !receiver) [[unlikely]]
                        return true;
                    if (edges) {
                        m_gesture = Resizing;
                        startSystemResize(window, edges, this);
                        handled = true;
                    } else if (onCaption) {
                        m_gesture = PreparingMove;
                        handled = true;
                    }
                } else if (mouseEvent->button() == Qt::RightButton && onCaption &&
                           m_backend->supports(WindowChrome::SystemMenu) &&
                           host->settings().isSystemMenuEnabled()) {
                    m_menuPress = true;
                    handled = true;
                    m_backend->showSystemMenu(mouseEventGlobalPos(*mouseEvent));
                }
                break;
            }

            case QEvent::MouseButtonRelease: {
                if (mouseEvent->button() != Qt::LeftButton) {
                    handled = mouseEvent->button() == Qt::RightButton &&
                              std::exchange(m_menuPress, false);
                    break;
                }
                switch (m_gesture) {
                    case Idle:
                        handled = onCaption;
                        break;
                    case WaitingRelease:
                        break;
                    case PreparingMove:
                    case Moving:
                    case Resizing:
                        handled = true;
                        break;
                }
                m_gesture = Idle;
                updateCursor();
                break;
            }

            case QEvent::MouseMove: {
                // The window manager can consume the release of a native move or resize.
                if (!(mouseEvent->buttons() & Qt::LeftButton))
                    m_gesture = Idle;
                switch (m_gesture) {
                    case Idle:
                    case WaitingRelease:
                        updateCursor();
                        break;
                    case PreparingMove:
                        m_gesture = Moving;
                        handled = true;
                        startSystemMove(window, this);
                        break;
                    case Moving:
                    case Resizing:
                        handled = true;
                        break;
                }
                break;
            }

            case QEvent::MouseButtonDblClick: {
                if (mouseEvent->button() == Qt::LeftButton && onCaption &&
                    host->buttons.toggleMaximized()) {
                    handled = true;
                }
                break;
            }

            default:
                break;
        }

        if (!self || !receiver) [[unlikely]]
            return true;
        if (handled) {
            event->accept();
            return true;
        }
        return false;
    }

}

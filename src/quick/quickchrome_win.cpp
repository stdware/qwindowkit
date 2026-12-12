/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickchrome_p.h"

#include <QtQuick/QQuickPaintedItem>
#include <QtQuick/QSGRectangleNode>
#include <QtQuick/QSGRendererInterface>

#include <QWKCore/private/qwkwindowsextra_p.h>
#include <QWKCore/private/windows10borderhandler_p.h>

namespace QWK {

    /*
     * The native path keeps its transparent painted surface and its subpixel offset, because the
     * workaround for the DWM seam has not been validated on Windows 10. Emulated borders do not use
     * the surface.
     */
    class NativeBorderSurface final : public QQuickPaintedItem {
        Q_OBJECT
    public:
        explicit NativeBorderSurface(QQuickItem *parent) : QQuickPaintedItem(parent) {
            setAntialiasing(true);
            setFillColor(Qt::transparent);
            setOpaquePainting(true);
            setAcceptedMouseButtons(Qt::NoButton);
            setAcceptTouchEvents(false);
            setAcceptHoverEvents(false);
        }
        ~NativeBorderSurface() override;

        void paint(QPainter *) override {
        }

    private:
        Q_DISABLE_COPY_MOVE(NativeBorderSurface)
    };

    NativeBorderSurface::~NativeBorderSurface() = default;

    /** @brief Native drawing state published by the GUI thread before synchronization. */
    class NativeBorderPainter final {
    public:
        NativeBorderPainter() = default;
        ~NativeBorderPainter();
        static bool supported(QQuickWindow *win);
        void reset() {
            nativeWindowId = 0;
            nativeSurface.reset();
        }
        void prepare(QQuickItem *item, WId id) {
            nativeWindowId = id;
            // The surface geometry and the opacity of the native workaround are preserved.
            item->setY(-0.49);
            item->setHeight(0.5);
            if (!nativeSurface) {
                nativeSurface = std::make_unique<NativeBorderSurface>(item);
            }
            nativeSurface->setSize(item->size());
            nativeSurface->update();
        }
        void paint() const {
            /*
             * The GUI thread is still blocked here. The border is painted regardless of the dirty
             * state of the item, which keeps the timing of the native path without queries of the
             * backend or its host from the render thread.
             */
            if (nativeWindowId)
                drawWindows10BorderNative(reinterpret_cast<HWND>(nativeWindowId));
        }

    private:
        WId nativeWindowId = 0;
        std::unique_ptr<NativeBorderSurface> nativeSurface;

        Q_DISABLE_COPY_MOVE(NativeBorderPainter)
    };
    NativeBorderPainter::~NativeBorderPainter() = default;
    bool NativeBorderPainter::supported(QQuickWindow *win) {
        if (win) {
            switch (win->rendererInterface()->graphicsApi()) {
                case QSGRendererInterface::OpenGL:
                case QSGRendererInterface::Direct3D11:
                case QSGRendererInterface::Direct3D12:
                    return true;
                default:
                    break;
            }
        }
        return false;
    }

    class SceneBorderPainter final {
    public:
        void prepare(QQuickItem *item, const QColor &color) {
            borderColor = color;
            item->setY(0);
            const auto dpr = item->window()->effectiveDevicePixelRatio();
            item->setHeight(dpr > 0 ? 1 / dpr : 1);
        }
        QSGNode *paint(QQuickItem *item, QSGNode *oldNode) const {
            if (!borderColor.isValid() || item->width() <= 0 || item->height() <= 0) {
                delete oldNode;
                return nullptr;
            }
            auto node = static_cast<QSGRectangleNode *>(oldNode);
            if (!node) {
                node = item->window()->createRectangleNode();
                if (!node)
                    return nullptr;
            }
            node->setRect(QRectF(0, 0, item->width(), item->height()));
            node->setColor(borderColor);
            return node;
        }

    private:
        QColor borderColor;
    };
    /**
     * @brief Item that paints the Windows 10 top border of a Qt Quick window.
     *
     * With OpenGL and Direct3D, the item draws the border natively after the scene graph is
     * synchronized. With other graphics interfaces, it paints a rectangle in the color of the
     * border.
     */
    class BorderItem final : public QQuickItem, public Windows10BorderHandler {
        Q_OBJECT
    public:
        BorderItem(QQuickItem *parent, PlatformBackend *backend, Windows10Border *border);
        ~BorderItem() override;

        void updateGeometry() override;

    protected:
        QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;
        void itemChange(ItemChange change, const ItemChangeData &data) override;

    private:
        void afterSynchronizing();

        // Written on the GUI thread and read only during synchronization, which blocks it.

        NativeBorderPainter nativePainter;
        SceneBorderPainter scenePainter;
        bool nativePainting = false;

        Q_DISABLE_COPY_MOVE(BorderItem)
    };

    BorderItem::BorderItem(QQuickItem *parent, PlatformBackend *backend, Windows10Border *border)
        : QQuickItem(parent), Windows10BorderHandler(backend, border, this) {
        setFlag(ItemHasContents);
        setAntialiasing(false);
        setAcceptedMouseButtons(Qt::NoButton);
        setAcceptTouchEvents(false);
        setAcceptHoverEvents(false);
        setActiveFocusOnTab(false);
        setEnabled(false);
        // A decoration above ordinary sibling content, not above other native windows.
        setZ((std::numeric_limits<qreal>::max)());

        connect(parent, &QQuickItem::widthChanged, this, &BorderItem::updateGeometry);
        if (auto win = window()) {
            connect(win, &QQuickWindow::activeChanged, this, &BorderItem::updateGeometry);
            connect(win, &QQuickWindow::screenChanged, this, &BorderItem::updateGeometry);
            // The graphics backend can still change before the first scene graph is initialized.
            connect(win, &QQuickWindow::sceneGraphInitialized, this, &BorderItem::updateGeometry,
                    Qt::QueuedConnection);
            connect(win, &QQuickWindow::afterSynchronizing, this, &BorderItem::afterSynchronizing,
                    Qt::DirectConnection);
        }

        updateGeometry();
    }

    BorderItem::~BorderItem() {
        /*
         * The render callbacks stop before the members are destroyed and the backend filters are
         * unregistered.
         */
        if (auto win = window()) {
            disconnect(win, nullptr, this, nullptr);
        }
        // Qt owns the node returned by updatePaintNode and releases it on the render thread.
    }

    void BorderItem::updateGeometry() {
        auto win = window();
        if (!win) {
            nativePainter.reset();
            setVisible(false);
            return;
        }

        nativePainting = NativeBorderPainter::supported(win);
        setX(0);
        setWidth(parentItem() ? parentItem()->width() : 0);
        if (nativePainting) {
            nativePainter.prepare(this, backend->windowId());
        } else {
            nativePainter.reset();
            scenePainter.prepare(this, border->windows10BorderColor());
        }
        setVisible(isNormalWindow());
        update();
    }

    QSGNode *BorderItem::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) {
        if (!nativePainting)
            return scenePainter.paint(this, oldNode);
        delete oldNode;
        return nullptr;
    }
    void BorderItem::itemChange(ItemChange change, const ItemChangeData &data) {
        QQuickItem::itemChange(change, data);
        if (change == ItemDevicePixelRatioHasChanged || change == ItemSceneChange) {
            updateGeometry();
        }
    }

    void BorderItem::afterSynchronizing() {
        if (nativePainting && isVisible())
            nativePainter.paint();
    }

    /**
     * @brief Owner of the border item, which the content item of the window can destroy first.
     */
    class BorderItemOwner final : public QObject {
        Q_OBJECT
    public:
        explicit BorderItemOwner(BorderItem *item) : item(item) {
        }

        ~BorderItemOwner() override;

    private:
        QPointer<BorderItem> item;

        Q_DISABLE_COPY_MOVE(BorderItemOwner)
    };

    BorderItemOwner::~BorderItemOwner() {
        delete item.data();
    }

    std::unique_ptr<QObject> createQuickPlatformComponent(QuickChromePrivate *d) {
        const auto backend = d->backend();
        const auto border = Windows10BorderHandler::requiredBorder(backend);
        if (!border)
            return {};
        return std::make_unique<BorderItemOwner>(
            new BorderItem(d->quickWindow()->contentItem(), backend, border));
    }

}

#include "quickchrome_win.moc"

/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "widgetchrome_p.h"

#include <QWKCore/private/platformbackend_p.h>

#include <QtCore/QList>
#include <QtCore/QPointer>
#include <QtGui/QtEvents>
#include <QtWidgets/QLayout>

using namespace Qt::StringLiterals;

namespace QWK {

    /**
     * @brief Opt-out of the safe-area margins of QWidget for a window whose content extends over
     *        the title bar.
     *
     * With @c Qt::ExpandedClientAreaHint, the safe area excludes the title bar, and a widget that
     * respects the safe area places its layout below it, which leaves an empty strip above the
     * custom title bar. Qt 6.9 enables @c Qt::WA_ContentsMarginsRespectsSafeArea on every widget,
     * and a child widget computes its own margins from its position, therefore the handler
     * disables the attribute on every widget of the window and on the widgets added later. Qt 6.10
     * and later enable the attribute only on windows, and the handler disables it on the window
     * alone. The handler restores the original values when it is destroyed.
     *
     * Qt 6.10 and later enable the attribute of a window in QWidget::create() unless the attribute
     * was set explicitly, therefore the attribute of the window is always set, also while it is
     * still disabled before the native window exists. The handler once skipped a window whose
     * attribute was still disabled before its creation, and the safe area applied after the window
     * was shown.
     */
    class CocoaWidgetSafeAreaHandler final : public QObject {
        Q_OBJECT
    public:
        explicit CocoaWidgetSafeAreaHandler(WidgetChromePrivate *owner)
            : m_owner(owner), m_host(owner->widget()) {
            m_hostRespected = m_host->testAttribute(Qt::WA_ContentsMarginsRespectsSafeArea) ||
                              !m_host->testAttribute(Qt::WA_WState_Created);
            m_host->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
            optOut(m_host);
            refreshLayout(m_host);
        }

        ~CocoaWidgetSafeAreaHandler() override;

    protected:
        bool eventFilter(QObject *obj, QEvent *event) override {
            if (event->type() == QEvent::ParentAboutToChange && obj != m_host &&
                obj->isWidgetType()) {
                // Restore the subtree before a different window adopts its safe-area state.
                releaseSubtree(static_cast<QWidget *>(obj));
            } else if (event->type() == QEvent::ChildPolished) {
                const auto child = static_cast<QChildEvent *>(event)->child();
                if (child->isWidgetType() && !static_cast<QWidget *>(child)->isWindow())
                    optOut(static_cast<QWidget *>(child));
            }
            return false;
        }

    private:
        void releaseSubtree(QWidget *widget) {
            widget->removeEventFilter(this);
            if (m_widgets.removeOne(widget)) {
                widget->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea);
                invalidateLayout(widget);
            }
            const auto children = widget->findChildren<QWidget *>(Qt::FindDirectChildrenOnly);
            for (const auto child : children) {
                if (!child->isWindow())
                    releaseSubtree(child);
            }
        }

        static void invalidateLayout(QWidget *widget) {
            if (auto layout = widget->layout())
                layout->invalidate();
            widget->updateGeometry();
            widget->update();
        }

        static void refreshLayout(QWidget *widget) {
            invalidateLayout(widget);
            if (auto layout = widget->layout())
                layout->activate();
        }

        /** @brief Disables the attribute on a widget and, on Qt 6.9, on its descendants. */
        void optOut(QWidget *widget) {
            if (widget->testAttribute(Qt::WA_ContentsMarginsRespectsSafeArea)) {
                widget->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
                // Destroyed descendants leave null entries, which are dropped here.
                m_widgets.removeAll(nullptr);
                m_widgets.append(widget);
                invalidateLayout(widget);
            }
#if QT_VERSION < QT_VERSION_CHECK(6, 10, 0)
            widget->installEventFilter(this);
            const auto children = widget->findChildren<QWidget *>(Qt::FindDirectChildrenOnly);
            for (const auto child : children) {
                if (!child->isWindow())
                    optOut(child);
            }
#endif
        }

        WidgetChromePrivate *const m_owner;
        QPointer<QWidget> m_host;

        /**
         * @brief Whether the window respected the safe area before, which includes a window that
         *        Qt enables at its creation.
         */
        bool m_hostRespected = true;

        /** @brief Widgets on which the handler has disabled the attribute. */
        QList<QPointer<QWidget>> m_widgets;

        Q_DISABLE_COPY_MOVE(CocoaWidgetSafeAreaHandler)
    };

    CocoaWidgetSafeAreaHandler::~CocoaWidgetSafeAreaHandler() {
        // The widgets of a window whose destruction has begun are left unchanged.
        if (m_owner->isHostBeingDestroyed())
            return;
        if (m_host && m_hostRespected)
            m_host->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea);
        for (const auto &widget : std::as_const(m_widgets)) {
            if (widget) {
                widget->removeEventFilter(this);
                widget->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea);
                invalidateLayout(widget);
            }
        }
        if (m_host)
            refreshLayout(m_host);
    }

    std::unique_ptr<QObject> createWidgetPlatformComponent(WidgetChromePrivate *d) {
        // QWK_DISABLE_SAFE_AREA_WORKAROUND=1 keeps the default safe-area margins of Qt.
        if (qEnvironmentVariableIntValue("QWK_DISABLE_SAFE_AREA_WORKAROUND"))
            return {};
        if (!d->backend() || d->backend()->name() != u"cocoa"_s)
            return {};
        return std::make_unique<CocoaWidgetSafeAreaHandler>(d);
    }

}

#include "widgetchrome_mac.moc"

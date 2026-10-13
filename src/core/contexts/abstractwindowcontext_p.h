// Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#ifndef ABSTRACTWINDOWCONTEXT_P_H
#define ABSTRACTWINDOWCONTEXT_P_H

//
//  W A R N I N G !!!
//  -----------------
//
// This file is not part of the QWindowKit API. It is used purely as an
// implementation detail. This header file may change from version to
// version without notice, or may even be removed.
//

#include <array>
#include <list>
#include <memory>
#include <utility>

#include <QtCore/QSet>
#include <QtCore/QPointer>
#include <QtGui/QColor>
#include <QtGui/QRegion>
#include <QtGui/QWindow>

#include <QWKCore/windowagentbase.h>
#include <QWKCore/private/nativeeventfilter_p.h>
#include <QWKCore/private/sharedeventfilter_p.h>
#include <QWKCore/private/windowitemdelegate_p.h>
#include <QWKCore/private/winidchangeeventfilter_p.h>

namespace QWK {

    class QWK_CORE_EXPORT AbstractWindowContext : public QObject,
                                                  public NativeEventDispatcher,
                                                  public SharedEventDispatcher {
        Q_OBJECT
    public:
        AbstractWindowContext();
        ~AbstractWindowContext() override;

    public:
        void setup(QObject *host, WindowItemDelegate *delegate);

        inline QObject *host() const;
        inline QWindow *window() const;
        inline WId windowId() const;
        inline WindowItemDelegate *delegate() const;

        inline bool isHitTestVisible(const QObject *obj) const;
        bool setHitTestVisible(QObject *obj, bool visible);

        inline QObject *systemButton(WindowAgentBase::SystemButton button) const;
        static constexpr bool isValidSystemButton(WindowAgentBase::SystemButton button) {
            return button >= WindowAgentBase::WindowIcon && button <= WindowAgentBase::Close;
        }
        bool setSystemButton(WindowAgentBase::SystemButton button, QObject *obj);

        inline QObject *titleBar() const;
        bool setTitleBar(QObject *obj);

#ifdef Q_OS_MAC
        inline ScreenRectCallback systemButtonAreaCallback() const;
        void setSystemButtonAreaCallback(const ScreenRectCallback &callback);
#endif

        bool isInSystemButtons(const QPoint &pos, WindowAgentBase::SystemButton *button) const;
        bool isInTitleBarDraggableArea(const QPoint &pos) const;

        inline bool isHostWidthFixed() const;
        inline bool isHostHeightFixed() const;
        inline bool isHostSizeFixed() const;

        virtual QString key() const;

        virtual void centralizeWindow();
        virtual void raiseWindow();
        virtual void showSystemMenu(const QPoint &pos);
#ifdef Q_OS_MAC
        virtual void updateSystemButtonArea();
#endif
#ifdef Q_OS_WINDOWS
        // Workarounds for the missing top border on Windows 10.
        // Returns the border color, queried on the GUI thread, or an invalid color if absent.
        virtual QColor windows10BorderColor() const;
        virtual void drawWindows10BorderNative();
        // Applies temporary DWM margins for the activation state without changing the cached
        // extra-margins attribute.
        virtual void setWindows10BorderActive(bool active);
#endif
        void notifyWinIdChange();

        virtual QVariant windowAttribute(const QString &key) const;
        virtual bool setWindowAttribute(const QString &key, const QVariant &attribute);

    protected:
        bool eventFilter(QObject *obj, QEvent *event) override;

    protected:
        virtual void winIdChanged(WId winId, WId oldWinId) = 0;
        virtual bool windowAttributeChanged(const QString &key, const QVariant &attribute,
                                            const QVariant &oldAttribute);

    protected:
        QObject *m_host{};
        std::unique_ptr<WindowItemDelegate> m_delegate;
        QPointer<QWindow> m_windowHandle;
        WId m_windowId{};

        QVector<QPointer<QObject>> m_hitTestVisibleItems;
#ifdef Q_OS_MAC
        ScreenRectCallback m_systemButtonAreaCallback;
#endif

        QPointer<QObject> m_titleBar{};
        bool m_titleBarAssigned = false;
        std::array<QPointer<QObject>, WindowAgentBase::Close + 1> m_systemButtons{};

        struct WindowAttribute {
            QString key;
            QVariant value;
            quint64 revision;
        };
        std::list<WindowAttribute> m_windowAttributesOrder;
        QHash<QString, decltype(m_windowAttributesOrder)::iterator> m_windowAttributes;

        // Frames live on the caller's stack, including when a callback deletes us.
        struct AttributeChange {
            AttributeChange(AbstractWindowContext *context, const QString &key);
            ~AttributeChange();
            AttributeChange(const AttributeChange &) = delete;
            AttributeChange &operator=(const AttributeChange &) = delete;
            bool isWindowCurrent() const {
                return context && context->m_windowRevision == windowRevision;
            }
            bool isCurrent() const {
                return !superseded && isWindowCurrent();
            }
            void supersedePrevious();

            QPointer<AbstractWindowContext> context;
            QString key;
            quint64 windowRevision;
            AttributeChange *previous;
            bool superseded = false;
        };
        AttributeChange *m_attributeChange = nullptr;
        quint64 m_attributeRevision = 0;
        quint64 m_windowRevision = 0;

        std::unique_ptr<WinIdChangeEventFilter> m_winIdChangeEventFilter;

        void removeSystemButtonsAndHitTestItems();

    private:
        // Returns whether the scene point is inside a title bar that takes part in hit tests.
        bool titleBarContains(const QPoint &pos) const;
    };

    inline QObject *AbstractWindowContext::host() const {
        return m_host;
    }

    inline QWindow *AbstractWindowContext::window() const {
        return m_windowHandle;
    }

    inline WId AbstractWindowContext::windowId() const {
        return m_windowId;
    }

    inline WindowItemDelegate *AbstractWindowContext::delegate() const {
        return m_delegate.get();
    }

    inline bool AbstractWindowContext::isHitTestVisible(const QObject *obj) const {
        return m_hitTestVisibleItems.contains(const_cast<QObject *>(obj));
    }

    inline QObject *
        AbstractWindowContext::systemButton(WindowAgentBase::SystemButton button) const {
        return isValidSystemButton(button) ? m_systemButtons[button].data() : nullptr;
    }

    inline QObject *AbstractWindowContext::titleBar() const {
        return m_titleBar;
    }

#ifdef Q_OS_MAC
    inline ScreenRectCallback AbstractWindowContext::systemButtonAreaCallback() const {
        return m_systemButtonAreaCallback;
    }
#endif

    inline bool AbstractWindowContext::isHostWidthFixed() const {
        return m_windowHandle
                   ? ((m_windowHandle->flags() & Qt::MSWindowsFixedSizeDialogHint) ||
                      m_windowHandle->minimumWidth() == m_windowHandle->maximumWidth())
                   : false;
    }

    inline bool AbstractWindowContext::isHostHeightFixed() const {
        return m_windowHandle
                   ? ((m_windowHandle->flags() & Qt::MSWindowsFixedSizeDialogHint) ||
                      m_windowHandle->minimumHeight() == m_windowHandle->maximumHeight())
                   : false;
    }

    inline bool AbstractWindowContext::isHostSizeFixed() const {
        return m_windowHandle ? ((m_windowHandle->flags() & Qt::MSWindowsFixedSizeDialogHint) ||
                                 m_windowHandle->minimumSize() == m_windowHandle->maximumSize())
                              : false;
    }

}

#endif // ABSTRACTWINDOWCONTEXT_P_H

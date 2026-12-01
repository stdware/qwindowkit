// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
// SPDX-License-Identifier: Apache-2.0

#ifndef WINDOWAGENTBASEPRIVATE_H
#define WINDOWAGENTBASEPRIVATE_H

//
//  W A R N I N G !!!
//  -----------------
//
// This file is not part of the QWindowKit API. It is used purely as an
// implementation detail. This header file may change from version to
// version without notice, or may even be removed.
//

#include <QWKCore/windowagentbase.h>
#include <QWKCore/private/abstractwindowcontext_p.h>

#include <QtCore/QList>
#include <QtCore/QMetaObject>
#include <QtCore/QObject>

namespace QWK {

    class QWK_CORE_EXPORT WindowAgentBasePrivate {
        Q_DECLARE_PUBLIC(WindowAgentBase)
    public:
        WindowAgentBasePrivate();
        virtual ~WindowAgentBasePrivate();

        void init();

        WindowAgentBase *q_ptr = nullptr;

        virtual AbstractWindowContext *createContext() const;

        void setup(QObject *host, WindowItemDelegate *delegate);

        std::unique_ptr<AbstractWindowContext> context;

        using SystemButtonList = QList<std::pair<WindowAgentBase::SystemButton, QObject *>>;

        // Returns the system buttons set on the context, in the order of their roles.
        SystemButtonList systemButtons() const;

        // Sets \a item as the title bar of the context and connects its destroyed signal.
        // Returns \c false if the context rejects the change. No notification is emitted then.
        bool replaceTitleBar(QObject *item);

        // Called after the title bar is replaced with \a item. \a clearedButtons lists the system
        // buttons that were unset by the replacement. Implementations emit the public signals.
        virtual void notifyTitleBarReplaced(QObject *item,
                                            const SystemButtonList &clearedButtons) = 0;

        // Called after the title bar is destroyed. \a clearedButtons lists the system buttons that
        // were unset by the destruction. Implementations emit the public signals.
        virtual void notifyTitleBarDestroyed(const SystemButtonList &clearedButtons) = 0;

    public:
        using WindowContextFactoryMethod = AbstractWindowContext *(*) ();

        static WindowContextFactoryMethod windowContextFactoryMethod;

    private:
        QMetaObject::Connection titleBarDestroyedConnection;
        void handleTitleBarDestroyed();

        Q_DISABLE_COPY(WindowAgentBasePrivate)
    };

}

#endif // WINDOWAGENTBASEPRIVATE_H

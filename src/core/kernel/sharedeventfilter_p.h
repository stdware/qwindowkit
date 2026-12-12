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

#include <QtCore/QEvent>
#include <QtCore/QObject>

#include <QWKCore/qwkglobal.h>
#include <QWKCore/private/eventdispatch_p.h>

namespace QWK {

    class SharedEventFilter;

    class QWK_CORE_EXPORT SharedEventDispatcher {
    public:
        SharedEventDispatcher();
        virtual ~SharedEventDispatcher();
        bool sharedDispatch(QObject *obj, QEvent *event);
        void installSharedEventFilter(SharedEventFilter *filter);
        void removeSharedEventFilter(SharedEventFilter *filter);

    protected:
        Private::EventDispatchState<SharedEventFilter> m_sharedDispatch;

        Q_DISABLE_COPY_MOVE(SharedEventDispatcher)
    };

    class QWK_CORE_EXPORT SharedEventFilter
        : public Private::EventDispatchState<SharedEventFilter>::Registration {
    public:
        SharedEventFilter();
        virtual ~SharedEventFilter();
        virtual bool sharedEventFilter(QObject *obj, QEvent *event) = 0;

    private:
        Q_DISABLE_COPY_MOVE(SharedEventFilter)
    };

}

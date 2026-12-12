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

#include <QtCore/QByteArray>

#include <QWKCore/qwkglobal.h>
#include <QWKCore/private/eventdispatch_p.h>

namespace QWK {

    class NativeEventFilter;

    class QWK_CORE_EXPORT NativeEventDispatcher {
    public:
        NativeEventDispatcher();
        virtual ~NativeEventDispatcher();
        bool nativeDispatch(const QByteArray &eventType, void *message, qintptr *result);
        void installNativeEventFilter(NativeEventFilter *filter);
        void removeNativeEventFilter(NativeEventFilter *filter);

    protected:
        Private::EventDispatchState<NativeEventFilter> m_nativeDispatch;

        Q_DISABLE_COPY_MOVE(NativeEventDispatcher)
    };

    class QWK_CORE_EXPORT NativeEventFilter
        : public Private::EventDispatchState<NativeEventFilter>::Registration {
    public:
        NativeEventFilter();
        virtual ~NativeEventFilter();
        virtual bool nativeEventFilter(const QByteArray &eventType, void *message,
                                       qintptr *result) = 0;

    private:
        Q_DISABLE_COPY_MOVE(NativeEventFilter)
    };

    // Installs itself on QCoreApplication at construction.
    class QWK_CORE_EXPORT AppNativeEventFilter : public NativeEventFilter {
    public:
        AppNativeEventFilter();
        ~AppNativeEventFilter() override;

    private:
        Q_DISABLE_COPY_MOVE(AppNativeEventFilter)
    };

}

/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "nativeeventfilter_p.h"

#include <QtCore/QAbstractNativeEventFilter>
#include <QtCore/QCoreApplication>

namespace QWK {

    NativeEventFilter::NativeEventFilter() = default;
    NativeEventFilter::~NativeEventFilter() = default;

    NativeEventDispatcher::NativeEventDispatcher() = default;
    NativeEventDispatcher::~NativeEventDispatcher() = default;

    bool NativeEventDispatcher::nativeDispatch(const QByteArray &eventType, void *message,
                                               qintptr *result) {
        return m_nativeDispatch.dispatch([&eventType, message, result](NativeEventFilter *filter) {
            return filter->nativeEventFilter(eventType, message, result);
        });
    }

    void NativeEventDispatcher::installNativeEventFilter(NativeEventFilter *filter) {
        m_nativeDispatch.install(filter);
    }

    void NativeEventDispatcher::removeNativeEventFilter(NativeEventFilter *filter) {
        m_nativeDispatch.remove(filter);
    }

    // The library installs at most one global native event filter on QGuiApplication.
    class AppMasterNativeEventFilter final : public QAbstractNativeEventFilter,
                                             public NativeEventDispatcher {
    public:
        static void subscribe(AppNativeEventFilter *filter) {
            if (!instance)
                instance = new AppMasterNativeEventFilter();
            instance->installNativeEventFilter(filter);
        }

        static void unsubscribe(AppNativeEventFilter *filter) {
            instance->removeNativeEventFilter(filter);
            instance->releaseIfIdle();
        }

    private:
        AppMasterNativeEventFilter();
        ~AppMasterNativeEventFilter() override;
        bool nativeEventFilter(const QByteArray &eventType, void *message,
                               qintptr *result) override;
        void releaseIfIdle();

        static inline AppMasterNativeEventFilter *instance = nullptr;

        Q_DISABLE_COPY_MOVE(AppMasterNativeEventFilter)
    };

    AppMasterNativeEventFilter::AppMasterNativeEventFilter() {
        qApp->installNativeEventFilter(this);
    }

    // The base class removes the filter automatically.
    AppMasterNativeEventFilter::~AppMasterNativeEventFilter() = default;

    bool AppMasterNativeEventFilter::nativeEventFilter(const QByteArray &eventType, void *message,
                                                       qintptr *result) {
        const bool filtered = nativeDispatch(eventType, message, result);
        releaseIfIdle();
        return filtered;
    }

    void AppMasterNativeEventFilter::releaseIfIdle() {
        // During dispatch the outermost frame releases the empty master after iteration.
        if (m_nativeDispatch.isIdleAndEmpty())
            delete std::exchange(instance, nullptr);
    }

    AppNativeEventFilter::AppNativeEventFilter() {
        AppMasterNativeEventFilter::subscribe(this);
    }

    AppNativeEventFilter::~AppNativeEventFilter() {
        AppMasterNativeEventFilter::unsubscribe(this);
    }

}

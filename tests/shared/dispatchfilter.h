/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QEvent>
#include <QtCore/QObject>

#include <QWKCore/private/nativeeventfilter_p.h>
#include <QWKCore/private/sharedeventfilter_p.h>

#include <functional>

namespace QwkTest {

    class DispatchFilter final : public QWK::SharedEventFilter, public QWK::NativeEventFilter {
    public:
        DispatchFilter() = default;
        ~DispatchFilter() override;

        std::function<bool()> callback = [] { return false; };
        QObject *objectSeen = nullptr;
        QEvent *eventSeen = nullptr;
        QByteArray typeSeen;
        void *messageSeen = nullptr;
        qintptr *resultSeen = nullptr;

        bool sharedEventFilter(QObject *object, QEvent *event) override {
            objectSeen = object;
            eventSeen = event;
            return invoke();
        }
        bool nativeEventFilter(const QByteArray &type, void *message, qintptr *result) override {
            typeSeen = type;
            messageSeen = message;
            resultSeen = result;
            return invoke();
        }
        [[nodiscard]] bool detached() const {
            return !SharedEventFilter::isRegistered() && !NativeEventFilter::isRegistered();
        }

    private:
        bool invoke() {
            // The callback can destroy the filter and its stored function.
            const auto action = callback;
            return action();
        }
        Q_DISABLE_COPY_MOVE(DispatchFilter)
    };

    /** @brief Adapts both dispatcher types for the same test scenarios. */
    class Dispatcher final {
    public:
        explicit Dispatcher(bool native) : native(native) {
        }
        ~Dispatcher();
        void install(DispatchFilter *filter) {
            if (native)
                nativeDispatcher.installNativeEventFilter(filter);
            else
                sharedDispatcher.installSharedEventFilter(filter);
        }
        void remove(DispatchFilter *filter) {
            if (native)
                nativeDispatcher.removeNativeEventFilter(filter);
            else
                sharedDispatcher.removeSharedEventFilter(filter);
        }
        bool dispatch() {
            return native ? nativeDispatcher.nativeDispatch("unit-test", &message, &result)
                          : sharedDispatcher.sharedDispatch(&object, &event);
        }
        QObject object;
        QEvent event{QEvent::User};
        int message = 17;
        qintptr result = 0;

    private:
        bool native;
        QWK::NativeEventDispatcher nativeDispatcher;
        QWK::SharedEventDispatcher sharedDispatcher;

        Q_DISABLE_COPY_MOVE(Dispatcher)
    };

    inline auto record(QString &calls, char16_t id) {
        return [&calls, id] {
            calls += id;
            return false;
        };
    }

}

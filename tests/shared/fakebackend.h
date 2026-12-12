/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QList>
#include <QtCore/QPoint>
#include <QtCore/QPointer>

#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/windowchrome_p.h>

#include <functional>

namespace QwkTest {

    /** @brief Observations retained after a fake backend has been destroyed. */
    struct FakeBackendLog final {
        int created = 0;
        int destroyed = 0;
        QPointer<QWK::PlatformBackend> lastAttached;
        int attached = 0;
        int detached = 0;
        int roleGeometryChanges = 0;
        QList<WId> attachedIds;
        QList<bool> restoreStates;
        QList<QWK::ChromeSettings::Fields> appliedFields;
        QList<QPoint> menus;
        QWK::ChromeSettings lastSettings;
    };
    struct FakeBackendConfig final {
        Qt::WindowFlags nextRequiredFlags = Qt::FramelessWindowHint;
        bool nextHasSystemBorder = false;
        qreal drawnBorderRadius = 0;
        bool nextSupportsEffects = true;
    };
    struct FakeBackendCallbacks final {
        std::function<void(QWK::PlatformBackend *)> onAttached;
        std::function<void(QWK::PlatformBackend *)> onApply;
        std::function<void(QWK::PlatformBackend *)> onDetached;
    };

    class FakeBackendGuard final {
    public:
        FakeBackendGuard();
        ~FakeBackendGuard();
        FakeBackendLog log;
        FakeBackendConfig config;
        FakeBackendCallbacks callbacks;

    private:
        QWK::BackendOverride selection;
        Q_DISABLE_COPY_MOVE(FakeBackendGuard)
    };
    inline FakeBackendGuard *fakeState = nullptr;
    /**
     * @brief Backend that records its calls and reports the requested effect as active if
     *        FakeBackendConfig::nextSupportsEffects is set.
     */
    class FakeBackend final : public QWK::PlatformBackend {
        Q_OBJECT
    public:
        explicit FakeBackend(QWK::BackendContext context) : QWK::PlatformBackend(context) {
            ++fakeState->log.created;
            connect(this, &PlatformBackend::nativeButtonAreaChanged, this,
                    [] { ++fakeState->log.roleGeometryChanges; });
        }

        ~FakeBackend() override;

        [[nodiscard]] Qt::WindowFlags requiredFlags() const override {
            return fakeState->config.nextRequiredFlags;
        }

        void applySettings(const QWK::ChromeSettings &settings,
                           QWK::ChromeSettings::Fields fields) override {
            fakeState->log.appliedFields.append(fields);
            fakeState->log.lastSettings = settings;
            if (fields & QWK::ChromeSettings::EffectField) {
                setActiveEffect(fakeState->config.nextSupportsEffects
                                    ? settings.effect()
                                    : QWK::WindowChrome::NoEffect);
            }
            if (fakeState->callbacks.onApply)
                fakeState->callbacks.onApply(this);
        }

        void showSystemMenu(const QPoint &globalPos) override {
            fakeState->log.menus.append(globalPos);
        }

        [[nodiscard]] bool hasSystemBorder() const override {
            return fakeState->config.nextHasSystemBorder;
        }

        [[nodiscard]] qreal drawnBorderRadius() const override {
            return fakeState->config.drawnBorderRadius;
        }

    protected:
        void attached() override {
            fakeState->log.lastAttached = this;
            ++fakeState->log.attached;
            fakeState->log.attachedIds.append(windowId());
            if (fakeState->callbacks.onAttached)
                fakeState->callbacks.onAttached(this);
        }

        void detached() override {
            ++fakeState->log.detached;
            fakeState->log.restoreStates.append(host()->shouldRestoreNativeState());
            if (fakeState->callbacks.onDetached)
                fakeState->callbacks.onDetached(this);
        }

    private:
        Q_DISABLE_COPY_MOVE(FakeBackend)
    };

    /** @brief Descriptor of the fake backend, which supports every effect and every feature. */
    inline const QWK::BackendDescriptor fakeBackendDescriptor = {
        "fake",
        [](const QString &) { return true; },
        QWK::BackendDescriptor::construct<FakeBackend>,
        [](QWK::WindowChrome::Effect) { return true; },
        [](QWK::WindowChrome::Feature) { return true; },
    };

}

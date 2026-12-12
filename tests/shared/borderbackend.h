/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once
#include <memory>
#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/windows10border_p.h>
namespace QwkTest {
    /**
     * @brief Backend that requires the painted border on every Windows version and records the
     *        draw calls instead of drawing with GDI.
     */
    class BorderBackend : public QWK::PlatformBackend, public QWK::Windows10Border {
        Q_OBJECT
        Q_INTERFACES(QWK::Windows10Border)
    public:
        explicit BorderBackend(QWK::BackendContext context) : PlatformBackend(context) {
        }

        ~BorderBackend() override;

        [[nodiscard]] bool isWindows10BorderNeeded() const override {
            return true;
        }
        [[nodiscard]] QColor windows10BorderColor() const override {
            return Qt::red;
        }
        void drawWindows10BorderNative() override {
            ++*draws;
        }
        const std::shared_ptr<int> draws = std::make_shared<int>();
        void setWindows10BorderActive(bool) override {
        }
        void setWindows10BorderPainted(bool) override {
        }

    private:
        Q_DISABLE_COPY_MOVE(BorderBackend)
    };

    template <class Backend>
    inline QPointer<Backend> borderInstance;

    template <class Backend>
    inline const QWK::BackendDescriptor borderDescriptor = {
        "border", [](const QString &) { return true; },
        [](QWK::BackendContext context) -> QWK::PlatformBackend * {
            auto b = new Backend(context);
            borderInstance<Backend> = b;
            return b;
        },
        [](QWK::WindowChrome::Effect) { return false; },
        [](QWK::WindowChrome::Feature) { return false; }};
}

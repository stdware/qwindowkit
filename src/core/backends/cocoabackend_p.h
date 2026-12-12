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

#include <QWKCore/private/captioninputfilter_p.h>
#include <QWKCore/private/platformbackend_p.h>

#include <memory>

namespace QWK {

    struct NSWindowProxy;

    /**
     * @brief Backend of the @c cocoa platform plugin.
     *
     * Qt extends the content view over the title bar through @c Qt::ExpandedClientAreaHint and
     * makes the title bar transparent through @c Qt::NoTitleBarBackgroundHint, which the backend
     * requires as window flags. Qt keeps both settings in the style mask of the @c NSWindow for
     * every later change of the window flags. The backend adds what Qt does not provide: it hides
     * the title text, manages the visibility and the position of the native window buttons, and
     * applies the effects. CaptionInputFilter provides the caption, and the window system provides
     * the resize border.
     */
    class CocoaBackend final : public PlatformBackend {
        Q_OBJECT
    public:
        explicit CocoaBackend(BackendContext context);
        ~CocoaBackend() override;

        [[nodiscard]] Qt::WindowFlags requiredFlags() const override;
        void applySettings(const ChromeSettings &settings, ChromeSettings::Fields fields) override;
        [[nodiscard]] bool hasSystemBorder() const override;

    protected:
        void attached() override;
        void detached() override;

    private:
        std::unique_ptr<CaptionInputFilter> m_inputFilter;

        /** @brief Native state of the attached window, or @c nullptr while detached. */
        NSWindowProxy *m_proxy = nullptr;

        friend struct NSWindowProxy;
        Q_DISABLE_COPY_MOVE(CocoaBackend)
    };

}

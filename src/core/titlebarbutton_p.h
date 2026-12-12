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

#include <optional>
#include <span>

#include <QWKCore/windowchrome.h>

namespace QWK {

    /** @brief Shared order, identity, decoration hint and labels of a title bar button. */
    struct QWK_CORE_EXPORT TitleBarButton final {
        WindowChrome::Role role;
        const char *objectName;
        const char *label;
        const char *checkedLabel = nullptr;
        std::optional<Qt::WindowType> hint = std::nullopt;

        /** @brief Default dimensions of the built-in title bars in device-independent pixels. */
        static constexpr int height = 32;
        static constexpr int buttonWidth = 46;
        // The three macOS buttons and gaps occupy about 54 points plus the leading margin.
        static constexpr int nativeAreaWidth = 76;

        [[nodiscard]] static std::span<const TitleBarButton> all();
        /** @brief Returns the buttons after the leading window icon in display order. */
        [[nodiscard]] static std::span<const TitleBarButton> trailing() {
            return all().subspan(1);
        }
        [[nodiscard]] static bool usesNativeButtons(const WindowChrome *chrome);
        [[nodiscard]] static const TitleBarButton *find(WindowChrome::Role role);
        [[nodiscard]] QString accessibleName(bool checked) const;
        [[nodiscard]] static bool hasButtonHint(Qt::WindowFlags flags, Qt::WindowType hint);

        /** @brief Returns whether the flags satisfy the decoration hint, if required. */
        [[nodiscard]] bool matchesDecoration(Qt::WindowFlags flags) const;

        struct State {
            bool maximized;
            bool fullScreen;
            bool stayOnTop;
        };
        [[nodiscard]] bool isChecked(State state) const;
        [[nodiscard]] bool isEnabled(bool chromeEnabled, bool maximizeEnabled) const;

        struct Visibility {
            Qt::WindowFlags flags;
            bool stayOnTop;
            bool fullScreen;
        };
        [[nodiscard]] bool isVisible(Visibility options) const;
    };

}

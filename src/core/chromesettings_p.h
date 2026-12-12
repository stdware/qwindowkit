/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QSharedDataPointer>
#include <QtGui/QColor>

#include <type_traits>

#include <QWKCore/windowchrome.h>

namespace QWK {

    template <class T>
    using SettingArgument = std::conditional_t<std::is_same_v<T, QColor>, const T &, T>;

    /*
     * The order specifies the replay and notification order. Each writable property has a type,
     * property name, getter, setter suffix, change mask and initial value. Read-only properties
     * have no stored value. The public declarations remain explicit for Doxygen.
     */
#define QWK_CHROME_PROPERTIES(SETTING, READONLY)                                                   \
    SETTING(bool, enabled, isEnabled, Enabled, 0x01, true)                                         \
    READONLY(bool, maximizeButtonEnabled, isMaximizeButtonEnabled)                                 \
    SETTING(QWK::WindowChrome::Effect, effect, effect, Effect, 0x02, WindowChrome::NoEffect)       \
    READONLY(QWK::WindowChrome::Effect, activeEffect, activeEffect)                                \
    SETTING(QColor, effectTint, effectTint, EffectTint, 0x04, QColor())                            \
    SETTING(qreal, effectCornerRadius, effectCornerRadius, EffectCornerRadius, 0x08, 0)            \
    SETTING(QWK::WindowChrome::CornerPreference, windowCornerPreference, windowCornerPreference,   \
            WindowCornerPreference, 0x200, WindowChrome::DefaultCorners)                           \
    SETTING(QColor, borderColor, borderColor, BorderColor, 0x10, QColor())                         \
    SETTING(QColor, inactiveBorderColor, inactiveBorderColor, InactiveBorderColor, 0x80, QColor()) \
    SETTING(qreal, borderWidth, borderWidth, BorderWidth, 0x100, 1)                                \
    SETTING(bool, systemMenuEnabled, isSystemMenuEnabled, SystemMenuEnabled, 0x20, true)           \
    SETTING(bool, nativeButtonsVisible, isNativeButtonsVisible, NativeButtonsVisible, 0x40, true)

#define QWK_SKIP_READONLY(TYPE, NAME, GET)
#define QWK_CHROME_SETTINGS(SETTING) QWK_CHROME_PROPERTIES(SETTING, QWK_SKIP_READONLY)

    /**
     * @brief Implicitly shared snapshot of the settings of one window chrome.
     *
     * The window chrome stores its settings in one snapshot, and a change produces a new snapshot.
     * A platform backend receives the snapshot together with the fields that differ from the
     * previous one, and applies the whole snapshot again when the native window is recreated.
     * Copying a snapshot only increments a reference count.
     */
    class ChromeSettings final {
    public:
        /**
         * @brief Field of the snapshot, used to report the fields that a change affects.
         */
        enum Field : int {
#define QWK_FIELD(TYPE, NAME, GET, SUFFIX, MASK, INITIAL) SUFFIX##Field = MASK,
            QWK_CHROME_SETTINGS(QWK_FIELD)
#undef QWK_FIELD
#define QWK_MASK(TYPE, NAME, GET, SUFFIX, MASK, INITIAL) | SUFFIX##Field
                AllFields = 0 QWK_CHROME_SETTINGS(QWK_MASK),
#undef QWK_MASK
        };
        Q_DECLARE_FLAGS(Fields, Field)

        /** @brief Constructs the snapshot of the default settings. */
        QWK_CORE_EXPORT ChromeSettings();
        QWK_CORE_EXPORT ChromeSettings(const ChromeSettings &other);
        QWK_CORE_EXPORT ChromeSettings(ChromeSettings &&other) noexcept;
        QWK_CORE_EXPORT ~ChromeSettings();
        QWK_CORE_EXPORT ChromeSettings &operator=(const ChromeSettings &other);
        QWK_CORE_EXPORT ChromeSettings &operator=(ChromeSettings &&other) noexcept;

#define QWK_ACCESSORS(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                      \
    [[nodiscard]] QWK_CORE_EXPORT TYPE GET() const;                                                \
    QWK_CORE_EXPORT void set##SUFFIX(SettingArgument<TYPE> value);                                 \
    QWK_CORE_EXPORT void reset##SUFFIX();
        QWK_CHROME_SETTINGS(QWK_ACCESSORS)
#undef QWK_ACCESSORS

        /**
         * @brief Returns the border color of an activation state.
         *
         * @return The inactive border color for an inactive window if it is valid, and the border
         *         color otherwise.
         */
        [[nodiscard]] QWK_CORE_EXPORT QColor borderColor(bool active) const;

        /**
         * @brief Returns the fields whose values differ between this snapshot and another one.
         *
         * Two invalid colors are equal, and a negative corner radius equals 0, because the
         * setters normalize the values.
         */
        [[nodiscard]] QWK_CORE_EXPORT Fields differences(const ChromeSettings &other) const;

    private:
        struct Data;
        QSharedDataPointer<Data> d;
    };

    Q_DECLARE_OPERATORS_FOR_FLAGS(ChromeSettings::Fields)

}

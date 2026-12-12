/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "chromesettings_p.h"

#include <QtCore/QSharedData>

#include <algorithm>
#include <cmath>

namespace QWK {

    struct ChromeSettings::Data final : QSharedData {
#define QWK_MEMBER(TYPE, NAME, GET, SUFFIX, MASK, INITIAL) TYPE NAME = INITIAL;
        QWK_CHROME_SETTINGS(QWK_MEMBER)
#undef QWK_MEMBER
    };

    template <class T>
    [[nodiscard]] static T normalizedSetting(T value) {
        return value;
    }

    [[nodiscard]] static qreal normalizedSetting(qreal value) {
        return std::isfinite(value) ? std::max<qreal>(0, value) : 0;
    }

    /**
     * @brief Returns the color that a setting stores for a requested color.
     *
     * A fully transparent color applies no tint and no border color, therefore it is stored as an
     * invalid color, which makes the two requests compare equal.
     */
    [[nodiscard]] static QColor normalizedSetting(const QColor &color) {
        return color.isValid() && color.alphaF() > 0 ? color : QColor();
    }

    ChromeSettings::ChromeSettings(const ChromeSettings &other) = default;

    ChromeSettings::ChromeSettings(ChromeSettings &&other) noexcept = default;

    ChromeSettings::~ChromeSettings() = default;

    ChromeSettings &ChromeSettings::operator=(const ChromeSettings &other) = default;

    ChromeSettings &ChromeSettings::operator=(ChromeSettings &&other) noexcept = default;

    ChromeSettings::ChromeSettings() : d(new Data) {
    }

    /*
     * The setters compare through constData(), because a non-const access of a QSharedDataPointer
     * detaches the shared value also if the value does not change.
     */

#define QWK_ACCESSORS(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                      \
    TYPE ChromeSettings::GET() const {                                                             \
        return d->NAME;                                                                            \
    }                                                                                              \
    void ChromeSettings::set##SUFFIX(SettingArgument<TYPE> value) {                                \
        const auto normalized = normalizedSetting(value);                                          \
        if (d.constData()->NAME != normalized)                                                     \
            d->NAME = normalized;                                                                  \
    }                                                                                              \
    void ChromeSettings::reset##SUFFIX() {                                                         \
        set##SUFFIX(INITIAL);                                                                      \
    }
    QWK_CHROME_SETTINGS(QWK_ACCESSORS)
#undef QWK_ACCESSORS

    QColor ChromeSettings::borderColor(bool active) const {
        return active || !d->inactiveBorderColor.isValid() ? d->borderColor
                                                           : d->inactiveBorderColor;
    }

    ChromeSettings::Fields ChromeSettings::differences(const ChromeSettings &other) const {
        Fields fields;
        if (d == other.d)
            return fields;
#define QWK_COMPARE(TYPE, NAME, GET, SUFFIX, MASK, INITIAL)                                        \
    if (d->NAME != other.d->NAME)                                                                  \
        fields |= SUFFIX##Field;
        QWK_CHROME_SETTINGS(QWK_COMPARE)
#undef QWK_COMPARE
        return fields;
    }

}

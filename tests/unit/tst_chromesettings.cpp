/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtTest/QTest>

#include <QWKCore/private/chromesettings_p.h>

#include <limits>

using QWK::ChromeSettings;
using QWK::WindowChrome;

/*
 * Tests of the implicitly shared settings snapshot: the defaults, the normalization of the values
 * and the reported differences. The sharing is observed through differences(), which compares
 * shared values without reading the fields.
 */
class ChromeSettingsTest final : public QObject {
    Q_OBJECT
public:
    ChromeSettingsTest() = default;
    ~ChromeSettingsTest() override;

private Q_SLOTS:
    void defaults() {
        const ChromeSettings settings;
        QVERIFY(settings.isEnabled());
        QCOMPARE(settings.effect(), WindowChrome::NoEffect);
        QVERIFY(!settings.effectTint().isValid());
        QCOMPARE(settings.effectCornerRadius(), 0.0);
        QCOMPARE(settings.windowCornerPreference(), WindowChrome::DefaultCorners);
        QVERIFY(!settings.borderColor().isValid());
        QVERIFY(!settings.inactiveBorderColor().isValid());
        QCOMPARE(settings.borderWidth(), 1.0);
        QVERIFY(settings.isSystemMenuEnabled());
        QVERIFY(settings.isNativeButtonsVisible());
    }

    void copiesCompareEqualUntilChanged() {
        ChromeSettings a;
        ChromeSettings b = a;
        QCOMPARE(a.differences(b), ChromeSettings::Fields());

        // Writing the current value keeps the snapshots equal.
        b.setEnabled(true);
        b.setEffect(WindowChrome::NoEffect);
        QCOMPARE(a.differences(b), ChromeSettings::Fields());

        b.setEffect(WindowChrome::Mica);
        QCOMPARE(a.differences(b), ChromeSettings::EffectField);
        QCOMPARE(a.effect(), WindowChrome::NoEffect);
        QCOMPARE(b.effect(), WindowChrome::Mica);
    }

    void differencesReportEveryField() {
        const ChromeSettings a;
        ChromeSettings b;
        b.setEnabled(false);
        b.setEffect(WindowChrome::Blur);
        b.setEffectTint(Qt::red);
        b.setEffectCornerRadius(4);
        b.setBorderColor(Qt::blue);
        b.setSystemMenuEnabled(false);
        b.setNativeButtonsVisible(false);
        b.setInactiveBorderColor(Qt::gray);
        b.setBorderWidth(2);
        b.setWindowCornerPreference(WindowChrome::RoundedCorners);
        QCOMPARE(a.differences(b), ChromeSettings::Fields(ChromeSettings::AllFields));
        QCOMPARE(b.differences(a), ChromeSettings::Fields(ChromeSettings::AllFields));
    }

    void transparentColorsAreNoColor() {
        ChromeSettings settings;
        settings.setEffectTint(Qt::transparent);
        settings.setBorderColor(QColor(10, 20, 30, 0));
        settings.setInactiveBorderColor(Qt::transparent);
        QVERIFY(!settings.effectTint().isValid());
        QVERIFY(!settings.borderColor().isValid());
        QVERIFY(!settings.inactiveBorderColor().isValid());
        QCOMPARE(ChromeSettings().differences(settings), ChromeSettings::Fields());

        settings.setEffectTint(QColor(10, 20, 30, 1));
        QCOMPARE(settings.effectTint(), QColor(10, 20, 30, 1));
        const auto tint = QColor::fromRgba64(65535, 0, 0, 1);
        settings.setEffectTint(tint);
        QCOMPARE(settings.effectTint(), tint);
    }

    void negativeRadiusIsZero() {
        ChromeSettings settings;
        settings.setEffectCornerRadius(std::numeric_limits<qreal>::infinity());
        QCOMPARE(settings.effectCornerRadius(), 0.0);
        settings.setEffectCornerRadius(-3);
        QCOMPARE(settings.effectCornerRadius(), 0.0);
        QCOMPARE(ChromeSettings().differences(settings), ChromeSettings::Fields());
    }

    void negativeBorderWidthIsZero() {
        ChromeSettings settings;
        settings.setBorderWidth(std::numeric_limits<qreal>::infinity());
        QCOMPARE(settings.borderWidth(), 0.0);
        settings.setBorderWidth(-2);
        QCOMPARE(settings.borderWidth(), 0.0);
        QCOMPARE(ChromeSettings().differences(settings), ChromeSettings::BorderWidthField);
    }

    void borderColorOfTheActivationState() {
        ChromeSettings settings;
        settings.setBorderColor(Qt::blue);
        // Without an inactive color, both states use the border color.
        QCOMPARE(settings.borderColor(true), QColor(Qt::blue));
        QCOMPARE(settings.borderColor(false), QColor(Qt::blue));
        settings.setInactiveBorderColor(Qt::gray);
        QCOMPARE(settings.borderColor(true), QColor(Qt::blue));
        QCOMPARE(settings.borderColor(false), QColor(Qt::gray));
    }

private:
    Q_DISABLE_COPY_MOVE(ChromeSettingsTest)
};

ChromeSettingsTest::~ChromeSettingsTest() = default;

QTEST_GUILESS_MAIN(ChromeSettingsTest)

#include "tst_chromesettings.moc"

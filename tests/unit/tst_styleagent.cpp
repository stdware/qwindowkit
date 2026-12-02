// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <memory>

#include <QtGui/QGuiApplication>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QWKCore/styleagent.h>
#include <QWKCore/private/styleagent_p.h>

// StyleAgentPrivate is not exported. styleagent.cpp is compiled into this test, and the platform
// hooks below replace styleagent_win.cpp, styleagent_mac.mm and styleagent_linux.cpp.
namespace {
    QList<QWK::StyleAgentPrivate *> registered;
    int setupCalls = 0;
    int removeCalls = 0;
    QWK::StyleAgent::SystemTheme initialTheme = QWK::StyleAgent::Light;
    QColor initialAccent = QColor(10, 20, 30);
}

namespace QWK {
    void StyleAgentPrivate::setupSystemThemeHook() {
        ++setupCalls;
        systemTheme = initialTheme;
        systemAccentColor = initialAccent;
        registered.append(this);
    }

    void StyleAgentPrivate::removeSystemThemeHook() {
        ++removeCalls;
        registered.removeOne(this);
    }
}

class StyleAgentTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void init() {
        registered.clear();
        setupCalls = 0;
        removeCalls = 0;
        initialTheme = QWK::StyleAgent::Light;
        initialAccent = QColor(10, 20, 30);
    }

    void constructionReadsPlatformState() {
        initialTheme = QWK::StyleAgent::Dark;
        QWK::StyleAgent agent;
        QCOMPARE(setupCalls, 1);
        QCOMPARE(registered.size(), 1);
        QCOMPARE(agent.systemTheme(), QWK::StyleAgent::Dark);
        QCOMPARE(agent.systemAccentColor(), QColor(10, 20, 30));
    }

    void destructionRemovesHookOnce() {
        {
            QWK::StyleAgent first;
            QWK::StyleAgent second;
            QCOMPARE(registered.size(), 2);
        }
        QCOMPARE(removeCalls, 2);
        QVERIFY(registered.isEmpty());
    }

    void themeNotificationsAreDeduplicated() {
        QWK::StyleAgent agent;
        auto d = registered.first();
        QSignalSpy changed(&agent, &QWK::StyleAgent::systemThemeChanged);
        QWK::StyleAgent::SystemTheme themeAtSignal = QWK::StyleAgent::Unknown;
        connect(&agent, &QWK::StyleAgent::systemThemeChanged, &agent,
                [&] { themeAtSignal = agent.systemTheme(); });

        d->notifyThemeChanged(QWK::StyleAgent::Light);
        QCOMPARE(changed.count(), 0);
        d->notifyThemeChanged(QWK::StyleAgent::HighContrast);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(themeAtSignal, QWK::StyleAgent::HighContrast); // State is committed first.
        d->notifyThemeChanged(QWK::StyleAgent::HighContrast);
        QCOMPARE(changed.count(), 1);
        d->notifyThemeChanged(QWK::StyleAgent::Dark);
        QCOMPARE(changed.count(), 2);
        QCOMPARE(agent.systemTheme(), QWK::StyleAgent::Dark);
    }

    void accentNotificationsAreDeduplicated() {
        QWK::StyleAgent agent;
        auto d = registered.first();
        QSignalSpy changed(&agent, &QWK::StyleAgent::systemAccentColorChanged);
        QColor colorAtSignal;
        connect(&agent, &QWK::StyleAgent::systemAccentColorChanged, &agent,
                [&] { colorAtSignal = agent.systemAccentColor(); });

        d->notifyAccentColorChanged(QColor(10, 20, 30));
        QCOMPARE(changed.count(), 0);
        d->notifyAccentColorChanged(QColor(40, 50, 60));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(colorAtSignal, QColor(40, 50, 60));
        // A platform that cannot determine the accent color reports an invalid color.
        d->notifyAccentColorChanged(QColor());
        QCOMPARE(changed.count(), 2);
        QVERIFY(!agent.systemAccentColor().isValid());
        d->notifyAccentColorChanged(QColor());
        QCOMPARE(changed.count(), 2);
    }

    void notificationsAreIndependentPerAgent() {
        QWK::StyleAgent first;
        QWK::StyleAgent second;
        QSignalSpy firstChanged(&first, &QWK::StyleAgent::systemThemeChanged);
        QSignalSpy secondChanged(&second, &QWK::StyleAgent::systemThemeChanged);
        registered.at(0)->notifyThemeChanged(QWK::StyleAgent::Dark);
        QCOMPARE(firstChanged.count(), 1);
        QCOMPARE(secondChanged.count(), 0);
        QCOMPARE(second.systemTheme(), QWK::StyleAgent::Light);
    }

    void receiverMayDestroyAgentInSignal() {
        auto agent = std::make_unique<QWK::StyleAgent>();
        auto d = registered.first();
        connect(agent.get(), &QWK::StyleAgent::systemThemeChanged, agent.get(),
                [&] { agent.reset(); });
        d->notifyThemeChanged(QWK::StyleAgent::Dark);
        QVERIFY(!agent);
        QCOMPARE(removeCalls, 1);
        QVERIFY(registered.isEmpty());
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    StyleAgentTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_styleagent.moc"

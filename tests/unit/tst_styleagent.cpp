// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <memory>

#include <QtGui/QGuiApplication>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QWKCore/styleagent.h>
#include <QWKCore/private/styleagent_p.h>
#include <QWKCore/private/styleagentregistry_p.h>

// StyleAgentPrivate is not exported. styleagent.cpp is compiled into this test, and the platform
// hooks below replace styleagent_win.cpp, styleagent_mac.mm and styleagent_linux.cpp.
namespace {
    QList<QWK::StyleAgentPrivate *> registered;
    int setupCalls = 0;
    int removeCalls = 0;
    QWK::StyleAgent::SystemTheme initialTheme = QWK::StyleAgent::Light;
    QColor initialAccent = QColor(10, 20, 30);
    // The production dispatch of styleagent_mac.mm, driven directly by the tests.
    QWK::Private::StyleAgentRegistry registry;

    class Agent : public QWK::StyleAgent {
    public:
        QWK::StyleAgentPrivate &state() {
            return *d_ptr;
        }
    };

    // A notification equal to the initial state emits no signal. The tests that observe
    // signals therefore start from an unknown theme and an invalid accent color.
    void startUnknown() {
        initialTheme = QWK::StyleAgent::Unknown;
        initialAccent = QColor();
    }
}

namespace QWK {
    void StyleAgentPrivate::setupSystemThemeHook() {
        ++setupCalls;
        systemTheme = initialTheme;
        systemAccentColor = initialAccent;
        registered.append(this);
        registry.insert(this);
    }

    void StyleAgentPrivate::removeSystemThemeHook() {
        ++removeCalls;
        registered.removeOne(this);
        registry.remove(this);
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

    void cleanup() {
        QVERIFY(registered.isEmpty());
        QVERIFY(registry.isEmpty());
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

    void reentrantNotifications() {
        startUnknown();
        Agent agent;
        QList<int> themes;
        connect(&agent, &Agent::systemThemeChanged, &agent, [&] {
            themes.append(int(agent.systemTheme()));
            if (agent.systemTheme() == Agent::Light)
                agent.state().notifyThemeChanged(Agent::Dark);
        });
        agent.state().notifyThemeChanged(Agent::Light);
        QCOMPARE(themes, QList<int>({int(Agent::Light), int(Agent::Dark)}));
        QCOMPARE(agent.systemTheme(), Agent::Dark);
        agent.state().notifyThemeChanged(Agent::Dark);
        QCOMPARE(themes.size(), 2);
    }

    void registryDeletesSelf() {
        startUnknown();
        auto agent = std::make_unique<Agent>();
        QObject observer;
        int colors = 0;
        connect(agent.get(), &Agent::systemAccentColorChanged, &observer, [&] { ++colors; });
        connect(agent.get(), &Agent::systemThemeChanged, &observer, [&] { agent.reset(); });
        registry.notify([] { return std::make_pair(Agent::Light, QColor(Qt::red)); });
        QVERIFY(!agent);
        QCOMPARE(colors, 0);
        QVERIFY(registry.isEmpty());
    }

    void registryChangesMembership() {
        startUnknown();
        std::unique_ptr<Agent> agents[2] = {std::make_unique<Agent>(), std::make_unique<Agent>()};
        std::unique_ptr<Agent> added;
        int themes = 0;
        for (int i = 0; i < 2; ++i) {
            connect(agents[i].get(), &Agent::systemThemeChanged, this, [&, i] {
                ++themes;
                agents[1 - i].reset();
                added = std::make_unique<Agent>();
            });
        }
        registry.notify([] { return std::make_pair(Agent::Light, QColor(Qt::red)); });
        // The batch skips the destroyed agent and the agent created during the batch.
        QCOMPARE(themes, 1);
        QVERIFY(added);
        QCOMPARE(added->systemTheme(), Agent::Unknown);
        QVERIFY(!added->systemAccentColor().isValid());
        auto *survivor = agents[0] ? agents[0].get() : agents[1].get();
        QCOMPARE(survivor->systemTheme(), Agent::Light);
        QCOMPARE(survivor->systemAccentColor(), QColor(Qt::red));
    }

    void registryUnregistersDuringSignal() {
        startUnknown();
        Agent agent;
        connect(&agent, &Agent::systemThemeChanged, &agent,
                [&] { registry.remove(&agent.state()); });
        registry.notify([] { return std::make_pair(Agent::Light, QColor(Qt::red)); });
        QCOMPARE(agent.systemTheme(), Agent::Light);
        QVERIFY(!agent.systemAccentColor().isValid());
    }

    void registryNestedNotificationWins() {
        startUnknown();
        Agent first, second;
        for (Agent *agent : {&first, &second}) {
            connect(agent, &Agent::systemThemeChanged, agent, [agent] {
                if (agent->systemTheme() == Agent::Light)
                    registry.notify([] { return std::make_pair(Agent::Dark, QColor(Qt::blue)); });
            });
        }
        registry.notify([] { return std::make_pair(Agent::Light, QColor(Qt::red)); });
        for (Agent *agent : {&first, &second}) {
            QCOMPARE(agent->systemTheme(), Agent::Dark);
            QCOMPARE(agent->systemAccentColor(), QColor(Qt::blue));
        }
    }

    void registryNestedReadWins() {
        startUnknown();
        Agent agent;
        registry.notify([] {
            registry.notify([] { return std::make_pair(Agent::Dark, QColor(Qt::blue)); });
            return std::make_pair(Agent::Light, QColor(Qt::red));
        });
        QCOMPARE(agent.systemTheme(), Agent::Dark);
        QCOMPARE(agent.systemAccentColor(), QColor(Qt::blue));
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    StyleAgentTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_styleagent.moc"

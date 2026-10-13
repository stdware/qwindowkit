// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#include <memory>

#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QTest>
#include <QWKCore/private/windowagentbase_p.h>
#include <QWKQuick/qwkquickglobal.h>
#include <QWKQuick/quickwindowagent.h>

namespace {
    // Records platform operations instead of touching a native window.
    class UnitContext : public QWK::AbstractWindowContext {
    public:
        static inline UnitContext *last = nullptr;
        QStringList operations;
        QList<QPoint> menus;

        UnitContext() {
            last = this;
        }
        ~UnitContext() override {
            if (last == this)
                last = nullptr;
        }
        void centralizeWindow() override {
            operations.append("centralize");
        }
        void raiseWindow() override {
            operations.append("raise");
        }
        void showSystemMenu(const QPoint &pos) override {
            operations.append("menu");
            menus.append(pos);
        }

    protected:
        void winIdChanged(WId, WId) override {
        }
    };

    class FactoryGuard {
    public:
        FactoryGuard() : previous(QWK::WindowAgentBasePrivate::windowContextFactoryMethod) {
            QWK::WindowAgentBasePrivate::windowContextFactoryMethod =
                []() -> QWK::AbstractWindowContext * { return new UnitContext; };
        }
        ~FactoryGuard() {
            QWK::WindowAgentBasePrivate::windowContextFactoryMethod = previous;
        }

    private:
        QWK::WindowAgentBasePrivate::WindowContextFactoryMethod previous;
    };

    const QByteArray minimalScene = R"(
        import QtQuick 2.15
        import QWindowKit 1.0
        Item { WindowAgent {} }
    )";

    // The usage of the QML API follows examples/qml/FramelessWindow.qml.
    const QByteArray windowScene = R"(
        import QtQuick 2.15
        import QtQuick.Window 2.15
        import QWindowKit 1.0
        Window {
            id: window
            width: 400; height: 300
            property bool setupResult: false
            property bool repeatedSetupResult: true
            property bool attributeResult: false
            property int titleChanges: 0
            property int buttonChanges: 0
            property int lastButton: -1

            WindowAgent {
                id: windowAgent
                objectName: "agent"
                onTitleBarWidgetChanged: window.titleChanges++
                onSystemButtonChanged: (button, item) => {
                    window.buttonChanges++
                    window.lastButton = button
                }
            }

            Rectangle {
                id: titleBar
                objectName: "title"
                width: 400; height: 40
                Rectangle { id: menu; objectName: "menu"; x: 10; width: 50; height: 40 }
                Rectangle { id: closeButton; objectName: "close"; x: 340; width: 50; height: 40 }
            }

            Component.onCompleted: {
                setupResult = windowAgent.setup(window)
                repeatedSetupResult = windowAgent.setup(window)
                windowAgent.setTitleBar(titleBar)
                windowAgent.setSystemButton(WindowAgent.Close, closeButton)
                windowAgent.setHitTestVisible(menu)
                attributeResult = windowAgent.setWindowAttribute("alpha", 7)
            }

            function registrationsMatch() {
                return windowAgent.titleBar() === titleBar
                    && windowAgent.systemButton(WindowAgent.Close) === closeButton
                    && windowAgent.systemButton(WindowAgent.Minimize) === null
                    && windowAgent.isHitTestVisible(menu)
                    && !windowAgent.isHitTestVisible(closeButton)
            }

            function readAttribute(key) {
                return windowAgent.windowAttribute(key)
            }

            function excludeMenu(excluded) {
                windowAgent.setHitTestVisible(menu, excluded)
                return windowAgent.isHitTestVisible(menu)
            }

            function invokeActions() {
                windowAgent.centralize()
                windowAgent.raise()
                windowAgent.showSystemMenu(Qt.point(3, 4))
            }
        }
    )";

    std::unique_ptr<QObject> create(QQmlEngine &engine, const QByteArray &qml, QString *errors) {
        QQmlComponent component(&engine);
        component.setData(qml, QUrl());
        std::unique_ptr<QObject> object(component.create());
        if (errors)
            *errors = component.errorString();
        return object;
    }
}

class QuickQmlTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    // Must run first: registration is process-wide.
    void importBeforeRegistration() {
        QQmlEngine engine;
        QString errors;
        auto object = create(engine, minimalScene, &errors);
#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
        // The registration generated by qt_add_qml_module() runs when the library is loaded.
        QVERIFY2(object, qPrintable(errors));
#else
        QVERIFY(!object);
        QVERIFY2(errors.contains(QStringLiteral("QWindowKit")), qPrintable(errors));
#endif
    }

    void registrationIsRepeatable() {
        QQmlEngine engine;
        QWK::registerTypes(&engine);
        QWK::registerTypes(&engine);
        QQmlEngine other;
        QWK::registerTypes(&other);
        QString errors;
        auto object = create(other, minimalScene, &errors);
        QVERIFY2(object, qPrintable(errors));
        QCOMPARE(object->findChildren<QWK::QuickWindowAgent *>().size(), 1);
    }

    void windowAgentFromQml() {
        QQmlEngine engine;
        QWK::registerTypes(&engine);
        QString errors;
        auto object = create(engine, windowScene, &errors);
        QVERIFY2(object, qPrintable(errors));
        auto window = qobject_cast<QQuickWindow *>(object.get());
        QVERIFY(window);
        QVERIFY(!window->isVisible());

        QVERIFY(window->property("setupResult").toBool());
        QVERIFY(!window->property("repeatedSetupResult").toBool());
        QVERIFY(window->property("attributeResult").toBool());
        QCOMPARE(window->property("titleChanges").toInt(), 1);
        QCOMPARE(window->property("buttonChanges").toInt(), 1);
        QCOMPARE(window->property("lastButton").toInt(), int(QWK::WindowAgentBase::Close));

        QVariant matched;
        QVERIFY(QMetaObject::invokeMethod(window, "registrationsMatch",
                                          Q_RETURN_ARG(QVariant, matched)));
        QVERIFY(matched.toBool());

        auto agent = window->findChild<QWK::QuickWindowAgent *>(QStringLiteral("agent"));
        QVERIFY(agent);
        const auto item = [&](const char *name) {
            return window->findChild<QQuickItem *>(QString::fromLatin1(name));
        };
        QCOMPARE(agent->titleBar(), item("title"));
        QCOMPARE(agent->systemButton(QWK::WindowAgentBase::Close), item("close"));
        QVERIFY(agent->isHitTestVisible(item("menu")));
        QCOMPARE(agent->windowAttribute(QStringLiteral("alpha")).toInt(), 7);

        // Attributes written from QML can be read back from QML.
        QVariant attribute;
        QVERIFY(QMetaObject::invokeMethod(window, "readAttribute",
                                          Q_RETURN_ARG(QVariant, attribute),
                                          Q_ARG(QVariant, QStringLiteral("alpha"))));
        QCOMPARE(attribute.toInt(), 7);
        QVERIFY(QMetaObject::invokeMethod(window, "readAttribute",
                                          Q_RETURN_ARG(QVariant, attribute),
                                          Q_ARG(QVariant, QStringLiteral("missing"))));
        QVERIFY(!attribute.isValid());

        // The registrations from QML drive the hit tests of the context.
        auto context = UnitContext::last;
        QVERIFY(context);
        QCOMPARE(context->host(), static_cast<QObject *>(window));
        QWK::WindowAgentBase::SystemButton role = QWK::WindowAgentBase::Unknown;
        QVERIFY(context->isInSystemButtons(QPoint(350, 10), &role));
        QCOMPARE(role, QWK::WindowAgentBase::Close);
        QVERIFY(!context->isInTitleBarDraggableArea(QPoint(20, 10)));
        QVERIFY(context->isInTitleBarDraggableArea(QPoint(200, 10)));
        QVERIFY(!context->isInTitleBarDraggableArea(QPoint(200, 100)));

        QVariant excluded;
        QVERIFY(QMetaObject::invokeMethod(window, "excludeMenu", Q_RETURN_ARG(QVariant, excluded),
                                          Q_ARG(QVariant, false)));
        QVERIFY(!excluded.toBool());
        QVERIFY(context->isInTitleBarDraggableArea(QPoint(20, 10)));

        QVERIFY(QMetaObject::invokeMethod(window, "invokeActions"));
        QCOMPARE(context->operations, QStringList({"centralize", "raise", "menu"}));
        QCOMPARE(context->menus, QList<QPoint>({QPoint(3, 4)}));
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    FactoryGuard guard;
    QuickQmlTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_quickqml.moc"

/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QScopedValueRollback>
#include <QtQml/QQmlProperty>

#include "quickfixture.h"
#include "../shared/chromeproperties.h"
#include "../shared/chromelifetime.h"
#include "../shared/offscreenmain.h"

class QuickChromeTest final : public QuickFixture {
    Q_OBJECT
public:
    QuickChromeTest() = default;
    ~QuickChromeTest() override;

private Q_SLOTS:
    void enumerationsAreAvailable() {
        const auto object = create("QtObject { "
                                   "property int caption: WindowChrome.Caption; "
                                   "property int close: WindowChrome.Close; "
                                   "property int mica: WindowChrome.Mica; "
                                   "property int nativeButtons: WindowChrome.NativeButtons }");
        QVERIFY(object);
        QCOMPARE(object->property("caption").toInt(), int(WindowChrome::Caption));
        QCOMPARE(object->property("close").toInt(), int(WindowChrome::Close));
        QCOMPARE(object->property("mica").toInt(), int(WindowChrome::Mica));
        QCOMPARE(object->property("nativeButtons").toInt(), int(WindowChrome::NativeButtons));
    }

    void roleOfAnItemCreatesTheChrome() {
        const auto window = createCaptionWindow();
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->quickWindow(), window);
        QCOMPARE(QuickChrome::role(child("bar")), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({10, 100}), WindowChrome::Interactive);
        const auto bar = child("bar");
        QVERIFY(bar);
        QQmlProperty role(bar, u"WindowChrome.role"_s, qmlContext(bar));
        QVERIFY(role.isResettable());
        QVERIFY(role.reset());
        QCOMPARE(QuickChrome::role(bar), WindowChrome::NoRole);
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Interactive);
    }

    void itemWithoutRoleCreatesNoChrome() {
        const auto window = createWindow("Item { width: 10; height: 10 }");
        QVERIFY(window);
        QVERIFY(!QuickChrome::find(window));
    }

    void windowPropertiesForwardToTheChrome() {
        const auto window = createWindow(
            "Text { objectName: 'label'; text: WindowChrome.systemMenuEnabled ? 'on' : 'off' }",
            "WindowChrome.effect: WindowChrome.Mica; WindowChrome.systemMenuEnabled: false;");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->effect(), WindowChrome::Mica);
        QVERIFY(!chrome->isSystemMenuEnabled());
        // The label is an item of the window and reads the chrome of the window.
        QVERIFY(child("label"));
        QCOMPARE(child("label")->property("text").toString(), u"off"_s);
        chrome->resetSystemMenuEnabled();
        QCOMPARE(child("label")->property("text").toString(), u"on"_s);
    }

    void propertiesOfAnItemWithoutWindowAreKept() {
        const auto window = createWindow("");
        QVERIFY(window);
        const auto item = createObject<QQuickItem>(
            "Item { WindowChrome.borderColor: 'red'; "
            "WindowChrome.windowCornerPreference: WindowChrome.SmallRoundedCorners; "
            "property int corners: WindowChrome.windowCornerPreference; "
            "WindowChrome.nativeButtonsVisible: false }");
        QVERIFY(item);
        QVERIFY(!QuickChrome::find(window));
        item->setParentItem(window->contentItem());
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->borderColor(), QColor(Qt::red));
        QCOMPARE(chrome->windowCornerPreference(), WindowChrome::SmallRoundedCorners);
        QCOMPARE(item->property("corners").toInt(), int(WindowChrome::SmallRoundedCorners));
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        QCOMPARE(item->property("corners").toInt(), int(WindowChrome::SquareCorners));
        QVERIFY(!chrome->isNativeButtonsVisible());
        item->setParentItem(nullptr);
        QCOMPARE(item->property("corners").toInt(), int(WindowChrome::DefaultCorners));
    }

    void pendingPropertiesSurviveRebinding() {
        QQuickWindow first, second;
        auto *original = QuickChrome::of(&first);
        auto *next = QuickChrome::of(&second);
        const auto item = createObject<QQuickItem>(
            "Item { WindowChrome.enabled: false; WindowChrome.borderWidth: 9; "
            "Component.onCompleted: WindowChrome.setButtonHandler(WindowChrome.Close, function() "
            "{}) }");
        QVERIFY(item);
        connect(
            original, &WindowChrome::enabledChanged, item.get(),
            [&] { item->setParentItem(second.contentItem()); }, Qt::SingleShotConnection);
        item->setParentItem(first.contentItem());
        QCOMPARE(item->window(), &second);
        QVERIFY(!original->isEnabled());
        QVERIFY(next->isEnabled());
        QCOMPARE(original->borderWidth(), qreal(1));
        QCOMPARE(next->borderWidth(), qreal(9));
        QVERIFY(next->buttonHandler(WindowChrome::Close));
    }

    void newerWriteSupersedesPendingProperty() {
        QQuickWindow window;
        auto chrome = QuickChrome::of(&window);
        chrome->setEffect(WindowChrome::Blur);
        const auto item = createObject<QQuickItem>(
            "Item { WindowChrome.enabled: false; WindowChrome.borderWidth: 9; "
            "WindowChrome.effect: WindowChrome.Mica; "
            "property real currentWidth: WindowChrome.borderWidth; "
            "function changeSettings() { WindowChrome.borderWidth = 5; "
            "WindowChrome.effect = undefined } }");
        QVERIFY(item);
        connect(
            chrome, &WindowChrome::enabledChanged, item.get(),
            [&] { QVERIFY(QMetaObject::invokeMethod(item.get(), "changeSettings")); },
            Qt::SingleShotConnection);
        item->setParentItem(window.contentItem());
        QCOMPARE(chrome->borderWidth(), qreal(5));
        QCOMPARE(chrome->effect(), WindowChrome::NoEffect);
        item->setParentItem(nullptr);
        QCOMPARE(item->property("currentWidth").toReal(), qreal(1));
    }
    void destructionDuringHostResolution() {
        QwkTest::checkDestructionDuringCreation<QuickChrome, QQuickWindow>();
    }

    void windowPropertiesMatchTheAttachedType() {
        QwkTest::FakeBackendGuard guard;
        QQuickWindow window;
        const auto chrome = QuickChrome::of(&window);
        QVERIFY(chrome);
        const auto target =
            createObject<QQuickItem>("Item { WindowChrome.role: WindowChrome.Caption }");
        QVERIFY(target);
        QObject *attached = nullptr;
        for (auto object : target->children()) {
            if (object->inherits("QWK::QuickChromeAttached"))
                attached = object;
        }
        QVERIFY(attached);
        const auto type = attached->metaObject();
        for (int index = type->propertyOffset(); index < type->propertyCount(); ++index) {
            const auto property = type->property(index);
            QCOMPARE(property.isResettable(), property.isWritable());
        }
        const auto requested = QwkTest::chromeProperties();
        const auto &meta = WindowChrome::staticMetaObject;
        for (int index = meta.propertyOffset(); index < meta.propertyCount(); ++index) {
            const auto property = meta.property(index);
            const auto forwarded = type->property(type->indexOfProperty(property.name()));
            QVERIFY2(forwarded.isValid(), property.name());
            QCOMPARE(forwarded.metaType(), property.metaType());
            QCOMPARE(forwarded.isWritable(), property.isWritable());
            QVERIFY(forwarded.hasNotifySignal());
            if (!property.isWritable())
                continue;
            const auto value = requested.value(property.name()).changed;
            QVERIFY2(value.isValid(), property.name());
            QCOMPARE(forwarded.read(attached), property.read(chrome));
            QSignalSpy changes(attached, forwarded.notifySignal());
            QVERIFY(forwarded.write(attached, value));
            QCOMPARE(changes.size(), 1);
            QVERIFY(forwarded.reset(attached));
            QCOMPARE(forwarded.read(attached), requested.value(property.name()).initial);
            QVERIFY(forwarded.reset(attached));
            QCOMPARE(changes.size(), 2);
            QVERIFY(forwarded.write(attached, value));
            QCOMPARE(changes.size(), 3);
            QCOMPARE(forwarded.read(attached), value);
            QVERIFY(forwarded.write(attached, value));
            QCOMPARE(changes.size(), 3);
        }
        target->setParentItem(window.contentItem());
        for (int index = meta.propertyOffset(); index < meta.propertyCount(); ++index) {
            const auto property = meta.property(index);
            if (property.isWritable())
                QCOMPARE(property.read(chrome), requested.value(property.name()).changed);
            QCOMPARE(attached->property(property.name()), property.read(chrome));
        }
        // Both an explicit default value and a reset must override existing window settings.
        const auto defaults = createObject<QQuickItem>(
            "Item { WindowChrome.systemMenuEnabled: true; "
            "Component.onCompleted: WindowChrome.borderWidth = undefined }");
        QVERIFY(defaults);
        defaults->setParentItem(window.contentItem());
        QCOMPARE(chrome->borderWidth(), qreal(1));
        QVERIFY(chrome->isSystemMenuEnabled());
        for (auto it = requested.cbegin(); it != requested.cend(); ++it) {
            const auto &name = it.key();
            QCOMPARE(attached->property(name.constData()), chrome->property(name.constData()));
            const auto forwarded = type->property(type->indexOfProperty(name.constData()));
            QVERIFY(forwarded.write(attached, it->changed));
            QSignalSpy changes(attached, forwarded.notifySignal());
            QVERIFY(forwarded.reset(attached));
            QCOMPARE(chrome->property(name.constData()), it->initial);
            QCOMPARE(forwarded.read(attached), it->initial);
            QVERIFY(forwarded.reset(attached));
            QCOMPARE(changes.size(), 1);
        }
    }

    void windowChromeOfAQuickWindowIsAQuickChrome() {
        QQuickWindow window;
        QVERIFY(!WindowChrome::find(&window));
        const auto chrome = WindowChrome::of(&window);
        QVERIFY(qobject_cast<QuickChrome *>(chrome));
        QCOMPARE(QuickChrome::of(&window), chrome);
        QCOMPARE(WindowChrome::find(&window), chrome);
    }

    /**
     * @brief Checks that an attached object that exists before the window chrome forwards the
     *        properties of the window chrome that is created later.
     */
    void attachedObjectFollowsALaterChrome() {
        const auto window = createWindow(
            "Item { objectName: 'reader'; property int requested: WindowChrome.effect }");
        QVERIFY(window);
        QVERIFY(!QuickChrome::find(window));
        const auto reader = child<QObject>("reader");
        QVERIFY(reader);
        const auto chrome = QuickChrome::of(window);
        QVERIFY(chrome);
        chrome->setEffect(WindowChrome::Blur);
        QCOMPARE(reader->property("requested").toInt(), int(WindowChrome::Blur));
    }

    /**
     * @brief Checks that the attached objects report the destruction of the window chrome and
     *        register their roles with the next window chrome of the window.
     */
    void attachedObjectsFollowARecreatedChrome() {
        // Both requested effects must be supported after exposure.
        QwkTest::FakeBackendGuard guard;
        const auto resetRoot = qScopeGuard([this] { root.reset(); });
        const auto window = createWindow(
            "TitleBar { objectName: 'titleBar'; width: 300 }"
            "Item { objectName: 'reader'; property int requested: WindowChrome.effect }");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto reader = child<QObject>("reader");
        QVERIFY(reader);
        const QPointer<QuickChrome> chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        chrome->setEffect(WindowChrome::Blur);
        QCOMPARE(reader->property("requested").toInt(), int(WindowChrome::Blur));
        delete chrome.data();
        QCOMPARE(reader->property("requested").toInt(), int(WindowChrome::NoEffect));
        QVERIFY(!QuickChrome::find(window));
        const auto next = QuickChrome::of(window);
        QVERIFY(next);
        QCOMPARE(next->roleAt({150, 16}), WindowChrome::Caption);
        // The fake backend provides native buttons, which hide the QML buttons by default.
        next->setNativeButtonsVisible(false);
        const auto close = child("qwk-close-button");
        QVERIFY(close && close->isVisible());
        QTRY_COMPARE(next->roleAt(center(close)), WindowChrome::Close);
        next->setButtonHandler(WindowChrome::Close, [](auto) {});
        QSignalSpy actions(next, &WindowChrome::buttonActivated);
        clickItem(window, close);
        QCoreApplication::processEvents();
        QCOMPARE(actions.size(), 1);
        next->setEffect(WindowChrome::Mica);
        QCOMPARE(reader->property("requested").toInt(), int(WindowChrome::Mica));
    }

    /** @brief Checks that a window property written without a window notifies its readers. */
    void attachedWriteWithoutAWindowNotifies() {
        const auto item = create("Item { property real width2: WindowChrome.borderWidth;"
                                 "       function write() { WindowChrome.borderWidth = 5 } }");
        QVERIFY(item);
        QCOMPARE(item->property("width2").toReal(), 1.0);
        QVERIFY(QMetaObject::invokeMethod(item, "write"));
        QCOMPARE(item->property("width2").toReal(), 5.0);
    }

    /**
     * @brief Checks that flags which QML assigns after the window chrome is created regain the
     *        required flags: at once since Qt 6.10, which reports the change, and before the
     *        window is shown in earlier versions.
     */
    void flagsAssignedAfterTheChromeAreCompleted() {
        const auto window =
            createWindow("", "WindowChrome.enabled: true; flags: Qt.Window | Qt.WindowTitleHint;");
        QVERIFY(window);
        QVERIFY(QuickChrome::find(window));
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        QVERIFY(window->flags() & Qt::FramelessWindowHint);
#else
        QVERIFY(!(window->flags() & Qt::FramelessWindowHint));
#endif
        QVERIFY(showWindow(window));
        QVERIFY(window->flags() & Qt::FramelessWindowHint);
        QVERIFY(window->flags() & Qt::WindowTitleHint);
    }

    void buttonHandlerFromQml() {
        const auto window = createWindow(
            "TitleBar { objectName: 'titleBar'; width: 300\n"
            "    function setHandler() {\n"
            "        WindowChrome.setButtonHandler(WindowChrome.Close,\n"
            "            function(activation) { win.activations.push(activation) })\n"
            "    }\n"
            "    function resetHandler() { WindowChrome.setButtonHandler(WindowChrome.Close, null) "
            "}\n"
            "    function setInvalidHandler() { WindowChrome.setButtonHandler(WindowChrome.Close, "
            "5) }\n"
            "    WindowChrome.onButtonActivated: (role, activation) => win.signals.push(role)\n"
            "}",
            "id: win; property var activations: []; property var signals: [];");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto titleBar = child("titleBar");
        QVERIFY(titleBar);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QVERIFY(QMetaObject::invokeMethod(titleBar, "setHandler"));
        QVERIFY(chrome->buttonHandler(WindowChrome::Close));

        const auto close = child("qwk-close-button");
        QVERIFY(close);
        clickItem(window, close);
        QTRY_COMPARE(window->property("activations").toList().size(), 1);
        QCOMPARE(window->property("activations").toList().constFirst().toInt(),
                 int(WindowChrome::Click));
        QCOMPARE(window->property("signals").toList(), QVariantList{int(WindowChrome::Close)});
        QVERIFY(window->isVisible());

        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"not a function"_s));
        QVERIFY(QMetaObject::invokeMethod(titleBar, "setInvalidHandler"));
        QVERIFY(chrome->buttonHandler(WindowChrome::Close));

        QVERIFY(QMetaObject::invokeMethod(titleBar, "resetHandler"));
        QVERIFY(!chrome->buttonHandler(WindowChrome::Close));
        clickItem(window, close);
        QTRY_VERIFY(!window->isVisible());
    }

    void throwingHandlerCanReplaceItself() {
        const auto window = createWindow(
            "Item { objectName: 'source'; property int calls: 0; "
            "Component.onCompleted: WindowChrome.setButtonHandler(WindowChrome.Close, function() {"
            "++calls; WindowChrome.setButtonHandler(WindowChrome.Close, function() {"
            "++calls; WindowChrome.setButtonHandler(WindowChrome.Close, null) });"
            "throw new Error('activation failed') }) }");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        const auto item = child("source");
        QVERIFY(chrome && item && chrome->buttonHandler(WindowChrome::Close));
        QSignalSpy actions(chrome, &WindowChrome::buttonActivated);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Error: activation failed"_s));
        chrome->activateButton(WindowChrome::Close);
        QCOMPARE(item->property("calls").toInt(), 1);
        QCOMPARE(actions.size(), 1);
        chrome->activateButton(WindowChrome::Close);
        QCOMPARE(item->property("calls").toInt(), 2);
        QCOMPARE(actions.size(), 2);
        QVERIFY(!chrome->buttonHandler(WindowChrome::Close));
    }

    void handlerAfterEngineDestruction() {
        QQuickWindow window;
        const auto chrome = QuickChrome::of(&window);
        {
            QQmlEngine temporary;
            temporary.addImportPath(QString::fromUtf8(QWK_TEST_QML_IMPORT_PATH));
            const QScopedValueRollback<QQmlEngine *> restore(engine, &temporary);
            const auto item = createObject<QQuickItem>(
                "Item { Component.onCompleted: WindowChrome.setButtonHandler(WindowChrome.Close,"
                "function() { throw new Error('expired handler') }) }");
            QVERIFY(item);
            item->setParentItem(window.contentItem());
            QVERIFY(chrome->buttonHandler(WindowChrome::Close));
        }
        QVERIFY(showWindow(&window));
        QSignalSpy actions(chrome, &WindowChrome::buttonActivated);
        chrome->activateButton(WindowChrome::Close);
        QCOMPARE(actions.size(), 1);
        QVERIFY(window.isVisible());
        chrome->setButtonHandler(WindowChrome::Close, {});
        chrome->activateButton(WindowChrome::Close);
        QVERIFY(!window.isVisible());
    }

    void handlerDestruction_data() {
        QTest::addColumn<bool>("destroyWindow");
        QTest::newRow("source") << false;
        QTest::newRow("window") << true;
    }

    void handlerDestruction() {
        QFETCH(bool, destroyWindow);
        auto window = std::make_unique<QQuickWindow>();
        auto item = createObject<QQuickItem>(
            "Item { Component.onCompleted: WindowChrome.setButtonHandler(WindowChrome.Close,"
            "function() { objectName = 'activated' }) }");
        QVERIFY(item);
        item->setParentItem(window->contentItem());
        QPointer<QuickChrome> chrome = QuickChrome::find(window.get());
        QVERIFY(chrome && chrome->buttonHandler(WindowChrome::Close));
        QSignalSpy actions(chrome, &WindowChrome::buttonActivated);
        connect(item.get(), &QObject::objectNameChanged, this, [&] {
            if (destroyWindow)
                window.reset();
            else
                item.reset();
        });
        chrome->activateButton(WindowChrome::Close);
        QCOMPARE(chrome.isNull(), destroyWindow);
        QCOMPARE(bool(item), destroyWindow);
        QCOMPARE(actions.size(), destroyWindow ? 0 : 1);
    }

    void buttonHandlerOfAnItemWithoutWindowIsKept() {
        const auto window = createWindow("");
        QVERIFY(window);
        const auto item =
            createObject<QQuickItem>("Item { Component.onCompleted: WindowChrome.setButtonHandler("
                                     "WindowChrome.Minimize, function() {}) }");
        QVERIFY(item);
        QVERIFY(!QuickChrome::find(window));
        item->setParentItem(window->contentItem());
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QVERIFY(chrome->buttonHandler(WindowChrome::Minimize));
    }

private:
    Q_DISABLE_COPY_MOVE(QuickChromeTest)
};

QuickChromeTest::~QuickChromeTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QGuiApplication, QuickChromeTest>(argc, argv);
}

#include "tst_quickchrome.moc"

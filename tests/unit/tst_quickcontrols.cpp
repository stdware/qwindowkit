/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickfixture.h"

#include <QtCore/QTranslator>
#include <QtGui/QAccessible>
#include "../shared/buttonchecks.h"
#include "../shared/offscreenmain.h"

#if QT_CONFIG(translation) && QT_CONFIG(accessibility)
class ButtonTranslator final : public QTranslator {
    Q_OBJECT
public:
    ButtonTranslator() = default;
    ~ButtonTranslator() override;
    bool isEmpty() const override {
        return false;
    }
    QString translate(const char *context, const char *source, const char *, int) const override {
        return qstrcmp(context, "QWK::TitleBar") == 0 && qstrcmp(source, "Close") == 0
                   ? u"Translated close"_s
                   : QString();
    }

private:
    Q_DISABLE_COPY_MOVE(ButtonTranslator)
};

ButtonTranslator::~ButtonTranslator() = default;
#endif

class QuickControlsTest final : public QuickFixture {
    Q_OBJECT
public:
    QuickControlsTest() = default;
    ~QuickControlsTest() override;

private:
    [[nodiscard]] QQuickWindow *showTitleBar() {
        auto window = createWindow("TitleBar { width: 300 }");
        return window && showWindow(window) ? window : nullptr;
    }

private Q_SLOTS:
    void helpHintIsAnExplicitDecoration() {
        auto window = createWindow("TitleBar { width: 300 }",
                                   "flags: Qt.Window | Qt.WindowContextHelpButtonHint;");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto maximize = child("qwk-maximize-button");
        const auto help = child("qwk-help-button");
        QVERIFY(maximize && help);
        QVERIFY(help->isVisible());
        QVERIFY(!maximize->isVisible());
    }

    void maximizeAvailabilityFollowsConstraintsAndHandlers() {
        const auto window = showTitleBar();
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        const auto button = child("qwk-maximize-button");
        QVERIFY(chrome && button && button->isEnabled());
        window->setMinimumSize(window->size());
        window->setMaximumSize(window->size());
        QVERIFY(!button->isEnabled());
        chrome->setButtonHandler(WindowChrome::Maximize, [](auto) {});
        QVERIFY(button->isEnabled());
        chrome->setButtonHandler(WindowChrome::Maximize, {});
        QVERIFY(!button->isEnabled());
        window->setMinimumSize({1, 1});
        QVERIFY(button->isEnabled());
        window->setWindowState(Qt::WindowFullScreen);
        QTRY_VERIFY(!button->isEnabled());
    }

    void keyboardAndAccessibleActivation() {
        const auto window = showTitleBar();
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        const auto button = child("qwk-close-button");
        QVERIFY(chrome && button);
        chrome->setButtonHandler(WindowChrome::Close, [](auto) {});
        QSignalSpy spy(chrome, &WindowChrome::buttonActivated);
        QVERIFY(button->activeFocusOnTab());
        button->forceActiveFocus();
        QwkTest::checkButtonKeys(window, spy);
#if QT_CONFIG(accessibility)
        const auto iface = QAccessible::queryAccessibleInterface(button);
        QVERIFY(iface);
        QCOMPARE(iface->role(), QAccessible::Button);
        QCOMPARE(iface->text(QAccessible::Name), u"Close"_s);
#  if QT_CONFIG(translation)
        ButtonTranslator translator;
        QVERIFY(QCoreApplication::installTranslator(&translator));
        engine->retranslate();
        QCOMPARE(iface->text(QAccessible::Name), u"Translated close"_s);
        QVERIFY(QCoreApplication::removeTranslator(&translator));
        engine->retranslate();
        QCOMPARE(iface->text(QAccessible::Name), u"Close"_s);
#  endif
        auto actions = iface->actionInterface();
        QVERIFY(actions);
        actions->doAction(QAccessibleActionInterface::pressAction());
        QTRY_COMPARE(spy.size(), 1);
#endif
        chrome->setEnabled(false);
        QVERIFY(!button->isEnabled());
        chrome->resetEnabled();
        QVERIFY(button->isEnabled());
    }

    void focusTraversalSkipsUnavailableButtons() {
        const auto window = showTitleBar();
        QVERIFY(window);
        const auto minimize = child("qwk-minimize-button");
        const auto maximize = child("qwk-maximize-button");
        const auto close = child("qwk-close-button");
        QVERIFY(minimize && maximize && close);
        minimize->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(window->activeFocusItem(), maximize);
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(window->activeFocusItem(), close);
        maximize->setEnabled(false);
        QTest::keyClick(window, Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(window->activeFocusItem(), minimize);
        maximize->setEnabled(true);
        maximize->setVisible(false);
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(window->activeFocusItem(), close);
    }

    void accessibleMaximizeState() {
        const auto window = showTitleBar();
        QVERIFY(window);
        const auto button = child("qwk-maximize-button");
        QVERIFY(button);
        const auto check = [button](bool checked, [[maybe_unused]] const QString &name) {
            QTRY_COMPARE(button->property("checked").toBool(), checked);
#if QT_CONFIG(accessibility)
            const auto iface = QAccessible::queryAccessibleInterface(button);
            QVERIFY(iface);
            QTRY_COMPARE(iface->text(QAccessible::Name), name);
#endif
        };
        check(false, u"Maximize"_s);
        window->showMaximized();
        check(true, u"Restore"_s);
        window->showNormal();
        check(false, u"Maximize"_s);
    }

    void titleBarDeclaresItsRoles() {
        const auto window = createWindow("TitleBar { objectName: 'titleBar'; width: 300 }");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        const auto titleBar = child("titleBar");
        QVERIFY(titleBar);
        QCOMPARE(QuickChrome::role(titleBar), WindowChrome::Caption);
        const auto close = child("qwk-close-button");
        const auto minimize = child("qwk-minimize-button");
        const auto maximize = child("qwk-maximize-button");
        QVERIFY(close && minimize && maximize);
        QCOMPARE(QuickChrome::role(close), WindowChrome::Close);
        QCOMPARE(QuickChrome::role(minimize), WindowChrome::Minimize);
        QCOMPARE(QuickChrome::role(maximize), WindowChrome::Maximize);
        QCOMPARE(chrome->roleAt(center(close)), WindowChrome::Close);
        QCOMPARE(chrome->roleAt(center(maximize)), WindowChrome::Maximize);
        QCOMPARE(chrome->roleAt({150, 16}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({150, 100}), WindowChrome::Interactive);
        // The offscreen platform has no native buttons.
        QVERIFY(child("qwk-native-button-area"));
        QVERIFY(!child("qwk-native-button-area")->isVisible());
        QVERIFY(close->isVisible());
    }

    /** @brief Checks that the title bar shows markup in the window title as characters. */
    void titleBarShowsThePlainTitle() {
        const auto window = createWindow("TitleBar { width: 300 }", "title: '<b>Title</b>';");
        QVERIFY(window);
        const auto label = child("qwk-title-label");
        QVERIFY(label);
        QCOMPARE(label->property("text").toString(), u"<b>Title</b>"_s);
        QCOMPARE(label->property("textFormat").toInt(), int(Qt::PlainText));
        const qreal markupWidth = label->implicitWidth();
        window->setTitle(u"Title"_s);
        // Rich text would draw the five letters in bold, which is narrower than the markup.
        QVERIFY(markupWidth > 1.5 * label->implicitWidth());
    }

    /**
     * @brief Checks that the title bar follows the flags of its window without a binding to the
     *        flags, which have no change signal before Qt 6.10.
     */
    void titleBarFollowsTheWindowFlags() {
        QTest::failOnWarning(QRegularExpression(u"non-NOTIFYable"_s));
        const auto window =
            createWindow("TitleBar { width: 300 }",
                         "flags: Qt.Window | Qt.WindowTitleHint | Qt.WindowCloseButtonHint;");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto maximize = child("qwk-maximize-button");
        const auto close = child("qwk-close-button");
        QVERIFY(maximize);
        QVERIFY(close);
        QVERIFY(!maximize->isVisible());
        QVERIFY(close->isVisible());
        window->setFlags(window->flags() | Qt::WindowMaximizeButtonHint);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        QVERIFY(maximize->isVisible());
#else
        QVERIFY(!maximize->isVisible());
        window->hide();
        QVERIFY(showWindow(window));
        QVERIFY(maximize->isVisible());
#endif
    }

    void titleBarButtonsActOnTheWindow() {
        const auto window = showTitleBar();
        QVERIFY(window);
        const auto maximize = child("qwk-maximize-button");
        const auto chrome = QuickChrome::find(window);
        QVERIFY(maximize && chrome);
        QSignalSpy actions(chrome, &WindowChrome::buttonActivated);
        clickItem(window, maximize);
        QTRY_COMPARE(window->visibility(), QWindow::Maximized);
        QTRY_VERIFY(maximize->property("checked").toBool());
        // A second activation of the same click would restore the window.
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QCOMPARE(actions.size(), 1);
        QCOMPARE(actions.constFirst().at(0).value<WindowChrome::Role>(), WindowChrome::Maximize);
        QCOMPARE(window->visibility(), QWindow::Maximized);
        clickItem(window, maximize);
        QTRY_COMPARE(window->visibility(), QWindow::Windowed);
        QVERIFY(child("qwk-close-button"));
        clickItem(window, child("qwk-close-button"));
        QTRY_VERIFY(!window->isVisible());
    }

    void titleBarOptionalButtons() {
        const auto window =
            createWindow("TitleBar { objectName: 'titleBar'; width: 300 }",
                         "flags: Qt.Window | Qt.WindowTitleHint | Qt.WindowContextHelpButtonHint "
                         "| Qt.WindowCloseButtonHint;");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto help = child("qwk-help-button");
        const auto stayOnTop = child("qwk-stay-on-top-button");
        const auto fullScreen = child("qwk-full-screen-button");
        QVERIFY(help && stayOnTop && fullScreen);
        QCOMPARE(QuickChrome::role(help), WindowChrome::Help);
        QCOMPARE(QuickChrome::role(stayOnTop), WindowChrome::StayOnTop);
        QCOMPARE(QuickChrome::role(fullScreen), WindowChrome::FullScreen);
        QVERIFY(help->isVisible());
        QVERIFY(!stayOnTop->isVisible());
        QVERIFY(!fullScreen->isVisible());
        QVERIFY(child("qwk-minimize-button"));
        QVERIFY(!child("qwk-minimize-button")->isVisible());

        const auto titleBar = child("titleBar");
        QVERIFY(titleBar);
        titleBar->setProperty("stayOnTopButtonVisible", true);
        titleBar->setProperty("fullScreenButtonVisible", true);
        QVERIFY(stayOnTop->isVisible());
        QVERIFY(fullScreen->isVisible());
        // The row places the buttons that became visible at the next polish.
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QTRY_COMPARE(chrome->roleAt(center(stayOnTop)), WindowChrome::StayOnTop);
        QCOMPARE(chrome->roleAt(center(fullScreen)), WindowChrome::FullScreen);

        clickItem(window, stayOnTop);
        QTRY_VERIFY(window->flags() & Qt::WindowStaysOnTopHint);
        QTRY_VERIFY(stayOnTop->property("checked").toBool());
        clickItem(window, stayOnTop);
        QTRY_VERIFY(!(window->flags() & Qt::WindowStaysOnTopHint));
        QTRY_VERIFY(!stayOnTop->property("checked").toBool());

        clickItem(window, fullScreen);
        QTRY_COMPARE(window->visibility(), QWindow::FullScreen);
        QTRY_VERIFY(fullScreen->property("checked").toBool());
        clickItem(window, fullScreen);
        QTRY_COMPARE(window->visibility(), QWindow::Windowed);
    }

    void titleBarShowsNativeButtons() {
        QwkTest::FakeBackendGuard guard;
        // The window is destroyed before the guard, also after a failed check.
        const auto resetRoot = qScopeGuard([this] { root.reset(); });
        const auto window = showTitleBar();
        QVERIFY(window);
        QwkTest::checkNativeButtons(QuickChrome::find(window), child("qwk-native-button-area"),
                                    child("qwk-close-button"));
    }

    void drawnBorderItem() {
        QwkTest::FakeBackendGuard guard;
        // The window is destroyed before the guard, also after a failed check.
        const auto resetRoot = qScopeGuard([this] { root.reset(); });
        const auto window = createWindow(
            "Rectangle { anchors.fill: parent; color: 'white' }",
            "WindowChrome.borderColor: 'red'; WindowChrome.inactiveBorderColor: 'lime'; "
            "WindowChrome.borderWidth: 3;");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->inactiveBorderColor(), QColor(0, 255, 0));
        QCOMPARE(chrome->borderWidth(), 3.0);
        QVERIFY(showWindow(window));
        window->requestActivate();
        QTRY_VERIFY(window->isActive());

        const auto border = window->contentItem()->findChild<QQuickItem *>(u"qwk-drawn-border"_s);
        QVERIFY(border);
        QTRY_VERIFY(border->isVisible());
        QCOMPARE(border->size(), window->contentItem()->size());
        const auto checkRedBorder = [window] {
            QTRY_COMPARE(window->grabWindow().pixelColor(1, 1), QColor(Qt::red));
            QCOMPARE(window->grabWindow().pixelColor(150, 100), QColor(Qt::white));
        };
        checkRedBorder();

        // A geometry notification can replace the color during a border update.
        connect(
            border, &QQuickItem::widthChanged, chrome,
            [chrome] { chrome->setBorderColor(Qt::blue); }, Qt::SingleShotConnection);
        window->resize(320, 200);
        QTRY_COMPARE(chrome->borderColor(), QColor(Qt::blue));
        QTRY_COMPARE(window->grabWindow().pixelColor(1, 1), QColor(Qt::blue));
        chrome->setBorderColor(Qt::red);

        // The arc crosses the diagonal between the two straight edges.
        guard.config.drawnBorderRadius = 8;
        chrome->setWindowCornerPreference(WindowChrome::RoundedCorners);
        QTRY_COMPARE(window->grabWindow().pixelColor(1, 1), QColor(Qt::white));
        QCOMPARE(window->grabWindow().pixelColor(3, 3), QColor(Qt::red));
        guard.config.drawnBorderRadius = 0;
        chrome->setWindowCornerPreference(WindowChrome::SquareCorners);
        QTRY_COMPARE(window->grabWindow().pixelColor(1, 1), QColor(Qt::red));

        // Content that is added after the border, for example by a Loader, remains below it.
        const auto late = createObject<QQuickItem>("Rectangle { color: 'white' }");
        QVERIFY(late);
        late->setParentItem(window->contentItem());
        late->setSize(window->contentItem()->size());
        checkRedBorder();

        QWindow other;
        other.show();
        other.requestActivate();
        QTRY_VERIFY(!window->isActive());
        QTRY_COMPARE(window->grabWindow().pixelColor(1, 1), QColor(0, 255, 0));

        window->showMaximized();
        QTRY_VERIFY(!border->isVisible());
        window->showNormal();
        QTRY_VERIFY(border->isVisible());
    }

private:
    Q_DISABLE_COPY_MOVE(QuickControlsTest)
};

QuickControlsTest::~QuickControlsTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QGuiApplication, QuickControlsTest>(argc, argv);
}

#include "tst_quickcontrols.moc"

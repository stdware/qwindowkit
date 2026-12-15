/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/qt_windows.h>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>

#include <QWKCore/private/qwkwindowsmessages_p.h>
#include <QWKWidgets/widgetchrome.h>
#ifdef TEST_QUICK
#  include <QtQuick/QQuickItem>
#  include <QtQuick/QQuickWindow>
#  include <QWKQuick/quickchrome.h>
#endif

#include "../shared/childprocess.h"
#include "../shared/windowexposure.h"

using QWK::WindowChrome;

namespace {
    [[nodiscard]] LPARAM screenPosition(HWND hwnd, QPoint point) {
        POINT position = {point.x(), point.y()};
        ::ClientToScreen(hwnd, &position);
        return MAKELPARAM(position.x, position.y);
    }

    // Dispatch only the message posted for this input, then drain queued button activations.
    void dispatch(HWND hwnd, UINT input, UINT output, LPARAM position) {
        ::SendMessageW(hwnd, input, HTCLOSE, position);
        MSG posted = {};
        QVERIFY(::PeekMessageW(&posted, hwnd, output, output, PM_REMOVE));
        ::DispatchMessageW(&posted);
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QVERIFY(!::PeekMessageW(&posted, hwnd, output, output, PM_NOREMOVE));
    }

    void checkActivation(QWindow *window, WindowChrome *chrome) {
        QVERIFY(window && chrome);
        QVERIFY(QwkTest::waitForExposure(window));
        const auto hwnd = reinterpret_cast<HWND>(window->winId());
        const auto inside = screenPosition(hwnd, QPoint(60, 45) * window->devicePixelRatio());
        const auto outside = screenPosition(hwnd, QPoint(160, 120) * window->devicePixelRatio());
        QCOMPARE(::SendMessageW(hwnd, WM_NCHITTEST, 0, inside), LRESULT(HTCLOSE));
        int calls = 0;
        chrome->setButtonHandler(WindowChrome::Close, [&calls](auto) { ++calls; });
        QSignalSpy actions(chrome, &WindowChrome::buttonActivated);
        dispatch(hwnd, WM_NCLBUTTONDOWN, WM_LBUTTONDOWN, inside);
        dispatch(hwnd, WM_NCLBUTTONUP, WM_LBUTTONUP, outside);
        QCOMPARE(calls, 0);
        QVERIFY(actions.isEmpty());
        QCOMPARE(::SendMessageW(hwnd, WM_NCHITTEST, 0, inside), LRESULT(HTCLOSE));
        dispatch(hwnd, WM_NCLBUTTONDOWN, WM_LBUTTONDOWN, inside);
        dispatch(hwnd, WM_NCLBUTTONUP, WM_LBUTTONUP, inside);
        QCOMPARE(calls, 1);
        QCOMPARE(actions.size(), 1);
        QCOMPARE(actions.first().at(0).value<WindowChrome::Role>(), WindowChrome::Close);
        QCOMPARE(actions.first().at(1).value<WindowChrome::ButtonActivation>(),
                 WindowChrome::Click);
        chrome->setButtonHandler(WindowChrome::Close, {});
    }
}

class Win32InputTest final : public QObject {
    Q_OBJECT
public:
    Win32InputTest() = default;
    ~Win32InputTest() override;
private Q_SLOTS:
    void logicalButtonState() {
        // Vary each physical key independently of the current desktop input.
        for (const bool swapped : {false, true}) {
            const auto verify = [swapped](int key, WPARAM mask) {
                QCOMPARE(QWK::mouseKeyState(swapped, [key](int pressed) { return pressed == key; }),
                         mask);
            };
            verify(VK_LBUTTON, swapped ? MK_RBUTTON : MK_LBUTTON);
            verify(VK_RBUTTON, swapped ? MK_LBUTTON : MK_RBUTTON);
            verify(VK_MBUTTON, MK_MBUTTON);
            verify(VK_XBUTTON1, MK_XBUTTON1);
            verify(VK_XBUTTON2, MK_XBUTTON2);
            verify(VK_CONTROL, MK_CONTROL);
            verify(VK_SHIFT, MK_SHIFT);
            verify(VK_MENU, 0);
            QCOMPARE(QWK::mouseKeyState(swapped,
                                        [](int key) {
                                            return key == VK_CONTROL || key == VK_SHIFT ||
                                                   key == VK_MBUTTON;
                                        }),
                     WPARAM(MK_CONTROL | MK_SHIFT | MK_MBUTTON));
        }
    }

    void widgetActivation_data() {
        QTest::addColumn<bool>("replaceChrome");
        QTest::newRow("click") << false;
        QTest::newRow("replace-during-press") << true;
    }

    void widgetActivation() {
        QFETCH(bool, replaceChrome);
        QWidget window;
        window.resize(300, 200);
        QWidget close(&window);
        close.setGeometry(30, 20, 60, 50);
        QWK::WidgetChrome::setRole(&close, WindowChrome::Close);
        const auto chrome = QWK::WidgetChrome::of(&window);
        window.show();
        if (!replaceChrome) {
            checkActivation(window.windowHandle(), chrome);
            return;
        }
        QVERIFY(QwkTest::waitForExposure(window.windowHandle()));
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        const auto inside = screenPosition(hwnd, QPoint(60, 45) * window.devicePixelRatioF());
        QCOMPARE(::SendMessageW(hwnd, WM_NCHITTEST, 0, inside), LRESULT(HTCLOSE));
        dispatch(hwnd, WM_NCLBUTTONDOWN, WM_LBUTTONDOWN, inside);
        delete chrome;
        const auto replacement = QWK::WidgetChrome::of(&window);
        QVERIFY(replacement);
        replacement->setButtonHandler(WindowChrome::Close, [](auto) {});
        QSignalSpy actions(replacement, &WindowChrome::buttonActivated);
        QCOMPARE(::SendMessageW(hwnd, WM_NCHITTEST, 0, inside), LRESULT(HTCLOSE));
        dispatch(hwnd, WM_NCLBUTTONUP, WM_LBUTTONUP, inside);
        QVERIFY(actions.isEmpty());
        checkActivation(window.windowHandle(), replacement);
    }

    void conversion_data() {
        QTest::addColumn<uint>("input");
        QTest::addColumn<uint>("output");
        QTest::addColumn<int>("mask");
        QTest::addColumn<bool>("pressed");
        QTest::addColumn<int>("extra");
        const auto button = [](const char *name, uint down, uint up, uint dbl, uint clientDown,
                               uint clientUp, uint clientDbl, int mask, int extra = 0) {
            QTest::addRow("%s-down", name) << down << clientDown << mask << true << extra;
            QTest::addRow("%s-up", name) << up << clientUp << mask << false << extra;
            QTest::addRow("%s-double", name) << dbl << clientDbl << mask << true << extra;
        };
        button("left", WM_NCLBUTTONDOWN, WM_NCLBUTTONUP, WM_NCLBUTTONDBLCLK, WM_LBUTTONDOWN,
               WM_LBUTTONUP, WM_LBUTTONDBLCLK, MK_LBUTTON);
        button("right", WM_NCRBUTTONDOWN, WM_NCRBUTTONUP, WM_NCRBUTTONDBLCLK, WM_RBUTTONDOWN,
               WM_RBUTTONUP, WM_RBUTTONDBLCLK, MK_RBUTTON);
        button("middle", WM_NCMBUTTONDOWN, WM_NCMBUTTONUP, WM_NCMBUTTONDBLCLK, WM_MBUTTONDOWN,
               WM_MBUTTONUP, WM_MBUTTONDBLCLK, MK_MBUTTON);
        for (int extra : {XBUTTON1, XBUTTON2})
            button(extra == XBUTTON1 ? "x1" : "x2", WM_NCXBUTTONDOWN, WM_NCXBUTTONUP,
                   WM_NCXBUTTONDBLCLK, WM_XBUTTONDOWN, WM_XBUTTONUP, WM_XBUTTONDBLCLK,
                   extra == XBUTTON1 ? MK_XBUTTON1 : MK_XBUTTON2, extra);
        QTest::newRow("move") << uint(WM_NCMOUSEMOVE) << uint(WM_MOUSEMOVE) << 0 << false << 0;
        QTest::newRow("hover") << uint(WM_NCMOUSEHOVER) << uint(WM_MOUSEHOVER) << 0 << false << 0;
        QTest::newRow("pointer-down")
            << uint(WM_NCPOINTERDOWN) << uint(WM_LBUTTONDOWN) << MK_LBUTTON << true << 0;
        QTest::newRow("pointer-up")
            << uint(WM_NCPOINTERUP) << uint(WM_LBUTTONUP) << MK_LBUTTON << false << 0;
        QTest::newRow("pointer-update")
            << uint(WM_NCPOINTERUPDATE) << uint(WM_MOUSEMOVE) << 0 << false << 0;
    }

    void conversion() {
        QFETCH(uint, input);
        QFETCH(uint, output);
        QFETCH(int, mask);
        QFETCH(bool, pressed);
        QFETCH(int, extra);
        QWidget window;
        window.resize(300, 200);
        const auto chrome = QWK::WidgetChrome::of(&window);
        chrome->setHitTestFunction([](const QPoint &) { return WindowChrome::Close; });
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        const auto hit = screenPosition(hwnd, QPoint(90, 60) * window.devicePixelRatioF());
        QCOMPARE(::SendMessageW(hwnd, WM_NCHITTEST, 0, hit), LRESULT(HTCLOSE));
        POINT expected = {-210, -80};
        const auto position = MAKELPARAM(expected.x, expected.y);
        QVERIFY(::ScreenToClient(hwnd, &expected));
        const auto result = ::SendMessageW(hwnd, input, MAKEWPARAM(HTCLOSE, extra), position);
        if (input != WM_NCMOUSEMOVE)
            QCOMPARE(result, LRESULT(extra ? TRUE : FALSE));
        MSG posted = {};
        QVERIFY(::PeekMessageW(&posted, hwnd, output, output, PM_REMOVE));
        QCOMPARE(posted.lParam, MAKELPARAM(expected.x, expected.y));
        QCOMPARE(int(HIWORD(posted.wParam)), extra);
        QCOMPARE(bool(LOWORD(posted.wParam) & mask), pressed);
    }

#ifdef TEST_QUICK
    void quickActivation() {
        QQuickWindow window;
        window.resize(300, 200);
        QQuickItem close(window.contentItem());
        close.setPosition({30, 20});
        close.setSize({60, 50});
        QWK::QuickChrome::setRole(&close, WindowChrome::Close);
        const auto chrome = QWK::QuickChrome::of(&window);
        window.show();
        checkActivation(&window, chrome);
    }
#endif
private:
    Q_DISABLE_COPY_MOVE(Win32InputTest)
};

Win32InputTest::~Win32InputTest() = default;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    return QwkTest::runWindowTest<Win32InputTest>(app);
}

#include "tst_win32input.moc"

/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QGuiApplication>
#include <QtGui/QWindow>
#include <QtTest/QTest>

#include <QWKCore/windowchrome.h>
#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/captioninputfilter_p.h>

#include "../shared/offscreenwarnings.h"
#include "../shared/offscreenmain.h"

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using QWK::WindowChrome;

/*
 * Window that records the mouse events that reach it, which are the events that the caption
 * filter does not consume. Moves without a pressed button are not recorded, because Qt Test sends
 * one before every press.
 */
class RecordingWindow final : public QWindow {
    Q_OBJECT
public:
    RecordingWindow() = default;
    ~RecordingWindow() override;

    QList<QEvent::Type> received;

protected:
    void mousePressEvent(QMouseEvent *event) override {
        received.append(event->type());
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        received.append(event->type());
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if (event->buttons() != Qt::NoButton)
            received.append(event->type());
    }
    void mouseDoubleClickEvent(QMouseEvent *event) override {
        received.append(event->type());
    }

private:
    Q_DISABLE_COPY_MOVE(RecordingWindow)
};

RecordingWindow::~RecordingWindow() = default;

/*
 * Tests of the caption and the resize border of the Qt backend, which the offscreen platform
 * selects. The top 30 pixels of the window are the caption, and a button area at the right end
 * of the caption is interactive.
 */
class CaptionInputTest final : public QObject {
    Q_OBJECT
public:
    CaptionInputTest() = default;
    ~CaptionInputTest() override;

private:
    std::unique_ptr<RecordingWindow> window;
    WindowChrome *chrome = nullptr;

    static constexpr int kBorder = QWK::CaptionInputFilter::resizeBorderThickness;

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
    }

    void init() {
        window = std::make_unique<RecordingWindow>();
        window->resize(300, 200);
        chrome = WindowChrome::of(window.get());
        chrome->setHitTestFunction([](QPoint pos) {
            if (pos.y() >= 30)
                return WindowChrome::NoRole;
            return pos.x() >= 250 ? WindowChrome::Interactive : WindowChrome::Caption;
        });
        QVERIFY(QwkTest::showAndWait(window.get()));
        QCOMPARE(QWK::BackendRegistry::select().displayName(), u"qt"_s);
        QVERIFY(window->flags() & Qt::FramelessWindowHint);
    }

    void cleanup() {
        window.reset();
        chrome = nullptr;
    }

    void captionGestureIsConsumed() {
        const QPoint pos(100, 15);
        QTest::mousePress(window.get(), Qt::LeftButton, {}, pos);
        QTest::mouseMove(window.get(), pos + QPoint(5, 0));
        QTest::mouseRelease(window.get(), Qt::LeftButton, {}, pos + QPoint(5, 0));
        QVERIFY2(window->received.isEmpty(), "The caption gesture reached the window");
    }

    void clientReceivesTheGesture_data() {
        QTest::addColumn<QPoint>("pos");
        QTest::newRow("interactive") << QPoint(260, 15);
        QTest::newRow("content") << QPoint(100, 100);
    }

    void clientReceivesTheGesture() {
        QFETCH(QPoint, pos);
        QTest::mousePress(window.get(), Qt::LeftButton, {}, pos);
        QTest::mouseRelease(window.get(), Qt::LeftButton, {}, pos);
        QCOMPARE(window->received,
                 (QList<QEvent::Type>{QEvent::MouseButtonPress, QEvent::MouseButtonRelease}));
    }

    void rightPressWithoutSystemMenuReachesTheWindow() {
        // The Qt backend has no system menu, therefore the press is not consumed.
        QTest::mousePress(window.get(), Qt::RightButton, {}, {100, 15});
        QCOMPARE(window->received, QList<QEvent::Type>{QEvent::MouseButtonPress});
        QTest::mouseRelease(window.get(), Qt::RightButton, {}, {100, 15});
    }

    void unhandledReleasesReachTheWindow() {
        for (const auto button : {Qt::RightButton, Qt::MiddleButton}) {
            window->received.clear();
            QTest::mousePress(window.get(), button, {}, {100, 15});
            QTest::mouseMove(window.get(), {110, 15});
            QTest::mouseRelease(window.get(), button, {}, {110, 15});
            QCOMPARE(window->received,
                     (QList<QEvent::Type>{QEvent::MouseButtonPress, QEvent::MouseMove,
                                          QEvent::MouseButtonRelease}));
        }
    }

    void smallWindowUsesTheNearestEdge() {
        window->resize(10, 10);
        QTest::mouseMove(window.get(), {4, 1});
        QCOMPARE(window->cursor().shape(), Qt::SizeFDiagCursor);
        QTest::mouseMove(window.get(), {5, 1});
        QCOMPARE(window->cursor().shape(), Qt::SizeBDiagCursor);
    }

    void outsideMoveRestoresCursor() {
        QTest::mouseMove(window.get(), {1, 20});
        QCOMPARE(window->cursor().shape(), Qt::SizeHorCursor);
        const QPoint pos(-5, 20);
        QMouseEvent move(QEvent::MouseMove, pos, pos, window->mapToGlobal(pos), Qt::NoButton,
                         Qt::NoButton, {});
        QCoreApplication::sendEvent(window.get(), &move);
        QCOMPARE(window->cursor().shape(), Qt::ArrowCursor);
    }

    void doubleClickOnTheCaptionTogglesMaximization() {
        QVERIFY(!(window->windowStates() & Qt::WindowMaximized));
        QTest::mouseDClick(window.get(), Qt::LeftButton, {}, {100, 15});
        QTRY_VERIFY(window->windowStates() & Qt::WindowMaximized);
        QTest::mouseDClick(window.get(), Qt::LeftButton, {}, {100, 15});
        QTRY_VERIFY(!(window->windowStates() & Qt::WindowMaximized));
    }

    void doubleClickOfAFixedWindowIsIgnored() {
        window->setMinimumSize(window->size());
        window->setMaximumSize(window->size());
        QTest::mouseDClick(window.get(), Qt::LeftButton, {}, {100, 15});
        QTest::qWait(50);
        QVERIFY(!(window->windowStates() & Qt::WindowMaximized));
    }

    void doubleClickOnContentIsIgnored() {
        QTest::mouseDClick(window.get(), Qt::LeftButton, {}, {100, 100});
        QTest::qWait(50);
        QVERIFY(!(window->windowStates() & Qt::WindowMaximized));
        QVERIFY(window->received.contains(QEvent::MouseButtonDblClick));
    }

    void resizeBorderSetsAndRestoresTheCursor() {
        window->setCursor(Qt::IBeamCursor);
        QTest::mouseMove(window.get(), {2, 100});
        QCOMPARE(window->cursor().shape(), Qt::SizeHorCursor);
        QTest::mouseMove(window.get(), {2, 197});
        QCOMPARE(window->cursor().shape(), Qt::SizeBDiagCursor);
        QTest::mouseMove(window.get(), {150, 100});
        QCOMPARE(window->cursor().shape(), Qt::IBeamCursor);
    }

    void resizeBorderPrecedesTheCaption() {
        // The top edge lies inside the caption and still resizes.
        QTest::mouseMove(window.get(), {100, 1});
        QCOMPARE(window->cursor().shape(), Qt::SizeVerCursor);
        QTest::mousePress(window.get(), Qt::LeftButton, {}, {100, 1});
        QTest::mouseMove(window.get(), {100, 3});
        QTest::mouseRelease(window.get(), Qt::LeftButton, {}, {100, 3});
        QVERIFY(window->received.isEmpty());
    }

    void fixedDimensionsHaveNoBorder() {
        window->setMinimumWidth(window->width());
        window->setMaximumWidth(window->width());
        QTest::mouseMove(window.get(), {2, 100});
        QCOMPARE(window->cursor().shape(), Qt::ArrowCursor);
        QTest::mouseMove(window.get(), {100, 197});
        QCOMPARE(window->cursor().shape(), Qt::SizeVerCursor);
    }

    void cursorIsRestoredOnLeaveAndOnDisable() {
        window->setCursor(Qt::PointingHandCursor);
        QTest::mouseMove(window.get(), {kBorder - 1, 100});
        QCOMPARE(window->cursor().shape(), Qt::SizeHorCursor);
        QEvent leave(QEvent::Leave);
        QCoreApplication::sendEvent(window.get(), &leave);
        QCOMPARE(window->cursor().shape(), Qt::PointingHandCursor);

        // Qt drops a move to the unchanged position, therefore the position differs.
        QTest::mouseMove(window.get(), {kBorder - 2, 100});
        QCOMPARE(window->cursor().shape(), Qt::SizeHorCursor);
        chrome->setEnabled(false);
        QCOMPARE(window->cursor().shape(), Qt::PointingHandCursor);
    }

    void moveWithoutLeftButtonEndsNativeGesture() {
        QTest::mousePress(window.get(), Qt::LeftButton, {}, QPoint(100, 15));
        QTest::mouseMove(window.get(), QPoint(120, 15));
        const QPoint pos(1, 100);
        QMouseEvent move(QEvent::MouseMove, pos, pos, window->mapToGlobal(pos), Qt::NoButton,
                         Qt::NoButton, {});
        QCoreApplication::sendEvent(window.get(), &move);
        QTest::mouseRelease(window.get(), Qt::LeftButton, {}, QPoint(140, 100));
        QVERIFY(window->received.contains(QEvent::MouseButtonRelease));
    }

    void maximizedWindowHasNoBorder() {
        window->showMaximized();
        QTRY_VERIFY(window->windowStates() & Qt::WindowMaximized);
        QTest::mouseMove(window.get(), {1, 100});
        QCOMPARE(window->cursor().shape(), Qt::ArrowCursor);
    }

private:
    Q_DISABLE_COPY_MOVE(CaptionInputTest)
};

CaptionInputTest::~CaptionInputTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QGuiApplication, CaptionInputTest>(argc, argv);
}

#include "tst_captioninput.moc"

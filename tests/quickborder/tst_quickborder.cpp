/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/QThread>
#include <QtCore/qt_windows.h>
#include <QtGui/QGuiApplication>
#include <QtQuick/QQuickPaintedItem>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGRendererInterface>
#include <QtTest/QTest>

#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/windows10border_p.h>
#include <QWKQuick/quickchrome.h>

#include <atomic>
#include <cmath>
#include <memory>

#include "../shared/borderbackend.h"
#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

using namespace QWK;

namespace {
    /** @brief Border item that the test observes for the destruction order. */
    QPointer<QQuickItem> observedBorder;

    /** @brief Whether the observed border item still existed when the backend was destroyed. */
    bool backendDestroyedWithBorder = false;

    /** @brief Whether the render thread queried the border color. */
    std::atomic_bool queriedOffGuiThread = {false};

    /** @brief Border color that the test backend reports. */
    QColor testColor(Qt::red);

    /**
     * @brief Backend that requires the painted border on every Windows version. The test does not
     *        reproduce DWM.
     */
    class BorderTestBackend final : public QwkTest::BorderBackend {
        Q_OBJECT
    public:
        explicit BorderTestBackend(QWK::BackendContext context) : BorderBackend(context) {
        }
        ~BorderTestBackend() override;
        [[nodiscard]] bool hasSystemBorder() const override {
            return true;
        }
        [[nodiscard]] QColor windows10BorderColor() const override {
            if (QThread::currentThread() != qGuiApp->thread())
                queriedOffGuiThread = true;
            return testColor;
        }

    private:
        Q_DISABLE_COPY_MOVE(BorderTestBackend)
    };

    BorderTestBackend::~BorderTestBackend() {
        detach();
        backendDestroyedWithBorder = !observedBorder.isNull();
    }

    auto &testBackend = QwkTest::borderInstance<BorderTestBackend>;

    /** @brief Owner of the window chrome of a window, which deletes the chrome with the owner. */
    class ChromeOwner final {
    public:
        explicit ChromeOwner(QQuickWindow *window) : chrome(QuickChrome::of(window)) {
            const auto children = window->contentItem()->childItems();
            observedBorder = children.size() == 1 ? children.constFirst() : nullptr;
        }

        ~ChromeOwner();

    private:
        QPointer<QuickChrome> chrome;

        Q_DISABLE_COPY_MOVE(ChromeOwner)
    };

    ChromeOwner::~ChromeOwner() {
        delete chrome.data();
    }

    void createExposedWindow(std::unique_ptr<QQuickWindow> &window,
                             std::unique_ptr<ChromeOwner> &owner) {
        window = std::make_unique<QQuickWindow>();
        window->resize(240, 120);
        owner = std::make_unique<ChromeOwner>(window.get());
        QVERIFY(observedBorder);
        window->show();
        QVERIFY(QwkTest::waitForExposure(window.get()));
    }

    bool hasTopLine(QQuickWindow &window, const QColor &color) {
        const QImage image = window.grabWindow();
        if (image.isNull() || image.height() < 3 || image.width() < 10)
            return false;
        /*
         * The whole interior span is checked for exactly one physical row, without a tolerance that
         * could conceal a missing line or an extra row. The native side edges are excluded.
         */
        for (int x = 3; x < image.width() - 3; ++x) {
            if (image.pixelColor(x, 0) != color || image.pixelColor(x, 1) != QColor(Qt::white) ||
                image.pixelColor(x, 2) != QColor(Qt::white))
                return false;
        }
        return true;
    }
}

class QuickBorderTest final : public QObject {
    Q_OBJECT
public:
    QuickBorderTest() = default;
    ~QuickBorderTest() override;

private:
    const BackendOverride selection{QwkTest::borderDescriptor<BorderTestBackend>};

private Q_SLOTS:
    void init() {
        backendDestroyedWithBorder = false;
        queriedOffGuiThread = false;
        observedBorder.clear();
        testColor = Qt::red;
    }

    void cleanup() {
        QVERIFY(!backendDestroyedWithBorder);
        QVERIFY(!queriedOffGuiThread.load());
    }

    void chromeBeforeWindow() {
        QQuickWindow window;
        window.resize(240, 120);
        window.setColor(Qt::white);
        auto owner = std::make_unique<ChromeOwner>(&window);
        QVERIFY(observedBorder);
        window.show();
        QVERIFY(QwkTest::waitForExposure(&window));
        QTRY_VERIFY(hasTopLine(window, Qt::red));

        owner.reset();
        QVERIFY(observedBorder.isNull());
        QVERIFY(window.contentItem()->childItems().isEmpty());
        window.resize(260, 140);
        window.requestActivate();
        window.update();
        QTRY_VERIFY(hasTopLine(window, Qt::white));
    }

    void windowBeforeChrome() {
        std::unique_ptr<QQuickWindow> window;
        std::unique_ptr<ChromeOwner> owner;
        createExposedWindow(window, owner);
        if (QTest::currentTestFailed())
            return;
        QVERIFY(!window->grabWindow().isNull());
        window.reset();
        QVERIFY(observedBorder.isNull());
        owner.reset(); // The decoration that is already destroyed must not be deleted again.
    }

    void geometryColorAndSceneAttachment() {
        QQuickWindow window;
        window.resize(240, 120);
        window.setColor(Qt::white);
        ChromeOwner owner(&window);
        QVERIFY(observedBorder);
        auto border = observedBorder.data();
        QVERIFY(!qobject_cast<QQuickPaintedItem *>(border));
        QVERIFY(border->childItems().isEmpty());
        QCOMPARE(border->acceptedMouseButtons(), Qt::NoButton);
        QVERIFY(!border->acceptTouchEvents());
        QVERIFY(!border->acceptHoverEvents());
        QVERIFY(!border->activeFocusOnTab());
        QVERIFY(!border->isEnabled());

        window.show();
        QVERIFY(QwkTest::waitForExposure(&window));
        QCOMPARE(border->y(), qreal(0));
        QVERIFY(std::abs(border->height() * window.effectiveDevicePixelRatio() - 1) < 0.000001);
        qInfo() << "Actual DPR:" << window.effectiveDevicePixelRatio();
        const qreal requestedScale = qEnvironmentVariable("QT_SCALE_FACTOR").toDouble();
        if (requestedScale > 0)
            QCOMPARE(window.effectiveDevicePixelRatio(), requestedScale);
        QTRY_VERIFY(hasTopLine(window, Qt::red));
        window.resize(320, 160);
        QTRY_COMPARE(border->width(), window.contentItem()->width());
        QTRY_VERIFY(hasTopLine(window, Qt::red));

        testColor = Qt::blue;
        MSG message = {};
        message.message = WM_SYSCOLORCHANGE;
        qintptr result = 0;
        QVERIFY(testBackend);
        testBackend->nativeDispatch({}, &message, &result);
        QTRY_VERIFY(hasTopLine(window, Qt::blue));

        window.setWindowStates(Qt::WindowMaximized);
        QTRY_VERIFY(!border->isVisible());
        window.setWindowStates(Qt::WindowNoState);
        QTRY_VERIFY(border->isVisible());
        QTRY_VERIFY(hasTopLine(window, Qt::blue));

        /*
         * Detachment releases the item's node even on backends that retain their entire
         * scene graph when a window is merely hidden or releaseResources() is requested.
         */
        border->setParentItem(nullptr);
        QTRY_VERIFY(hasTopLine(window, Qt::white));
        border->setParentItem(window.contentItem());
        QTRY_VERIFY(hasTopLine(window, Qt::blue));
    }

    void nativeSurfaceLifecycle() {
        std::unique_ptr<QQuickWindow> window;
        std::unique_ptr<ChromeOwner> owner;
        createExposedWindow(window, owner);
        if (QTest::currentTestFailed())
            return;
        QCOMPARE(window->rendererInterface()->graphicsApi(), QSGRendererInterface::Direct3D11);
        QTRY_COMPARE(observedBorder->childItems().size(), 1);
        QVERIFY(qobject_cast<QQuickPaintedItem *>(observedBorder->childItems().constFirst()));
        QCOMPARE(observedBorder->height(), qreal(0.5));
        QCOMPARE(observedBorder->y(), qreal(-0.49));

        // The threaded render loop emits afterSynchronizing from the render thread.
        const auto frames = std::make_shared<std::atomic_uint>(0);
        connect(
            window.get(), &QQuickWindow::afterSynchronizing, window.get(), [frames] { ++*frames; },
            Qt::DirectConnection);
        const auto beforeResize = frames->load();
        window->resize(260, 140);
        QTRY_VERIFY(frames->load() > beforeResize);
        owner.reset();
        QVERIFY(observedBorder.isNull());
        const auto beforeUpdate = frames->load();
        window->update();
        QTRY_VERIFY(frames->load() > beforeUpdate);

        owner = std::make_unique<ChromeOwner>(window.get());
        QVERIFY(observedBorder);
        window->update();
        QTRY_COMPARE(observedBorder->childItems().size(), 1);
        window.reset();
        QVERIFY(observedBorder.isNull());
        owner.reset();
    }

private:
    Q_DISABLE_COPY_MOVE(QuickBorderTest)
};

QuickBorderTest::~QuickBorderTest() = default;

int main(int argc, char **argv) {
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QGuiApplication application(argc, argv);
    QuickBorderTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_quickborder.moc"

/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtGui/QBitmap>
#include <QtGui/QMouseEvent>
#include <QtTest/QTest>
#include <QWKCore/private/backendregistry_p.h>

#include "../shared/offscreenwarnings.h"
#ifdef TEST_WIDGETS
#  include <QtWidgets/QApplication>
#  include <QWKWidgets/widgetchrome.h>
#endif
#ifdef TEST_QUICK
#  include <QtGui/QGuiApplication>
#  include <QWKQuick/quickchrome.h>
#endif

#include <memory>
#include <functional>
#include <type_traits>
#include <utility>

namespace {
#ifdef TEST_WIDGETS
    /**
     * @brief Event filter that runs a callback once at the next cursor change of the watched
     *        object, which lets a test act while the backend changes the cursor.
     */
    class CursorCallback final : public QObject {
        Q_OBJECT
    public:
        CursorCallback() = default;
        ~CursorCallback() override;

        std::function<void()> callback;
        bool eventFilter(QObject *, QEvent *event) override {
            if (event->type() == QEvent::CursorChange && callback) {
                /*
                 * The callback is emptied explicitly, because libc++ leaves a moved-from
                 * std::function that stores a small functor in place intact.
                 */
                auto once = std::exchange(callback, nullptr);
                once();
            }
            return false;
        }

    private:
        Q_DISABLE_COPY_MOVE(CursorCallback)
    };

    CursorCallback::~CursorCallback() = default;

    /** @brief Widget whose protected destroy() a test calls to destroy the native window. */
    class Widget final : public QWidget {
        Q_OBJECT
    public:
        ~Widget() override;

        using QWidget::destroy;
        using QWidget::QWidget;

    private:
        Q_DISABLE_COPY_MOVE(Widget)
    };

    Widget::~Widget() = default;

    QWindow *handle(Widget &w) {
        return w.windowHandle();
    }
#endif
#ifdef TEST_QUICK
    QWindow *handle(QQuickWindow &w) {
        return &w;
    }
#endif

    /**
     * @brief Sends a mouse event to a window, without a button for a move and with the left
     *        button otherwise.
     */
    void mouse(QWindow *window, QPoint point, QEvent::Type type = QEvent::MouseMove) {
        QMouseEvent event(type, QPointF(point), QPointF(point), QPointF(window->mapToGlobal(point)),
                          type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, Qt::NoButton,
                          Qt::NoModifier);
        QCoreApplication::sendEvent(window, &event);
    }

    QCursor customCursor(int kind) {
        if (kind == 0)
            return QCursor(Qt::CrossCursor);
        if (kind == 1) {
            QPixmap pixmap(19, 23);
            pixmap.fill(Qt::transparent);
            QImage image = pixmap.toImage();
            for (int x = 2; x < 16; ++x)
                for (int y = 3; y < 18; ++y)
                    image.setPixelColor(x, y, QColor(20 + x * 10, 20 + y * 10, 80));
            return QCursor(QPixmap::fromImage(image), 3, 7);
        }
        QBitmap bits(16, 16), mask(16, 16);
        bits.fill(Qt::color0);
        mask.fill(Qt::color1);
        return QCursor(bits, mask, 5, 9);
    }

    /*
     * Compares two cursors. A failed comparison returns from this function only, therefore every
     * caller checks QTest::currentTestFailed() afterwards.
     */
    void compareCursor(const QCursor &actual, const QCursor &expected) {
        QCOMPARE(actual.shape(), expected.shape());
        QCOMPARE(actual.hotSpot(), expected.hotSpot());
        if (expected.shape() == Qt::BitmapCursor) {
            QCOMPARE(actual.pixmap().toImage(), expected.pixmap().toImage());
            QCOMPARE(actual.bitmap().toImage(), expected.bitmap().toImage());
            QCOMPARE(actual.mask().toImage(), expected.mask().toImage());
        }
    }

    /** @brief Owner of the window chrome, which a test deletes explicitly or with its window. */
    struct ChromeHandle final {
        QPointer<QWK::WindowChrome> object;
        void reset() {
            delete object.data();
        }
        explicit operator bool() const {
            return object;
        }
    };

#ifdef TEST_WIDGETS
    QWK::WindowChrome *createChrome(Widget *window) {
        return QWK::WidgetChrome::of(window);
    }
#endif
#ifdef TEST_QUICK
    QWK::WindowChrome *createChrome(QQuickWindow *window) {
        return QWK::QuickChrome::of(window);
    }
#endif

    template <typename Window>
    struct Fixture final {
        // Select the Qt resize border even on a native Windows desktop.
        const QWK::BackendOverride backend{QWK::qtBackendDescriptor};
        std::unique_ptr<Window> window = std::make_unique<Window>();
        ChromeHandle chrome;
        Fixture() {
            window->resize(320, 240);
            chrome.object = createChrome(window.get());
            window->show();
            QCoreApplication::processEvents();
        }
        void edge() {
            mouse(handle(*window), {1, 100});
            QCOMPARE(window->cursor().shape(), Qt::SizeHorCursor);
            mouse(handle(*window), {100, 1});
            QCOMPARE(window->cursor().shape(), Qt::SizeVerCursor);
        }
    };

    template <typename Callback>
    void withFixture([[maybe_unused]] bool quick, Callback callback) {
#ifdef TEST_WIDGETS
        if (!quick) {
            Fixture<Widget> f;
            callback(f);
        }
#endif
#ifdef TEST_QUICK
        if (quick) {
            Fixture<QQuickWindow> f;
            callback(f);
        }
#endif
    }

    void backendRows() {
        QTest::addColumn<bool>("quick");
#ifdef TEST_WIDGETS
        QTest::newRow("widgets") << false;
#endif
#ifdef TEST_QUICK
        QTest::newRow("quick") << true;
#endif
    }
}

class FallbackCursorTest final : public QObject {
    Q_OBJECT
public:
    FallbackCursorTest() = default;
    ~FallbackCursorTest() override;

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
    }

    void restore_data() {
        QTest::addColumn<bool>("quick");
        QTest::addColumn<int>("kind");
        QTest::addColumn<QString>("boundary");
        QList<bool> backends;
#ifdef TEST_WIDGETS
        backends << false;
#endif
#ifdef TEST_QUICK
        backends << true;
#endif
        for (bool quick : std::as_const(backends))
            for (int kind = 0; kind < 3; ++kind)
                for (const auto boundary : {"client", "release", "leave", "hide", "state",
                                            "constraints", "recreate", "chrome", "app-write"}) {
                    const auto name = QByteArray(quick ? "quick-" : "widgets-") +
                                      QByteArray::number(kind) + "-" + boundary;
                    QTest::newRow(name.constData()) << quick << kind << QString::fromUtf8(boundary);
                }
    }

    void restore() {
        QFETCH(bool, quick);
        QFETCH(int, kind);
        QFETCH(QString, boundary);
        withFixture(quick, [&](auto &f) {
            auto &w = *f.window;
            const auto original = customCursor(kind);
            w.setCursor(original);
            f.edge();
            if (QTest::currentTestFailed())
                return;
            if (boundary == u"client")
                mouse(handle(w), {100, 100});
            else if (boundary == u"release")
                mouse(handle(w), {100, 100}, QEvent::MouseButtonRelease);
            else if (boundary == u"leave") {
                QEvent leave(QEvent::Leave);
                QCoreApplication::sendEvent(handle(w), &leave);
            } else if (boundary == u"hide")
                w.hide();
            else if (boundary == u"state")
                w.showMaximized();
            else if (boundary == u"constraints") {
                w.setMinimumSize(w.size());
                w.setMaximumSize(w.size());
#ifdef TEST_WIDGETS
                // QWidget writes QWindow's constraints without emitting its signals.
                if constexpr (std::is_base_of_v<QWidget, std::decay_t<decltype(w)>>)
                    mouse(handle(w), {100, 1});
#endif
            } else if (boundary == u"recreate") {
                w.destroy();
                compareCursor(w.cursor(), original);
                if (QTest::currentTestFailed())
                    return;
                w.show();
            } else if (boundary == u"chrome")
                f.chrome.reset();
            else if (boundary == u"app-write") {
                w.setCursor(Qt::WaitCursor);
                f.edge();
                if (QTest::currentTestFailed())
                    return;
                mouse(handle(w), {100, 100});
            }
            compareCursor(w.cursor(), original);
            if (QTest::currentTestFailed())
                return;
#ifdef TEST_WIDGETS
            if constexpr (std::is_base_of_v<QWidget, std::decay_t<decltype(w)>>)
                QVERIFY(w.testAttribute(Qt::WA_SetCursor));
#endif
        });
    }

    void repeatedOwnership_data() {
        backendRows();
    }
    void repeatedOwnership() {
        QFETCH(bool, quick);
        withFixture(quick, [](auto &f) {
            for (int i = 0; i < 4; ++i) {
                const auto cursor = customCursor(i % 3);
                f.window->setCursor(cursor);
                f.edge();
                if (QTest::currentTestFailed())
                    return;
                mouse(handle(*f.window), {100, 100});
                compareCursor(f.window->cursor(), cursor);
                if (QTest::currentTestFailed())
                    return;
                f.edge();
                if (QTest::currentTestFailed())
                    return;
                f.window->destroy();
                compareCursor(f.window->cursor(), cursor);
                if (QTest::currentTestFailed())
                    return;
                f.window->show();
                QCoreApplication::processEvents();
            }
        });
    }

    void hostDestroyedFirst_data() {
        backendRows();
    }
    void hostDestroyedFirst() {
        QFETCH(bool, quick);
        withFixture(quick, [](auto &f) {
            f.window->setCursor(customCursor(1));
            f.edge();
            if (QTest::currentTestFailed())
                return;
            f.window.reset();
            f.chrome.reset();
        });
    }

    void hostOwnsChrome_data() {
        backendRows();
    }
    void hostOwnsChrome() {
        QFETCH(bool, quick);
        withFixture(quick, [](auto &f) {
            QCOMPARE(f.chrome.object->parent(), f.window.get());
            f.edge();
            if (QTest::currentTestFailed())
                return;
            f.window.reset();
            QVERIFY(!f.chrome);
        });
    }

    void flagsChange_data() {
        backendRows();
    }
    void flagsChange() {
        QFETCH(bool, quick);
        withFixture(quick, [](auto &f) {
            f.window->setCursor(Qt::CrossCursor);
            f.edge();
            if (QTest::currentTestFailed())
                return;
            auto native = handle(*f.window);
            native->setFlags(native->flags() | Qt::MSWindowsFixedSizeDialogHint);
            mouse(native, {1, 100});
            QCOMPARE(f.window->cursor().shape(), Qt::CrossCursor);
        });
    }

    void defaultCursor_data() {
        backendRows();
    }
    void defaultCursor() {
        QFETCH(bool, quick);
        withFixture(quick, [](auto &f) {
            f.window->unsetCursor();
            const auto original = f.window->cursor();
            f.edge();
            if (QTest::currentTestFailed())
                return;
            f.chrome.reset();
            compareCursor(f.window->cursor(), original);
            if (QTest::currentTestFailed())
                return;
#ifdef TEST_WIDGETS
            if constexpr (std::is_base_of_v<QWidget, std::decay_t<decltype(*f.window)>>)
                QVERIFY(!f.window->testAttribute(Qt::WA_SetCursor));
#endif
        });
    }

#ifdef TEST_WIDGETS
    void deleteChromeInCursorNotification_data() {
        QTest::addColumn<bool>("restoring");
        QTest::newRow("takeover") << false;
        QTest::newRow("restore") << true;
    }
    void deleteChromeInCursorNotification() {
        QFETCH(bool, restoring);
        Fixture<Widget> f;
        const auto original = customCursor(1);
        f.window->setCursor(original);
        if (restoring)
            f.edge();
        if (QTest::currentTestFailed())
            return;
        CursorCallback filter;
        filter.callback = [&] { f.chrome.reset(); };
        f.window->installEventFilter(&filter);
        mouse(handle(*f.window), restoring ? QPoint(100, 100) : QPoint(1, 100));
        QVERIFY(!f.chrome);
        compareCursor(f.window->cursor(), original);
        if (QTest::currentTestFailed())
            return;
    }

#endif

private:
    Q_DISABLE_COPY_MOVE(FallbackCursorTest)
};

FallbackCursorTest::~FallbackCursorTest() = default;

QTEST_MAIN(FallbackCursorTest)

#include "tst_fallbackcursor.moc"

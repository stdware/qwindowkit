/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>

#include <QWKWidgets/widgetchrome.h>
#ifdef TEST_QUICK
#  include <QtQuick/QQuickItem>
#  include <QtQuick/QQuickWindow>
#  include <QWKQuick/quickchrome.h>
#endif

#include <memory>

#include "../shared/windowexposure.h"

using namespace Qt::StringLiterals;

/*
 * The double-click policy of the custom title bar on the Cocoa platform, as specified in
 * tests/manual/cocoa-doubleclick.md. Qt mouse events reach the caption filter of the Cocoa backend
 * as the events of a real double-click do. The rows of the full screen state and of the native
 * double-click preferences remain manual.
 */
namespace {

    /**
     * @brief Window of one module with a caption of 32 pixels and an interactive child of 40
     *        pixels at the left edge of the caption.
     */
    class Host {
    public:
        Host() = default;
        virtual ~Host();

        [[nodiscard]] virtual QWindow *window() const = 0;
        /**
         * @brief Sets explicit decoration hints, which include the maximize button if @a maximize
         *        is @c true, and shows the window again.
         */
        virtual void setExplicitHints(bool maximize) = 0;
        virtual void setFixedSize() = 0;
        virtual void setTitleBarVisible(bool visible) = 0;
        [[nodiscard]] virtual bool isMaximized() const = 0;
        virtual void showMaximized() = 0;

        /** @brief Returns a point of the caption outside the interactive child. */
        static QPoint titleBarPoint() {
            return {200, 16};
        }
        /** @brief Returns a point below the caption. */
        static QPoint clientPoint() {
            return {200, 120};
        }
        /** @brief Returns a point of the interactive child. */
        static QPoint childPoint() {
            return {20, 16};
        }

    private:
        Q_DISABLE_COPY_MOVE(Host)
    };

    Host::~Host() = default;

    template <class Window, class Area>
    class CaptionHost : public Host {
    public:
        void setTitleBarVisible(bool visible) override {
            titleBar->setVisible(visible);
        }
        void showMaximized() override {
            host->showMaximized();
        }

    protected:
        std::unique_ptr<Window> host = std::make_unique<Window>();
        Area *titleBar = nullptr;
    };

    /** @brief Host of a top-level QWidget with role widgets. */
    class WidgetHost final : public CaptionHost<QWidget, QWidget> {
    public:
        WidgetHost() {
            host->resize(400, 240);
            titleBar = new QWidget(host.get());
            titleBar->setGeometry(0, 0, 400, 32);
            auto child = new QWidget(titleBar);
            child->setGeometry(0, 0, 40, 32);
            QWK::WidgetChrome::of(host.get());
            QWK::WidgetChrome::setRole(titleBar, QWK::WindowChrome::Caption);
            QWK::WidgetChrome::setRole(child, QWK::WindowChrome::Interactive);
            host->show();
        }

        ~WidgetHost() override;

        [[nodiscard]] QWindow *window() const override {
            return host->windowHandle();
        }
        void setExplicitHints(bool maximize) override {
            // QWidget has explicit hints already, which include the maximize button.
            host->setWindowFlag(Qt::WindowMaximizeButtonHint, maximize);
            host->show();
        }
        void setFixedSize() override {
            host->setFixedSize(host->size());
        }
        [[nodiscard]] bool isMaximized() const override {
            return host->isMaximized();
        }

    private:
        Q_DISABLE_COPY_MOVE(WidgetHost)
    };

    WidgetHost::~WidgetHost() = default;

#ifdef TEST_QUICK
    /**
     * @brief Host of a QQuickWindow with role items. The roles create the window chrome when the
     *        items enter the window.
     */
    class QuickHost final : public CaptionHost<QQuickWindow, QQuickItem> {
    public:
        QuickHost() {
            host->resize(400, 240);
            titleBar = new QQuickItem(host->contentItem());
            titleBar->setSize(QSizeF(400, 32));
            auto child = new QQuickItem(titleBar);
            child->setSize(QSizeF(40, 32));
            QWK::QuickChrome::setRole(titleBar, QWK::WindowChrome::Caption);
            QWK::QuickChrome::setRole(child, QWK::WindowChrome::Interactive);
            host->show();
        }

        ~QuickHost() override;

        [[nodiscard]] QWindow *window() const override {
            return host.get();
        }
        void setExplicitHints(bool maximize) override {
            Qt::WindowFlags flags = Qt::Window | Qt::WindowTitleHint |
                                    Qt::WindowMinimizeButtonHint | Qt::WindowCloseButtonHint;
            flags.setFlag(Qt::WindowMaximizeButtonHint, maximize);
            host->setFlags(flags);
            host->show();
        }
        void setFixedSize() override {
            host->setMinimumSize(host->size());
            host->setMaximumSize(host->size());
        }
        [[nodiscard]] bool isMaximized() const override {
            return host->windowStates() & Qt::WindowMaximized;
        }

    private:
        Q_DISABLE_COPY_MOVE(QuickHost)
    };

    QuickHost::~QuickHost() = default;

#endif

}

class tst_CocoaDoubleClick final : public QObject {
    Q_OBJECT
public:
    tst_CocoaDoubleClick() = default;
    ~tst_CocoaDoubleClick() override;

private Q_SLOTS:
    void cleanup();

    void togglesTheMaximizedState_data();
    void togglesTheMaximizedState();
    void keepsTheStateWithoutTheHint_data();
    void keepsTheStateWithoutTheHint();
    void ignoresIneligibleDoubleClicks_data();
    void ignoresIneligibleDoubleClicks();
    void keepsTheConstraintsOfAnEarlierFixedSize();

private:
    void addModules();
    bool createHost();
    void doubleClick(QPoint pos, Qt::MouseButton button = Qt::LeftButton);
    /**
     * @brief Returns whether the maximized state equals @a maximized after the native transition
     *        settles.
     */
    bool settlesAt(bool maximized);

    std::unique_ptr<Host> host;

    Q_DISABLE_COPY_MOVE(tst_CocoaDoubleClick)
};

tst_CocoaDoubleClick::~tst_CocoaDoubleClick() = default;

void tst_CocoaDoubleClick::addModules() {
    QTest::addColumn<QString>("module");
}

bool tst_CocoaDoubleClick::createHost() {
    QFETCH(QString, module);
#ifdef TEST_QUICK
    if (module == u"quick"_s)
        host = std::make_unique<QuickHost>();
    else
#endif
        host = std::make_unique<WidgetHost>();
    return QTest::qWaitForWindowExposed(host->window());
}

void tst_CocoaDoubleClick::cleanup() {
    host.reset();
}

void tst_CocoaDoubleClick::doubleClick(QPoint pos, Qt::MouseButton button) {
    QTest::mouseDClick(host->window(), button, Qt::NoModifier, pos);
}

bool tst_CocoaDoubleClick::settlesAt(bool maximized) {
    if (!QTest::qWaitFor([&] { return host->isMaximized() == maximized; }, 5000))
        return false;
    // The native transition can still change the state after the first matching value.
    QTest::qWait(300);
    return host->isMaximized() == maximized;
}

void tst_CocoaDoubleClick::togglesTheMaximizedState_data() {
    addModules();
    QTest::newRow("widgets") << u"widgets"_s;
#ifdef TEST_QUICK
    QTest::newRow("quick") << u"quick"_s;
#endif
}

/**
 * @brief Checks the toggle with the default flags of both modules, which QQuickWindow reports as
 *        Qt::Window alone.
 */
void tst_CocoaDoubleClick::togglesTheMaximizedState() {
    QVERIFY(createHost());
    doubleClick(Host::titleBarPoint());
    QVERIFY(settlesAt(true));
    doubleClick(Host::titleBarPoint());
    QVERIFY(settlesAt(false));
}

void tst_CocoaDoubleClick::keepsTheStateWithoutTheHint_data() {
    addModules();
    QTest::addColumn<bool>("maximized");
    QTest::newRow("widgets, normal") << u"widgets"_s << false;
    QTest::newRow("widgets, maximized") << u"widgets"_s << true;
#ifdef TEST_QUICK
    QTest::newRow("quick, normal") << u"quick"_s << false;
    QTest::newRow("quick, maximized") << u"quick"_s << true;
#endif
}

void tst_CocoaDoubleClick::keepsTheStateWithoutTheHint() {
    QFETCH(bool, maximized);
    QVERIFY(createHost());
    host->setExplicitHints(false);
    QVERIFY(QTest::qWaitForWindowExposed(host->window()));
    QVERIFY(!(host->window()->flags() & Qt::WindowMaximizeButtonHint));
    if (maximized) {
        host->showMaximized();
        QVERIFY(settlesAt(true));
    }
    doubleClick(Host::titleBarPoint());
    QVERIFY(settlesAt(maximized));

    // Setting the hint again enables the toggle on the same window.
    host->setExplicitHints(true);
    QVERIFY(QTest::qWaitForWindowExposed(host->window()));
    const bool before = host->isMaximized();
    doubleClick(Host::titleBarPoint());
    QVERIFY(settlesAt(!before));
}

void tst_CocoaDoubleClick::ignoresIneligibleDoubleClicks_data() {
    addModules();
    QTest::addColumn<QString>("kind");
    const QStringList modules = {
        u"widgets"_s,
#ifdef TEST_QUICK
        u"quick"_s,
#endif
    };
    for (const auto &module : modules) {
        for (const char *kind : {"fixed size", "right button", "middle button", "client area",
                                 "interactive child", "hidden caption"}) {
            QTest::addRow("%s, %s", qUtf8Printable(module), kind)
                << module << QString::fromUtf8(kind);
        }
    }
}

void tst_CocoaDoubleClick::ignoresIneligibleDoubleClicks() {
    QFETCH(QString, kind);
    QVERIFY(createHost());
    QPoint pos = Host::titleBarPoint();
    Qt::MouseButton button = Qt::LeftButton;
    if (kind == u"fixed size"_s) {
        host->setFixedSize();
    } else if (kind == u"right button"_s) {
        button = Qt::RightButton;
    } else if (kind == u"middle button"_s) {
        button = Qt::MiddleButton;
    } else if (kind == u"client area"_s) {
        pos = Host::clientPoint();
    } else if (kind == u"interactive child"_s) {
        pos = Host::childPoint();
    } else if (kind == u"hidden caption"_s) {
        host->setTitleBarVisible(false);
    }
    /*
     * AppKit reports a window whose size equals its maximum size as zoomed, which Qt reports as
     * maximized, therefore the state is compared with the state before the double-click.
     */
    QTest::qWait(300);
    const bool before = host->isMaximized();
    doubleClick(pos, button);
    QTest::qWait(500);
    QCOMPARE(host->isMaximized(), before);
}

/**
 * @brief Checks that a window chrome created after the size constraints keeps them, and that a
 *        double click does not change the state.
 */
void tst_CocoaDoubleClick::keepsTheConstraintsOfAnEarlierFixedSize() {
    QWidget window;
    window.setFixedSize(300, 200);
    auto title = new QWidget(&window);
    title->setGeometry(0, 0, 300, 30);
    QWK::WidgetChrome::of(&window);
    QWK::WidgetChrome::setRole(title, QWK::WindowChrome::Caption);
    QVERIFY(QwkTest::showAndWait(&window));
    QTest::qWait(300);
    QCOMPARE(window.size(), QSize(300, 200));
    QCOMPARE(window.windowHandle()->minimumSize(), QSize(300, 200));
    QCOMPARE(window.windowHandle()->maximumSize(), QSize(300, 200));
    const Qt::WindowStates before = window.windowState();
    QTest::mouseDClick(window.windowHandle(), Qt::LeftButton, {}, QPoint(150, 15));
    QTest::qWait(500);
    QCOMPARE(window.windowState(), before);
    QCOMPARE(window.size(), QSize(300, 200));
}

QTEST_MAIN(tst_CocoaDoubleClick)

#include "tst_cocoadoubleclick.moc"

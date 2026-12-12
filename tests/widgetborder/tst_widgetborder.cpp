/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include <QtCore/qscopeguard.h>
#include <QtGui/QExposeEvent>
#include <QtTest/QTest>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <QWKCore/private/backendregistry_p.h>
#include <QWKCore/private/platformbackend_p.h>
#include <QWKCore/private/windows10border_p.h>
#include <QWKWidgets/widgetchrome.h>

#include <functional>

#include "../shared/childprocess.h"
#include "../shared/offscreenwarnings.h"
#include "../shared/borderbackend.h"

using namespace Qt::StringLiterals;

namespace {

    auto &backend = QwkTest::borderInstance<QwkTest::BorderBackend>;

    /**
     * @brief Window that counts its update requests and runs an action during each, which lets a
     *        test change the window chrome while the border is painted.
     */
    class Widget final : public QWidget {
        Q_OBJECT
    public:
        Widget() = default;
        ~Widget() override;

        std::function<void()> updateAction;
        int updates = 0;
        bool event(QEvent *event) override {
            if (event->type() == QEvent::UpdateRequest) {
                ++updates;
                const auto action = updateAction;
                if (action)
                    action();
                return true;
            }
            return QWidget::event(event);
        }

    private:
        Q_DISABLE_COPY_MOVE(Widget)
    };

    Widget::~Widget() = default;

    /**
     * @brief Event filter that runs an action for events of one type and returns its result, which
     *        lets a test act inside the event delivery.
     */
    class Filter final : public QObject {
        Q_OBJECT
    public:
        Filter() = default;
        ~Filter() override;

        QEvent::Type type = QEvent::User;
        std::function<bool()> action;
        int calls = 0;
        bool eventFilter(QObject *, QEvent *event) override {
            if (event->type() != type || !action)
                return false;
            ++calls;
            const auto callback = action;
            return callback();
        }

    private:
        Q_DISABLE_COPY_MOVE(Filter)
    };

    Filter::~Filter() = default;

    /**
     * @brief Shared event filter installed after the border handler, which counts the expose
     *        events that reach the end of the filter chain.
     */
    class Tail final : public QWK::SharedEventFilter {
    public:
        Tail() = default;
        ~Tail() override;

        int calls = 0;
        bool sharedEventFilter(QObject *, QEvent *event) override {
            if (event->type() == QEvent::Expose)
                ++calls;
            return false;
        }

    private:
        Q_DISABLE_COPY_MOVE(Tail)
    };

    Tail::~Tail() = default;

}

class WidgetBorderTest final : public QObject {
    Q_OBJECT
public:
    WidgetBorderTest() = default;
    ~WidgetBorderTest() override;

private Q_SLOTS:
    void initTestCase() {
        QwkTest::dropOffscreenPlatformWarnings();
    }

    void forwarding_data() {
        QTest::addColumn<bool>("expose");
        QTest::addColumn<QString>("action");
        for (bool expose : {false, true}) {
            for (const QString &action : {u"normal"_s, u"consume"_s, u"delete-chrome"_s,
                                          u"delete-window"_s, u"nested-delete"_s}) {
                const auto tag = ((expose ? u"expose-"_s : u"update-"_s) + action).toUtf8();
                QTest::newRow(tag.constData()) << expose << action;
            }
        }
        QTest::newRow("update-delete-chrome-in-event") << false << u"delete-chrome-in-event"_s;
    }

    void forwarding() {
        if (QwkTest::runInChildProcess())
            return;

        QFETCH(bool, expose);
        QFETCH(QString, action);
        QCOMPARE(QGuiApplication::platformName(), u"offscreen"_s);
        const QWK::BackendOverride selection(QwkTest::borderDescriptor<QwkTest::BorderBackend>);
        QPointer<Widget> widget = new Widget;
        QPointer<QWK::WindowChrome> chrome;
        const auto cleanup = qScopeGuard([&] {
            delete chrome.data();
            delete widget.data();
        });
        widget->resize(240, 120);
        widget->winId();
        auto window = widget->windowHandle();
        QVERIFY(window);
        if (expose) {
            widget->show(); // Offscreen component without native desktop or GDI rendering.
            QCoreApplication::processEvents();
            QVERIFY(window->isExposed());
        }

        Filter remaining;
        remaining.type = expose ? QEvent::Expose : QEvent::UpdateRequest;
        QObject *receiver = expose ? static_cast<QObject *>(window) : widget.data();
        // Runs after the production border and the window chrome.
        receiver->installEventFilter(&remaining);
        chrome = QWK::WidgetChrome::of(widget);
        QVERIFY(backend);
        Tail tail;
        backend->installSharedEventFilter(&tail);
        widget->updates = 0;
        const auto draws = backend->draws;
        *draws = 0;
        bool nested = false;
        auto send = [&] {
            if (expose) {
                QExposeEvent event(QRegion(0, 0, 240, 120));
                return QCoreApplication::sendEvent(window, &event);
            }
            QEvent event(QEvent::UpdateRequest);
            return QCoreApplication::sendEvent(widget, &event);
        };
        remaining.action = [&] {
            if (action == u"delete-chrome") {
                delete chrome.data();
                return false; // A surviving receiver must still receive its event once.
            }
            if (action.startsWith(u"delete-window")) {
                delete widget.data();
                return true;
            }
            if (action == u"nested-delete") {
                if (!nested) {
                    nested = true;
                    send();
                } else {
                    delete widget.data();
                }
                return true;
            }
            return action == u"consume";
        };
        if (action == u"delete-chrome-in-event")
            widget->updateAction = [&] { delete chrome.data(); };

        QVERIFY(send());
        QCOMPARE(remaining.calls, action == u"nested-delete" ? 2 : 1);
        QCOMPARE(*draws, action == u"normal" || action == u"consume" ? 1 : 0);
        QCOMPARE(tail.calls, 0); // The forwarded expose must never continue down the shared list.
        if (action.contains(u"window") || action == u"nested-delete")
            QVERIFY(!widget);
        else if (!expose)
            QCOMPARE(widget->updates, action == u"consume" ? 0 : 1);
        if (action != u"normal" && action != u"consume") {
            QVERIFY(!chrome);
            QVERIFY(!backend);
        }
    }

private:
    Q_DISABLE_COPY_MOVE(WidgetBorderTest)
};

WidgetBorderTest::~WidgetBorderTest() = default;

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    return QwkTest::runWindowTest<WidgetBorderTest>(app);
}

#include "tst_widgetborder.moc"

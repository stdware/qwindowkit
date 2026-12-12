/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "quickfixture.h"

#include <QtQuick/private/qquickitem_p.h>
#include <QWKCore/private/systemwindow_p.h>

#include "../shared/offscreenmain.h"

class QuickHitTest final : public QuickFixture {
    Q_OBJECT
public:
    QuickHitTest() = default;
    ~QuickHitTest() override;

private:
    void checkPress(QQuickWindow *window, QPoint position, bool expected) {
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        const auto area = child("area");
        QVERIFY(area);
        QCOMPARE(chrome->roleAt(position),
                 expected ? WindowChrome::Minimize : WindowChrome::Interactive);
        QTest::mousePress(window, Qt::LeftButton, {}, position);
        const bool pressed = area->property("pressed").toBool();
        QTest::mouseRelease(window, Qt::LeftButton, {}, position);
        QCOMPARE(pressed, expected);
    }

private Q_SLOTS:
    void emulatedMovePrecedesCaptionFilter() {
        auto window = createWindow(
            "Item { width: 300; height: 30; WindowChrome.role: WindowChrome.Caption }");
        QVERIFY(window && showWindow(window));
        const QPoint point(80, 15);
        const QPoint initial = window->position();
        const auto global = window->mapToGlobal(point);
        QTest::mousePress(window, Qt::LeftButton, {}, point);
        const QPointer<QObject> operation = new QWK::WindowMoveManipulator(window, global);
        const QPoint delta(30, 10);
        QMouseEvent move(QEvent::MouseMove, point + delta, point + delta, global + delta,
                         Qt::NoButton, Qt::LeftButton, {});
        QCoreApplication::sendEvent(window, &move);
        const auto moved = window->position();
        QTest::mouseRelease(window, Qt::LeftButton, {}, point);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(moved, initial + delta);
        QVERIFY(!operation);
    }

    void descendantPrecedesItsAncestor() {
        const auto window = createWindow(
            "Item { width: 300; height: 30; WindowChrome.role: WindowChrome.Caption;"
            "  Item { x: 260; width: 40; height: 30; WindowChrome.role: WindowChrome.Close }"
            "  Item { x: 0; width: 40; height: 30; z: -1; WindowChrome.role: WindowChrome.Minimize "
            "}"
            "}");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->roleAt({280, 10}), WindowChrome::Close);
        // A child with a negative z is painted below its parent.
        QCOMPARE(chrome->roleAt({20, 10}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({150, 10}), WindowChrome::Caption);
    }

    void siblingsFollowThePaintOrder() {
        const auto window = createWindow("Item { objectName: 'first'; width: 100; height: 100; "
                                         "WindowChrome.role: WindowChrome.Caption }"
                                         "Item { objectName: 'second'; width: 100; height: 100; "
                                         "WindowChrome.role: WindowChrome.Close }");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->roleAt({50, 50}), WindowChrome::Close);
        const auto first = child("first");
        QVERIFY(first);
        first->setZ(1);
        QCOMPARE(chrome->roleAt({50, 50}), WindowChrome::Caption);
    }

    void itemWithoutRoleDoesNotHideItemsBelow() {
        const auto window =
            createWindow("Item { width: 100; height: 100; WindowChrome.role: WindowChrome.Caption }"
                         "Rectangle { width: 100; height: 100; color: 'red' }");
        QVERIFY(window);
        QVERIFY(QuickChrome::find(window));
        QCOMPARE(QuickChrome::find(window)->roleAt({50, 50}), WindowChrome::Caption);
    }

    void inputOverlayPrecedesSystemButtons() {
        auto window = createWindow(R"(
            TitleBar { width: 300 }
            MouseArea { objectName: "cover"; anchors.fill: parent
                property int clicks: 0
                onClicked: ++clicks
            }
        )");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        const auto close = child("qwk-close-button");
        const auto cover = child("cover");
        QVERIFY(close && cover);
        const auto point = center(close);
        QCOMPARE(chrome->roleAt(point), WindowChrome::Interactive);
        clickItem(window, close);
        QCoreApplication::processEvents();
        QCOMPARE(cover->property("clicks").toInt(), 1);
        QVERIFY(window->isVisible());
        QVERIFY(cover->setProperty("enabled", false));
        QCOMPARE(chrome->roleAt(point), WindowChrome::Close);
        QVERIFY(cover->setProperty("enabled", true));
        cover->setEnabled(false);
        QCOMPARE(chrome->roleAt(point), WindowChrome::Close);
        cover->setEnabled(true);
        cover->setZ(-1);
        QCOMPARE(chrome->roleAt(point), WindowChrome::Close);
        cover->setZ(1);
        QCOMPARE(chrome->roleAt(point), WindowChrome::Interactive);
        cover->setVisible(false);
        QCOMPARE(chrome->roleAt(point), WindowChrome::Close);
    }

#ifdef QWK_TEST_QUICK_CONTROLS
    void drawerOverlayFollowsPopupVisibility() {
        auto window = qobject_cast<QQuickWindow *>(create(R"(
            import QtQuick.Controls as Controls
            Window {
                width: 500
                height: 300
                TitleBar { width: parent.width }
                Controls.Drawer {
                    objectName: "drawer"
                    width: 120
                    height: parent.height
                    modal: true
                    enter: Transition {}
                    exit: Transition {}
                }
            }
        )"));
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto chrome = QuickChrome::find(window);
        const auto button = child("qwk-maximize-button");
        const auto drawer = child<QObject>("drawer");
        QVERIFY(chrome && button && drawer);
        const auto point = center(button);
        QCOMPARE(chrome->roleAt({200, 15}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt(point), WindowChrome::Maximize);
        QSignalSpy actions(chrome, &WindowChrome::buttonActivated);
        chrome->setButtonHandler(WindowChrome::Maximize, [](auto) {});
        clickItem(window, button);
        QCoreApplication::processEvents();
        QCOMPARE(actions.size(), 1);
        QVERIFY(drawer->setProperty("visible", true));
        QTRY_COMPARE(chrome->roleAt(point), WindowChrome::Interactive);
        QVERIFY(drawer->setProperty("visible", false));
        QTRY_COMPARE(chrome->roleAt(point), WindowChrome::Maximize);
        clickItem(window, button);
        QCoreApplication::processEvents();
        QCOMPARE(actions.size(), 2);
    }
#endif

    void pointerHandlersBlockUnderlyingRoles() {
        auto window = createWindow(R"(
            Item { width: 100; height: 100; WindowChrome.role: WindowChrome.Close }
            Item { width: 100; height: 100
                TapHandler { objectName: "tap"; acceptedPointerTypes: PointerDevice.Pen }
            }
        )");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        auto tap = child<QObject>("tap");
        QVERIFY(tap);
        QCOMPARE(chrome->roleAt({30, 30}), WindowChrome::Close);
        QVERIFY(tap->setProperty("acceptedPointerTypes",
                                 QVariant::fromValue(QPointingDevice::PointerTypes(
                                     QPointingDevice::PointerType::Generic))));
        QCOMPARE(chrome->roleAt({30, 30}), WindowChrome::Interactive);
        QVERIFY(tap->setProperty("enabled", false));
        QCOMPARE(chrome->roleAt({30, 30}), WindowChrome::Close);
    }

    void hiddenAreasAreAllObserved() {
        QwkTest::FakeBackendGuard guard;
        const auto resetRoot = qScopeGuard([this] { root.reset(); });
        auto window = createWindow(R"(
            Item { visible: false; width: 50; height: 24; WindowChrome.role: WindowChrome.NativeButtonArea }
            Item { objectName: "second"; visible: false; width: 50; height: 24; WindowChrome.role: WindowChrome.NativeButtonArea }
        )");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        auto second = child("second");
        QVERIFY(second);
        const int before = guard.log.roleGeometryChanges;
        second->setVisible(true);
        QTRY_VERIFY(guard.log.roleGeometryChanges > before);
    }

    void ignoredItemsAndAreas() {
        const auto window =
            createWindow("Item { width: 300; height: 30; WindowChrome.role: WindowChrome.Caption;"
                         "  Item { objectName: 'close'; x: 260; width: 40; height: 30;"
                         "         WindowChrome.role: WindowChrome.Close }"
                         "  Item { x: 0; width: 60; height: 30;"
                         "         WindowChrome.role: WindowChrome.NativeButtonArea }"
                         "}");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        const auto close = child("close");
        QVERIFY(close);
        close->setVisible(false);
        QCOMPARE(chrome->roleAt({280, 10}), WindowChrome::Caption);
        close->setVisible(true);
        close->setEnabled(false);
        QCOMPARE(chrome->roleAt({280, 10}), WindowChrome::Caption);
        close->setEnabled(true);
        QCOMPARE(chrome->roleAt({280, 10}), WindowChrome::Close);
        // The native button area takes the role of the items below it.
        QCOMPARE(chrome->roleAt({20, 10}), WindowChrome::Caption);
    }

    void clippingAncestorLimitsTheItem() {
        const auto window = createWindow(
            "Item { width: 100; height: 30; clip: true;"
            "  Item { width: 200; height: 30; WindowChrome.role: WindowChrome.Caption }"
            "}");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->roleAt({50, 10}), WindowChrome::Caption);
        QCOMPARE(chrome->roleAt({150, 10}), WindowChrome::Interactive);
    }

    /**
     * @brief Checks that a clipping ancestor limits its children by its bounds and not by its
     *        containment mask, and that the input delivery of Qt Quick agrees.
     *
     * The items have a system button role, because a press on the caption moves the window and
     * does not reach the item.
     */
    void clipBoundsIgnoreTheContainmentMask() {
        const auto window = createWindow("Item { width: 100; height: 30; clip: true;"
                                         "  containmentMask: Item { width: 20; height: 30 }"
                                         "  MouseArea { objectName: 'area'; width: 200; height: 30;"
                                         "              WindowChrome.role: WindowChrome.Minimize }"
                                         "}");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        checkPress(window, {50, 10}, true);
        checkPress(window, {150, 10}, false);
    }

    /**
     * @brief Checks that a culled ancestor removes its descendants from the hit test, as it
     *        removes them from the input delivery of Qt Quick.
     *
     * The item has a system button role, because a press on the caption moves the window and
     * does not reach the item.
     */
    void culledItemsAreIgnored() {
        const auto window = createWindow("Item { objectName: 'outer'; width: 300; height: 30;"
                                         "  MouseArea { objectName: 'area'; anchors.fill: parent;"
                                         "              WindowChrome.role: WindowChrome.Minimize }"
                                         "}");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->roleAt({50, 10}), WindowChrome::Minimize);
        QVERIFY(child("outer"));
        QQuickItemPrivate::get(child("outer"))->setCulled(true);
        checkPress(window, {50, 10}, false);
        QQuickItemPrivate::get(child("outer"))->setCulled(false);
        QCOMPARE(chrome->roleAt({50, 10}), WindowChrome::Minimize);
    }

    void transformAndContainmentMaskApply() {
        const auto window =
            createWindow("Item { x: 100; y: 50; width: 100; height: 100; rotation: 45;"
                         "       WindowChrome.role: WindowChrome.Caption }"
                         "Item { objectName: 'masked'; x: 0; y: 150; width: 100; height: 50;"
                         "       WindowChrome.role: WindowChrome.Close;"
                         "       containmentMask: Item { width: 50; height: 50 } }");
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QCOMPARE(chrome->roleAt({150, 100}), WindowChrome::Caption);
        // A corner of the bounding rectangle lies outside the rotated item.
        QCOMPARE(chrome->roleAt({105, 55}), WindowChrome::Interactive);
        QCOMPARE(chrome->roleAt({25, 175}), WindowChrome::Close);
        QCOMPARE(chrome->roleAt({75, 175}), WindowChrome::Interactive);
    }

    void itemMovedToAnotherWindowIsIgnored() {
        const auto window = createCaptionWindow();
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        QQuickWindow other;
        other.resize(300, 200);
        const auto bar = child("bar");
        QVERIFY(bar);
        bar->setParentItem(other.contentItem());
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Interactive);
        QVERIFY(QuickChrome::find(&other));
        QCOMPARE(QuickChrome::find(&other)->roleAt({10, 10}), WindowChrome::Caption);
        bar->setParentItem(window->contentItem());
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Caption);
    }

    void destroyedItemIsRemoved() {
        const auto window = createCaptionWindow();
        QVERIFY(window);
        const auto chrome = QuickChrome::find(window);
        QVERIFY(chrome);
        delete child("bar");
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Interactive);
    }

    void rolesFromCpp() {
        QQuickWindow window;
        window.resize(100, 100);
        QQuickItem item(window.contentItem());
        item.setSize({100, 30});
        QCOMPARE(QuickChrome::role(&item), WindowChrome::NoRole);
        QVERIFY(!QuickChrome::find(&window));
        QuickChrome::setRole(&item, WindowChrome::Caption);
        QCOMPARE(QuickChrome::role(&item), WindowChrome::Caption);
        const auto chrome = QuickChrome::find(&window);
        QVERIFY(chrome);
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Caption);
        QuickChrome::resetRole(&item);
        QCOMPARE(chrome->roleAt({10, 10}), WindowChrome::Interactive);
        QCOMPARE(QuickChrome::role(nullptr), WindowChrome::NoRole);
    }

    void roleRectOfTheNativeButtonArea() {
        QwkTest::FakeBackendGuard guard;
        // The window is destroyed before the guard, also after a failed check.
        const auto resetRoot = qScopeGuard([this] { root.reset(); });
        const auto window =
            createWindow("Item { objectName: 'area'; x: 10; y: 2; width: 60; height: 28;"
                         "       WindowChrome.role: WindowChrome.NativeButtonArea }");
        QVERIFY(window);
        QVERIFY(showWindow(window));
        const auto backend = guard.log.lastAttached;
        QVERIFY(backend);
        QCOMPARE(backend->host()->roleRect(WindowChrome::NativeButtonArea), QRect(10, 2, 60, 28));
        // The tracker reports a move of the area once per iteration of the event loop.
        const int before = guard.log.roleGeometryChanges;
        QVERIFY(child("area"));
        child("area")->setX(20);
        QTRY_VERIFY(guard.log.roleGeometryChanges > before);
        QCOMPARE(backend->host()->roleRect(WindowChrome::NativeButtonArea), QRect(20, 2, 60, 28));
        child("area")->setX(20.5);
        child("area")->setScale(0);
        QCOMPARE(backend->host()->roleRect(WindowChrome::NativeButtonArea), QRect());
        child("area")->setScale(1);
        child("area")->setWidth(0);
        QCOMPARE(backend->host()->roleRect(WindowChrome::NativeButtonArea), QRect());
        child("area")->setWidth(60);
        // The tracker reports the hiding of the area, which removes the rectangle.
        const int beforeHiding = guard.log.roleGeometryChanges;
        child("area")->setVisible(false);
        QTRY_VERIFY(guard.log.roleGeometryChanges > beforeHiding);
        QCOMPARE(backend->host()->roleRect(WindowChrome::NativeButtonArea), QRect());
    }

private:
    Q_DISABLE_COPY_MOVE(QuickHitTest)
};

QuickHitTest::~QuickHitTest() = default;

int main(int argc, char **argv) {
    return QwkTest::runOffscreen<QGuiApplication, QuickHitTest>(argc, argv);
}

#include "tst_quickhittest.moc"

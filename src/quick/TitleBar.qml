// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

pragma ComponentBehavior: Bound

import QtQuick
import QWindowKit

/*
 * Title bar of a window with an optional icon, the title and the system buttons. The title bar is
 * the caption of the window and declares the roles of its buttons. The window chrome performs the
 * actions of the buttons, which WindowChrome.Role describes, and WindowChrome.setButtonHandler()
 * replaces an action. Items declared as children of the title bar are placed between the icon and
 * the title, which suits a menu bar. WindowChrome.Interactive explicitly reserves a region for
 * controls, including those that receive no left mouse presses.
 *
 * The minimize, maximize and close buttons are visible if the window flags contain their hints or
 * the window has type Qt.Window without decoration hints. The help button is visible only if the flags contain
 * Qt.WindowContextHelpButtonHint, because the default decorations of the platforms include no help
 * button. Qt has no hint for a stay-on-top button, therefore stayOnTopButtonVisible controls that
 * button. fullScreenButtonVisible controls the full screen button, because Qt uses
 * Qt.WindowFullscreenButtonHint for the zoom button of macOS, and the platform plugin of Windows
 * removes the hint.
 *
 * If the platform shows native window buttons, as macOS does, the title bar hides the icon and
 * its own buttons and reserves an area with the role WindowChrome.NativeButtonArea for the native
 * buttons at the leading edge.
 */
Item {
    id: root

    /* Title, which defaults to the title of the window. */
    property string title: Window.window ? Window.window.title : ""

    /* Source of the window icon, or an empty URL for no icon. */
    property url iconSource

    property color foregroundColor: systemPalette.windowText
    property color backgroundColor: "transparent"

    /* Items between the icon and the title. */
    default property alias content: contentRow.data

    /* Whether the stay-on-top button is visible. */
    property bool stayOnTopButtonVisible: false

    /* Whether the full screen button is visible. */
    property bool fullScreenButtonVisible: false

    /* Whether the native window buttons replace the buttons of the title bar. */
    readonly property bool nativeButtons: root.WindowChrome.usesNativeButtons

    /*
     * Flags of the window. QWindow::flags has a change signal only since Qt 6.10, and a binding to
     * it is not updated before. The flags are therefore read when the window changes and when it
     * is shown, and at every change of the flags since Qt 6.10. Before Qt 6.10, a change of the
     * flags of a visible window takes effect at the next show, as in the title bar of Qt Widgets,
     * where QWidget::setWindowFlags() hides the window.
     */
    readonly property int windowFlags: flagsReader.flags
    readonly property bool maximized: Window.window ? Window.window.visibility === Window.Maximized
                                                    : false
    readonly property bool fullScreen: Window.window
                                       ? Window.window.visibility === Window.FullScreen : false
    readonly property bool stayOnTop: (windowFlags & Qt.WindowStaysOnTopHint) !== 0

    implicitHeight: root.WindowChrome.titleBarHeight
    height: implicitHeight

    WindowChrome.role: WindowChrome.Caption

    Window.onWindowChanged: flagsReader.read()
    Component.onCompleted: flagsReader.read()

    QtObject {
        id: flagsReader

        property int flags: 0

        function read() {
            flags = root.Window.window ? root.Window.window.flags : 0
        }
    }

    Connections {
        target: root.Window.window
        // flagsChanged exists since Qt 6.10.
        ignoreUnknownSignals: true

        function onVisibleChanged() {
            flagsReader.read()
        }

        function onFlagsChanged() {
            flagsReader.read()
        }
    }

    /*
     * The stay-on-top action changes the flags without QWindow::flagsChanged before Qt 6.10,
     * therefore the flags are also read after the default action.
     */
    Connections {
        target: root.WindowChrome

        function onStayOnTopToggled() {
            flagsReader.read()
        }
    }

    SystemPalette {
        id: systemPalette
    }

    Rectangle {
        anchors.fill: parent
        visible: root.backgroundColor.a > 0
        color: root.backgroundColor
    }

    Row {
        id: leadingRow

        anchors {
            left: parent.left
            top: parent.top
            bottom: parent.bottom
        }

        Item {
            objectName: "qwk-native-button-area"
            visible: root.nativeButtons
            width: root.WindowChrome.nativeAreaWidth
            height: parent.height

            WindowChrome.role: WindowChrome.NativeButtonArea
        }

        WindowButton {
            objectName: root.WindowChrome.buttonObjectName(role)
            role: WindowChrome.WindowIcon
            visible: !root.nativeButtons && icon.status === Image.Ready
            width: root.WindowChrome.titleBarHeight
            height: parent.height

            Image {
                id: icon
                anchors.centerIn: parent
                width: 16
                height: 16
                sourceSize: Qt.size(16, 16)
                source: root.iconSource
                Accessible.ignored: true
            }
        }

        Row {
            id: contentRow

            height: parent.height
        }
    }

    Text {
        objectName: "qwk-title-label"
        visible: width > 0
        anchors.centerIn: parent
        width: Math.max(0, parent.width - 2 * Math.max(leadingRow.width, buttonRow.width))
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        // The window title is plain text, which AutoText would render as rich text.
        textFormat: Text.PlainText
        text: root.title
        color: root.foregroundColor
    }

    Row {
        id: buttonRow

        visible: !root.nativeButtons
        anchors {
            right: parent.right
            top: parent.top
            bottom: parent.bottom
        }

        // Repeater delegates were absent from the QObject child tree used by findChild().
        // Explicit creation assigns both the visual parent and the QObject parent.
        Component {
            id: titleButton
            WindowButton {
                objectName: root.WindowChrome.buttonObjectName(role)
                height: buttonRow.height
                visible: root.WindowChrome.isButtonVisible(role, root.windowFlags,
                                                          root.stayOnTopButtonVisible,
                                                          root.fullScreenButtonVisible)
                foregroundColor: root.foregroundColor
                checked: root.WindowChrome.isButtonChecked(role, root.maximized, root.fullScreen,
                                                          root.stayOnTop)
            }
        }

        Component.onCompleted: {
            for (const role of root.WindowChrome.titleButtonRoles())
                titleButton.createObject(buttonRow, { role: role })
        }
    }
}

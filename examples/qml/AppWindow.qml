/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

import QtQuick
import QWindowKit

/*
 * Window of the example with the title bar of QWindowKit. A right click opens a menu with the
 * color scheme and the native effects of the platform.
 */
Window {
    id: root

    required property var cornerOptions
    required property var effectOptions
    property alias titleBar: titleBarItem
    readonly property bool dark: Application.styleHints.colorScheme !== Qt.ColorScheme.Light
    readonly property color opaqueColor: dark ? "#1E1E1E" : "#F3F3F3"

    minimumWidth: 320
    minimumHeight: 280
    width: 800
    height: 600
    visible: true
    title: qsTr("QWindowKit QtQuick Demo")
    // An opaque window color would reset the alpha buffer request of the existing swapchain.
    color: "transparent"

    Rectangle {
        anchors.fill: parent
        z: -1
        color: root.opaqueColor
        visible: root.WindowChrome.activeEffect === WindowChrome.NoEffect
    }

    Shortcut {
        sequences: ["Menu", "Shift+F10"]
        onActivated: contextMenu.popup(root.contentItem, Qt.point(root.width / 2, root.height / 2))
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (eventPoint) => contextMenu.popup(root.contentItem, eventPoint.position)
    }

    TitleBar {
        id: titleBarItem

        foregroundColor: root.dark ? "#ECECEC" : "#202020"
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
    }

    ClockLabel {
        width: parent.width - 32
        anchors.centerIn: parent
        color: root.dark ? "#FEFEFE" : "#202020"
    }

    WindowContextMenu {
        id: contextMenu

        hostWindow: root
        cornerOptions: root.cornerOptions
        effectOptions: root.effectOptions
    }
}

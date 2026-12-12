// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

pragma ComponentBehavior: Bound

import QtQuick
import QWindowKit

/*
 * System button of a title bar. The button declares the role given in "role" and draws the glyph
 * of the role. The window chrome performs the action of the role on a click, and clicked() only
 * reports the click. "checked" selects the glyph of the active state: the restore glyph of
 * WindowChrome.Maximize, the filled pin of WindowChrome.StayOnTop and the inward corners of
 * WindowChrome.FullScreen. The colors follow the system palette unless the properties are set.
 */
Item {
    id: root

    /*
     * Role of the button: WindowChrome.WindowIcon, WindowChrome.Help, WindowChrome.StayOnTop, WindowChrome.FullScreen,
     * WindowChrome.Minimize, WindowChrome.Maximize or WindowChrome.Close.
     */
    property int role: WindowChrome.Close

    /* Whether the state of the role is active, which selects the glyph of the active state. */
    property bool checked: false

    property color foregroundColor: systemPalette.windowText
    property color hoverColor: role === WindowChrome.Close ? "#c42b1c" : Qt.rgba(0.5, 0.5, 0.5, 0.2)
    property color pressColor: role === WindowChrome.Close ? "#b22a1b" : Qt.rgba(0.5, 0.5, 0.5, 0.3)
    property color hoverForegroundColor: role === WindowChrome.Close ? "white" : foregroundColor

    signal clicked()

    implicitWidth: root.WindowChrome.titleButtonWidth
    implicitHeight: root.WindowChrome.titleBarHeight

    enabled: root.WindowChrome.isButtonEnabled(role, root.WindowChrome.enabled,
                                               root.WindowChrome.maximizeButtonEnabled)
    activeFocusOnTab: true
    opacity: enabled ? 1 : 0.5
    WindowChrome.role: root.role
    Accessible.role: Accessible.Button
    Accessible.name: root.WindowChrome.buttonAccessibleName(root.role, root.checked)
    Accessible.checkable: role === WindowChrome.StayOnTop
    Accessible.checked: Accessible.checkable && checked
    Accessible.onPressAction: root.activate()

    function activate() {
        if (root.enabled && root.visible && root.WindowChrome.enabled) {
            root.WindowChrome.queueButtonClick(root.role)
            root.clicked()
        }
    }

    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Space || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            event.accepted = true
            if (!event.isAutoRepeat)
                root.activate()
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: root.activeFocus
        color: "transparent"
        border.color: root.foregroundColor
        z: 1
    }

    SystemPalette {
        id: systemPalette
    }

    Rectangle {
        anchors.fill: parent
        color: mouseArea.pressed ? root.pressColor : root.hoverColor
        visible: mouseArea.containsMouse
    }

    Item {
        id: glyph

        readonly property color color: mouseArea.containsMouse ? root.hoverForegroundColor
                                                               : root.foregroundColor

        anchors.centerIn: parent
        width: 10
        height: 10

        component SquareOutline: Rectangle {
            color: "transparent"
            border.width: 1
            border.color: glyph.color
        }

        // Minimize: a horizontal line.
        Rectangle {
            visible: root.role === WindowChrome.Minimize
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: 1
            color: glyph.color
        }

        // Help: a question mark.
        Text {
            visible: root.role === WindowChrome.Help
            anchors.centerIn: parent
            textFormat: Text.PlainText
            text: "?"
            font.pixelSize: 13
            color: glyph.color
            Accessible.ignored: true
        }

        // Stay on top: a pin, whose head is filled while the window stays on top. Full screen:
        // four corners, which point inwards while the window is in full screen.
        Canvas {
            id: canvas

            readonly property color strokeColor: glyph.color
            readonly property bool checked: root.checked
            readonly property int role: root.role

            visible: role === WindowChrome.StayOnTop || role === WindowChrome.FullScreen
            anchors.fill: parent
            onStrokeColorChanged: requestPaint()
            onCheckedChanged: requestPaint()
            onRoleChanged: requestPaint()
            onVisibleChanged: requestPaint()

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.strokeStyle = strokeColor
                ctx.fillStyle = strokeColor
                ctx.lineWidth = 1
                ctx.beginPath()
                if (role === WindowChrome.StayOnTop) {
                    if (checked)
                        ctx.fillRect(3, 0, 4, 5)
                    ctx.rect(3.5, 0.5, 3, 4)
                    ctx.moveTo(1, 5.5)
                    ctx.lineTo(9, 5.5)
                    ctx.moveTo(5, 5.5)
                    ctx.lineTo(5, 10)
                } else {
                    const corners = checked
                        ? [[0.5, 3.5, 3.5, 3.5, 3.5, 0.5], [6.5, 0.5, 6.5, 3.5, 9.5, 3.5],
                           [9.5, 6.5, 6.5, 6.5, 6.5, 9.5], [3.5, 9.5, 3.5, 6.5, 0.5, 6.5]]
                        : [[0.5, 3, 0.5, 0.5, 3, 0.5], [7, 0.5, 9.5, 0.5, 9.5, 3],
                           [9.5, 7, 9.5, 9.5, 7, 9.5], [3, 9.5, 0.5, 9.5, 0.5, 7]]
                    for (const c of corners) {
                        ctx.moveTo(c[0], c[1])
                        ctx.lineTo(c[2], c[3])
                        ctx.lineTo(c[4], c[5])
                    }
                }
                ctx.stroke()
            }
        }

        SquareOutline {
            visible: root.role === WindowChrome.Maximize && !root.checked
            anchors.fill: parent
        }

        // The restore glyph consists of two overlapping square outlines.
        Item {
            visible: root.role === WindowChrome.Maximize && root.checked
            anchors.fill: parent

            SquareOutline { x: 2; width: 8; height: width }
            SquareOutline { y: 2; width: 8; height: width }
        }

        // Close: two diagonal lines.
        Repeater {
            model: root.role === WindowChrome.Close ? [45, -45] : []

            Rectangle {
                required property int modelData

                anchors.centerIn: parent
                width: 13
                height: 1
                rotation: modelData
                antialiasing: true
                color: glyph.color
            }
        }
    }

    MouseArea {
        id: mouseArea

        anchors.fill: parent
        hoverEnabled: true
        onClicked: root.clicked()
    }
}

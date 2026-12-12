/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

import QtQuick
import QtQuick.Controls

AppWindow {
    id: root

    readonly property AppWindow childWindow: AppWindow {
        visible: false
        cornerOptions: root.cornerOptions
        effectOptions: root.effectOptions
    }

    /*
     * The frame rate averages the actual frame intervals, as fpsItem in CanvasView.qml of Qt does.
     * FrameAnimation measures the animation updates and keeps the animation loop running.
     */
    FrameAnimation {
        id: fps

        property int ticks: 0
        property real frameTimes: 0
        property real frameRate: 0
        readonly property int value: Math.round(frameRate)
        property int maxVal: 0
        running: root.visible && root.visibility !== Window.Minimized
        onValueChanged: fps.maxVal = Math.max(fps.value, fps.maxVal)
        onTriggered: {
            ++ticks
            frameTimes += frameTime
            if (frameTimes > 1.0) {
                frameRate = ticks / frameTimes
                ticks = 0
                frameTimes = 0
            }
        }
    }

    Text {
        color: root.dark ? "#90EE90" : "#126528"
        textFormat: Text.PlainText
        text: qsTr("FPS: %1, Max: %2").arg(fps.value).arg(fps.maxVal)
        anchors {
            bottom: buttonsRow.top
            bottomMargin: 10
            horizontalCenter: parent.horizontalCenter
        }
        font {
            pointSize: 16
            bold: true
        }
    }

    Drawer {
        id: drawer

        width: 0.66 * root.width
        height: root.height
        edge: Qt.RightEdge
        // A disabled caption leaves the area to the drawer, which receives the input.
        Binding {
            target: root.titleBar
            property: "enabled"
            when: drawer.visible
            value: false
        }

        Label {
            textFormat: Text.PlainText
            text: qsTr("Drawer content")
            anchors.centerIn: parent
        }
    }

    Row {
        id: buttonsRow

        spacing: 10
        anchors {
            horizontalCenter: parent.horizontalCenter
            bottom: parent.bottom
            bottomMargin: 20
        }

        Button {
            text: qsTr("Open Child Window")
            onClicked: root.childWindow.visible = true
        }

        Button {
            text: qsTr("Open Drawer")
            onClicked: drawer.visible = true
        }
    }
}

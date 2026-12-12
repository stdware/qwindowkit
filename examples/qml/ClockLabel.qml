/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

import QtQuick
import QtQuick.Controls

Label {
    id: root

    horizontalAlignment: Text.AlignHCenter
    fontSizeMode: Text.Fit
    minimumPointSize: 12
    renderType: Text.CurveRendering
    textFormat: Text.PlainText
    font {
        pointSize: 75
        bold: true
    }

    Timer {
        interval: 1000
        running: root.visible && root.Window.window !== null && root.Window.window.visible
        triggeredOnStart: true
        repeat: true
        onTriggered: root.text = new Date().toLocaleTimeString(Qt.locale(), Locale.LongFormat)
    }
}

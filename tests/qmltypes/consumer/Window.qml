// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

import QtQuick
import QWindowKit

/*
 * Attached properties of the type WindowChrome on a window and on its items. The consumer checks
 * the window chrome that the properties create.
 */
Window {
    id: root

    property int captionRole: WindowChrome.Caption
    property int closeRole: WindowChrome.Close
    property bool supported: WindowChrome.isEffectSupported(WindowChrome.NoEffect)

    width: 320
    height: 240
    WindowChrome.effect: WindowChrome.Blur
    WindowChrome.systemMenuEnabled: false

    Item {
        objectName: "titleBar"
        width: parent.width
        height: 32
        WindowChrome.role: WindowChrome.Caption

        Item {
            objectName: "closeButton"
            x: parent.width - 40
            width: 40
            height: 32
            WindowChrome.role: WindowChrome.Close
        }
    }
}

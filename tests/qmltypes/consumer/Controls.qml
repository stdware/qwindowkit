// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

import QtQuick
import QWindowKit

/*
 * The controls of the module. The consumer checks the roles that the title bar declares.
 */
Window {
    id: root

    property int captionRole: WindowChrome.Caption
    property int closeRole: WindowChrome.Close

    width: 320
    height: 240

    TitleBar {
        objectName: "titleBar"
        width: parent.width
        iconSource: ""

        WindowButton {
            role: WindowChrome.Close
            onClicked: Qt.quit()
        }
    }
}

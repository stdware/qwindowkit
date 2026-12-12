/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QWindowKit

/*
 * Color scheme, window corners and effects of the host window.
 */
Menu {
    id: root

    required property Window hostWindow
    required property var cornerOptions
    required property var effectOptions

    component ChoiceMenu: Menu {
        id: choiceMenu

        required property int currentValue
        required property var choices
        signal selected(int value)

        ButtonGroup {
            id: group
        }

        Instantiator {
            model: choiceMenu.choices

            delegate: MenuItem {
                required property var modelData

                text: modelData.label
                checkable: true
                checked: choiceMenu.currentValue === modelData.value
                ButtonGroup.group: group
                onTriggered: choiceMenu.selected(modelData.value)
            }

            onObjectAdded: (index, object) => choiceMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => choiceMenu.removeItem(object)
        }
    }

    ChoiceMenu {
        title: qsTr("Theme")
        currentValue: Application.styleHints.colorScheme === Qt.ColorScheme.Light
                      ? Qt.ColorScheme.Light : Qt.ColorScheme.Dark
        choices: [
            { label: qsTr("Light"), value: Qt.ColorScheme.Light },
            { label: qsTr("Dark"), value: Qt.ColorScheme.Dark }
        ]
        onSelected: value => Application.styleHints.colorScheme = value
    }

    ChoiceMenu {
        title: qsTr("Window corners")
        enabled: root.hostWindow.WindowChrome.isFeatureSupported(WindowChrome.WindowCornerPreference)
        currentValue: root.hostWindow.WindowChrome.windowCornerPreference
        choices: root.cornerOptions
        onSelected: value => {
            if (value === WindowChrome.DefaultCorners)
                root.hostWindow.WindowChrome.windowCornerPreference = undefined
            else
                root.hostWindow.WindowChrome.windowCornerPreference = value
        }
    }

    ChoiceMenu {
        title: qsTr("Effect")
        currentValue: root.hostWindow.WindowChrome.effect
        choices: root.effectOptions
        onSelected: value => {
            if (value === WindowChrome.NoEffect)
                root.hostWindow.WindowChrome.effect = undefined
            else
                root.hostWindow.WindowChrome.effect = value
        }
    }
}

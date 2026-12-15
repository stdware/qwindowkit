/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

import QtQuick

Item {
    id: root

    property bool transformAncestor: false
    property string mode: "scale"
    readonly property real modeScale: mode === "scale" ? 2
                                      : mode === "shrink" ? 0.5
                                      : mode === "zero" ? 0 : 1

    width: 640
    height: 400

    Item {
        objectName: "backgroundTitle"
        x: 20
        y: 20
        width: 600
        height: 360
    }

    Item {
        x: 300
        y: 160
        width: 100
        height: 40
        transformOrigin: Item.TopLeft
        scale: root.transformAncestor ? root.modeScale : 1
        rotation: root.transformAncestor && root.mode === "rotation" ? 45 : 0
        transform: Scale {
            xScale: root.transformAncestor && root.mode === "matrix" ? 2 : 1
            yScale: root.transformAncestor && root.mode === "matrix" ? 0.5 : 1
        }

        Rectangle {
            objectName: "target"
            width: 100
            height: 40
            color: "steelblue"
            transformOrigin: Item.TopLeft
            scale: !root.transformAncestor ? root.modeScale : 1
            rotation: !root.transformAncestor && root.mode === "rotation" ? 45 : 0
            transform: Scale {
                xScale: !root.transformAncestor && root.mode === "matrix" ? 2 : 1
                yScale: !root.transformAncestor && root.mode === "matrix" ? 0.5 : 1
            }
        }
    }
}

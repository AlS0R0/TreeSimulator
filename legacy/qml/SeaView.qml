import QtQuick

Item {
    id: root

    property real zoom: 1
    property real cx: 0
    property real cy: 0

    signal view_zoom_changed(real z)

    onZoomChanged: root.view_zoom_changed(zoom)

    focus: true

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#07162d" }
            GradientStop { position: 0.6; color: "#092242" }
            GradientStop { position: 1.0; color: "#0c2d54" }
        }
    }

    WheelHandler {
        onWheel: function(wheel) {
            var factor = wheel.angleDelta.y > 0 ? 1.09 : 1.0 / 1.09
            var next = root.zoom * factor
            if (next < 0.1 || next > 12.0) return
            var px = wheel.position.x
            var py = wheel.position.y
            var sx = root.cx + (px - root.width / 2) / root.zoom
            var sy = root.cy + (py - root.height / 2) / root.zoom
            root.cx = sx - (px - root.width / 2) / next
            root.cy = sy - (py - root.height / 2) / next
            root.zoom = next
        }
    }

    Item {
        id: content
        x: root.width / 2 - root.cx * root.zoom
        y: root.height / 2 - root.cy * root.zoom
        scale: root.zoom

        Repeater {
            model: bridge.edges
            Edge { z: 1 }
        }
        Repeater {
            model: bridge.krakens
            Kraken { z: 9; part: "head" }
        }
        Repeater {
            model: bridge.nodes
            Node { z: 10 }
        }
        Repeater {
            model: bridge.krakens
            Kraken { z: 11; part: "tentacles" }
        }
        Repeater {
            model: bridge.flies
            FlyKey { z: 40 }
        }
    }

    Keys.onPressed: function(event) {
        var step = 80
        if (event.key === Qt.Key_Left) root.cx -= step
        else if (event.key === Qt.Key_Right) root.cx += step
        else if (event.key === Qt.Key_Up) root.cy -= step
        else if (event.key === Qt.Key_Down) root.cy += step
        else return
        event.accepted = true
    }
}

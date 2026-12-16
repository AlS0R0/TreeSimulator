import QtQuick

Item {
    id: edge

    property real dx: model.x2 - model.x1
    property real dy: model.y2 - model.y1

    x: model.x1
    y: model.y1

    Rectangle {
        width: Math.hypot(edge.dx, edge.dy)
        height: 2
        color: "#aad7ff"
        opacity: model.eopacity * 0.67
        transformOrigin: Item.TopLeft
        rotation: Math.atan2(edge.dy, edge.dx) * 180 / Math.PI

        Behavior on opacity {
            enabled: bridge.animating
            NumberAnimation { duration: 220 }
        }
    }
}

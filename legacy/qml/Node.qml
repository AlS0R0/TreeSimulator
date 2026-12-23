import QtQuick

Item {
    id: node

    property var m: model
    property real w: m.is_rect ? m.nwidth : 48
    property real h: m.is_rect ? 40 : 48
    property color fill: m.rb_mode
                         ? (m.is_red ? "#c62828" : "#1c1c20")
                         : (m.is_rect ? "#1565c0" : "#1e88e5")
    property color body: hover.hovered ? Qt.lighter(fill, 1.2) : fill
    property real cell: w / m.keys.length

    x: m.nx - w / 2
    y: m.ny - h / 2 + m.sink * 95
    width: w
    height: h
    opacity: m.nopacity * (1 - m.sink)

    Behavior on x {
        enabled: bridge.animating
        NumberAnimation { duration: 550; easing.type: Easing.OutCubic }
    }
    Behavior on y {
        enabled: bridge.animating
        NumberAnimation { duration: 550; easing.type: Easing.OutCubic }
    }
    Behavior on opacity {
        enabled: bridge.animating
        NumberAnimation { duration: 400 }
    }

    Rectangle {
        anchors.fill: parent
        radius: m.is_rect ? 8 : node.w / 2
        border.width: 2
        border.color: Qt.darker(node.body, 1.6)
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.lighter(node.body, 1.15) }
            GradientStop { position: 1.0; color: node.body }
        }
    }

    Repeater {
        model: m.is_rect ? m.keys.length - 1 : 0
        Rectangle {
            x: node.cell * (index + 1)
            y: 4
            width: 1
            height: node.h - 8
            color: Qt.darker(node.body, 1.4)
        }
    }

    Repeater {
        model: m.keys.length
        Text {
            x: m.is_rect ? node.cell * index : 0
            y: 0
            width: m.is_rect ? node.cell : node.w
            height: node.h
            text: m.keys[index]
            color: "#ffffff"
            font.pixelSize: 13
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -4
        radius: (m.is_rect ? 8 : node.w / 2) + 4
        color: "transparent"
        border.width: 3
        border.color: "#ffd54f"
        visible: m.highlight
    }

    MouseArea {
        id: hover
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: function(mouse) {
            var index = 0
            if (m.is_rect && m.keys.length > 1) {
                index = Math.max(0, Math.min(m.keys.length - 1,
                                             Math.floor(mouse.x / node.cell)))
            }
            bridge.node_clicked(m.keys[index])
        }
    }
}

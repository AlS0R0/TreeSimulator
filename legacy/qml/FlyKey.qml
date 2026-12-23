import QtQuick

Item {
    id: fly

    x: model.x1
    y: model.y1

    Text {
        anchors.centerIn: parent
        text: model.text
        color: "#ffd54f"
        font.pixelSize: 13
        font.bold: true
    }

    SequentialAnimation {
        id: anim
        ParallelAnimation {
            NumberAnimation {
                target: fly
                property: "x"
                to: model.x2
                duration: 500
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                target: fly
                property: "y"
                to: model.y2
                duration: 500
                easing.type: Easing.OutCubic
            }
        }
        NumberAnimation {
            target: fly
            property: "opacity"
            to: 0
            duration: 200
        }
        ScriptAction {
            script: bridge.remove_fly(model.id)
        }
    }

    Component.onCompleted: anim.start()
}

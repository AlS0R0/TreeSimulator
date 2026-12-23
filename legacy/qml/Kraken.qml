import QtQuick

Item {
    id: kraken

    property string part: "head"
    property real progress: 0
    property real sub: Math.max(0, Math.min(1, (progress - 0.8) / 0.2))
    property real rise: part === "head"
                        ? Math.max(0, Math.min(1, progress / 0.28))
                        : Math.max(0, Math.min(1, (progress - 0.2) / 0.24))
    property real size: part === "head" ? 180 : 204
    property bool started: false
    property bool reversed: false

    x: model.x - size / 2
    y: model.y - size / 2 + sub * 98
       + (part === "head" ? Math.sin(progress * 10) * 2 * rise : 0)
    width: size
    height: size
    opacity: 1 - sub

    NumberAnimation on progress {
        from: 0
        to: 1
        duration: 2600
        running: true
    }

    AnimatedSprite {
        id: sprite
        anchors.fill: parent
        source: part === "head"
                ? "qrc:/assets/kraken_head_anim.png"
                : "qrc:/assets/kraken_tentacles_anim.png"
        frameWidth: 256
        frameHeight: 256
        frameCount: part === "head" ? 7 : 6
        frameRate: 10
        loops: 1
        running: false
        smooth: part === "head"
    }

    onProgressChanged: {
        var begin = part === "head" ? 0.02 : 0.2
        if (!started && progress > begin) {
            started = true
            sprite.running = true
        }
        if (!reversed && progress >= 0.8) {
            reversed = true
            sprite.reverse = true
            sprite.running = true
        }
        if (part === "head") {
            bridge.set_sink(model.victim, sub)
            if (progress >= 1) {
                bridge.kraken_done()
                bridge.remove_kraken(model.id)
            }
        }
    }
}

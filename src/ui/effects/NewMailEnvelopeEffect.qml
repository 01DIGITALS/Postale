import QtQuick

Item {
    id: root

    width: 118
    height: 86
    visible: false
    enabled: false
    opacity: 0

    property string variant: "static"
    property int totalDuration: 1200
    property int animatedDuration: 0
    readonly property int transitionDuration: Math.max(
        1,
        Math.floor(root.animatedDuration / 2))
    readonly property int holdDuration: Math.max(
        1,
        root.totalDuration - (root.transitionDuration * 2))

    function play(effectVariant, durationMs, animationDurationMs) {
        root.stop()
        root.variant = effectVariant
        root.totalDuration = Math.max(1, durationMs)
        root.animatedDuration = Math.max(0, animationDurationMs)
        root.visible = true

        if (effectVariant === "static" || root.animatedDuration === 0) {
            root.opacity = 1
            root.scale = 1
            staticTimer.start()
        } else if (effectVariant === "reduced") {
            reducedAnimation.start()
        } else {
            fullAnimation.start()
            glowAnimation.start()
        }
    }

    function stop() {
        fullAnimation.stop()
        reducedAnimation.stop()
        glowAnimation.stop()
        staticTimer.stop()
        root.visible = false
        root.opacity = 0
        root.scale = 1
        glow.opacity = 0
    }

    Rectangle {
        id: glow

        anchors.centerIn: envelope
        width: envelope.width + 16
        height: envelope.height + 16
        radius: 14
        color: "transparent"
        border.color: "#df6847"
        border.width: 3
        opacity: 0
    }

    Rectangle {
        id: envelope

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 8
        width: 92
        height: 58
        radius: 7
        color: "#fff3d6"
        border.color: "#d7b985"
        border.width: 2

        Canvas {
            anchors.fill: parent

            onPaint: {
                const context = getContext("2d")
                context.clearRect(0, 0, width, height)
                context.lineWidth = 2
                context.strokeStyle = "#c45e43"
                context.beginPath()
                context.moveTo(3, 5)
                context.lineTo(width / 2, height / 2 + 5)
                context.lineTo(width - 3, 5)
                context.stroke()

                context.strokeStyle = "#d7b985"
                context.beginPath()
                context.moveTo(3, height - 4)
                context.lineTo(width * 0.38, height * 0.48)
                context.moveTo(width - 3, height - 4)
                context.lineTo(width * 0.62, height * 0.48)
                context.stroke()
            }
        }

        Rectangle {
            anchors.centerIn: parent
            width: 24
            height: 24
            radius: 12
            color: "#df6847"

            Text {
                anchors.centerIn: parent
                text: "P"
                color: "#fff8e8"
                font.bold: true
                font.family: "serif"
            }
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        text: qsTr("Nuova posta")
        color: "#df6847"
        font.pixelSize: 11
        font.bold: true
    }

    Timer {
        id: staticTimer
        interval: root.totalDuration
        repeat: false
        onTriggered: root.stop()
    }

    SequentialAnimation {
        id: fullAnimation

        PropertyAction {
            target: root
            property: "opacity"
            value: 0
        }
        PropertyAction {
            target: root
            property: "scale"
            value: 0.88
        }
        ParallelAnimation {
            NumberAnimation {
                target: root
                property: "opacity"
                from: 0
                to: 1
                duration: root.transitionDuration
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                target: root
                property: "scale"
                from: 0.88
                to: 1
                duration: root.transitionDuration
                easing.type: Easing.OutBack
            }
        }
        PauseAnimation { duration: root.holdDuration }
        NumberAnimation {
            target: root
            property: "opacity"
            to: 0
            duration: root.transitionDuration
            easing.type: Easing.InCubic
        }
        onFinished: root.stop()
    }

    SequentialAnimation {
        id: reducedAnimation

        PropertyAction {
            target: root
            property: "opacity"
            value: 0
        }
        PropertyAction {
            target: root
            property: "scale"
            value: 1
        }
        NumberAnimation {
            target: root
            property: "opacity"
            from: 0
            to: 1
            duration: root.transitionDuration
        }
        PauseAnimation { duration: root.holdDuration }
        NumberAnimation {
            target: root
            property: "opacity"
            to: 0
            duration: root.transitionDuration
        }
        onFinished: root.stop()
    }

    SequentialAnimation {
        id: glowAnimation
        loops: 2

        NumberAnimation {
            target: glow
            property: "opacity"
            from: 0
            to: 0.5
            duration: Math.max(1, root.animatedDuration / 4)
        }
        NumberAnimation {
            target: glow
            property: "opacity"
            from: 0.5
            to: 0
            duration: Math.max(1, root.animatedDuration / 4)
        }
    }
}

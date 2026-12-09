import QtQuick
import QtQuick.Window
import PwSpectrum

Window {
    id: window

    width: 720
    height: 360
    visible: true
    color: "#0f1117"
    title: "pw-spectrum for Qt"

    AudioSpectrum {
        id: spectrum

        active: true
        bandCount: 32
        windowSize: 4096
    }

    Row {
        id: bars

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            bottom: meters.top
            margins: 24
        }
        spacing: 4

        Repeater {
            model: spectrum.bandCount

            Rectangle {
                required property int index

                anchors.bottom: parent.bottom
                width: (bars.width - bars.spacing * (spectrum.bandCount - 1)) / spectrum.bandCount
                height: Math.max(2, (spectrum.bands[index] ?? 0) * bars.height)
                radius: 2
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#7dd3fc" }
                    GradientStop { position: 1.0; color: "#6366f1" }
                }
            }
        }
    }

    Row {
        id: meters

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: 24
        }
        height: 28
        spacing: 16

        Repeater {
            model: [
                { name: "Level", value: spectrum.level },
                { name: "Bass", value: spectrum.bass },
                { name: "Mid", value: spectrum.mid },
                { name: "Treble", value: spectrum.treble }
            ]

            Item {
                required property var modelData

                width: (meters.width - meters.spacing * 3) / 4
                height: meters.height

                Text {
                    id: label

                    anchors.verticalCenter: parent.verticalCenter
                    width: 52
                    text: parent.modelData.name
                    color: "#94a3b8"
                    font.pixelSize: 13
                }

                Rectangle {
                    anchors {
                        left: label.right
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                    }
                    height: 6
                    radius: 3
                    color: "#1e2330"

                    Rectangle {
                        width: parent.width * parent.parent.modelData.value
                        height: parent.height
                        radius: parent.radius
                        color: "#7dd3fc"
                    }
                }
            }
        }
    }

    Text {
        anchors.centerIn: parent
        visible: !spectrum.running
        text: "Waiting for PipeWire..."
        color: "#94a3b8"
        font.pixelSize: 16
    }
}

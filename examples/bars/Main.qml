import QtQuick
import QtQuick.Shapes
import QtQuick.Window
import PwSpectrum

Window {
    id: window

    width: 720
    height: 420
    visible: true
    color: "#0f1117"
    title: "pw-spectrum for Qt"

    AudioSpectrum {
        id: spectrum

        active: true
        bandCount: 32
        windowSize: 4096

        onBeat: (strength) => {
            pulse.opacity = 0.4 + 0.6 * strength
            fade.restart()
        }
    }

    Row {
        id: bars

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            bottom: wave.top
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

    Shape {
        id: wave

        anchors {
            left: parent.left
            right: parent.right
            bottom: meters.top
            leftMargin: 24
            rightMargin: 24
            bottomMargin: 16
        }
        height: 60
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "#a5b4fc"
            strokeWidth: 1.5
            fillColor: "transparent"

            PathPolyline {
                path: spectrum.waveform.map((value, index) => Qt.point(
                    index * wave.width / Math.max(1, spectrum.waveform.length - 1),
                    wave.height / 2 - value * wave.height / 2))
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
                { name: "Left", value: spectrum.leftLevel, peak: spectrum.leftPeak },
                { name: "Right", value: spectrum.rightLevel, peak: spectrum.rightPeak },
                { name: "Bass", value: spectrum.bass, peak: -1 },
                { name: "Mid", value: spectrum.mid, peak: -1 },
                { name: "Treble", value: spectrum.treble, peak: -1 }
            ]

            Item {
                required property var modelData

                width: (meters.width - meters.spacing * 4) / 5
                height: meters.height

                Text {
                    id: label

                    anchors.verticalCenter: parent.verticalCenter
                    width: 48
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

                    Rectangle {
                        visible: parent.parent.modelData.peak > 0
                        x: Math.min(parent.width - width, parent.width * parent.parent.modelData.peak)
                        width: 2
                        height: parent.height + 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: "#f472b6"
                    }
                }
            }
        }
    }

    Row {
        anchors {
            top: parent.top
            right: parent.right
            margins: 24
        }
        spacing: 8

        Rectangle {
            id: pulse

            anchors.verticalCenter: parent.verticalCenter
            width: 10
            height: 10
            radius: 5
            color: "#f472b6"
            opacity: 0

            NumberAnimation on opacity {
                id: fade

                to: 0
                duration: 250
                running: false
            }
        }

        Text {
            text: spectrum.bpm > 0 ? Math.round(spectrum.bpm) + " BPM" : "-- BPM"
            color: "#94a3b8"
            font.pixelSize: 13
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

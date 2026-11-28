import QtQuick
import QtQuick.Controls

// A square of colour with a pixel bevel; the custom one shows the whole spectrum.
Button {
    id: swatch
    readonly property TfxColors colors: TfxColors {}
    property int tone: 0
    property bool rainbow: false
    property bool selected: false
    readonly property bool lit: hovered || visualFocus
    readonly property color fill: Qt.rgba(((tone >> 16) & 255) / 255, ((tone >> 8) & 255) / 255, (tone & 255) / 255, 1)
    hoverEnabled: true
    padding: 0
    implicitWidth: 40
    implicitHeight: 40
    background: PixelFrame {
        y: swatch.down ? 2 : 0
        px: 4
        fill: swatch.colors.sunken
        edge: swatch.visualFocus ? swatch.colors.cyan : swatch.selected ? swatch.colors.acid : swatch.lit ? swatch.colors.text : swatch.colors.line
    }
    contentItem: Item {
        Item {
            id: face
            x: 8
            y: 8 + (swatch.down ? 2 : 0)
            width: swatch.width - 16
            height: swatch.height - 16
            Rectangle { visible: !swatch.rainbow; anchors.fill: parent; color: swatch.fill }
            Repeater {
                model: swatch.rainbow ? ["#ff6a6a", "#ffb04a", "#ffe45c", "#6fe07a", "#5aa9ff", "#b07cff"] : []
                delegate: Rectangle {
                    required property int index
                    required property string modelData
                    x: index * face.width / 6
                    width: face.width / 6
                    height: face.height
                    color: modelData
                }
            }
            Rectangle { width: parent.width; height: 4; color: "#59ffffff" }
            Rectangle { y: parent.height - 4; width: parent.width; height: 4; color: "#40000000" }
            // A pixel tick that reads on any colour.
            Repeater {
                model: swatch.selected ? [[0, 2], [1, 3], [2, 2], [3, 1], [4, 0]] : []
                delegate: Rectangle {
                    required property var modelData
                    x: (face.width - 15) / 2 + modelData[0] * 3 - 1
                    y: (face.height - 12) / 2 + modelData[1] * 3 - 1
                    width: 5
                    height: 5
                    color: "#151516"
                }
            }
        }
    }
}

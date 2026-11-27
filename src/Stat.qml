import QtQuick

// A small labelled value: the label spaced out above, the value below.
Column {
    property string label
    property string value
    property string detail
    property color valueColor: ui.text
    property int valueSize: 17
    spacing: 4

    Text {
        text: parent.label.toUpperCase()
        color: ui.faint
        font.family: ui.sans
        font.pixelSize: 9
        font.weight: Font.DemiBold
        font.letterSpacing: 1.8
    }
    Row {
        spacing: 6
        Text {
            text: parent.parent.value
            color: parent.parent.valueColor
            font.family: ui.mono
            font.pixelSize: parent.parent.valueSize
        }
        Text {
            anchors.baseline: parent.children[0].baseline
            text: parent.parent.detail
            visible: text.length > 0
            color: ui.muted
            font.family: ui.mono
            font.pixelSize: 11
        }
    }
}

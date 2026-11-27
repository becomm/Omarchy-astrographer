import QtQuick

// A panel on the dashboard: a quiet frame, a spaced-out title, and an
// optional note on the right of the title line.
Rectangle {
    id: card
    property string title
    property string note
    property color noteColor: ui.muted
    default property alias content: body.data
    property real padding: 20

    color: ui.card
    border.color: ui.line
    border.width: 1
    radius: theme.radius

    Text {
        id: heading
        z: 1
        x: card.padding
        y: card.padding - 2
        text: card.title.toUpperCase()
        color: ui.muted
        font.family: ui.sans
        font.pixelSize: 11
        font.weight: Font.DemiBold
        font.letterSpacing: 2.4
    }

    Text {
        z: 1
        anchors.right: parent.right
        anchors.rightMargin: card.padding
        anchors.baseline: heading.baseline
        text: card.note
        color: card.noteColor
        font.family: ui.sans
        font.pixelSize: 11
        font.letterSpacing: 0.6
        elide: Text.ElideLeft
        width: Math.min(implicitWidth, card.width - heading.implicitWidth - card.padding * 3)
        horizontalAlignment: Text.AlignRight
    }

    Item {
        id: body
        anchors.fill: parent
        anchors.margins: card.padding
        anchors.topMargin: card.padding + 26
    }
}

import QtQuick
import QtQuick.Controls
import DogSC

MenuItem {
    id: actionItem
    readonly property bool dangerous: text.startsWith(qsTr("删除")) || text.startsWith(qsTr("清空"))
    implicitHeight: 29
    height: visible ? implicitHeight : 0
    leftPadding: 10
    rightPadding: 10
    indicator: null
    contentItem: Text {
        text: (actionItem.checked ? "✓  " : "") + actionItem.text
        color: !actionItem.enabled ? theme.muted :
               actionItem.dangerous ? theme.destructiveInk : theme.primaryText
        font.family: theme.fontFamily
        font.pixelSize: 12
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 6
        color: actionItem.highlighted || actionItem.hovered ? Qt.alpha(theme.chrome, 0.09) : "transparent"
    }
}

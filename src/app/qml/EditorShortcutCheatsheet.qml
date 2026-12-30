import QtQuick
import QtQuick.Controls
import DogSC

// EditorShortcutCheatsheet.swift: modal cheatsheet of editor keyboard & gesture shortcuts
// (Windows Ctrl/Alt equivalents of macOS Command/Option).
Popup {
    id: root
    anchors.centerIn: Overlay.overlay
    width: 520
    height: 480
    padding: 0
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    readonly property var groups: settings.shortcutGroups.concat([{
        title: "手势与固定按键",
        items: [
            { keys: "悬停时间线", action: "预览所指帧，不移动播放头" },
            { keys: "拖动总览条", action: "快速定位播放头与可视范围" },
            { keys: "滚轮", action: "以指针为锚缩放时间线" },
            { keys: "Shift / Ctrl 点击主片段", action: "连续选择或增减选择" },
            { keys: "Alt 点击主片段", action: "在点击处直接切分" },
            { keys: "拖动缩放轨空白", action: "创建缩放片段" },
            { keys: "拖动运动轨空白", action: "创建屏幕 3D 或摄像运动" },
            { keys: "Ctrl+Alt+M", action: "录制时添加标记" },
            { keys: "Esc", action: "取消操作或返回选择工具" }
        ]
    }])

    background: Rectangle {
        radius: 18
        color: theme.base
        border.width: 1
        border.color: theme.islandOutline
    }

    contentItem: Column {
        anchors.fill: parent
        spacing: 0

        Item {
            width: parent.width
            height: 52
            Text {
                anchors.verticalCenter: parent.verticalCenter
                x: 20
                text: qsTr("快捷键速查")
                font.family: theme.fontFamily
                font.pointSize: 11.25
                font.weight: Font.DemiBold
                color: theme.primaryText
            }
            Item {
                width: 28; height: 28
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: parent.right
                anchors.rightMargin: 16
                Rectangle {
                    anchors.fill: parent; radius: 14
                    color: Qt.alpha(theme.chrome, closeBtnArea.containsMouse ? 0.08 : 0)
                }
                AppLineIcon { anchors.centerIn: parent; width: 13; height: 13; kind: "close"; color: theme.secondaryText }
                MouseArea { id: closeBtnArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.close() }
            }
        }

        Rectangle { width: parent.width; height: 1; color: theme.hairline }

        Flickable {
            width: parent.width
            height: parent.height - 53
            contentHeight: listCol.implicitHeight + 36
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: listCol
                x: 18; y: 18
                width: parent.width - 36
                spacing: 16

                Repeater {
                    model: root.groups
                    delegate: Column {
                        required property var modelData
                        width: listCol.width
                        spacing: 8

                        Text {
                            text: qsTr(modelData.title)
                            font.family: theme.fontFamily
                            font.pointSize: 8.5
                            font.weight: Font.DemiBold
                            color: theme.tertiaryText
                        }

                        Rectangle {
                            width: parent.width
                            height: entriesCol.implicitHeight + 20
                            radius: 14
                            color: theme.cardFill
                            Column {
                                id: entriesCol
                                x: 12; y: 10
                                width: parent.width - 24
                                spacing: 8
                                Repeater {
                                    model: modelData.items
                                    delegate: Row {
                                        required property var modelData
                                        width: entriesCol.width
                                        spacing: 12
                                        Item {
                                            width: 148
                                            height: keyPill.height
                                            Rectangle {
                                                id: keyPill
                                                height: 24
                                                width: keyText.implicitWidth + 16
                                                radius: 6
                                                color: theme.base
                                                border.width: 1
                                                border.color: Qt.alpha(theme.chrome, 0.12)
                                                Text {
                                                    id: keyText
                                                    anchors.centerIn: parent
                                                    text: qsTr(modelData.keys)
                                                    font.family: "Consolas"
                                                    font.pointSize: 8.5
                                                    font.weight: Font.Medium
                                                    color: theme.primaryText
                                                }
                                            }
                                        }
                                        Text {
                                            width: parent.width - 160
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: qsTr(modelData.action)
                                            font.family: theme.fontFamily
                                            font.pointSize: 9
                                            color: theme.primaryText
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

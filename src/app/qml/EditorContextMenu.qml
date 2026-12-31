import QtQuick
import QtQuick.Controls
import DogSC

// Retain Qt Menu focus, keyboard navigation and positioning. Give a long menu
// a bounded, scrollable area even when opened at the lower edge of the window.
Menu {
    id: menu
    popupType: Popup.Item
    padding: 5
    margins: 6
    spacing: 1
    implicitWidth: Math.max(174, Math.min(330, implicitContentWidth + 2 * padding))
    implicitHeight: Math.min(contentHeight + 2 * padding, Math.max(44, (menu.parent?.Window.window?.height ?? 720) - 16))
    background: Rectangle {
        radius: 10
        color: theme.panelSurface
        border.color: Qt.alpha(theme.chrome, 0.16)
    }
    contentItem: ListView {
        implicitHeight: contentHeight
        implicitWidth: 225
        model: menu.contentModel
        currentIndex: menu.currentIndex
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollIndicator.vertical: ScrollIndicator {}
    }
}

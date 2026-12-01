/**
 * <summary>
 * The right click menu of a box's title bar: rename, choose folder, the
 * title bar position, remove, the box's appearance page, and the desktop
 * commands as a submenu.
 * </summary>
 * <remarks>
 * One instance lives in Main.qml and is shown for whichever box was right
 * clicked, with boxId set first. Remove says in its own text that the
 * folder is kept, because that is the promise in PLAN.md section 4 and the
 * item is the one place a person reads it. Drawn inside the surface like
 * the file menu, so Main.qml adds its rectangle, and the submenu's, to the
 * input region while open.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls

Menu {
    id: menu

    /** <summary>The main window (Main.qml), whose functions the items call; handed in because a popup has no Window attached property of its own.</summary> */
    required property var surface
    /** <summary>The box the menu is for.</summary> */
    property int boxId: 0
    /** <summary>Whether that box's title bar is at the bottom, so the check mark shows its state when the menu opens.</summary> */
    property bool titleAtBottom: false
    /** <summary>The desktop submenu, so Main.qml can add its rectangle to the mask.</summary> */
    readonly property alias desktop: desktopMenu

    popupType: Popup.Item

    MenuItem {
        text: "Rename"
        onTriggered: menu.surface.renameRequested(menu.boxId)
    }
    MenuItem {
        text: "Choose folder..."
        onTriggered: menu.surface.chooseFolder(menu.boxId)
    }
    // The check mark is set each time the menu opens (onAboutToShow below)
    // rather than bound, because a click flips the item's own state and a
    // binding to an unchanged property would not put it back for the next box.
    MenuItem {
        id: titlePositionItem
        text: "Title bar at the bottom"
        checkable: true
        onTriggered: boxModel.setTitleAtBottom(menu.boxId, checked)
    }
    MenuItem {
        text: "Appearance..."
        onTriggered: menu.surface.openSettings(menu.boxId)
    }
    onAboutToShow: titlePositionItem.checked = menu.titleAtBottom
    MenuItem {
        text: "Remove box (the folder and its files stay)"
        onTriggered: boxModel.remove(menu.boxId)
    }
    MenuSeparator {}
    DesktopMenu {
        id: desktopMenu
        surface: menu.surface
        popupType: Popup.Item
    }
}

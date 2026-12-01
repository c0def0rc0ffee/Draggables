/**
 * <summary>
 * The right click menu of a file: Open, Open containing folder, Move to
 * wastebasket.
 * </summary>
 * <remarks>
 * One instance lives in Main.qml and is shown for whichever file was right
 * clicked, with path set first. It is drawn inside the surface (Popup.Item)
 * rather than as a window, which is what phase 0 proved works on a layer
 * surface, so Main.qml adds its rectangle to the input region while it is
 * open or its items outside a box would fall through to the desktop. The
 * surface has no keyboard focus, so Escape never reaches it; it closes on a
 * click elsewhere on a box. The wastebasket item says what it does and
 * never deletes: it is the desktop's wastebasket, from which the file can
 * be restored.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls

Menu {
    id: menu

    /** <summary>Absolute path of the file the menu is for.</summary> */
    property string path: ""
    /** <summary>Whether that entry is a folder, which changes the first item's wording.</summary> */
    property bool isDir: false

    popupType: Popup.Item

    MenuItem {
        text: menu.isDir ? "Open folder" : "Open"
        onTriggered: fileOps.openPath(menu.path)
    }
    MenuItem {
        text: "Open containing folder"
        onTriggered: fileOps.showInFolder(menu.path)
    }
    MenuSeparator {}
    MenuItem {
        text: "Move to wastebasket"
        onTriggered: fileOps.wastebasket(menu.path)
    }
}

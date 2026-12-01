/**
 * <summary>
 * The desktop level commands: a new box, hide every box, the settings
 * window, quit.
 * </summary>
 * <remarks>
 * PLAN.md 5.2 wanted this on a right click on empty desktop, but the input
 * region leaves no empty surface to click, so in milestone 1 it is a
 * submenu of every box's title bar menu (BoxMenu.qml) and the launcher
 * entry is the other way in: a plain second start opens this menu at the
 * screen centre. New box puts the box at the menu's point with a fresh
 * folder under Draggables in the home folder named "New box" (numbered when
 * taken) and starts the rename at once; in milestone 1 renaming the box
 * does not rename the folder, so Choose folder is the way to point it
 * elsewhere. Hide all is the same as the toggle command: the boxes, and
 * Plasma's icons and the chosen panels when the settings window says so
 * (PLAN.md section 13, phase 14); they come back with it, with --show or
 * with a second start of the program.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls

Menu {
    id: menu

    /** <summary>The main window (Main.qml), whose functions the items call. A menu is a popup, not an item, so the Window attached property gives it nothing; this is handed in instead (found on the first installed run, 28/11/2026).</summary> */
    required property var surface
    /** <summary>Surface point to put a new box at, set by whoever opens the menu.</summary> */
    property point at: Qt.point(100, 100)

    title: "Draggables"

    MenuItem {
        text: "New box"
        onTriggered: menu.surface.newBox(menu.at.x, menu.at.y)
    }
    MenuItem {
        text: settings.hidden ? "Show all" : "Hide all"
        onTriggered: settings.hidden = !settings.hidden
    }
    MenuItem {
        text: "Settings..."
        onTriggered: menu.surface.openSettings(0)
    }
    MenuSeparator {}
    MenuItem {
        text: "Quit Draggables"
        onTriggered: Qt.quit()
    }
}

/**
 * <summary>
 * The Draggables surface: one full screen layer surface on the bottom layer
 * with every box drawn on it and the input region cut to the boxes.
 * </summary>
 * <remarks>
 * Geometry lives in the C++ model (boxModel, a BoxListModel set as a context
 * property by main.cpp); this file only draws it and forwards gestures. The
 * input region is rebuilt from the model after every change it reports,
 * rather than bound to each delegate, so one list of rectangles reaches
 * InputMask per change however many boxes moved. The one file menu and the
 * failure message live here too: the menu because its rectangle must join
 * the input region while open, the message because it belongs to no box.
 * Boxes reach both through functions on this window, found from a delegate
 * with the Window attached property, and reach the box menu, the folder
 * dialog, the new box command and the settings window (openSettings) the
 * same way. The surface asks for keyboard focus only while a
 * title is being renamed (keyboardInteractivity on demand), and gives it
 * back after, so the desktop's shortcuts are never swallowed. Hidden, from
 * the toggle command or the menu, fades the boxes out and shrinks the input
 * region to one pixel off screen, since an empty region would mean the
 * whole surface takes input; the surface stays mapped so showing again is
 * instant. The layer and anchors are the ones phase 0 proved on this
 * desktop (docs/probe-2026-11-28).
 * </remarks>
 */
import QtQuick
import QtQuick.Dialogs
import QtQuick.Window
import org.kde.layershell as LayerShell
import Draggables

Window {
    id: root

    width: Screen.width
    height: Screen.height
    color: "transparent"
    visible: true

    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
                              | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.layer: LayerShell.Window.LayerBottom
    LayerShell.Window.exclusionZone: 0
    LayerShell.Window.keyboardInteractivity: root.editing ? LayerShell.Window.KeyboardInteractivityOnDemand
                                                           : LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "draggables"

    /** <summary>True while a box title is being edited, which is the only time the surface asks for the keyboard.</summary> */
    property bool editing: false
    /** <summary>Box waiting for the folder dialog's answer, or 0.</summary> */
    property int folderDialogBoxId: 0

    /**
     * <summary>Asks the box with this id to start editing its title.</summary>
     * <param name="boxId">The box.</param>
     */
    signal renameRequested(int boxId)

    // Found by main.cpp through objectName for the --report counters.
    InputMask {
        id: mask
        objectName: "inputMask"
        window: root
    }

    // One rebuild of the whole region per model change, however many boxes
    // moved in it. rename does not emit this, so a title change costs nothing
    // here.
    Connections {
        target: boxModel
        function onRectsChanged() { root.refreshMask(); }
    }

    // The first rects are set here rather than bound, because the model is
    // complete before the window exists and would otherwise never signal. A
    // settings file that failed to read is reported once here too; the
    // settings connection below covers later hand edits.
    Component.onCompleted: {
        root.refreshMask();
        if (settings.lastError !== "")
            root.showMessage(settings.lastError);
    }

    /**
     * <summary>A popup's rectangle in surface coordinates, whatever item it is parented to.</summary>
     * <param name="popup">An open Popup.</param>
     * <returns>Its rect, for the input region.</returns>
     */
    function popupRect(popup) {
        const p = popup.parent ? popup.parent.mapToItem(null, popup.x, popup.y) : Qt.point(popup.x, popup.y);
        return Qt.rect(p.x, p.y, popup.width, popup.height);
    }

    /**
     * <summary>Rebuilds the input region: every box's visible rect plus any open menu, or one pixel off screen while hidden.</summary>
     */
    function refreshMask() {
        if (settings.hidden) {
            mask.rects = [Qt.rect(-1, -1, 1, 1)];
            return;
        }
        const rects = boxModel.inputRects();
        for (const popup of [fileMenu, boxMenu, boxMenu.desktop]) {
            if (popup.visible)
                rects.push(root.popupRect(popup));
        }
        mask.rects = rects;
    }

    /**
     * <summary>Shows the box menu for one box at a point on the surface.</summary>
     * <param name="boxId">The box.</param>
     * <param name="x">Surface x to open at.</param>
     * <param name="y">Surface y to open at.</param>
     * <param name="titleAtBottom">The box's current title position, for the check mark.</param>
     * <remarks>Also sets the desktop submenu's point, so New box from it lands at the click.</remarks>
     */
    function showBoxMenu(boxId, x, y, titleAtBottom) {
        boxMenu.boxId = boxId;
        boxMenu.titleAtBottom = titleAtBottom;
        boxMenu.desktop.at = Qt.point(x, y);
        boxMenu.popup(root.contentItem, x, y);
    }

    /**
     * <summary>Opens the settings window on a section.</summary>
     * <param name="boxId">A box id for the Boxes section with that box chosen, or 0 for the Appearance section.</param>
     */
    function openSettings(boxId) {
        settingsWindow.showPage(boxId);
    }

    SettingsWindow {
        id: settingsWindow
    }

    /**
     * <summary>Opens the desktop menu on its own at a point on the surface, for the launcher entry and for a start with no boxes.</summary>
     * <param name="x">Surface x to open at.</param>
     * <param name="y">Surface y to open at.</param>
     */
    function showDesktopMenu(x, y) {
        boxMenu.desktop.at = Qt.point(x, y);
        boxMenu.desktop.popup(root.contentItem, x, y);
    }

    Connections {
        target: commands
        function onActivateRequested() { root.showDesktopMenu(root.width / 2 - 100, root.height / 2 - 60); }
        function onSettingsRequested() { root.openSettings(0); }
        // From the tray menu's update item (PLAN.md section 17.3).
        function onAboutRequested() { settingsWindow.showAbout(); }
        // From the tray menu (PLAN.md section 13, phase 15), which has no point
        // on the surface, so the box goes near the screen centre, as the menu
        // opened by a second start does.
        function onNewBoxRequested() { root.newBox(root.width / 2 - 200, root.height / 2 - 150); }
    }

    /**
     * <summary>Adds a box at a point with a fresh folder under Draggables in the home folder, and starts its rename. Shows everything first if it is hidden, as a new box that cannot be seen would still take the keyboard.</summary>
     * <param name="x">Surface x for the box's top left.</param>
     * <param name="y">Surface y for the box's top left.</param>
     */
    function newBox(x, y) {
        const title = "New box";
        const folder = settings.createBoxFolder(title);
        if (folder === "") {
            root.showMessage("The folder for the new box could not be created.");
            return;
        }
        settings.hidden = false;
        const id = boxModel.add(folder, title, x, y, 360, 240);
        root.renameRequested(id);
    }

    /**
     * <summary>Opens the folder dialog for a box; its answer becomes the box's folder.</summary>
     * <param name="boxId">The box.</param>
     */
    function chooseFolder(boxId) {
        root.folderDialogBoxId = boxId;
        folderDialog.open();
    }

    FolderDialog {
        id: folderDialog
        title: "Choose the folder this box shows"
        onAccepted: {
            const path = fileOps.localPath(selectedFolder);
            if (path !== "" && root.folderDialogBoxId !== 0)
                boxModel.setFolder(root.folderDialogBoxId, path);
            root.folderDialogBoxId = 0;
        }
        onRejected: root.folderDialogBoxId = 0
    }

    BoxMenu {
        id: boxMenu
        surface: root
        onOpened: root.refreshMask()
        onClosed: root.refreshMask()
        onXChanged: if (visible) root.refreshMask()
        onYChanged: if (visible) root.refreshMask()
        onWidthChanged: if (visible) root.refreshMask()
        onHeightChanged: if (visible) root.refreshMask()
        Connections {
            target: boxMenu.desktop
            function onOpened() { root.refreshMask(); }
            function onClosed() { root.refreshMask(); }
            function onXChanged() { if (boxMenu.desktop.visible) root.refreshMask(); }
            function onYChanged() { if (boxMenu.desktop.visible) root.refreshMask(); }
            function onHeightChanged() { if (boxMenu.desktop.visible) root.refreshMask(); }
        }
    }

    Connections {
        target: settings
        function onHiddenChanged() { root.refreshMask(); }
        function onLastErrorChanged() { if (settings.lastError !== "") root.showMessage(settings.lastError); }
    }

    /**
     * <summary>Shows the file menu for one entry at a point on the surface.</summary>
     * <param name="path">Absolute path of the entry.</param>
     * <param name="isDir">Whether it is a folder.</param>
     * <param name="x">Surface x to open at.</param>
     * <param name="y">Surface y to open at.</param>
     */
    function showFileMenu(path, isDir, x, y) {
        fileMenu.path = path;
        fileMenu.isDir = isDir;
        fileMenu.popup(root.contentItem, x, y);
    }

    /**
     * <summary>Shows a failure message for a few seconds.</summary>
     * <param name="text">The sentence to show.</param>
     */
    function showMessage(text) {
        message.text = text;
        messageTimer.restart();
    }

    FileMenu {
        id: fileMenu
        onOpened: root.refreshMask()
        onClosed: root.refreshMask()
        // The menu may be repositioned to fit the screen after it opens, and
        // the mask must follow or its items fall through to the desktop.
        onXChanged: if (visible) root.refreshMask()
        onYChanged: if (visible) root.refreshMask()
        onWidthChanged: if (visible) root.refreshMask()
        onHeightChanged: if (visible) root.refreshMask()
    }

    Connections {
        target: fileOps
        function onFailed(text) { root.showMessage(text); }
    }

    // Failure banner, bottom centre. Takes no input, so it is not in the mask.
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 80
        width: message.implicitWidth + 32
        height: message.implicitHeight + 20
        radius: 8
        color: Qt.rgba(0.35, 0.08, 0.08, 0.9)
        border.color: Qt.rgba(1, 1, 1, 0.3)
        visible: messageTimer.running

        Text {
            id: message
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: 14
        }
    }

    Timer {
        id: messageTimer
        interval: 6000
    }

    // Boxes fade with the hidden state; the input region goes with them.
    Item {
        anchors.fill: parent
        opacity: settings.hidden ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 180 } }

        Repeater {
            model: boxModel
            delegate: Box {}
        }
    }

}

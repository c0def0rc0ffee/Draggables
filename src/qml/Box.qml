/**
 * <summary>
 * One box: a title bar at the top or the bottom that moves it and rolls it
 * up, a shaded body showing the folder's files as icons, and handles on
 * every edge and corner that resize it.
 * </summary>
 * <remarks>
 * A delegate of the box model, placed at the full geometry the model holds
 * whether rolled or not. No gesture changes x, y, width or height here
 * directly: each pointer move is sent to the model as a request, the model
 * clamps it (BoxList's rules), and the result comes back through the
 * bindings. That keeps the clamping in one tested place and means a box can
 * never be dragged out of reach. Deltas are measured in window coordinates,
 * because the title bar moves with the box while it is being dragged and its
 * own coordinates would drift. Pressing anywhere on the box raises it.
 *
 * The body folds towards the title bar: its shown height is animated between
 * the full body height and zero, so rolling is a short slide rather than a
 * jump; the input region follows the model's visible rect at once, so the
 * sliding remainder takes no clicks. With the title at the bottom the body
 * sits above the bar and folds upwards into it, its contents sliding with
 * the bottom edge so the last rows go first. The slide runs only for a roll:
 * while a handle is being dragged the body height follows the box height
 * directly, or the body would lag the pointer. Resizing from an edge keeps
 * the opposite edge fixed, including when the size hits the minimum, which
 * resizeFrom does using the model's minimum sizes; the model then clamps the
 * position by the title bar rule.
 *
 * The body shows the folder's entries from a FolderModel of its own, each
 * placed at the cell IconGrid gives it for the body's current width, so
 * widening the box reflows them. The cell list is computed once per change
 * of count or width. A folder that has gone shows one line saying so; the
 * box itself still moves, resizes and rolls. The body is a drop target: a
 * drag from another box or from any other application moves the file here
 * (PLAN.md section 11.2), a drop on the box the file came from does nothing,
 * and a drop on a missing folder is refused with a message. A drop of one of
 * our own drags reads its file and mark from fileOps rather than from the
 * drop, which would wait on this same process (30/11/2026). The border, in
 * the box's own colour, opacity and width (milestone 6), goes round the
 * title bar and body together and lights while a drag is over it. A double click on empty space in the body hides
 * everything, as Hide all does (PLAN.md section 13, phase 16); on an icon it
 * opens the file and on the title bar it rolls the box, as before. A right
 * click on the title bar opens the box menu
 * through the window; Rename there, or on a new box, swaps the title for an
 * editor, asks the window for the keyboard while it is open, and commits on
 * Return or on losing focus. Escape puts the old title back. Colours,
 * opacities and the title font come from the model already resolved against
 * the defaults (phase 8), so this file applies them and decides nothing.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Window
import DraggablesCore

Item {
    id: box

    // The BoxListModel roles. index is the draw order, used as z so the
    // last raised box is on top.
    required property int index
    required property int boxId
    required property string folder
    required property string title
    required property int boxX
    required property int boxY
    required property int boxWidth
    required property int boxHeight
    required property bool rolled
    required property bool titleAtBottom
    // The resolved look roles (phase 8).
    required property string bodyColour
    required property real bodyOpacity
    required property string titleColour
    required property real titleOpacity
    required property string fontFamily
    required property int fontSize
    required property bool fontBold
    /** <summary>The border's colour, resolved against the defaults (milestone 6).</summary> */
    required property string borderColour
    /** <summary>The border's opacity, 0 to 1.</summary> */
    required property real borderOpacity
    /** <summary>The border's width in pixels; 0 draws none.</summary> */
    required property int borderWidth
    /** <summary>This box's title bar height in pixels: its own, or the default (milestone 6). The clamp in the model works from the same value.</summary> */
    required property int titleHeight
    /** <summary>The least height this box may be resized to: its title bar plus one icon cell.</summary> */
    required property int minimumHeight
    /** <summary>The title font family to use: the box's own, or the application's when none is set.</summary> */
    readonly property string titleFontFamily: fontFamily !== "" ? fontFamily : Qt.application.font.family
    /** <summary>Height the model says is drawn: the title bar alone when rolled, otherwise boxHeight. The input region uses it; the drawing animates towards it.</summary> */
    required property int visibleHeight

    /** <summary>Cell rectangles for the current entry count and body width, in grid coordinates.</summary> */
    readonly property var cells: boxModel.cellRects(folderModel.count, grid.width)
    /** <summary>True while a drag that this box would accept is over the body.</summary> */
    property bool dropHover: false
    /** <summary>True while the title editor is showing.</summary> */
    property bool renaming: false
    /** <summary>Inset of the grid from the body edge, so cells do not touch the rounded border.</summary> */
    readonly property int gridInset: 6
    /** <summary>Thickness of the edge handles and size of the corner handles, in pixels.</summary> */
    readonly property int grip: 7
    /** <summary>Full height of the body, below or above the title bar.</summary> */
    readonly property int bodyFull: boxHeight - box.titleHeight
    /** <summary>Height of the body currently shown. Animated for a roll, so it lags the model for 150 ms then; not animated while a handle is dragged, so a resize is immediate.</summary> */
    property real bodyShown: rolled ? 0 : bodyFull
    Behavior on bodyShown { enabled: !box.resizing; NumberAnimation { duration: 150; easing.type: Easing.InOutQuad } }
    /** <summary>True from a handle's press to its release, which switches the body slide off.</summary> */
    property bool resizing: false
    /** <summary>Pointer position in window coordinates when a drag began.</summary> */
    property point pressAt
    /** <summary>Box geometry when a drag began, so each move is origin plus delta rather than cumulative.</summary> */
    property rect startRect

    /** <summary>Opens the title editor with the current title selected and takes the keyboard.</summary> */
    function startRename() {
        box.renaming = true;
        box.Window.window.editing = true;
        titleEditor.text = box.title;
        titleEditor.forceActiveFocus();
        titleEditor.selectAll();
    }

    /**
     * <summary>Closes the title editor and gives the keyboard back.</summary>
     * <param name="commit">True to store the edited title, trimmed; a blank title is discarded and the old one kept. False keeps the old title.</param>
     */
    function finishRename(commit) {
        if (!box.renaming)
            return;
        box.renaming = false;
        box.Window.window.editing = false;
        if (commit && titleEditor.text.trim() !== "")
            boxModel.rename(box.boxId, titleEditor.text.trim());
    }

    /**
     * <summary>Starts an edge or corner resize: remembers where the pointer and the full rect were.</summary>
     * <param name="area">The handle's mouse area.</param>
     * <param name="mouse">The press.</param>
     */
    function beginResize(area, mouse) {
        boxModel.raise(box.boxId);
        box.pressAt = area.mapToItem(null, mouse.x, mouse.y);
        box.startRect = Qt.rect(box.boxX, box.boxY, box.boxWidth, box.boxHeight);
    }

    /**
     * <summary>Continues a resize from the named edges, keeping the opposite edges fixed.</summary>
     * <param name="area">The handle's mouse area.</param>
     * <param name="mouse">The move.</param>
     * <param name="left">Whether the left edge follows the pointer.</param>
     * <param name="right">Whether the right edge does.</param>
     * <param name="top">Whether the top edge does.</param>
     * <param name="bottom">Whether the bottom edge does.</param>
     * <remarks>Deltas are in window coordinates from the press recorded by beginResize. An edge is never pulled past the minimum size: the dragged edge stops and the far edge stays where it was, so a box shrinks towards the edge the pointer is on. left wins over right and top over bottom if both are given, which no handle does. The model clamps the result again for the screen and the title bar rule.</remarks>
     */
    function resizeFrom(area, mouse, left, right, top, bottom) {
        const now = area.mapToItem(null, mouse.x, mouse.y);
        const dx = now.x - box.pressAt.x;
        const dy = now.y - box.pressAt.y;
        const s = box.startRect;
        const screen = box.Window.window;
        let x = s.x, y = s.y, w = s.width, h = s.height;
        if (left) {
            // The dragged edge is held inside the model's own range for the
            // left edge, so the model's position clamp never has to move the
            // whole box and the far edge stays put.
            x = Math.min(s.x + dx, s.x + s.width - boxModel.minimumWidth, screen.width - boxModel.minimumWidth);
            x = Math.round(x);
            w = s.x + s.width - x;
        } else if (right) {
            w = Math.max(boxModel.minimumWidth, s.width + dx);
        }
        if (top) {
            y = Math.min(s.y + dy, s.y + s.height - box.minimumHeight);
            if (!box.titleAtBottom)
                y = Math.max(0, y);
            y = Math.round(y);
            h = s.y + s.height - y;
        } else if (bottom) {
            h = Math.max(box.minimumHeight, s.height + dy);
        }
        // The dragged edge is rounded first and the size taken from it, so
        // the far edge never drifts by a pixel on fractional coordinates.
        boxModel.setRect(box.boxId, x, y, Math.round(w), Math.round(h));
    }

    Connections {
        target: box.Window.window
        function onRenameRequested(boxId) { if (boxId === box.boxId) box.startRename(); }
    }

    // A reload from the settings file can destroy this delegate while its
    // title is being edited; the keyboard must still be given back.
    Component.onDestruction: if (box.renaming) box.Window.window.editing = false

    x: boxX
    y: boxY
    width: boxWidth
    height: boxHeight
    z: index

    FolderModel {
        id: folderModel
        folder: box.folder
    }

    // The body: below the title bar, or above it when the title is at the
    // bottom. Its height is the animated bodyShown; its contents keep their
    // full height and slide with whichever edge touches the bar, so the
    // rows nearest the bar stay put and the far rows go first.
    Rectangle {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        y: box.titleAtBottom ? titleBar.y - height : titleBar.y + titleBar.height
        height: Math.max(0, box.bodyShown)
        visible: height > 0
        radius: 10
        color: box.dropHover ? Qt.alpha(Qt.lighter(box.bodyColour, 1.6), Math.min(1, box.bodyOpacity + 0.15))
                             : Qt.alpha(box.bodyColour, box.bodyOpacity)
        // The border is drawn round the whole box by the outline below.
        border.width: 0
        clip: true

        // Square off the corners that meet the title bar.
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: parent.border.width
            anchors.rightMargin: parent.border.width
            y: box.titleAtBottom ? parent.height - parent.radius : 0
            height: parent.radius
            color: parent.color
        }

        Text {
            anchors.fill: parent
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            visible: folderModel.missing
            color: Qt.rgba(1, 1, 1, 0.7)
            font.italic: true
            text: "This folder is missing"
        }

        // A double click on empty space in the body hides everything, as Hide
        // all does (PLAN.md section 13, phase 16, route C). It sits beneath the
        // icons, so a double click on an icon still opens the file, and the
        // press layer above lets every press through to it.
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton
            onDoubleClicked: settings.hidden = true
        }

        Item {
            id: grid
            x: box.gridInset
            width: parent.width - 2 * box.gridInset
            height: box.bodyFull - 2 * box.gridInset
            y: (box.titleAtBottom ? parent.height - box.bodyFull : 0) + box.gridInset

            Repeater {
                model: box.rolled ? null : folderModel
                // index is minus one for a delegate on its way out during a
                // model reset, so the lookup guards both ends.
                delegate: FileIcon {
                    folderModel: folderModel
                    boxId: box.boxId
                    labelFamily: box.titleFontFamily
                    readonly property bool placed: index >= 0 && index < box.cells.length
                    x: placed ? box.cells[index].x : 0
                    y: placed ? box.cells[index].y : 0
                    width: placed ? box.cells[index].width : 0
                    height: placed ? box.cells[index].height : 0
                }
            }
        }
    }

    // Raise on a press anywhere in the body, then let the press through
    // (accepted = false) so the file icons under it still get it.
    MouseArea {
        anchors.fill: body
        visible: body.visible
        onPressed: mouse => { boxModel.raise(box.boxId); mouse.accepted = false; }
    }

    // Drop target for files, over the body only.
    DropArea {
        anchors.fill: body
        visible: !box.rolled
        keys: ["text/uri-list"]
        onEntered: drag => {
            box.dropHover = true;
            drag.accepted = true;
        }
        onExited: box.dropHover = false
        // Every local drop is a move, from a box or from outside; the URLs go
        // to fileOps in one call so a mixed drop gets one message. The private
        // mark means "from a box": the same box, nothing.
        onDropped: drop => {
            box.dropHover = false;
            // A drag of ours is read from fileOps, never through the drop:
            // reading it back through Wayland would wait on this same process,
            // which is busy running the drag (30/11/2026, phase 16).
            const own = fileOps.dragging;
            const mark = own ? fileOps.ownDragMark()
                       : drop.formats.indexOf("application/x-draggables-box") >= 0
                       ? drop.getDataAsString("application/x-draggables-box") : "";
            const internal = fileOps.isOwnDragMark(mark);
            if (internal && mark === fileOps.dragMark(box.boxId)) {
                drop.accept(Qt.IgnoreAction);
                return;
            }
            if (folderModel.missing) {
                box.Window.window.showMessage("This box's folder is missing, so nothing was dropped into it.");
                drop.accept(Qt.IgnoreAction);
                return;
            }
            const done = fileOps.dropUrls(own ? fileOps.ownDragUrls() : drop.urls, box.folder, true);
            // The move was done here, so the source is told it was a copy and
            // never removes anything itself; a source that deletes on a
            // returned move would otherwise delete what we failed to move.
            drop.accept(done > 0 ? Qt.CopyAction : Qt.IgnoreAction);
        }
    }

    Rectangle {
        id: titleBar
        anchors.left: parent.left
        anchors.right: parent.right
        y: box.titleAtBottom ? box.boxHeight - height : 0
        height: box.titleHeight
        radius: 10
        color: Qt.alpha(box.titleColour, box.titleOpacity)

        // Square off the corners that meet the body while it shows; rolled,
        // the bar is the whole box and keeps all four.
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            y: box.titleAtBottom ? 0 : parent.height - parent.radius
            height: parent.radius
            color: parent.color
            visible: body.visible
        }

        Text {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            color: "white"
            font.family: box.titleFontFamily
            font.pointSize: box.fontSize
            font.bold: box.fontBold
            text: box.title
            visible: !box.renaming
        }

        TextField {
            id: titleEditor
            anchors.fill: parent
            anchors.margins: 3
            visible: box.renaming
            font.family: box.titleFontFamily
            font.pointSize: box.fontSize
            font.bold: box.fontBold
            onAccepted: box.finishRename(true)
            onActiveFocusChanged: if (!activeFocus) box.finishRename(true)
            Keys.onEscapePressed: box.finishRename(false)
        }

        // Title bar gestures: press raises, left drag moves, double click
        // rolls, right click opens the box menu. The drag sends origin plus
        // delta each time rather than a running sum, so a clamped move does
        // not accumulate error.
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            visible: !box.renaming
            onPressed: mouse => {
                boxModel.raise(box.boxId);
                if (mouse.button !== Qt.LeftButton)
                    return;
                box.pressAt = mapToItem(null, mouse.x, mouse.y);
                box.startRect = Qt.rect(box.boxX, box.boxY, box.boxWidth, box.boxHeight);
            }
            onClicked: mouse => {
                if (mouse.button === Qt.RightButton) {
                    const p = mapToItem(null, mouse.x, mouse.y);
                    box.Window.window.showBoxMenu(box.boxId, p.x, p.y, box.titleAtBottom);
                }
            }
            onPositionChanged: mouse => {
                if (!pressed || !(mouse.buttons & Qt.LeftButton))
                    return;
                const now = mapToItem(null, mouse.x, mouse.y);
                boxModel.move(box.boxId, box.startRect.x + now.x - box.pressAt.x,
                                         box.startRect.y + now.y - box.pressAt.y);
            }
            onDoubleClicked: mouse => { if (mouse.button === Qt.LeftButton) boxModel.toggleRolled(box.boxId); }
        }
    }

    // The border, round the title bar and the body together, inside the box's
    // edge so it changes no size or place (PLAN.md section 15.2). It follows
    // the body as it slides, so a rolled box has it round its title bar. While
    // a drag this box would take is over it, it lights light blue and at
    // least 2 pixels wide, as the body's own edge did before milestone 6.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        y: box.titleAtBottom ? titleBar.y - Math.max(0, box.bodyShown) : 0
        height: titleBar.height + Math.max(0, box.bodyShown)
        radius: 10
        color: "transparent"
        border.color: box.dropHover ? Qt.rgba(0.4, 0.7, 1, 0.9) : Qt.alpha(box.borderColour, box.borderOpacity)
        border.width: box.dropHover ? Math.max(2, box.borderWidth) : box.borderWidth
        visible: border.width > 0

        // While a drag is over the box, a dark line just inside the light
        // blue, so the highlight shows against a pale wallpaper or body too.
        Rectangle {
            anchors.fill: parent
            anchors.margins: parent.border.width
            radius: Math.max(0, parent.radius - parent.border.width)
            color: "transparent"
            border.color: Qt.rgba(0, 0, 0, 0.7)
            border.width: 1
            visible: box.dropHover
        }
    }

    // Three diagonal lines in the corner away from the title bar, the usual
    // resize grip. A hint only: the handles below do the work.
    Canvas {
        width: 20
        height: 20
        anchors.right: parent.right
        y: box.titleAtBottom ? 0 : box.boxHeight - height
        visible: !box.rolled
        rotation: box.titleAtBottom ? 270 : 0
        onPaint: {
            const c = getContext("2d");
            c.clearRect(0, 0, width, height);
            c.strokeStyle = "rgba(255,255,255,0.45)";
            c.lineWidth = 1.5;
            for (let i = 6; i <= 14; i += 4) {
                c.beginPath();
                c.moveTo(width - 4, i);
                c.lineTo(i, height - 4);
                c.stroke();
            }
        }
    }

    /**
     * <summary>A resize handle: a mouse area over one edge or corner that drags the flagged edges of the full rect.</summary>
     * <remarks>
     * Press calls beginResize, each move calls resizeFrom with the flags, and
     * release ends the resize so the body slide comes back on. Hidden while
     * rolled, when there is no body to resize against. Four edge handles are
     * declared first and four corner handles after them, so a corner wins
     * where they overlap. The flags are named drag* because every Item
     * already has left, right, top and bottom as its anchor lines, which
     * cannot be overridden. A seven pixel strip at each end of the title bar
     * therefore resizes rather than moves; the rest of the bar moves.
     * </remarks>
     */
    component EdgeHandle: MouseArea {
        /** <summary>The left edge follows the pointer; with dragTop or dragBottom as well, this is a corner.</summary> */
        property bool dragLeft: false
        /** <summary>The right edge follows the pointer.</summary> */
        property bool dragRight: false
        /** <summary>The top edge follows the pointer.</summary> */
        property bool dragTop: false
        /** <summary>The bottom edge follows the pointer.</summary> */
        property bool dragBottom: false
        visible: !box.rolled
        onPressed: mouse => { box.resizing = true; box.beginResize(this, mouse); }
        onReleased: box.resizing = false
        onCanceled: box.resizing = false
        onPositionChanged: mouse => { if (pressed) box.resizeFrom(this, mouse, dragLeft, dragRight, dragTop, dragBottom); }
        // Taken and dropped: the strips overlap the body's edges, and a double
        // click left unhandled here would fall through to the body's double
        // click and hide everything (phase 16 rules check, 30/11/2026).
        onDoubleClicked: mouse => { mouse.accepted = true; }
    }

    EdgeHandle { dragLeft: true; x: 0; y: box.grip; width: box.grip; height: box.boxHeight - 2 * box.grip; cursorShape: Qt.SizeHorCursor }
    EdgeHandle { dragRight: true; x: box.boxWidth - box.grip; y: box.grip; width: box.grip; height: box.boxHeight - 2 * box.grip; cursorShape: Qt.SizeHorCursor }
    EdgeHandle { dragTop: true; x: box.grip; y: 0; width: box.boxWidth - 2 * box.grip; height: box.grip; cursorShape: Qt.SizeVerCursor }
    EdgeHandle { dragBottom: true; x: box.grip; y: box.boxHeight - box.grip; width: box.boxWidth - 2 * box.grip; height: box.grip; cursorShape: Qt.SizeVerCursor }
    EdgeHandle { dragLeft: true; dragTop: true; x: 0; y: 0; width: 2 * box.grip; height: 2 * box.grip; cursorShape: Qt.SizeFDiagCursor }
    EdgeHandle { dragRight: true; dragBottom: true; x: box.boxWidth - 2 * box.grip; y: box.boxHeight - 2 * box.grip; width: 2 * box.grip; height: 2 * box.grip; cursorShape: Qt.SizeFDiagCursor }
    EdgeHandle { dragRight: true; dragTop: true; x: box.boxWidth - 2 * box.grip; y: 0; width: 2 * box.grip; height: 2 * box.grip; cursorShape: Qt.SizeBDiagCursor }
    EdgeHandle { dragLeft: true; dragBottom: true; x: 0; y: box.boxHeight - 2 * box.grip; width: 2 * box.grip; height: 2 * box.grip; cursorShape: Qt.SizeBDiagCursor }
}

/**
 * <summary>
 * One file in a box body: its theme icon above its name, opened with a
 * double click.
 * </summary>
 * <remarks>
 * A delegate of a FolderModel, placed by the box at the cell IconGrid gave
 * it. The icon is fetched from the installed icon theme through the "theme"
 * image provider registered in main.cpp, at exactly the icon size, so the
 * theme's own rendering is used rather than a scaled bitmap. The name has
 * two lines and is elided in the middle, keeping the suffix visible. The
 * press is taken here; the box still raises, because its press layer above
 * the icons notes the press and lets it through. The double click is taken
 * here and opens the file with the desktop's default application through
 * fileOps, so a failure is shown. A left drag starts a platform drag
 * carrying the file URL plus a private mark naming the box it came from:
 * another box moves the file (reading our own drag's file and mark from
 * fileOps), any other application sees a copy offered, which is what file
 * managers expect (PLAN.md 5.5). The drag is started by fileOps once the
 * pointer has moved eight pixels from the press, and fileOps owns it, so
 * this item may be destroyed while the drag runs; before 30/11/2026 the drag
 * belonged to this item and a box rebuilt during a drag crashed the program
 * (PLAN.md section 13, phase 16). A right click asks the window for the file
 * menu at the pointer.
 * </remarks>
 */
import QtQuick
import QtQuick.Window

Item {
    id: icon

    required property int index
    required property string name
    required property string path
    required property bool isDir
    /** <summary>Icon theme name for the entry's type, fed to the theme image provider; never a path.</summary> */
    required property string iconName
    /** <summary>The FolderModel this is a row of, for open().</summary> */
    required property var folderModel
    /** <summary>IconGrid::padding, matching the layout.</summary> */
    readonly property int cellPadding: 12
    /** <summary>Identifier of the box this file is shown in, carried in the drag so a drop on the same box is ignored.</summary> */
    required property int boxId
    /** <summary>Font family for the name, following the box's title font (PLAN.md 11.2).</summary> */
    property string labelFamily: Qt.application.font.family

    Image {
        id: image
        anchors.top: parent.top
        anchors.topMargin: icon.cellPadding
        anchors.horizontalCenter: parent.horizontalCenter
        width: boxModel.iconSize
        height: boxModel.iconSize
        sourceSize.width: boxModel.iconSize
        sourceSize.height: boxModel.iconSize
        source: "image://theme/" + icon.iconName
        // Synchronous on purpose: the theme provider calls QIcon, which must
        // run on the main thread with the platform theme. An icon lookup is
        // quick and the folders are small.
        asynchronous: false
        smooth: true
    }

    Text {
        anchors.top: image.bottom
        anchors.topMargin: 2
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 4
        anchors.rightMargin: 4
        horizontalAlignment: Text.AlignHCenter
        maximumLineCount: 2
        wrapMode: Text.WrapAnywhere
        elide: Text.ElideMiddle
        color: "white"
        font.family: icon.labelFamily
        font.pixelSize: 12
        style: Text.Outline
        styleColor: Qt.rgba(0, 0, 0, 0.6)
        text: icon.name
    }

    /** <summary>The icon as last grabbed at a press, handed to the drag to show under the pointer; empty until the grab finishes.</summary> */
    property var dragImage: undefined
    /** <summary>Where the left press went down, in this item's coordinates, to tell a drag from a click.</summary> */
    property point pressPoint: Qt.point(0, 0)
    /** <summary>True once this press has started a drag, so one press starts one drag.</summary> */
    property bool dragStarted: false

    // The drag itself is started and owned by fileOps, not by this item, so
    // it outlives this delegate if the box rebuilds while it runs (crash
    // during quick drags, 30/11/2026, PLAN.md section 13, phase 16).
    MouseArea {
        id: dragArea
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onPressed: mouse => {
            if (mouse.button === Qt.LeftButton) {
                icon.pressPoint = Qt.point(mouse.x, mouse.y);
                icon.dragStarted = false;
                icon.grabToImage(result => { icon.dragImage = result.image; }, Qt.size(icon.width, icon.height));
            }
        }
        onPositionChanged: mouse => {
            if (!(mouse.buttons & Qt.LeftButton) || icon.dragStarted)
                return;
            const dx = mouse.x - icon.pressPoint.x;
            const dy = mouse.y - icon.pressPoint.y;
            // Eight pixels, so a slightly unsteady click is not a drag.
            if (dx * dx + dy * dy >= 64) {
                icon.dragStarted = true;
                fileOps.startDrag(icon.path, icon.boxId, icon.dragImage);
            }
        }
        onReleased: icon.dragStarted = false
        onClicked: mouse => {
            if (mouse.button === Qt.RightButton) {
                const p = icon.mapToItem(null, mouse.x, mouse.y);
                icon.Window.window.showFileMenu(icon.path, icon.isDir, p.x, p.y);
            }
        }
        onDoubleClicked: mouse => {
            if (mouse.button === Qt.LeftButton)
                fileOps.openPath(icon.path);
        }
    }
}

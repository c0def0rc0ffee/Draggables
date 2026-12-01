/**
 * <summary>
 * The phase 0 proof surface: a full screen layer surface with two draggable
 * boxes on it, the input region cut to the boxes, and a drop target in each.
 * </summary>
 * <remarks>
 * Proves the three unknowns in PLAN.md section 9: the bottom layer, clicks
 * falling through between the boxes, and drag and drop into a layer surface.
 * It prints the number of URLs dropped and their scheme, never their paths,
 * so the log carries no file names from this machine. The menu is drawn
 * inside the surface (Popup.Item), the approach Wobbledock settled on, so
 * this proof does not reopen that question; its rectangle joins the input
 * region while it is open. A "drag me out" token in each box starts a drag
 * to another application, since phase 3 depends on that working from a
 * surface with no keyboard focus. Escape and typing never reach this
 * surface, by design, so the menu closes by clicking elsewhere on a box.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Window
import org.kde.layershell as LayerShell
import DraggablesPhase0

Window {
    id: root

    /** <summary>Height of the strip kept in the input region when keepStrip is set.</summary> */
    readonly property int stripHeight: 6
    /** <summary>Milliseconds since the epoch when the menu last opened, to time how long it stayed up.</summary> */
    property double menuOpenedAt: 0
    /** <summary>Mask apply count when the current box drag began, so dragEnd can print the count for that drag alone.</summary> */
    property int appliesAtDragStart: 0
    /** <summary>Number of times a box was moved, counted for the report.</summary> */
    property int moves: 0

    width: Screen.width
    height: Screen.height
    color: "transparent"
    visible: true

    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom
                              | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.layer: layerName === "top" ? LayerShell.Window.LayerTop
                           : layerName === "background" ? LayerShell.Window.LayerBackground
                           : LayerShell.Window.LayerBottom
    LayerShell.Window.exclusionZone: 0
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "draggables-phase0"

    onWidthChanged: console.info("PHASE0 surface=" + root.width + "x" + root.height)
    onHeightChanged: console.info("PHASE0 surface=" + root.width + "x" + root.height)
    // The first binding of the mask ran before the boxes and menu existed
    // and so changed nothing; set it once everything is there.
    Component.onCompleted: root.refreshMask()

    /**
     * <summary>Prints one line summing up the state.</summary>
     * <param name="why">Short label saying what triggered the report.</param>
     */
    function report(why) {
        console.info("PHASE0 report=" + why + " surface=" + root.width + "x" + root.height
                     + " screen=" + Screen.width + "x" + Screen.height
                     + " maskApplies=" + mask.applyCount + " moves=" + root.moves
                     + " boxA=" + boxA.x + "," + boxA.y + " boxB=" + boxB.x + "," + boxB.y);
    }

    /**
     * <summary>The rectangles that take input: both boxes, plus the strip if asked for.</summary>
     * <returns>A list of rects in window coordinates.</returns>
     */
    function inputRects() {
        // Bindings are first evaluated before the boxes exist; an empty list
        // is InputMask's "not ready yet" and changes nothing.
        if (!boxA || !boxB || !menu)
            return [];
        const rects = [Qt.rect(boxA.x, boxA.y, boxA.width, boxA.height),
                       Qt.rect(boxB.x, boxB.y, boxB.width, boxB.height)];
        if (keepStrip)
            rects.push(Qt.rect(0, 0, root.width, root.stripHeight));
        // An open menu drawn inside the surface must take input too, or its
        // items outside a box fall through to the desktop. The product has
        // the same constraint.
        if (menu.visible) {
            const p = menu.parent ? menu.parent.mapToItem(null, menu.x, menu.y) : Qt.point(menu.x, menu.y);
            rects.push(Qt.rect(p.x, p.y, menu.width, menu.height));
        }
        return rects;
    }

    /** <summary>Recomputes the input region. Called from every change that moves a rectangle.</summary> */
    function refreshMask() {
        mask.rects = root.inputRects();
    }

    // Compositor latency is not measured here: InputMask counts the calls to
    // setMask, which happen synchronously inside the position change, and the
    // count per drag is printed at dragEnd. Phase 1 measures what the
    // compositor does with them.
    InputMask {
        id: mask
        window: root
        rects: root.inputRects()
    }

    // The strip is drawn faintly so the person at the desk can see where it is.
    Rectangle {
        visible: keepStrip
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: root.stripHeight
        color: "#553daee9"

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            onClicked: mouse => {
                console.info("PHASE0 rightclick=strip");
                menu.popup(parent, mouse.x, root.stripHeight);
            }
        }
    }

    component ProofBox: Rectangle {
        id: box

        /** <summary>Letter printed in the log for this box.</summary> */
        required property string name
        /** <summary>Fill colour of the body.</summary> */
        required property color tint

        width: 360
        height: 240
        radius: 10
        color: Qt.rgba(tint.r, tint.g, tint.b, 0.35)
        border.color: Qt.rgba(tint.r, tint.g, tint.b, 0.8)

        onXChanged: root.refreshMask()
        onYChanged: root.refreshMask()

        Rectangle {
            id: title
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 32
            radius: 10
            color: Qt.rgba(box.tint.r, box.tint.g, box.tint.b, 0.7)

            Text {
                anchors.centerIn: parent
                color: "white"
                font.bold: true
                text: "Draggables phase 0, box " + box.name + ": drag me, drop a file, right click"
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                drag.target: box
                drag.axis: Drag.XAndYAxis
                drag.minimumX: 0
                drag.minimumY: 0
                drag.maximumX: root.width - box.width
                drag.maximumY: root.height - box.height
                onPressed: mouse => {
                    if (mouse.button === Qt.LeftButton) {
                        root.appliesAtDragStart = mask.applyCount;
                        console.info("PHASE0 dragStart box=" + box.name);
                    }
                }
                onReleased: mouse => {
                    if (mouse.button === Qt.LeftButton) {
                        root.moves += 1;
                        console.info("PHASE0 dragEnd box=" + box.name + " at=" + box.x + "," + box.y
                                     + " maskAppliesThisDrag=" + (mask.applyCount - root.appliesAtDragStart));
                    }
                }
                onClicked: mouse => {
                    if (mouse.button === Qt.RightButton) {
                        console.info("PHASE0 rightclick=box" + box.name);
                        menu.popup(box, mouse.x, mouse.y);
                    }
                }
            }
        }

        Text {
            id: body
            anchors.centerIn: parent
            anchors.verticalCenterOffset: title.height / 2
            color: "white"
            horizontalAlignment: Text.AlignHCenter
            text: "drop a file here"
        }

        // A pretend file that can be dragged OUT of the box to another
        // application, to show whether Qt can start a drag from a surface
        // with no keyboard focus. The URL is a temporary file made by main.cpp.
        // Positioned by x and y rather than anchors, because an anchored item
        // cannot be a drag target, and raised above the body click area that
        // is declared after it, which would otherwise take the press first.
        Rectangle {
            id: token
            x: 12
            y: parent.height - height - 12
            z: 1
            width: 150
            height: 36
            radius: 6
            color: "#cc2a2e32"
            border.color: "white"

            Drag.active: tokenArea.drag.active
            Drag.dragType: Drag.Automatic
            Drag.supportedActions: Qt.CopyAction
            Drag.mimeData: ({ "text/uri-list": dragOutUrl })
            Drag.onDragStarted: console.info("PHASE0 dragOut=started box=" + box.name)
            Drag.onDragFinished: action => console.info("PHASE0 dragOut=finished box=" + box.name + " action=" + action)

            Text {
                anchors.centerIn: parent
                color: "white"
                text: "drag me out"
            }

            MouseArea {
                id: tokenArea
                anchors.fill: parent
                drag.target: token
                onPressed: token.grabToImage(result => { token.Drag.imageSource = result.url; })
                onReleased: { token.x = 12; token.y = token.parent.height - token.height - 12; }
            }
        }

        MouseArea {
            anchors.top: title.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            onClicked: console.info("PHASE0 click=box" + box.name + "-body")
        }

        DropArea {
            anchors.fill: parent
            onEntered: drag => {
                console.info("PHASE0 dropEntered box=" + box.name + " hasUrls=" + drag.hasUrls
                             + " formats=" + drag.formats.length + " proposed=" + drag.proposedAction
                             + " supported=" + drag.supportedActions);
                body.text = "release to drop";
                drag.accept();
            }
            onExited: body.text = "drop a file here"
            onDropped: drop => {
                let local = 0, remote = 0;
                for (const u of drop.urls) {
                    if (String(u).startsWith("file:"))
                        ++local;
                    else
                        ++remote;
                }
                console.info("PHASE0 dropped box=" + box.name + " urls=" + drop.urls.length
                             + " local=" + local + " remote=" + remote + " action=" + drop.action);
                body.text = "got " + drop.urls.length + " item(s)";
                drop.accept();
            }
        }
    }

    ProofBox {
        id: boxA
        name: "A"
        tint: "#3daee9"
        x: 120
        y: 120
    }

    ProofBox {
        id: boxB
        name: "B"
        tint: "#e9a83d"
        x: 620
        y: 420
    }

    Menu {
        id: menu
        popupType: Popup.Item
        onOpened: {
            root.menuOpenedAt = Date.now();
            root.refreshMask();
            console.info("PHASE0 menu=opened");
        }
        onClosed: {
            root.refreshMask();
            console.info("PHASE0 menu=closed afterMs=" + (Date.now() - root.menuOpenedAt));
        }
        MenuItem {
            text: "Report"
            onTriggered: root.report("menu")
        }
        MenuItem {
            text: "Quit"
            onTriggered: {
                console.info("PHASE0 menu=quit-triggered");
                Qt.quit();
            }
        }
    }

    Timer {
        interval: 2500
        running: true
        onTriggered: root.report("startup")
    }

    Timer {
        interval: Math.max(1, autoQuitSeconds) * 1000
        running: autoQuitSeconds > 0
        onTriggered: {
            root.report("autoquit");
            Qt.quit();
        }
    }
}

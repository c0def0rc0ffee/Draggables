/**
 * <summary>
 * The settings window: the look every box has by default, one box's own
 * look, what hiding takes with it, starting at login, and about, each a
 * section chosen from a list down the left.
 * </summary>
 * <remarks>
 * Laid out as Wobbledock's settings window is (PLAN.md section 14, phase
 * 18): a list of sections with a picture and a name each, and beside it a
 * line saying changes are saved at once, the section's name as a heading,
 * the section in framed group boxes, and Open settings file and Close at
 * the foot, always in view. The list is one stop for the Tab key and the
 * up and down arrows move through it; a screen reader hears it as page
 * tabs, and each section as a named pane. Escape closes the window, and
 * Control with Page Down, Page Up or Tab moves between sections from
 * anywhere. A control that takes the keyboard is scrolled into view.
 *
 * An ordinary window, not drawn on the surface, so it gets the keyboard and
 * the desktop's own dialogs without the layer surface being involved. The
 * looks are edited through the box model, by LookEditor below: Appearance
 * writes boxModel.defaults, Boxes writes the chosen box's own look with
 * setLook. A box that follows the defaults has no look of its own;
 * unticking Follow copies the resolved values into the box so the controls
 * then edit the box alone, and ticking it again clears them. Every change
 * is applied at once and the settings file is written by BoxSettings on the
 * model's looksChanged. Colours are chosen with Qt's own colour dialog
 * rather than the platform's, so it behaves the same on every desktop.
 * Hiding is PLAN.md section 13, phase 14; New box sends the tray menu's
 * command (commands.newBoxRequested), and the start tick writes the same
 * setting as the settings file's startWithSession, which main.cpp follows.
 * About also holds the Updates box (PLAN.md section 17.3), which reads the
 * context property "updater" and is hidden when main.cpp made none.
 * </remarks>
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

ApplicationWindow {
    id: win

    /** <summary>The box chosen in the Boxes section, or 0 when there is none.</summary> */
    property int chosenBoxId: 0
    /** <summary>Plasma's panels as last read for the hiding list: maps with id, screen, location and hiding. Read when the window opens, not live.</summary> */
    property var panelList: []
    /** <summary>The look editor the colour dialog is choosing for.</summary> */
    property var pickingEditor: null
    /** <summary>Which colour the dialog is choosing: "bodyColour", "titleColour" or "borderColour".</summary> */
    property string pickingKey: ""

    title: "Draggables Settings"
    width: 820
    height: 640
    minimumWidth: 680
    minimumHeight: 420

    /**
     * <summary>Shows the window: Appearance for the defaults, or Boxes with one box chosen. Named apart from the window's own show() so neither hides the other.</summary>
     * <param name="boxId">A box id for that box in the Boxes section, or 0 for Appearance.</param>
     */
    function showPage(boxId) {
        win.panelList = plasmaDesktop.panels();
        if (boxId !== 0) {
            win.chosenBoxId = boxId;
            tabs.currentIndex = 1;
        } else {
            tabs.currentIndex = 0;
        }
        win.pickBox();
        win.visible = true;
        win.raise();
        win.requestActivate();
        defaultsEditor.load();
        boxEditor.load();
        tabs.forceActiveFocus();
    }

    /**
     * <summary>Keeps the Boxes section on a box that exists.</summary>
     * <remarks>A chosen box that has gone (removed, or renumbered by a reload of the file) gives way to the first box, or to none when there are no boxes; the chooser is then set to match, since a box stops following its binding once a choice has been made in it.</remarks>
     */
    function pickBox() {
        if (win.chosenBoxId === 0 || !boxModel.hasBox(win.chosenBoxId))
            win.chosenBoxId = boxChooser.count > 0 ? boxChooser.valueAt(0) : 0;
        boxChooser.currentIndex = boxChooser.indexOfValue(win.chosenBoxId);
    }

    /**
     * <summary>Shows the window on its About section, where a newer version is offered. For the tray menu's update item.</summary>
     */
    function showAbout() {
        win.showPage(0);
        win.showTab(3);
    }

    /**
     * <summary>Shows a section and puts the keyboard on the list of sections.</summary>
     * <param name="index">The section, from 0.</param>
     * <remarks>Used by the section shortcuts. Without moving the keyboard, a control on the section being hidden would lose it to nothing, and a screen reader would not say which section is now showing.</remarks>
     */
    function showTab(index) {
        tabs.currentIndex = index;
        tabs.forceActiveFocus();
    }

    /**
     * <summary>Opens the colour dialog for one colour of one look editor.</summary>
     * <param name="editor">The LookEditor whose colour is being chosen.</param>
     * <param name="key">"bodyColour", "titleColour" or "borderColour".</param>
     */
    function pickColour(editor, key) {
        win.pickingEditor = editor;
        win.pickingKey = key;
        colourDialog.selectedColor = editor.shown[key];
        colourDialog.open();
    }

    /**
     * <summary>Scrolls the section so a control that has taken the keyboard is in view.</summary>
     * <param name="item">The item with the keyboard; anything outside a section's scrolling pane is left alone.</param>
     */
    function reveal(item) {
        if (!item)
            return;
        let view = null;
        for (let p = item.parent; p; p = p.parent) {
            if (p.objectName === "settingsPage") {
                view = p;
                break;
            }
        }
        const flick = view ? view.contentItem : null;
        if (!flick || !flick.contentItem)
            return;
        const top = item.mapToItem(flick.contentItem, 0, 0).y - 8;
        const bottom = top + item.height + 16;
        if (top < flick.contentY)
            flick.contentY = Math.max(0, top);
        else if (bottom > flick.contentY + flick.height)
            flick.contentY = Math.max(0, bottom - flick.height);
    }

    onActiveFocusItemChanged: reveal(activeFocusItem)

    /** <summary>Escape, or the desktop's close shortcut, closes the window; not while the colour dialog or a list is open, so Escape there closes only that.</summary> */
    Shortcut {
        sequences: [StandardKey.Cancel, StandardKey.Close]
        enabled: !colourDialog.visible && !boxChooser.popup.visible && !defaultsEditor.popupOpen && !boxEditor.popupOpen
        onActivated: win.close()
    }
    /** <summary>Control and Page Down, or Control and Tab, goes to the next section, round to the first.</summary> */
    Shortcut {
        sequences: [StandardKey.NextChild, "Ctrl+PgDown"]
        onActivated: win.showTab((tabs.currentIndex + 1) % tabs.count)
    }
    /** <summary>Control and Page Up, or Control, Shift and Tab, goes to the section before, round to the last.</summary> */
    Shortcut {
        sequences: [StandardKey.PreviousChild, "Ctrl+PgUp"]
        onActivated: win.showTab((tabs.currentIndex + tabs.count - 1) % tabs.count)
    }

    /** <summary>Qt's own colour dialog, shared by both look editors; pickColour says which colour of which editor it is choosing.</summary> */
    ColorDialog {
        id: colourDialog
        options: ColorDialog.DontUseNativeDialog
        onAccepted: if (win.pickingEditor) win.pickingEditor.setColour(win.pickingKey, selectedColor)
    }

    /** <summary>Refills the window when the model changes behind it.</summary> */
    // Refill when the model changes behind the window: a hand edit of the
    // file (looksChanged, and modelReset when the boxes were replaced) or a
    // box added or removed from its menu (countChanged).
    Connections {
        target: boxModel
        function onLooksChanged() { win.refill(); }
        function onCountChanged() { win.refill(); }
        function onModelReset() { win.refill(); }
    }

    /** <summary>Puts the box chooser and both look editors right after the model changed behind the window; nothing while the window is shut or an editor is writing.</summary> */
    function refill() {
        if (!win.visible || defaultsEditor.loading || boxEditor.loading)
            return;
        win.pickBox();
        defaultsEditor.load();
        boxEditor.load();
    }

    /**
     * <summary>A colour shown as a swatch with its value written beside it.</summary>
     * <remarks>Both are left out for a screen reader: the Choose button beside them gives the value in its description. Dimmed with the greyed controls while a box follows the defaults, so it does not look editable.</remarks>
     */
    component ColourSwatch: RowLayout {
        /** <summary>The colour as "#rrggbb", or empty when there is none.</summary> */
        property string colour: ""
        /** <summary>Whether to draw the swatch faded.</summary> */
        property bool dimmed: false

        spacing: 8

        Rectangle {
            implicitWidth: 40
            implicitHeight: 24
            radius: 4
            color: parent.colour !== "" ? parent.colour : "transparent"
            border.color: palette.windowText
            opacity: parent.dimmed ? 0.5 : 1
            Accessible.ignored: true
        }
        Label {
            text: parent.colour !== "" ? parent.colour : "Not set"
            Accessible.ignored: true
        }
    }

    /**
     * <summary>The controls for one look: Colours, Border and Title font (with the bar height), each a group box.</summary>
     * <remarks>
     * Used twice, for the defaults (boxId 0) and for the box chosen in the
     * Boxes section. For a box it begins with Follow the appearance
     * defaults, and the group boxes grey out while it is ticked. load fills
     * the controls from the model; the loading flag stops that refill
     * writing back. A font family the system list does not know is added to
     * the list for the session, so an uninstalled or hand typed family is
     * kept rather than dropped on the first edit.
     * </remarks>
     */
    component LookEditor: ColumnLayout {
        id: editor

        /** <summary>The box whose look this edits, or 0 for the defaults.</summary> */
        property int boxId: 0
        /** <summary>True while the controls are being filled from the model, so their change handlers write nothing.</summary> */
        property bool loading: false
        /** <summary>The look the controls show: the defaults, or the box's resolved look.</summary> */
        property var shown: ({})
        /** <summary>Whether the controls edit anything: always for the defaults, for a box only while it has its own look.</summary> */
        readonly property bool editable: boxId === 0 || !follow.checked
        /** <summary>Whether this editor's font list is open, so Escape closes the list and not the window.</summary> */
        readonly property bool popupOpen: fontFamily.popup.visible

        spacing: 12
        onBoxIdChanged: load()

        /**
         * <summary>The look for this editor, resolved.</summary>
         * <returns>boxModel.defaults for the defaults; for a box, its own fields over the defaults. A box always gets a fontFamily, boxModel.systemFont when neither names one, since the defaults leave the key out for the system font.</returns>
         */
        function resolvedLook() {
            const d = boxModel.defaults;
            if (editor.boxId === 0 || !boxModel.hasBox(editor.boxId))
                return d;
            const own = boxModel.look(editor.boxId);
            const r = {};
            for (const k in d)
                r[k] = (k in own) ? own[k] : d[k];
            r.fontFamily = own.fontFamily || d.fontFamily || boxModel.systemFont;
            return r;
        }

        /** <summary>Fills the controls from the model.</summary> */
        function load() {
            editor.loading = true;
            editor.shown = editor.resolvedLook();
            follow.checked = editor.boxId !== 0 && Object.keys(boxModel.look(editor.boxId)).length === 0;
            bodyOpacity.value = editor.shown.bodyOpacity;
            titleOpacity.value = editor.shown.titleOpacity;
            // The system font is the list's first entry, not a family in it.
            const fam = editor.shown.fontFamily === boxModel.systemFont ? "" : editor.shown.fontFamily || "";
            let idx = fontFamily.model.indexOf(fam);
            if (idx < 0 && fam !== "") {
                fontFamily.model = fontFamily.model.concat([fam]);
                idx = fontFamily.model.length - 1;
            }
            fontFamily.currentIndex = idx < 0 ? 0 : idx;
            fontSize.value = editor.shown.fontSize;
            fontBold.checked = editor.shown.fontBold;
            borderOpacity.value = editor.shown.borderOpacity;
            borderWidth.value = editor.shown.borderWidth;
            titleHeight.value = editor.shown.titleHeight;
            editor.loading = false;
        }

        /**
         * <summary>Writes the controls' values to the model.</summary>
         * <remarks>Does nothing while loading, with no box chosen, or for a box that follows the defaults.</remarks>
         */
        function apply() {
            if (editor.loading || !editor.editable)
                return;
            if (editor.boxId !== 0 && !boxModel.hasBox(editor.boxId))
                return;
            const look = {
                bodyColour: editor.shown.bodyColour,
                bodyOpacity: bodyOpacity.value,
                titleColour: editor.shown.titleColour,
                titleOpacity: titleOpacity.value,
                // Said outright for a box, or it would follow the default's font.
                fontFamily: fontFamily.currentIndex !== 0 ? fontFamily.currentText : editor.boxId !== 0 ? boxModel.systemFont : "",
                fontSize: fontSize.value,
                fontBold: fontBold.checked,
                borderColour: editor.shown.borderColour,
                borderOpacity: borderOpacity.value,
                borderWidth: borderWidth.value,
                titleHeight: titleHeight.value
            };
            if (look.fontFamily === "")
                delete look.fontFamily;
            if (editor.boxId === 0)
                boxModel.defaults = look;
            else
                boxModel.setLook(editor.boxId, look);
        }

        /**
         * <summary>Stores a colour picked in the dialog and applies it.</summary>
         * <param name="key">"bodyColour", "titleColour" or "borderColour".</param>
         * <param name="colour">The chosen colour.</param>
         */
        function setColour(key, colour) {
            const s = Object.assign({}, editor.shown);
            // Rebuilt opaque, so a colour with an alpha channel ("#aarrggbb")
            // cannot be cut into the wrong "#rrggbb".
            s[key] = Qt.rgba(colour.r, colour.g, colour.b, 1).toString();
            editor.shown = s;
            editor.apply();
        }

        CheckBox {
            id: follow
            text: "Follow the appearance defaults"
            visible: editor.boxId !== 0
            Accessible.description: "Ticked, this box takes its look from the Appearance section. Unticked, it keeps its own look, starting from the defaults."
            onToggled: {
                if (editor.loading)
                    return;
                if (checked)
                    boxModel.setLook(editor.boxId, {});
                else
                    boxModel.setLook(editor.boxId, editor.resolvedLook());
                editor.load();
            }
        }

        Label {
            visible: editor.boxId !== 0 && !editor.editable
            text: "This box follows the appearance defaults. Untick Follow the appearance defaults to change its look here."
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        GroupBox {
            title: "Colours"
            enabled: editor.editable
            Layout.fillWidth: true

            GridLayout {
                anchors.fill: parent
                columns: 3
                columnSpacing: 12
                rowSpacing: 8

                Label {
                    text: "Body colour:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                ColourSwatch {
                    colour: editor.shown.bodyColour || ""
                    dimmed: !editor.editable
                }
                Button {
                    text: "Choose..."
                    Accessible.name: "Choose the body colour"
                    Accessible.description: "Now " + (editor.shown.bodyColour || "not set")
                    onClicked: win.pickColour(editor, "bodyColour")
                }

                Label {
                    text: "Body opacity:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: bodyOpacity
                    Accessible.name: "Body opacity"
                    // The slider runs 0 to 1; a screen reader is given the percentage too.
                    Accessible.description: Math.round(value * 100) + " percent"
                    Layout.fillWidth: true
                    from: 0; to: 1; stepSize: 0.05
                    snapMode: Slider.SnapAlways
                    onMoved: editor.apply()
                }
                Label {
                    text: Math.round(bodyOpacity.value * 100) + " %"
                    // The slider gives its own value to a screen reader.
                    Accessible.ignored: true
                    Layout.minimumWidth: 60
                }

                Label {
                    text: "Title bar colour:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                ColourSwatch {
                    colour: editor.shown.titleColour || ""
                    dimmed: !editor.editable
                }
                Button {
                    text: "Choose..."
                    Accessible.name: "Choose the title bar colour"
                    Accessible.description: "Now " + (editor.shown.titleColour || "not set")
                    onClicked: win.pickColour(editor, "titleColour")
                }

                Label {
                    text: "Title bar opacity:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: titleOpacity
                    Accessible.name: "Title bar opacity"
                    // The slider runs 0 to 1; a screen reader is given the percentage too.
                    Accessible.description: Math.round(value * 100) + " percent"
                    Layout.fillWidth: true
                    from: 0; to: 1; stepSize: 0.05
                    snapMode: Slider.SnapAlways
                    onMoved: editor.apply()
                }
                Label {
                    text: Math.round(titleOpacity.value * 100) + " %"
                    Accessible.ignored: true
                    Layout.minimumWidth: 60
                }
            }
        }

        // The border round the whole box (PLAN.md section 15.2).
        GroupBox {
            title: "Border"
            enabled: editor.editable
            Layout.fillWidth: true

            GridLayout {
                anchors.fill: parent
                columns: 3
                columnSpacing: 12
                rowSpacing: 8

                Label {
                    text: "Colour:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                ColourSwatch {
                    colour: editor.shown.borderColour || ""
                    dimmed: !editor.editable
                }
                Button {
                    text: "Choose..."
                    Accessible.name: "Choose the border colour"
                    Accessible.description: "Now " + (editor.shown.borderColour || "not set")
                    onClicked: win.pickColour(editor, "borderColour")
                }

                Label {
                    text: "Opacity:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: borderOpacity
                    Accessible.name: "Border opacity"
                    // The slider runs 0 to 1; a screen reader is given the percentage too.
                    Accessible.description: Math.round(value * 100) + " percent"
                    Layout.fillWidth: true
                    from: 0; to: 1; stepSize: 0.05
                    snapMode: Slider.SnapAlways
                    onMoved: editor.apply()
                }
                Label {
                    text: Math.round(borderOpacity.value * 100) + " %"
                    // The slider gives its own value to a screen reader.
                    Accessible.ignored: true
                    Layout.minimumWidth: 60
                }

                Label {
                    text: "Width:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: borderWidth
                    Accessible.name: "Border width in pixels"
                    Accessible.description: "0 draws no border."
                    Layout.fillWidth: true
                    from: 0; to: 8; stepSize: 1
                    snapMode: Slider.SnapAlways
                    onMoved: editor.apply()
                }
                Label {
                    text: borderWidth.value === 0 ? "None" : Math.round(borderWidth.value) + (borderWidth.value === 1 ? " pixel" : " pixels")
                    Accessible.ignored: true
                    Layout.minimumWidth: 60
                }
            }
        }

        GroupBox {
            title: "Title font"
            enabled: editor.editable
            Layout.fillWidth: true

            GridLayout {
                anchors.fill: parent
                columns: 2
                columnSpacing: 12
                rowSpacing: 8

                Label {
                    text: "Family:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                ComboBox {
                    id: fontFamily
                    Accessible.name: "Title font family"
                    Layout.fillWidth: true
                    model: ["System font"].concat(Qt.fontFamilies())
                    onActivated: editor.apply()
                }

                Label {
                    text: "Size:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                RowLayout {
                    spacing: 12
                    SpinBox {
                        id: fontSize
                        Accessible.name: "Title font size in points"
                        from: 6; to: 72
                        onValueModified: editor.apply()
                    }
                    CheckBox {
                        id: fontBold
                        text: "Bold"
                        onToggled: editor.apply()
                    }
                }

                // The bar's height (PLAN.md section 15.3); a box too short for a
                // taller bar grows to fit from its top edge.
                Label {
                    text: "Bar height:"
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                RowLayout {
                    spacing: 12
                    Layout.fillWidth: true
                    Slider {
                        id: titleHeight
                        Accessible.name: "Title bar height in pixels"
                        Accessible.description: "A box too short for a taller bar grows to fit, from its top edge."
                        Layout.fillWidth: true
                        from: 24; to: 96; stepSize: 1
                        snapMode: Slider.SnapAlways
                        onMoved: editor.apply()
                    }
                    Label {
                        text: Math.round(titleHeight.value) + " pixels"
                        // The slider gives its own value to a screen reader.
                        Accessible.ignored: true
                        Layout.minimumWidth: 60
                    }
                }

                Label {
                    text: "The file names under the icons follow the title font."
                    wrapMode: Text.WordWrap
                    Layout.columnSpan: 2
                    Layout.fillWidth: true
                }
            }
        }
    }

    // Everything the window shows: the list of sections down the left, and
    // beside it the line about saving, the section showing, and the buttons.
    RowLayout {
        anchors.fill: parent
        spacing: 0

        // The list of sections, on a panel of its own down the left. A pane,
        // so the style draws it in the theme's own colours, light or dark.
        Pane {
            Layout.fillHeight: true
            Layout.preferredWidth: 220
            padding: 0

            // The panel's edge: a thin line in the theme's own colour.
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: win.palette.mid
            }

            /**
             * <summary>The sections, each with a picture and a name. Choosing one shows its settings beside the list.</summary>
             * <remarks>
             * One stop for the Tab key; the up and down arrows then move
             * between the sections, and the section follows at once. For a
             * screen reader it is a list of page tabs, each saying whether
             * it is the one showing. The pictures are the desktop's own,
             * from its icon theme.
             * </remarks>
             */
            ListView {
                id: tabs
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: newBoxButton.top
                anchors.margins: 10
                spacing: 4
                interactive: false
                activeFocusOnTab: true
                keyNavigationEnabled: true
                highlightMoveDuration: 0
                Accessible.role: Accessible.PageTabList
                Accessible.name: "Sections"
                Accessible.description: "Up and down arrows move between the sections. Control and Page Down or Page Up do too, from anywhere in the window."
                model: [{
                        "name": "Appearance",
                        "icon": "preferences-desktop-theme"
                    }, {
                        "name": "Boxes",
                        "icon": "folder"
                    }, {
                        "name": "Hiding and starting",
                        "icon": "view-hidden"
                    }, {
                        "name": "About",
                        "icon": "help-about"
                    }]

                // One section: its picture and its name, marked when it is
                // the one showing, and outlined when the list has the keyboard.
                delegate: ItemDelegate {
                    required property int index
                    required property var modelData

                    /** <summary>Whether this is the section showing.</summary> */
                    readonly property bool current: ListView.isCurrentItem
                    /** <summary>The theme's text colour, from which the marks below are drawn.</summary> */
                    readonly property color ink: palette.windowText

                    width: ListView.view.width
                    // Grows with the text size, never below 44 pixels.
                    height: Math.max(44, implicitHeight)
                    text: modelData.name
                    icon.name: modelData.icon
                    icon.width: 28
                    icon.height: 28
                    // The section showing is marked by a shade, bold text in
                    // the ordinary text colour, and a bar at its left edge in
                    // that colour, not by the theme's highlight, as in
                    // Wobbledock's window, whose review found the highlight's
                    // white on light blue too faint to read.
                    font.bold: current
                    leftPadding: 14
                    // The list takes the keyboard, not each row.
                    focusPolicy: Qt.NoFocus
                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData.name
                    Accessible.selected: current
                    // Told to a screen reader as focused while the list has the
                    // keyboard, so that moving with the arrows is announced.
                    Accessible.focusable: true
                    Accessible.focused: current && tabs.activeFocus
                    /** <summary>Shows this section and puts the keyboard on the list.</summary> */
                    onClicked: win.showTab(index)

                    background: Rectangle {
                        radius: 6
                        color: Qt.rgba(parent.ink.r, parent.ink.g, parent.ink.b, parent.current ? 0.12 : parent.hovered ? 0.06 : 0)

                        // The bar at the left edge of the section showing.
                        Rectangle {
                            visible: parent.parent.current
                            x: 3
                            anchors.verticalCenter: parent.verticalCenter
                            width: 4
                            height: parent.height - 16
                            radius: 2
                            color: parent.parent.ink
                        }
                    }

                    // The keyboard's place: an outline in the text colour round
                    // the section showing, while the list has the keyboard.
                    Rectangle {
                        anchors.fill: parent
                        visible: tabs.activeFocus && parent.current
                        color: "transparent"
                        border.width: 2
                        border.color: parent.ink
                        radius: 6
                    }
                }
            }

            // Makes a box as the tray menu's New box does, near the middle of
            // the screen with its title ready to type. At the foot of the
            // list, as Wobbledock has Add a dock there; after the list in the
            // file, so the keyboard and a screen reader meet it after the list.
            Button {
                id: newBoxButton
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 10
                text: "New box"
                icon.name: "list-add"
                Accessible.description: "Makes a box near the middle of the screen, with a new folder of its own, and starts renaming it."
                onClicked: commands.newBoxRequested()
            }
        }

        // Beside the list: the line about saving, the section heading, the
        // section showing, and the buttons. On a pane, as the list is, so
        // the style draws the whole window in the theme's own colours.
        Pane {
            Layout.fillWidth: true
            Layout.fillHeight: true
            padding: 18

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                Label {
                    // Said before anything is touched, because a box changes
                    // at the first move of a slider.
                    text: "Changes take effect straight away and are saved as you make them."
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                // The name of the section showing, as a heading above it.
                Label {
                    text: tabs.model[tabs.currentIndex].name
                    font.bold: true
                    font.pointSize: Application.font.pointSize * 1.4
                    Accessible.role: Accessible.Heading
                    Layout.topMargin: 4
                }

                // The section showing. Only it is in the Tab key's round, since
                // the others are hidden.
                StackLayout {
                    currentIndex: tabs.currentIndex
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    // The Appearance section: the look every box has unless it
                    // has its own.
                    ScrollView {
                        /** <summary>Marks a section's scrolling page, for reveal().</summary> */
                        objectName: "settingsPage"
                        // Qt has no role for a tab's panel; a named pane is the nearest.
                        Accessible.role: Accessible.Pane
                        Accessible.name: "Appearance"
                        clip: true
                        contentWidth: availableWidth

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.topMargin: 12
                            spacing: 12

                            Label {
                                text: "The look every box has, unless it is given its own in the Boxes section."
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                            LookEditor {
                                id: defaultsEditor
                                boxId: 0
                                Layout.fillWidth: true
                            }
                        }
                    }

                    // The Boxes section: one box's own look, chosen from the boxes
                    // by title.
                    ScrollView {
                        objectName: "settingsPage"
                        Accessible.role: Accessible.Pane
                        Accessible.name: "Boxes"
                        clip: true
                        contentWidth: availableWidth

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.topMargin: 12
                            spacing: 12

                            RowLayout {
                                spacing: 12
                                visible: boxChooser.count > 0
                                Layout.fillWidth: true

                                Label {
                                    text: "Box:"
                                }
                                ComboBox {
                                    id: boxChooser
                                    Accessible.name: "Box"
                                    Accessible.description: "The box whose look the controls below set."
                                    model: boxModel
                                    textRole: "title"
                                    valueRole: "boxId"
                                    // A box whose title is empty is shown as untitled, never as a blank row.
                                    displayText: currentText !== "" ? currentText : "Untitled box"
                                    Layout.fillWidth: true
                                    /** <summary>One box in the list, by its title, or "Untitled box" when it has none.</summary> */
                                    delegate: ItemDelegate {
                                        required property int index
                                        required property string title
                                        width: ListView.view ? ListView.view.width : implicitWidth
                                        text: title !== "" ? title : "Untitled box"
                                        highlighted: boxChooser.highlightedIndex === index
                                    }
                                    onActivated: win.chosenBoxId = currentValue
                                }
                            }
                            Label {
                                visible: boxChooser.count === 0
                                text: "There are no boxes yet. New box, below the list of sections, makes one."
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                            LookEditor {
                                id: boxEditor
                                boxId: win.chosenBoxId
                                visible: win.chosenBoxId !== 0
                                Layout.fillWidth: true
                            }
                        }
                    }

                    // The Hiding and starting section: what Hide all takes with it
                    // besides the boxes (PLAN.md section 13, phase 14), and starting
                    // with the session.
                    ScrollView {
                        objectName: "settingsPage"
                        Accessible.role: Accessible.Pane
                        Accessible.name: "Hiding and starting"
                        clip: true
                        contentWidth: availableWidth

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.topMargin: 12
                            spacing: 12

                            // A panel is listed by its edge and screen; "hidden" for
                            // a panel means auto hide, the only way Plasma has to put
                            // a panel out of the way.
                            GroupBox {
                                title: "When hiding"
                                Layout.fillWidth: true

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 6

                                    Label {
                                        text: "Hide all on the Draggables menu or the tray entry, a double click on empty space inside a box or on the tray entry, or draggables --toggle hides every box, and with them what is ticked here. Show all or a double click on the tray entry, draggables --toggle or draggables --show brings everything back."
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                    }
                                    CheckBox {
                                        text: "Also hide Plasma's desktop icons"
                                        checked: settings.hideDesktopIcons
                                        onToggled: settings.hideDesktopIcons = checked
                                    }
                                    Repeater {
                                        model: win.panelList
                                        delegate: CheckBox {
                                            /** <summary>One panel from win.panelList.</summary> */
                                            required property var modelData
                                            text: "Also hide the panel at the " + modelData.location + (modelData.screen >= 0 ? " of screen " + (modelData.screen + 1) : ", on no screen") + " (it will auto hide)"
                                            checked: settings.hidePanels.indexOf(modelData.id) >= 0
                                            onToggled: settings.setPanelHidden(modelData.id, checked)
                                        }
                                    }
                                    Label {
                                        visible: win.panelList.length === 0
                                        text: "No panels were found, or Plasma could not be asked."
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        visible: plasmaDesktop.lastError !== ""
                                        text: plasmaDesktop.lastError
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                    }
                                }
                            }

                            GroupBox {
                                title: "Starting"
                                Layout.fillWidth: true

                                CheckBox {
                                    text: "Start when I log in"
                                    checked: settings.startWithSession
                                    onToggled: settings.startWithSession = checked
                                }
                            }
                        }
                    }

                    // The About section.
                    ScrollView {
                        objectName: "settingsPage"
                        Accessible.role: Accessible.Pane
                        Accessible.name: "About"
                        clip: true
                        contentWidth: availableWidth

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.topMargin: 12
                            spacing: 12

                            GroupBox {
                                title: "About"
                                Layout.fillWidth: true

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 14

                                    /**
                                     * <summary>The application icon, drawn from tiles and not loaded from a file.</summary>
                                     * <remarks>
                                     * Drawn by the same rule as data/icons/draggables.svg, so the
                                     * window needs no image file and no SVG plugin at run time and
                                     * shows it whether or not the icon is installed. Change both
                                     * together; the rule is explained in that file.
                                     * </remarks>
                                     */
                                    Item {
                                        id: mark
                                        /** <summary>The mark's side in pixels; the icon's 256 unit square is scaled to it.</summary> */
                                        readonly property int side: 64
                                        /** <summary>One tile per lattice position that lies inside the disc, as the icon's doc comment states the rule.</summary> */
                                        readonly property var tiles: {
                                            var out = [];
                                            for (var j = 0; j < 7; ++j) {
                                                for (var i = 0; i < 7; ++i) {
                                                    var x = 128 + (i - 3) * 30, y = 128 + (j - 3) * 30;
                                                    // The whole 20 unit square inside radius 118: its farthest corner is the test.
                                                    if (Math.hypot(Math.abs(x - 128) + 10, Math.abs(y - 128) + 10) > 118) continue;
                                                    var front = i >= 3 && i <= 5 && j >= 3 && j <= 5;
                                                    var back = i >= 1 && i <= 3 && j >= 1 && j <= 3;
                                                    out.push({ x: x - 10, y: y - 10, colour: front ? "#26a69a" : (back ? "#1e7d73" : "#3a3a3a") });
                                                }
                                            }
                                            return out;
                                        }
                                        implicitWidth: side
                                        implicitHeight: side
                                        Layout.alignment: Qt.AlignTop
                                        // Decoration: the name beside it says the same thing.
                                        Accessible.ignored: true

                                        // The disc: radius 120 of the icon's 256 unit square, centred.
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 240 * mark.side / 256
                                            height: width
                                            radius: width / 2
                                            color: "#000000"
                                        }
                                        Repeater {
                                            model: mark.tiles
                                            delegate: Rectangle {
                                                /** <summary>One entry of mark.tiles: the tile's top left in icon units and its colour.</summary> */
                                                required property var modelData
                                                /** <summary>Pixels per icon unit: the whole 256 unit square maps onto the item's side.</summary> */
                                                readonly property real k: mark.side / 256
                                                x: modelData.x * k
                                                y: modelData.y * k
                                                width: 20 * k
                                                height: 20 * k
                                                radius: 5 * k
                                                color: modelData.colour
                                            }
                                        }
                                    }

                                    ColumnLayout {
                                        spacing: 2
                                        Layout.fillWidth: true

                                        Label {
                                            text: "Draggables"
                                            font.bold: true
                                        }
                                        Label {
                                            text: "Version " + Qt.application.version
                                        }
                                        Label {
                                            text: "Titled, shaded boxes on the KDE Plasma desktop, each showing the files of one folder."
                                            wrapMode: Text.WordWrap
                                            Layout.fillWidth: true
                                        }
                                    }
                                }
                            }

                            // New versions (PLAN.md section 17.3). Hidden in a
                            // demo or test run, which has no updater.
                            GroupBox {
                                title: "Updates"
                                Layout.fillWidth: true
                                visible: updater !== null

                                ColumnLayout {
                                    anchors.left: parent.left
                                    anchors.right: parent.right

                                    CheckBox {
                                        text: "Look for a new version once a day"
                                        Accessible.description: "Asks GitHub for the latest release. Nothing else is sent, and nothing is installed unless you choose Update now."
                                        checked: settings.checkForUpdates
                                        /** <summary>Switches the daily look for a new version on or off.</summary> */
                                        onToggled: settings.checkForUpdates = checked
                                    }
                                    // Where things stand, in one sentence from the updater.
                                    Label {
                                        text: updater ? (updater.message !== "" ? updater.message : "Not looked yet since Draggables started.") : ""
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                        Accessible.role: Accessible.StaticText
                                        Accessible.name: text
                                    }
                                    RowLayout {
                                        spacing: 8

                                        Button {
                                            text: "Check now"
                                            enabled: updater !== null && !updater.busy
                                            /** <summary>Asks GitHub now.</summary> */
                                            onClicked: updater.checkNow()
                                        }
                                        Button {
                                            text: "Update now"
                                            visible: updater !== null && updater.canInstall
                                            Accessible.description: "Downloads the new version, checks it, installs it and restarts Draggables."
                                            /** <summary>Installs the newer version and restarts the program.</summary> */
                                            onClicked: updater.install()
                                        }
                                        Button {
                                            text: "Release notes"
                                            visible: updater !== null && updater.latestVersion !== "" && updater.state === "available"
                                            /** <summary>Opens the release's page in the browser.</summary> */
                                            onClicked: updater.openReleasePage()
                                        }
                                        Button {
                                            text: "Not this version"
                                            visible: updater !== null && updater.state === "available"
                                            /** <summary>Stops offering this version until a newer one comes out.</summary> */
                                            onClicked: updater.skipThisVersion()
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    spacing: 8

                    Button {
                        text: "Open settings file"
                        Accessible.description: "Opens the settings file in the desktop's text editor. Hand edits are picked up when the file is saved."
                        onClicked: Qt.openUrlExternally("file://" + encodeURI(settings.path))
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    Button {
                        text: "Close"
                        onClicked: win.close()
                    }
                }
            }
        }
    }
}

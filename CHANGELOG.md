# Changelog

One line per build, newest first. Dates are day, month, year.

## 1.6.4, 15/12/2026

- The release build's check of the `.deb` for files that must not ship now follows wildcards and names with spaces, and finds a match wherever it sits. Before, it could miss all three. Nothing in the program itself changed.

## 1.6.3, 15/12/2026

- The release build's check for entries that must not ship finds one wherever it sits in a zip. Before, one near the start of a very long listing was missed. Nothing in the program itself changed.

## 1.6.2, 15/12/2026

- A link to a folder, such as one to the home folder, can be moved between boxes. Before, it was refused as a move into itself.
- A link to a file moved to another drive stays a link. Before, it was replaced by a copy of the file.
- A file that arrives while a box is refreshing is no longer missed.
- New box while everything is hidden shows everything again first, where before the new box was made out of sight and took the keyboard.
- A box can be given the system font when Appearance names another. A box with a font of its own no longer loses it when something else about its look is changed in the settings window.

## 1.6.1, 15/12/2026

- Undoing a hand edit of the settings file is now picked up. Before, it was ignored, and after a typo the next change could save a file with no boxes.
- With no boxes, the whole desktop takes clicks again. Before, the place of the last box removed went on catching them, as did the whole screen after a start with a settings file that could not be read.
- A folder moved to another drive keeps its permissions, so a private folder stays private.
- The release build's search of the program for a home path no longer misses one that comes early in the file.

## 1.6.0, 02/12/2026

- Draggables looks once a day for a new release on GitHub and offers it in a notification, in About in the settings window and in the tray entry's menu. Update now installs it and restarts Draggables: from the release zip with no password, or from the `.deb` through the desktop's password prompt. Every download is checked against the release's checksums first, and a copy installed any other way is only told. "Look for a new version once a day", under Updates in About, switches it off.
- Nothing is sent but the request itself, which names the program and its version. A demo run never looks.
- The zip's install script now replaces the program in one step, so a full disc part way through can no longer leave a broken program.
- 1.5.3 and earlier have no updater, so getting to 1.6.0 is one last update by hand.

## 1.5.3, 01/12/2026

- The README and the building guide point to the Releases page, where 1.5.2 is published with a .deb and a zip.

## 1.5.2, 01/12/2026

- A new README: a banner, a short clip of the boxes at work, a screenshot of the settings window, a feature list and badges. Every menu, setting and command is now described in docs/USING.md.

## 1.5.1, 01/12/2026

- Published under the GNU General Public License, version 3. The zip carries the licence text, and a .deb is now built beside it.

## 1.5.0, 01/12/2026

- A border round each box, title bar and body together, with its own colour, opacity and width (0 for none, up to 8 pixels), set for every box in Appearance or for one box in Boxes. Left alone, boxes look as before.
- The title bar's height can be set from 24 to 96 pixels, for every box or for one box. A box too short for a taller bar grows to fit, keeping its top edge; moving, rolling and the screen edges all follow the box's own bar.
- The light blue shown while a file is dragged over a box now has a dark inner line, so it shows on a pale desktop too.
- Opacity sliders give a screen reader their value as a percentage, and an unset colour reads Not set.

## 1.4.0, 01/12/2026

- The settings window is laid out in sections down its left, each with a picture: Appearance, Boxes, Hiding and starting, and About. Settings sit in framed groups under the section's name, with Open settings file and Close at the foot. Control with Page Down or Page Up moves between sections, and Escape closes the window.
- One box's own look is now set in the Boxes section, choosing the box from a list.
- Each colour's value is written beside its swatch.
- A Start when I log in tick, for the setting that was only in the settings file before.
- A New box button in the settings window.
- A double click on the tray entry hides everything, or shows everything when it is hidden. A single click still opens the settings window, a moment after the click.

## 1.3.0, 01/12/2026

- Hiding can take Plasma's desktop icons and chosen panels with it. In the settings window, under When hiding, tick Also hide Plasma's desktop icons, and tick any panel to have it auto hide while everything is hidden. Show all puts the icons back where they were and the panels back as they were.
- A double click on empty space inside a box hides everything, as Hide all does.
- A system tray entry while the program runs. A left click opens the settings window; a right click gives Hide all or Show all, New box, Settings and Quit Draggables.
- `draggables --show` shows everything again, and a start after the program was stopped while hidden puts Plasma's icons and panels back.
- The Draggables submenu reads Hide all or Show all, and its Quit item reads Quit Draggables.
- Quick drags between boxes and out to the file manager could crash the program. Fixed.
- Building needs KDE's status notifier library; the dependency script installs it.

## 1.2.0, 30/11/2026

- An application icon: a lattice of tiles with two overlapping groups lit in teal, on a black disc. It shows in the application menu, on the settings window and in the task switcher once installed. The zip's install.sh puts it in the user's icon folder.
- A banner at the top of the README, and a footer in the settings window with the mark, the name and the running version.

## 1.1.0, 30/11/2026

- Boxes resize from every edge and corner, not only the bottom right. The far edge stays where it was.
- A box's title bar can sit at the bottom instead of the top, from the box menu, box by box. It is kept in the settings file.
- Rolling a box up and down slides instead of jumping.
- Appearance: body colour, body opacity, title bar colour, title bar opacity and the title font (family, size, bold) are settable, for every box by default and for any one box on its own. The file names under the icons follow the title font.
- A settings window for the above, reached from Settings on the Draggables submenu, from Appearance on a box's menu, and from `draggables --settings`. It writes the usual settings file, and hand edits still work.
- Hiding and showing every box from the keyboard: bind a Plasma global shortcut to `draggables --toggle`, as described in the README.

## 1.0.2, 29/11/2026

- A file dropped in from another application is now moved into the box, not copied. The source is never asked to delete anything; the box does the move.
- A harmless warning at the end of a drag while a box was being rebuilt is gone.

## 1.0.1, 28/11/2026

- New box, Rename and Choose folder in the menus did nothing in the installed program, because the menus could not reach the window. Fixed.

## 1.0.0, 28/11/2026

- First packaged build. Titled, shaded boxes on the KDE Plasma 6 desktop, each showing the files of one folder as icons, on a layer surface below every window.
- Boxes move by their title bar, resize by the bottom right corner, roll up to the title bar on a double click, and come to the front when pressed.
- Files move between boxes by drag, come in from the file manager as it proposes, and go out as copies. A name clash gets a numbered suffix; nothing is overwritten or deleted permanently.
- A file's right click menu: Open, Open containing folder, Move to wastebasket.
- A box's right click menu: Rename, Choose folder, Remove box (the folder stays), and the Draggables submenu with New box, Hide all boxes and Quit.
- Settings in `~/.config/draggables/draggablesrc`, read at start, written after each change, and picked up when edited by hand while the program runs. A file that cannot be read is reported and kept aside, never written over.
- One instance at a time. `draggables --toggle` hides or shows every box, `draggables --quit` stops it, and a plain second start opens the Draggables menu.
- Start with the session, on by default and switchable in the settings file.
- Known limitation: Plasma's show desktop hides the boxes while it is active.

<!--
  <summary>How to use Draggables once it is running: every menu, setting and command.</summary>
  <remarks>The README keeps only the short version and links here. Building and running from source is in BUILDING.md, not repeated here.</remarks>
-->
# Using Draggables

## Boxes

- Right click a box's title bar for Rename, Choose folder, Title bar at the bottom, Appearance, Remove box, and the Draggables submenu with New box, Hide all, Settings and Quit Draggables.
- Drag the title bar to move a box, any edge or corner to resize it, and double click the title bar to roll it up to its title.
- The title bar can sit at the bottom of a box instead of the top, box by box.

## Files

- Drag a file to another box to move it there.
- A file dragged in from the file manager or any other program is moved into the box, not copied.
- Right click a file for Open, Open containing folder and Move to wastebasket.

## Hiding and showing

- Double click empty space inside a box to hide everything. Bring it back from the tray entry, the Draggables submenu, the keyboard shortcut below, or `draggables --show`.
- While it runs, Draggables has an entry in Plasma's system tray. Left click it for the settings window, double click it to hide or show everything, and right click it for Hide all or Show all, New box, Settings and Quit Draggables.
- Under Hiding and starting in the settings window, hiding can take Plasma's desktop icons with it, and any ticked panel switches to auto hide while everything is hidden. Showing again puts the icons back in their places and the panels back as they were.
- Start when I log in, in the same section, switches starting with the session on and off.
- Plasma's show desktop hides the boxes while it is active.

## The settings window

- Settings on the Draggables submenu, or a left click on the tray entry, opens the settings window, laid out in sections down its left.
- Appearance sets body colour and opacity, title bar colour and opacity, the border's colour, opacity and width, the title font and the title bar's height for every box. The file names under the icons follow the title font. A box too short for a taller title bar grows to fit, keeping its top edge.
- Boxes gives any one box its own look. Appearance on a box's menu opens it with that box chosen.
- About shows the version, and under Updates whether a newer one is out.
- New box, under the sections, makes a box. If everything is hidden it is shown again first, here and from the tray entry.

## Updates

- Once a day, and first a minute and a half after it starts, Draggables asks GitHub for its latest release. Nothing is sent but that request, which names the program and its version. Untick "Look for a new version once a day" under Updates in About to stop it.
- A newer version is offered in a notification, in About and in the tray entry's menu. Nothing is installed unless you choose Update now.
- Update now downloads the release, checks it against the release's checksums, installs it and restarts Draggables. A copy installed from the zip needs no password. A copy installed from the `.deb` asks for your password through the desktop's own prompt. A copy built from source or run from where it was unpacked is only told, with a link to the release page.
- A zip install keeps the program you had beside the new one as `draggables.previous`, and puts it back if the install fails.
- Not this version stops the offer until a newer release comes out. Check now looks at once and shows a version you passed over.
- Your boxes, their folders and your settings are not touched by an update.
- Releases are not signed: an update is trusted because it comes from the project's own GitHub releases over HTTPS.

## Commands and a keyboard shortcut

- `draggables --toggle` hides or shows every box. Bind it to a Plasma global shortcut (System Settings, Shortcuts, Add Command) to hide and show the desktop boxes from the keyboard.
- `draggables --show` shows everything again.
- `draggables --settings` opens the settings window.
- `draggables --quit` stops it.
- Starting it again while it runs opens the Draggables menu.

## The settings file

Settings live in `~/.config/draggables/draggablesrc` and take effect when you save the file. The settings window writes the same file, so hand edits keep working.

## Plasma's own desktop icons

Plasma's own desktop icons are drawn beneath the boxes, so a box placed over them hides them. Draggables shows the contents of folders and cannot group Plasma's icons, so consider turning them off in the desktop settings, or tick Also hide Plasma's desktop icons to hide them along with the boxes.

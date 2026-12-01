# Manual checklist

What cannot be tested automatically (PLAN.md section 7). Each line is checked by a
person, with the date it was last seen working. An unchecked line is unverified and must
be looked at again before a release depends on it. Everything below was checked on a
single screen in a KDE Plasma 6 Wayland session.

## Surface

- [x] The boxes sit above the wallpaper and below every window, and are absent from the task manager and Alt+Tab. 28/11/2026, owner (phase 0).
- [x] A right click between the boxes opens Plasma's own desktop menu; its icons and widgets respond. 28/11/2026, owner.
- [ ] The boxes are hidden while Plasma's show desktop is active and return when it ends. Known limitation, seen 28/11/2026; not a pass.
- [ ] A screen size change keeps every box reachable.

## Boxes

- [x] Move by the title bar, with the title bar never leaving the screen. 28/11/2026, owner.
- [x] Resize by the bottom right handle, no smaller than one icon cell. 28/11/2026, owner.
- [x] Resize from each of the four edges and the other three corners, the far edge staying put, including a drag past the screen edge. 29/11/2026, owner, version 1.1.0 development build.
- [x] Double click the title bar rolls the box up and opens it again. 28/11/2026, owner.
- [x] The roll slides shut and open rather than jumping, with the title bar at the top and at the bottom. 29/11/2026, owner.
- [x] Title bar at the bottom from the box menu puts the title under the body, on boxes in both positions. 29/11/2026, owner.
- [ ] The Title bar at the bottom check mark shows the state of the box the menu was opened on, not the previous box's.
- [ ] A box with its title bar at the bottom is still that way after the program is restarted.
- [x] A press on any box brings it to the front. 28/11/2026, owner.
- [x] Right click a title bar for the box menu: Rename, Choose folder, Title bar at the bottom, Appearance, Remove box, and the Draggables submenu with New box, Hide all boxes, Settings and Quit. 28/11/2026, owner; the two appearance items and Settings 29/11/2026, owner.
- [x] Rename takes the keyboard while the editor is open and gives it back after. 28/11/2026, owner.
- [x] Choose folder points the box at a folder picked in the dialog. 28/11/2026, owner.
- [x] Remove box leaves the folder and its files where they were. 28/11/2026, owner.
- [x] New box appears at the menu's point with its title in edit mode. 28/11/2026, owner (demo mode, folder under the demo directory).
- [x] New box in a real run makes its folder under Draggables in the home folder. 28/11/2026, owner, version 1.0.1.

## Files

- [x] Icons by file type from the installed theme, folders first, hidden files absent. 28/11/2026, owner.
- [x] A file added to the folder by another program appears within a second. 28/11/2026, owner.
- [x] A box whose folder is missing says so and still moves, resizes and rolls. 28/11/2026, owner.
- [x] Double click opens the file in its default application. 28/11/2026, owner.
- [x] Drag a file to another box: it moves between the folders. 28/11/2026, owner.
- [x] Drop on the box it came from does nothing. 28/11/2026, owner.
- [x] Drop on a missing folder shows the message and leaves the file alone. 28/11/2026, owner.
- [x] Drag in from Dolphin moves the file into the box and out of its old folder, whatever Dolphin proposed. 29/11/2026, owner, version 1.0.2. (Copied as Dolphin proposed up to 1.0.1.)
- [x] Drag out to Dolphin is offered as a copy. 28/11/2026, owner.
- [x] The file menu: Open, Open containing folder, Move to wastebasket. 28/11/2026, owner.
- [ ] A move across file systems (a USB stick) falls back to copy then remove.

## Settings and commands

- [x] A hand edit of the settings file moves, rolls and retitles a box while the program runs. 28/11/2026, owner (demo mode).
- [x] Hide all boxes, then a plain second start brings them back and opens the desktop menu. 28/11/2026, owner (demo mode).
- [x] --toggle and --quit from a second start reach the running instance. 28/11/2026, script, demo mode.
- [x] A real run creates the settings file under the config folder and the autostart entry. 28/11/2026, owner's machine.
- [ ] Start with the session: the boxes are there after logging in again.
- [ ] A malformed settings file is reported, starts with no boxes, and is renamed aside on the first change. Tested automatically; not yet seen at the desk.

## Appearance

- [x] The settings window opens from the Draggables submenu, from a box's Appearance item on that box's page, and from `draggables --settings` while the program runs. 29/11/2026, owner; seen again 30/11/2026.
- [x] On the Defaults page, body colour, body opacity, title bar colour, title bar opacity, title font, font size and bold change every box as the control moves. 29/11/2026, owner; seen again 30/11/2026.
- [x] On a box's page, Follow the defaults ticked makes the box track the defaults; unticked, the box keeps its own values while the defaults change. 29/11/2026, owner; seen again 30/11/2026.
- [ ] The file icon names follow the title font family.
- [ ] A hand edit of a colour, opacity or font key in the settings file changes the box while the program runs, and a bad value is reported and the file kept aside.
- [ ] A font family chosen in the window that is later uninstalled falls back without the program failing to start.
- [ ] A Plasma global shortcut bound to `draggables --toggle` hides and shows every box from the keyboard.

## Hiding with Plasma's icons and panels

- [x] With Also hide Plasma's desktop icons ticked, Hide all hides the boxes and Plasma's icons on every screen, and Show all brings both back with every icon in its place. 30/11/2026, owner, development build (demo boxes; hide and show sent by the toggle and show commands).
- [ ] A ticked panel that is always visible switches to auto hide on Hide all and back on Show all; a panel already on auto hide is left as it is.
- [ ] Ticking or unticking an option while hidden applies at once.
- [ ] Quitting while hidden brings Plasma's icons and panels back; the next start hides everything again.
- [ ] After the program is killed while hidden, the next start, or `draggables --show`, puts Plasma's icons and panels back.
- [ ] With neither option ticked, Hide all changes nothing in Plasma.
- [ ] A panel set so windows go below it is left alone on Hide all, and the settings window says why.
- [ ] With plasmashell not answering, the settings window says Plasma could not be asked, and Hide all still hides the boxes.
- [ ] If Plasma moves icons after Show all, the program puts them back and says so in its log.

## Double click to hide

- [x] A double click on empty space inside a box hides everything, as Hide all does; the tray entry, the menu or `--show` brings it back. 30/11/2026, owner, development build (demo, with Plasma's icons and panel 3 ticked).
- [x] A double click on an icon still opens the file, and on the title bar still rolls the box. 30/11/2026, owner, development build (demo).
- [x] A single click on empty space does nothing, and a drag starting on an icon still drags the file. 30/11/2026, owner, development build (demo).
- [x] Several drags in quick succession, between boxes and out to Dolphin, do not crash the program. Failed 30/11/2026 on the development build: a crash inside Qt's drag loop. Passed 01/12/2026 on the development build once the drag moved into FileOps: no crash, drags work.
- [x] A double click on a box's edge or corner, where it resizes, does not hide anything. 30/11/2026, owner, development build (demo).

## Tray entry

- [x] While the program runs, Plasma's system tray shows the Draggables mark; a demo run shows its own entry named Draggables (demo). 30/11/2026, owner, development build (demo).
- [x] A left click on the entry opens the settings window. 30/11/2026, owner, development build (demo).
- [x] A right click gives Hide all, New box, Settings and Quit Draggables; Hide all reads Show all while everything is hidden, and brings everything back. 30/11/2026, owner, development build (demo).
- [x] New box from the tray makes a box near the centre of the screen with its title ready to type. 30/11/2026, owner, development build (demo).
- [x] Quit Draggables from the tray stops the program and the entry leaves the tray. 30/11/2026, owner, development build (demo).

## Settings window (1.4.0)

- [x] The window looks like Wobbledock's: sections down the left with a picture and a name (Appearance, Boxes, Hiding and starting, About), the section showing marked by a shade, bold text and a bar, its name as a heading, settings in framed groups, Open settings file and Close at the foot. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] Appearance changes every box that follows the defaults, at once. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] Boxes: choosing a box in the box chooser shows its look; unticking Follow the appearance defaults lets it be changed alone; ticking it again puts the box back on the defaults. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] Appearance on a box's menu opens Boxes with that box chosen; the tray's left click, Settings on the menus and `draggables --settings` open Appearance. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] Hiding and starting shows the When hiding ticks as before, and Start when I log in switches the session start on and off. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] New box under the list makes a box near the middle of the screen with its title ready to type. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] Open settings file opens the settings file in a text editor; Close and Escape close the window. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] From the keyboard alone: Tab reaches the section list, the arrows move through it, Control and Page Down or Page Up move between sections from anywhere. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] The window reads well in a light and a dark colour scheme. 01/12/2026, owner, installed 1.4.0 ("All works").

## Tray double click (1.4.0)

- [x] A double click on the tray entry hides everything, as a double click on empty space in a box does; a double click while hidden shows everything again. 01/12/2026, owner, installed 1.4.0 ("All works").
- [x] A single click on the tray entry still opens the settings window, a moment after the click, and a double click does not open it. 01/12/2026, owner, installed 1.4.0 ("All works").

## Borders and title bar height (1.5.0)

- [x] A box has a border round its title bar and body together; with no settings changed it looks as before, thin and faint. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] Border colour, opacity and width in Appearance change every box that follows the defaults; in Boxes they change one box alone. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] A border width of 0 draws no border; 8 draws a thick one, inside the box's edge, and no box moves or changes size. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] A rolled box has the border round its title bar alone, and it follows the body as it rolls and unrolls. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] A file dragged over a box still lights the border light blue. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] Title bar height in Appearance makes every following box's bar taller or shorter, with the title centred in it; in Boxes it changes one box alone. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] A box made too short for a taller bar grows to fit, from its top edge, and nothing else moves. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] With a tall bar, the whole bar still moves the box, a double click rolls it, and a rolled box is the bar's height. 01/12/2026, owner, installed 1.5.0 ("All works").
- [x] A box with a tall bar dragged to each screen edge stays reachable by its bar, title at the top and at the bottom. 01/12/2026, owner, installed 1.5.0 ("All works").

## Icon and branding

- [ ] The application menu shows the Draggables mark, the teal lattice on a black disc, beside the entry.
- [ ] The settings window's title bar and the task switcher show the same mark.
- [ ] The per user install puts draggables.svg in the user's icon folder and the menu picks it up without logging out.
- [ ] The README banner renders at the top of the page with the mark, the name and the line, on its black panel, on a light page and a dark one.
- [ ] The settings window's About section shows the mark drawn at 64 pixels, the name and the running version. (Until 1.4.0 this was a footer with the mark at 24 pixels.)

## Packaging

- [x] The zip's install.sh installs for one user: program under the data folder, launcher entry names its real path and validates, reports 1.0.0. 28/11/2026, owner's machine.
- [x] The installed launcher entry starts the program from the application menu, and a second click reaches the running instance. 28/11/2026, owner. (New box did nothing in 1.0.0; fixed in 1.0.1.)
- [ ] The 1.3.0 zip's install.sh installs over 1.2.0 for one user, puts the icon in the user's icon folder, reports 1.3.0, and the settings file and boxes are untouched. (1.1.0 was built on 30/11/2026 and never installed; 1.2.0 was installed over 1.0.2 and its own checks above are still open.)
- [ ] The installed 1.3.0 shows its entry in the system tray, and Hide all from it hides Plasma's icons and the ticked panels as the development build did.
- [ ] The .deb installs and the launcher entry starts the program.

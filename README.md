<p align="center"><img src="data/icons/draggables-banner.svg" width="100%" alt="Draggables: titled boxes of files on the KDE Plasma desktop"></p>

<p align="center"><a href="#quick-start">Quick start</a> · <a href="#using-it">Using it</a> · <a href="docs/BUILDING.md">Building</a> · <a href="docs/MANUAL-CHECKS.md">Manual checks</a> · <a href="CHANGELOG.md">Changelog</a></p>

Titled, shaded boxes on your KDE Plasma desktop, each showing the files of one folder. Drag files between them and in from the file manager, roll a box up to its title, and hide the lot with one command.

Status: version 1.5.1, early. You build it from source, or install a packaged zip with its install.sh.

## Quick start

You need a KDE Plasma 6 Wayland session and Qt 6.8 or newer.

```bash
sudo bash dev/install-build-deps.sh
dev/run.sh
```

- The first line installs the build tools. It is for Ubuntu or Kubuntu only; on other distributions install the equivalents listed in [docs/BUILDING.md](docs/BUILDING.md).
- `dev/run.sh` needs no root. It builds outside the project folder, runs the tests, and starts with three demo boxes over folders under the system temp directory, so nothing in your home is touched.
- Run it without demo boxes to use your own settings file; see the building guide.

## Using it

- Right click a box's title bar for Rename, Choose folder, Title bar at the bottom, Appearance, Remove box, and the Draggables submenu with New box, Hide all, Settings and Quit Draggables.
- Drag the title bar to move a box, any edge or corner to resize it, and double click the title bar to roll it up to its title. The title bar can sit at the bottom of a box instead of the top, box by box.
- Drag a file to another box to move it there. A file dragged in from the file manager or any other program is moved into the box, not copied. Right click a file for Open, Open containing folder and Move to wastebasket.
- Double click empty space inside a box to hide everything. Bring it back from the tray entry, the Draggables submenu, the keyboard shortcut below, or `draggables --show`.
- While it runs, Draggables has an entry in Plasma's system tray. Left click it for the settings window, double click it to hide or show everything, and right click it for Hide all or Show all, New box, Settings and Quit Draggables.
- Settings on the Draggables submenu, or a left click on the tray entry, opens the settings window, laid out in sections down its left. Appearance sets body colour and opacity, title bar colour and opacity, the border's colour, opacity and width, the title font and the title bar's height for every box; the file names under the icons follow the title font. A box too short for a taller title bar grows to fit, keeping its top edge. Boxes gives any one box its own look, and Appearance on a box's menu opens it with that box chosen. About shows the version. New box, under the sections, makes a box.
- Under Hiding and starting in the settings window, hiding can take Plasma's desktop icons with it, and any ticked panel switches to auto hide while everything is hidden. Showing again puts the icons back in their places and the panels back as they were. Start when I log in switches starting with the session on and off.
- `draggables --toggle` hides or shows every box. Bind it to a Plasma global shortcut (System Settings, Shortcuts, Add Command) to hide and show the desktop boxes from the keyboard. `draggables --show` shows everything again, `draggables --settings` opens the settings window, `draggables --quit` stops it, and starting it again while it runs opens the Draggables menu.
- Settings live in `~/.config/draggables/draggablesrc` and take effect when you save the file. The settings window writes the same file, so hand edits keep working.

Plasma's own desktop icons are drawn beneath the boxes, so a box placed over them hides them. Draggables shows the contents of folders and cannot group Plasma's icons, so consider turning them off in the desktop settings, or tick Also hide Plasma's desktop icons to hide them along with the boxes. Plasma's show desktop hides the boxes while it is active.

## Project layout

| Folder | Holds |
|---|---|
| `src/` | The program: C++ for the logic that is tested, QML for drawing |
| `tests/` | Unit tests |
| `data/` | The launcher entry template and a per user install script for packaged builds |
| `dev/` | Scripts for building and running while developing |
| `docs/` | Building, and the manual checklist |

`dev/phase0/` is a small separate program, built only on request, that checked before the boxes were written that Plasma would draw a surface beneath its windows and let files be dropped on it. It is not part of the program.

Comments in the code that cite `PLAN.md` or `JOURNAL.md` refer to the plan and the work record, which are kept outside this repository, as is the backlog.

What a person has checked so far is listed in [docs/MANUAL-CHECKS.md](docs/MANUAL-CHECKS.md). Changes are in [CHANGELOG.md](CHANGELOG.md).

## Licence

GNU General Public License, version 3. The full text is in [LICENSE](LICENSE).

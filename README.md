<!--
  <summary>The front page of the repository: what Draggables is, how to try it, and where the detail lives.</summary>
  <remarks>Kept short on purpose. Every menu, setting and command is in docs/USING.md, building in docs/BUILDING.md. The images live in docs/screenshots/, with the banner's source beside it.</remarks>
-->
<p align="center"><img src="docs/screenshots/banner.png" width="100%" alt="Draggables banner: the name Draggables and the line Boxes of files on the KDE Plasma 6 desktop, beside three tiles: a box with a teal title bar over a grid of files, a box rolled up to its amber title bar, and a file being dragged from one blue box to another"></p>

<p align="center"><a href="#quick-start">Quick start</a> · <a href="#features">Features</a> · <a href="docs/USING.md">Using it</a> · <a href="docs/BUILDING.md">Building</a> · <a href="CHANGELOG.md">Changelog</a></p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.6.0-blue" alt="Version 1.6.0">
  <img src="https://img.shields.io/badge/licence-GPL%20v3-green" alt="GPL version 3 licence">
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white" alt="C++20">
  <img src="https://img.shields.io/badge/Qt-6.8%2B-41CD52?logo=qt&logoColor=white" alt="Qt 6.8 or newer">
  <img src="https://img.shields.io/badge/platform-KDE%20Plasma%206%20Wayland-1D99F3?logo=kdeplasma&logoColor=white" alt="KDE Plasma 6 on Wayland only">
</p>

Draggables puts titled, shaded boxes on the KDE Plasma desktop, each showing the files of one folder, for anyone who keeps a working set of files on the desktop and wants them grouped instead of scattered.

Tested on KDE Plasma 6.6 with Qt 6.10, on one screen. Version 1.6.0, early. A .deb for Ubuntu 26.04 and a zip for any distribution are on the [Releases](https://github.com/c0def0rc0ffee/Draggables/releases) page, or build it from source as below.

<p align="center"><img src="docs/screenshots/hero.gif" width="640" alt="Three Draggables boxes on a desktop. A file is dragged from the Projects box into the Reading box, the Photos box rolls up to its title bar and back down, then every box hides and comes back"></p>

## Quick start

You need a KDE Plasma 6 Wayland session and Qt 6.8 or newer.

```bash
sudo bash dev/install-build-deps.sh
dev/run.sh
```

- The first line installs the build tools on Ubuntu or Kubuntu. For other distributions see [docs/BUILDING.md](docs/BUILDING.md).
- `dev/run.sh` needs no root. It builds outside the project folder, runs the tests and starts with three demo boxes over temporary folders, so nothing in your home is touched.

## Features

- Titled boxes, each showing one folder's files as icons.
- Drag files between boxes, or in from the file manager.
- Move a box by its title bar; resize it from any edge or corner.
- Double click the title bar to roll a box up to its title.
- Hide every box and bring them back with one command, a shortcut or the tray entry.
- Hide Plasma's desktop icons and chosen panels along with the boxes, if you like.
- Colours, opacity, border, title font and title bar height, for every box or just one.
- A settings window, and a plain text settings file you can edit by hand.
- Looks for a new version once a day and updates itself when you say so. It can be switched off.

<p align="center"><img src="docs/screenshots/settings.png" width="560" alt="The Draggables settings window open at Appearance, with colour swatches and opacity sliders for the box body, title bar and border"></p>

## Using it

- Right click a box's title bar for its menu, or a file for Open and Move to wastebasket.
- A file dragged in from another program is moved into the box, not copied.
- Double click empty space in a box to hide everything.
- `draggables --toggle` hides or shows every box. Bind it in System Settings, Shortcuts, Add Command.
- Plasma draws its own desktop icons beneath the boxes, so a box placed over them hides them. Turn them off in the desktop settings, or let Draggables hide them with the boxes.

Every menu, setting and command is in [docs/USING.md](docs/USING.md).

## Licence

GNU General Public License, version 3, in [LICENSE](LICENSE). Hand checks are listed in [docs/MANUAL-CHECKS.md](docs/MANUAL-CHECKS.md) and changes in [CHANGELOG.md](CHANGELOG.md).

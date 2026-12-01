<!--
  <summary>How to build, test, run and package Draggables from source, and how the tree is laid out.</summary>
  <remarks>The README links here and never copies these steps. Using the program is in USING.md.</remarks>
-->
# Building from source

Packaged builds are on the project's Releases page on GitHub; building from source is the way to run Draggables anywhere else.

## What it needs

- KDE Plasma 6 in a Wayland session. X11 and other desktops are not supported yet.
- Qt 6.8 or newer, and a compiler with C++20.
- CMake 3.21 or newer, and Ninja.
- The layer shell QML module (`org.kde.layershell`), which a Plasma 6 desktop normally already has.

## Ubuntu or Kubuntu

One step needs root. It installs a fixed list of packages from the distribution's own archive and is safe to repeat:

```bash
sudo bash dev/install-build-deps.sh
```

## Other distributions

`dev/install-build-deps.sh` works on Ubuntu or Kubuntu only. Elsewhere, install your distribution's packages for the same things:

- CMake and Ninja
- KDE Extra CMake Modules
- the Qt 6 Declarative (QML and Quick) development files
- the Qt 6 Wayland client development files
- the Layer Shell Qt development files
- the Qt 6 QML test module
- the KDE Frameworks 6 StatusNotifierItem development files, for the tray entry

## Build, test and run

```bash
dev/build.sh             # build and run the unit tests
dev/build.sh --no-tests  # build only
dev/run.sh               # build, test, then start with three demo boxes
```

- The build tree goes under your cache folder, never inside the project folder. Configuring inside the project folder is refused.
- `dev/run.sh` with no arguments starts in demo mode: three boxes over folders made under the system temp directory, with a settings file beside them. Nothing in your home is touched. Pass any argument to leave demo mode off; a plain `dev/run.sh --report` uses your real settings file.
- `dev/run.sh --help` lists the options. `--toggle` hides or shows every box, `--settings` opens the settings window, `--quit` stops the running instance, and all three are sent to the running instance if there is one.

## Packaging

`./build-zip.sh` builds a release outside the project folder, runs the tests on it, and writes a zip for one user and a `.deb` into `Draggables Dist/`, with the source in `Draggables Git/`. The zip's `install.sh` installs for one user without root. The `.deb` is built only once a licence file exists in the project, because a package carries a copyright file that names it.

## Project layout

| Folder | Holds |
|---|---|
| `src/` | The program: C++ for the logic that is tested, QML for drawing |
| `tests/` | Unit tests |
| `data/` | The launcher entry template, the icons, and a per user install script for packaged builds |
| `dev/` | Scripts for building and running while developing |
| `docs/` | Building, using it, the manual checklist, and the README's images with the banner's source |

`dev/phase0/` is a small separate program, built only on request, that checked before the boxes were written that Plasma would draw a surface beneath its windows and let files be dropped on it. It is not part of the program.

Comments in the code that cite `PLAN.md` or `JOURNAL.md` refer to the plan and the work record, which are kept outside this repository, as is the backlog.

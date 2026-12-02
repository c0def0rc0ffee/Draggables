#!/usr/bin/env bash
# <summary>
# Installs Draggables for the current user from an unpacked release zip. No
# root, and nothing outside the user's own folders is touched.
#   ./install.sh
# </summary>
# <remarks>
# Copies the program and its icon to the user's data folder and writes a launcher entry
# that names the program's real path, so the application menu can start it
# and a second start from there reaches the running instance. Safe to run
# again: it replaces the program and the entry with the same ones, the
# program in one step by a rename, so a failure part way never leaves a
# broken one. It removes nothing. It does not register the program to start at login by
# itself: the program does that on its first real run, and the
# startWithSession line in its settings file switches it off.
# </remarks>
set -euo pipefail

if [ "$(id -u)" -eq 0 ]; then
    echo "Run this as yourself, not as root: it installs for one user." >&2
    exit 1
fi

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
bindir="$data/draggables/bin"
entry="$data/applications/draggables.desktop"
template="$here/share/draggables/draggables.desktop.in"
icon="$here/share/icons/hicolor/scalable/apps/draggables.svg"
icondir="$data/icons/hicolor/scalable/apps"

[ -x "$here/bin/draggables" ] || { echo "ERROR: bin/draggables not found beside this script" >&2; exit 1; }
[ -f "$template" ] || { echo "ERROR: $template not found" >&2; exit 1; }
[ -f "$icon" ] || { echo "ERROR: $icon not found" >&2; exit 1; }

mkdir -p "$bindir" "$(dirname "$entry")" "$icondir"
# Written beside the real name and then renamed over it, so the program is
# replaced in one step: a full disc or a kill part way leaves the one that was
# there, whole, and never a cut short file under the real name.
install -m 755 "$here/bin/draggables" "$bindir/draggables.new"
mv -f "$bindir/draggables.new" "$bindir/draggables"
# The launcher entry names its icon "draggables"; this is where the desktop
# looks for that name among the user's own icons.
install -m 644 "$icon" "$icondir/draggables.svg"
binary="$(readlink -f "$bindir/draggables")"

# The entry must name the real path of the program, with no link in between,
# and the template's comment header is for people reading the source.
grep -v '^#' "$template" | sed -e "s|@DRAGGABLES_EXEC@|$binary|" -e "s|@PROJECT_VERSION@|$("$binary" --version 2>/dev/null | awk '{print $NF}')|" > "$entry"
command -v kbuildsycoca6 >/dev/null && kbuildsycoca6 >/dev/null 2>&1 || true

echo "Draggables is installed for this user."
echo "Start it with: $binary"

#!/usr/bin/env bash
# <summary>
# Builds Draggables, runs the tests, then starts the program.
#   dev/run.sh [arguments for draggables]
# With no arguments it starts with --demo-boxes, the only way to have boxes
# until phase 4 brings the settings file.
# </summary>
# <remarks>
# Everything the program prints also goes to a dated log under the cache
# directory, headed by the desktop and Qt versions, so measurements can be
# copied into JOURNAL.md. The log carries no paths from this machine beyond
# its own location, which is printed last and is not for copying.
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="${XDG_CACHE_HOME:-$HOME/.cache}/draggables/build"
logdir="${XDG_CACHE_HOME:-$HOME/.cache}/draggables/run-logs"
log="$logdir/$(date +%Y-%m-%dT%H-%M-%S).log"

"$root/dev/build.sh"

if [ $# -eq 0 ]; then
    set -- --demo-boxes
fi

mkdir -p "$logdir"
{
    echo "DRAGGABLES run=$(date -Iseconds)"
    echo "DRAGGABLES plasma=$(plasmashell --version 2>/dev/null | awk '{print $2}' || echo unknown)"
    echo "DRAGGABLES qt=$(qmake6 -query QT_VERSION 2>/dev/null || echo unknown)"
    echo "DRAGGABLES session=${XDG_SESSION_TYPE:-unknown} desktop=${XDG_CURRENT_DESKTOP:-unknown}"
    echo "DRAGGABLES args=$*"
} | tee "$log"

export QT_FORCE_STDERR_LOGGING=1
"$build/src/draggables" "$@" 2>&1 | tee -a "$log"
echo "DRAGGABLES log=$log"

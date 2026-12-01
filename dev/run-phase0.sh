#!/usr/bin/env bash
# <summary>
# Builds the phase 0 proof outside the project folder, runs it, and keeps a
# log of the run.
#   dev/run-phase0.sh [arguments for draggables-phase0]
# </summary>
# <remarks>
# Nothing is built inside the project folder: the build tree goes under the
# cache directory, because the folder is synced and a build tree embeds
# absolute paths. Needs no root and installs nothing: unlike Wobbledock's
# proof, this one asks the compositor for nothing that needs a launcher
# entry. Every line the program prints goes both to the terminal and to a
# dated log under the cache directory, headed by the desktop and Qt versions,
# so the evidence can be copied into docs/probe-<date>/ afterwards with the
# home path replaced. Pass --help to see the program's options (--auto-quit,
# --strip, --layer).
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="${XDG_CACHE_HOME:-$HOME/.cache}/draggables/build"
logdir="${XDG_CACHE_HOME:-$HOME/.cache}/draggables/phase0-logs"
log="$logdir/$(date +%Y-%m-%dT%H-%M-%S).log"

for tool in cmake ninja; do
    command -v "$tool" >/dev/null || { echo "ERROR: $tool is not installed. Run dev/install-build-deps.sh with sudo first." >&2; exit 1; }
done

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DDRAGGABLES_BUILD_PHASE0=ON
cmake --build "$build" --target draggables-phase0

mkdir -p "$logdir"
{
    echo "PHASE0 run=$(date -Iseconds)"
    echo "PHASE0 plasma=$(plasmashell --version 2>/dev/null | awk '{print $2}' || echo unknown)"
    echo "PHASE0 qt=$(qmake6 -query QT_VERSION 2>/dev/null || echo unknown)"
    echo "PHASE0 session=${XDG_SESSION_TYPE:-unknown} desktop=${XDG_CURRENT_DESKTOP:-unknown}"
    echo "PHASE0 args=$*"
} | tee "$log"

export QT_FORCE_STDERR_LOGGING=1
"$build/dev/phase0/draggables-phase0" "$@" 2>&1 | tee -a "$log"
echo "PHASE0 log=$log"

#!/usr/bin/env bash
# <summary>
# Configures and builds Draggables outside the project folder and runs the
# unit tests.
#   dev/build.sh [--no-tests] [--build-type Debug|RelWithDebInfo|Release]
# --no-tests skips ctest only; the test executables are still built. The
# build type defaults to RelWithDebInfo, the configuration the journal
# measurements are taken on. Exit status is that of the first step to fail:
# configure, build or tests.
# </summary>
# <remarks>
# The build tree goes under the cache directory, never in the project folder,
# because the folder is synced and a build tree embeds absolute paths; the
# top level CMakeLists.txt refuses an in source build anyway. Needs cmake and
# ninja; dev/install-build-deps.sh is the one root step that installs them.
# Prints the build directory at the end so a caller can find the binary. A
# failing test fails the script, which is what a gate is for.
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="${XDG_CACHE_HOME:-$HOME/.cache}/draggables/build"
build_type="RelWithDebInfo"
run_tests=1

while [ $# -gt 0 ]; do
    case "$1" in
        --no-tests) run_tests=0 ;;
        --build-type) build_type="$2"; shift ;;
        *) echo "ERROR: unknown argument $1" >&2; exit 1 ;;
    esac
    shift
done

for tool in cmake ninja; do
    command -v "$tool" >/dev/null || { echo "ERROR: $tool is not installed. Run dev/install-build-deps.sh with sudo first." >&2; exit 1; }
done

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE="$build_type" -Wno-dev
cmake --build "$build"

if [ "$run_tests" -eq 1 ]; then
    ctest --test-dir "$build" --output-on-failure
fi

echo "BUILD_DIR=$build"

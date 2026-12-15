#!/usr/bin/env bash
# <summary>
# Checks that the release build's search of the compiled program for this
# machine's home path (assert_binary_clean in build-zip.sh) finds it wherever
# it sits, and passes a clean file. Does the same for its search of a zip for
# entries that must not ship (assert_entries_clean), and of the .deb for names
# kept on this machine or that look like secrets (assert_deb_clean).
#   tests/tst_leakgate.sh <path to build-zip.sh>
# </summary>
# <remarks>
# Each function is cut out of build-zip.sh and run on files made here, so the
# real text is tested without a build. The files are large, and one carries
# the path in its first line, because the fault of 15/12/2026 only showed
# when a match came early in a lot of output: grep stopped reading, the
# program feeding it was killed, and under pipefail that read as "clean".
# The zip with a bad entry first has 60000 more after it for the same reason:
# at 4000 the fault did not show. HOME is a made up path, so no real one is written anywhere. Exit 0 when
# every case is right, 1 otherwise.
# </remarks>
set -euo pipefail

script="$1"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
export HOME="/planted/home-for-the-test"

# <summary>Stands in for build-zip.sh's die: says why and stops the subshell the check runs in.</summary>
# <param name="$*">The message.</param>
die() { echo "refused: $*"; exit 1; }

for name in assert_binary_clean assert_entries_clean assert_deb_clean; do
    body="$(sed -n "/^$name() {\$/,/^}\$/p" "$script")"
    [ -n "$body" ] || { echo "FAIL: $name not found in build-zip.sh"; exit 1; }
    eval "$body"
done

seq 1000000 1200000 > "$work/filler"
{ echo "$HOME/src/x.cpp"; cat "$work/filler"; } > "$work/early"
{ cat "$work/filler"; echo "$HOME/src/x.cpp"; } > "$work/late"

failed=0
for where in early late; do
    if ( assert_binary_clean "$work/$where" ) >/dev/null; then
        echo "FAIL: a home path that comes $where in the file was not found"
        failed=1
    fi
done
( assert_binary_clean "$work/filler" ) || { echo "FAIL: a clean file was refused"; failed=1; }
if ( assert_binary_clean "$work/missing" ) >/dev/null 2>&1; then
    echo "FAIL: a file that cannot be read passed as clean"
    failed=1
fi

python3 - "$work" <<'PY'
import sys
import zipfile


def make(name, entries):
    """
    <summary>Writes a zip with the given entry names, kept exactly as given.</summary>
    <param name="name">File name, without .zip, in the work folder.</param>
    <param name="entries">The entry names, in order.</param>
    """
    with zipfile.ZipFile('{}/{}.zip'.format(sys.argv[1], name), 'w') as z:
        for entry in entries:
            z.writestr(entry, 'x')


many = ['files/entry-{}.txt'.format(i) for i in range(60000)]
make('early', ['.git/config'] + many)
make('late', many + ['.git/config'])
make('backslash', ['dir\\file.txt'])
make('modules', ['web/node_modules/x.js'])
make('clean', ['bin/program', '.gitignore', '.gitattributes'])
PY
for bad in early late backslash modules missing; do
    if ( assert_entries_clean "$work/$bad.zip" ) >/dev/null 2>&1; then
        echo "FAIL: the zip \"$bad\" passed as clean"
        failed=1
    fi
done
( assert_entries_clean "$work/clean.zip" ) || { echo "FAIL: a clean zip was refused"; failed=1; }

# The patterns are made up: the real ones are never written in a tracked file.
local_patterns=( "KEPT.md" "NOTES*.md" ".localtool/" "READ FIRST.md" )

# <summary>Builds a small .deb in the work folder holding the given files, each one empty.</summary>
# <param name="$1">Its name, without .deb.</param>
# <param name="$2...">Paths of the files, from the root of the package.</param>
make_deb() {
    local root="$work/deb-$1" name="$1" path; shift
    mkdir -p "$root/DEBIAN"
    printf 'Package: leakgate\nVersion: 1\nArchitecture: all\nMaintainer: Test <test@example.test>\nDescription: test\n' > "$root/DEBIAN/control"
    for path in "$@"; do
        mkdir -p "$root/$(dirname "$path")"
        : > "$root/$path"
    done
    dpkg-deb --root-owner-group -Znone --build "$root" "$work/$name.deb" >/dev/null
}

if command -v dpkg-deb >/dev/null; then
    make_deb plain usr/share/doc/KEPT.md
    make_deb wildcard usr/share/doc/NOTES-2.md
    make_deb folder usr/share/.localtool/settings
    make_deb space "usr/share/doc/READ FIRST.md"
    make_deb secret usr/share/my-password.txt
    # A match early in a very long list, for the private names and the secrets.
    mkdir -p "$work/deb-longkept/usr/share" "$work/deb-longsecret/usr/share"
    ( cd "$work/deb-longkept/usr/share" && seq -f 'file-%g' 50000 | xargs touch )
    ( cd "$work/deb-longsecret/usr/share" && seq -f 'file-%g' 50000 | xargs touch )
    make_deb longkept a/KEPT.md
    make_deb longsecret a/my-password.txt
    echo "not a package" > "$work/broken.deb"
    make_deb clean usr/bin/program usr/share/doc/README.md usr/share/doc/KEPT.md.txt
    for bad in plain wildcard folder space secret longkept longsecret broken; do
        if ( assert_deb_clean "$work/$bad.deb" ) >/dev/null 2>&1; then
            echo "FAIL: the .deb \"$bad\" passed as clean"
            failed=1
        fi
    done
    ( assert_deb_clean "$work/clean.deb" ) || { echo "FAIL: a clean .deb was refused"; failed=1; }
else
    echo "SKIPPED: the .deb cases, dpkg-deb is not installed"
fi
[ "$failed" = 0 ] && echo "all cases right"
exit "$failed"
